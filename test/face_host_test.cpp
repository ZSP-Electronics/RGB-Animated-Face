// Host-side test for the face: drawn through ZGFX (ZgfxCanvas), through a TFT_eSPI sprite
// (GfxCanvas), and the interactions (single task: interaction_thread_test.cpp
// covers several). ZGFX is only a test dependency: the library has none.
// No framework, no firmware. From the library root, with ZGFX checked out next to it:
//   g++ -std=c++17 -Wall -fsanitize=address,undefined -I test/stub -I src -I ../ZGFX/src test/face_host_test.cpp src/*.cpp src/canvas/*.cpp src/interactions/*.cpp $(find ../ZGFX/src -name '*.cpp') -o face_test && ./face_test
//
// Not part of the PlatformIO build (only src/ is).
//
// The face is built in memory pre-filled with junk, the way `new` hands it out on the
// device, so a member left uninitialised shows up here instead of as stretched or
// flickering eyes on the panel.

#include "RGBRoboFace.h"
#include "canvas/ZgfxCanvas.h"
#include "interactions/Interactions.h"
#include <new>
#include <string.h>
#include <vector>

unsigned long g_millis = 0;

using namespace zgfx;

// The smallest zgfx::Widget around the face: what an application wraps it in to put it on
// a zgfx::Screen (tick -> takeDirty -> invalidate, draw -> render).
class FaceWidget : public Widget
{
public:
    explicit FaceWidget(const Rect &area) : Widget(area), _face(area.w, area.h) { _face.begin(area.w, area.h); }
    RGBroboFace &face() { return _face; }
    void tick()
    {
        _face.tick();
        FaceRect dirty[Animated_Face::MAX_DIRTY];
        const uint8_t n = _face.takeDirty(dirty);
        for (uint8_t i = 0; i < n; i++)
        {
            Rect r = toZgfx(dirty[i]);
            r.x += _bounds.x;
            r.y += _bounds.y;
            invalidate(r);
        }
    }
    void draw(Canvas &c) override
    {
        ZgfxCanvas fc(c);
        _face.render(fc, _bounds.x, _bounds.y);
    }
    bool opaque() const override { return true; }

private:
    RGBroboFace _face;
};

static int g_checks = 0;
static int g_failed = 0;

#define CHECK(...)                                                       \
    do                                                                   \
    {                                                                    \
        g_checks++;                                                      \
        if (!(__VA_ARGS__))                                              \
        {                                                                \
            g_failed++;                                                  \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #__VA_ARGS__); \
        }                                                                \
    } while (0)

static const int SCR_W = 480, SCR_H = 480;
static const int EYE_W = 130, EYE_H = 160;
static const int FRAME_MS = 46; // a UI frame that presents: two vsyncs at 12 MHz

// A FaceWidget constructed over junk bytes, configured like UI_Home.
struct JunkFace
{
    alignas(FaceWidget) unsigned char mem[sizeof(FaceWidget)];
    FaceWidget *w;

    explicit JunkFace(bool animate)
    {
        memset(mem, 0xA5, sizeof(mem));
        w = new (mem) FaceWidget(Rect{0, 0, SCR_W, SCR_H});
        RGBroboFace &f = w->face();
        f.setEyeWidth(EYE_W);
        f.setEyeHeight(EYE_H);
        f.setEyeBorderradius(40);
        f.setEyeSpacebetween(20);
        if (animate)
        {
            f.setAutoblinker(true, 2, 4);
            f.setCuriosity(true);
            f.setPositionDistance(15);
        }
    }
    ~JunkFace() { w->~FaceWidget(); }
};

// Bounding box of the non-background pixels.
static Rect paintedBox(const std::vector<color_t> &px, color_t bg)
{
    int x0 = SCR_W, y0 = SCR_H, x1 = -1, y1 = -1;
    for (int i = 0; i < SCR_W * SCR_H; i++)
    {
        if (px[i] == bg)
            continue;
        int x = i % SCR_W, y = i / SCR_W;
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    if (x1 < 0)
        return Rect{0, 0, 0, 0};
    return Rect{(int16_t)x0, (int16_t)y0, (int16_t)(x1 - x0 + 1), (int16_t)(y1 - y0 + 1)};
}

// A still face must settle to the configured size, whatever the memory held before.
static void testStillFaceSize()
{
    srand(1);
    g_millis = 0;
    JunkFace jf(false);
    RGBroboFace &f = jf.w->face();
    for (int i = 0; i < 100; i++)
    {
        g_millis += FRAME_MS;
        jf.w->tick();
    }

    std::vector<color_t> px(SCR_W * SCR_H);
    Canvas c(px.data(), SCR_W, SCR_H);
    jf.w->draw(c);
    Rect box = paintedBox(px, f.backgroundColor());
    CHECK(box.h >= EYE_H - 4 && box.h <= EYE_H + 4);
    CHECK(box.w >= 2 * EYE_W && box.w <= 2 * EYE_W + 60);
    // centred on the screen
    CHECK(box.y + box.h / 2 > SCR_H / 2 - 10 && box.y + box.h / 2 < SCR_H / 2 + 10);

    // Nothing moves, so nothing is reported dirty.
    FaceRect d[Animated_Face::MAX_DIRTY];
    g_millis += FRAME_MS;
    f.tick();
    f.takeDirty(d);
    g_millis += FRAME_MS;
    f.tick();
    CHECK(f.takeDirty(d) == 0);
}

// The firmware's loop: tick, partial redraw into the back buffer, swap. After every
// presented frame the visible buffer must equal a from-scratch render, and the eyes must
// stay within their configured size while they blink and wander.
static void testDoubleBufferedAnimation()
{
    srand(2);
    g_millis = 0;
    JunkFace jf(true);
    RGBroboFace &f = jf.w->face();
    Screen screen(SCR_W, SCR_H, colors::Black);
    screen.add(jf.w);

    std::vector<color_t> fb[2] = {std::vector<color_t>(SCR_W * SCR_H, 0), std::vector<color_t>(SCR_W * SCR_H, 0)};
    std::vector<color_t> ref(SCR_W * SCR_H);
    std::vector<color_t> scratch(480 * 16); // the firmware's UI_SCRATCH_PIXELS
    int front = 0, presented = 0, mismatched = 0, tooBig = 0, minH = SCR_H, maxH = 0;

    for (int frame = 0; frame < 20000; frame++) // ~15 minutes
    {
        g_millis += FRAME_MS;
        jf.w->tick();
        int back = 1 - front;
        Canvas c(fb[back].data(), SCR_W, SCR_H);
        if (screen.render(c, scratch.data(), scratch.size()))
        {
            presented++;
            front = back;

            Canvas rc(ref.data(), SCR_W, SCR_H);
            rc.clear(colors::Black);
            jf.w->draw(rc);
            if (fb[front] != ref && mismatched++ < 5)
                printf("  frame %d (t=%lu ms): visible buffer differs from a full render\n", frame, g_millis);

            Rect box = paintedBox(ref, f.backgroundColor());
            if (box.h > maxH) maxH = box.h;
            if (box.h < minH) minH = box.h;
            if (box.h > EYE_H + 20 && tooBig++ < 5)
                printf("  frame %d: eyes %d px tall\n", frame, box.h);
        }
        screen.endFrame();
    }

    CHECK(presented > 1000); // it really animated
    CHECK(mismatched == 0);
    CHECK(tooBig == 0);
    CHECK(minH < 20); // blinks close the eyes
    CHECK(maxH >= EYE_H - 4);
}

static uint16_t swap16(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }

static int countPixels(const TFT_eSprite &s, uint16_t v)
{
    int n = 0;
    for (int i = 0; i < s.w * s.h; i++) n += s.buf[i] == v;
    return n;
}

// begin(&sprite) + update(): what Robi's ZSPR_01 does. The colours must land in the
// sprite in the sprite's own byte order, whichever that is.
static void testSpriteAdapter()
{
    const uint16_t bg = 0x001F, eye = 0x07E0; // blue, green: both change when swapped
    for (bool swaps : {true, false})
    {
        TFT_eSprite::swaps = swaps;
        TFT_eSprite spr;
        spr.createSprite(200, 160);
        g_millis = 1000;
        RGBroboFace f;
        f.begin(&spr);
        f.setEyeWidth(50);
        f.setEyeHeight(60);
        f.setBGColor(bg);
        f.setEyeColor(eye);
        CHECK(spr.buf[0] == 0xA5A5); // begin() draws nothing

        g_millis += 500;
        f.update();
        const uint16_t wantBg = swaps ? swap16(bg) : bg;
        const uint16_t wantEye = swaps ? swap16(eye) : eye;
        CHECK(spr.buf[0] == wantBg);                       // corner: background
        CHECK(spr.buf[199 + 159 * 200] == wantBg);
        CHECK(countPixels(spr, wantEye) > 1000);            // the eyes are there...
        CHECK(countPixels(spr, swaps ? eye : swap16(eye)) == 0); // ...in one byte order only
        CHECK(countPixels(spr, 0xA5A5) == 0);               // the whole frame was drawn

        // No time passed: nothing to redraw, and the buffer must not be swapped again.
        f.update();
        CHECK(spr.buf[0] == wantBg);
        CHECK(countPixels(spr, wantEye) > 1000);
    }

    // No sprite memory (createSprite failed): update() does nothing rather than crash.
    TFT_eSprite empty;
    RGBroboFace f;
    f.begin(&empty);
    f.update();
    TFT_eSprite::swaps = true;
}

static void settle(RGBroboFace &f, int frames = 80)
{
    for (int i = 0; i < frames; i++)
    {
        g_millis += FRAME_MS;
        f.tick();
    }
}

// Where an eye was drawn: the box of non-background pixels in its half of the screen (the
// faces these tests draw have no mouth). side is LEFT or RIGHT.
static void eyeBox(const std::vector<color_t> &px, uint16_t bg, int side, int &x, int &y, int &w, int &h)
{
    int x0 = SCR_W, y0 = SCR_H, x1 = -1, y1 = -1;
    const int from = side == LEFT ? 0 : SCR_W / 2, to = side == LEFT ? SCR_W / 2 : SCR_W;
    for (int yy = 0; yy < SCR_H; yy++)
        for (int xx = from; xx < to; xx++)
            if (px[yy * SCR_W + xx] != bg)
            {
                if (xx < x0) x0 = xx;
                if (xx > x1) x1 = xx;
                if (yy < y0) y0 = yy;
                if (yy > y1) y1 = yy;
            }
    x = x0;
    y = y0;
    w = x1 - x0 + 1;
    h = y1 - y0 + 1;
}

// An interaction that counts what the list does with it. `fire` decides check().
struct Counter : InteractionBase
{
    bool fire = true;
    int checks = 0, performs = 0;
    unsigned long lastNow = 0;
    void (*onPerform)(Counter &) = nullptr;
    bool check() override { checks++; lastNow = now(); return fire; }
    void perform() override { performs++; if (onPerform) onPerform(*this); }
};

static InteractionList *g_list = nullptr;
static Counter *g_other = nullptr;

static void frame(RGBroboFace &f)
{
    g_millis += FRAME_MS;
    CHECK(f.tick());
}

// The interaction list: add/attach, capacity, enable, removal at any point (mid-frame
// included), lifetimes, and EyeTouchBlink driven through a SharedTouch.
static void testInteractions()
{
    srand(3);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    f.setEyeSpacebetween(20);
    f.setAutoblinker(false);
    settle(f);
    CHECK(f.frameHook() == nullptr);

    Interactions<3> list(f);
    CHECK(f.frameHook() == &list && list.capacity() == 3 && list.count() == 0);

    // The face's eye helpers.
    const FaceRect L = f.eyeBounds(LEFT), R = f.eyeBounds(RIGHT);
    const int lx = L.x + L.w / 2, ly = L.y + L.h / 2, rx = R.x + R.w / 2, ry = R.y + R.h / 2;
    CHECK(L.w == EYE_W && L.h == EYE_H);
    CHECK(lx < SCR_W / 2 && rx > SCR_W / 2);
    CHECK(f.eyeAt(lx, ly) == LEFT && f.eyeAt(rx, ry) == RIGHT && f.eyeAt(0, 0) == -1);
    CHECK(f.eyeAt(R.x + R.w + 10, ry, 20) == RIGHT && f.eyeAt(R.x + R.w + 30, ry, 20) == -1);

    // add() then attach(), chained; touches through a SharedTouch.
    SharedTouch touch;
    touch.press(lx, ly); // before attach: not ours
    touch.release();
    EyeTouchBlink eyeTouch;
    CHECK(&list.add(eyeTouch).attach(&touch) == &eyeTouch);
    CHECK(eyeTouch.added() && list.contains(eyeTouch) && list.count() == 1);
    frame(f);
    CHECK(!f.eyeBlinking(LEFT) && !f.eyeBlinking(RIGHT));

    touch.press(lx, ly); // the left eye: it blinks, the right does not
    frame(f);
    CHECK(f.eyeBlinking(LEFT) && !f.eyeBlinking(RIGHT) && eyeTouch.lastEye() == LEFT);
    touch.press(lx + 3, ly); // still the same press: no second blink
    settle(f);
    CHECK(!f.eyeBlinking(LEFT));
    touch.release();

    touch.press(R.x + R.w + 10, ry); // a tap between two frames, just outside the right eye
    touch.release();
    frame(f);
    CHECK(f.eyeBlinking(RIGHT) && !f.eyeBlinking(LEFT));
    settle(f);
    touch.press(R.x + R.w + 30, ry); // beyond the margin
    touch.release();
    frame(f);
    CHECK(!f.eyeBlinking(RIGHT));

    eyeTouch.setBlinkBoth(true);
    touch.press(rx, ry);
    touch.release();
    frame(f);
    CHECK(f.eyeBlinking(LEFT) && f.eyeBlinking(RIGHT));
    settle(f);

    // isEnabled(): the one-line switch. Still in the list, just skipped.
    CHECK(&eyeTouch.isEnabled(false) == &eyeTouch && !eyeTouch.isEnabled() && eyeTouch.added());
    touch.press(lx, ly);
    touch.release();
    frame(f);
    CHECK(!f.eyeBlinking(LEFT));
    eyeTouch.isEnabled(true);
    touch.press(lx, ly);
    touch.release();
    frame(f);
    CHECK(f.eyeBlinking(LEFT));
    settle(f);

    // Disabled: not even checked.
    Counter a, b, c, d;
    list.add(a);
    a.isEnabled(false);
    frame(f);
    CHECK(a.checks == 0);
    a.isEnabled(true);
    frame(f);
    CHECK(a.checks == 1 && a.performs == 1 && a.lastNow == g_millis);
    a.fire = false;
    frame(f);
    CHECK(a.checks == 2 && a.performs == 1);

    // Full, and already added.
    list.add(b);
    list.add(c);
    CHECK(!c.added() && list.count() == 3);
    list.add(a);
    CHECK(list.count() == 3);
    Interactions<2> other(f); // the face runs one list: the newest
    CHECK(f.frameHook() == &other);
    other.add(b);
    CHECK(!list.contains(c) && !other.contains(b) && b.added());
    f.setFrameHook(&list);

    // perform() removes itself and adds another: both take effect, nothing is skipped.
    a.fire = true;
    g_list = &list;
    g_other = &c;
    a.onPerform = [](Counter &self) { g_list->remove(self); g_list->add(*g_other); };
    const int bChecks = b.checks;
    frame(f);
    CHECK(!a.added() && c.added() && list.count() == 3); // c took a's slot
    CHECK(a.checks == 3 && b.checks == bChecks + 1 && c.checks == 0);
    frame(f);
    CHECK(a.checks == 3 && b.checks == bChecks + 2 && c.checks == 1);

    // remove() and clear().
    CHECK(list.remove(b) && !list.remove(b) && !b.added() && list.count() == 2);
    {
        Counter temp; // destroyed while added: leaves the list
        list.add(temp);
        CHECK(list.count() == 3);
    }
    CHECK(list.count() == 2);
    list.clear();
    CHECK(list.count() == 0 && !eyeTouch.added() && !c.added());

    // An interaction can drive the rest of the face, e.g. expressions.
    struct MakeHappy : InteractionBase
    {
        bool check() override { return face().expression() != Happy; }
        void perform() override { face().setEyeExpression(Happy); }
    } happy;
    list.add(happy);
    CHECK(f.expression() == Normal);
    frame(f);
    CHECK(f.expression() == Happy);

    // Added, attached and switched off in one line: in the list, never run.
    Counter off;
    list.add(off).isEnabled(false);
    frame(f);
    CHECK(off.added() && !off.isEnabled() && off.checks == 0);

    // A list destroyed first lets go of its interactions and of the face.
    {
        Interactions<1> temp(f);
        temp.add(d);
        CHECK(d.added());
    }
    CHECK(!d.added() && f.frameHook() == nullptr);
    frame(f); // no hook: the face just animates
}

// Tap (press and lift) at x, y, then run one frame.
static void tap(RGBroboFace &f, SharedTouch &touch, int x, int y)
{
    touch.press(x, y);
    touch.release();
    frame(f);
}

// AngerAfterEyeTouch: counts eye touches, gets Angry and shakes on the Nth, calms down after
// the angry time back to the earlier expression. Plus the face's shake() on its own.
static void testAngerAfterEyeTouch()
{
    srand(5);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    f.setAutoblinker(false);
    settle(f);
    const FaceRect rest = f.eyeBounds(LEFT);
    const int lx = rest.x + rest.w / 2, ly = rest.y + rest.h / 2;

    Interactions<2> list(f);
    SharedTouch touch;
    AngerAfterEyeTouch anger(3);
    list.add(anger).attach(&touch).setAngryTime(4000); // frames here are 46 ms

    tap(f, touch, lx, ly);
    tap(f, touch, 0, 0); // not an eye: does not count
    tap(f, touch, lx, ly);
    CHECK(anger.count() == 2 && !anger.angry() && f.expression() == Normal);

    tap(f, touch, lx, ly); // the 3rd: angry, shaking
    CHECK(anger.angry() && anger.count() == 0 && f.expression() == Angry && f.shaking());
    int lo = 1 << 30, hi = -(1 << 30);
    for (int i = 0; i < 20; i++) // the shake moves the eyes both ways
    {
        tap(f, touch, lx, ly); // pokes while angry are ignored
        const int x = f.eyeBounds(LEFT).x;
        if (x < lo) lo = x;
        if (x > hi) hi = x;
    }
    CHECK(anger.count() == 0);
    CHECK(hi - lo >= 6);
    settle(f, 30);
    CHECK(!f.shaking() && f.expression() == Angry);
    settle(f, 80); // past the angry time
    CHECK(!anger.angry() && f.expression() == Normal);
    CHECK(abs(f.eyeBounds(LEFT).x - rest.x) <= 1); // back where it was

    // The count starts over after the forget time.
    tap(f, touch, lx, ly);
    tap(f, touch, lx, ly);
    g_millis += 11000;
    tap(f, touch, lx, ly);
    CHECK(anger.count() == 1);

    // If the sketch changes the expression meanwhile, calming down leaves it alone.
    f.setEyeExpression(Happy);
    tap(f, touch, lx, ly);
    tap(f, touch, lx, ly);
    CHECK(anger.angry() && f.expression() == Angry);
    f.setEyeExpression(Focused);
    settle(f, 120);
    CHECK(!anger.angry() && f.expression() == Focused);
}

// SadnessAfterEyeTouch: Sad with tears on the Nth eye touch; the tears are drawn and
// repainted as they fall; they stop after the cry time.
static void testSadnessAfterEyeTouch()
{
    srand(6);
    std::vector<color_t> px(SCR_W * SCR_H);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    f.setAutoblinker(false);
    settle(f);
    const FaceRect eye = f.eyeBounds(LEFT);
    const int lx = eye.x + eye.w / 2, ly = eye.y + eye.h / 2;
    const uint16_t TEAR = 0x551F;
    auto tearPixels = [&]() {
        Canvas c(px.data(), SCR_W, SCR_H);
        ZgfxCanvas fc(c);
        f.render(fc);
        int n = 0;
        for (color_t p : px) n += p == TEAR;
        return n;
    };

    Interactions<2> list(f);
    SharedTouch touch;
    SadnessAfterEyeTouch sadness(2);
    list.add(sadness).attach(&touch).setCryTime(2000);
    CHECK(tearPixels() == 0);

    tap(f, touch, lx, ly);
    CHECK(!sadness.crying() && sadness.count() == 1);
    tap(f, touch, lx, ly);
    CHECK(sadness.crying() && f.expression() == Sad && f.tears());

    // Tears are drawn below the eyes, and every frame repaints where they fall.
    settle(f, 5);
    CHECK(tearPixels() > 0);
    FaceRect d[Animated_Face::MAX_DIRTY];
    f.takeDirty(d);
    frame(f);
    const uint8_t n = f.takeDirty(d);
    bool below = false;
    for (uint8_t i = 0; i < n; i++) below |= d[i].y + d[i].h > eye.y + eye.h + 10;
    CHECK(n > 0 && below);

    settle(f, 120); // past the cry time: dry, and back to Normal
    CHECK(!sadness.crying() && !f.tears() && f.expression() == Normal);
    CHECK(tearPixels() == 0);
}

// EmotionColor: the eye colour follows the expression, fading; emotions without a colour go
// back to the face's own colour (whatever the sketch last set, gradients included).
static void testEmotionColor()
{
    srand(7);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setAutoblinker(false);
    settle(f);
    Interactions<1> list(f);
    EmotionColor ec;
    list.add(ec);
    settle(f, 3);
    CHECK(f.eyeColor(LEFT).c0 == WHITE); // Normal has no colour: left alone

    auto show = [&](eEmotions e) { f.setEyeExpression(e); settle(f, 20); return f.eyeColor(LEFT).c0; };
    CHECK(show(Angry) == RED);
    CHECK(show(Excited) == ORANGE);
    CHECK(show(Happy) == YELLOW);
    CHECK(show(Disgust) == GREEN);
    CHECK(show(Sad) == BLUE);
    CHECK(show(Worried) == EmotionColor::WORRIED_GREY);
    CHECK(f.eyeColor(RIGHT).c0 == EmotionColor::WORRIED_GREY);
    CHECK(show(Normal) == WHITE); // back to the base colour
    CHECK(show(Focused) == WHITE);

    // It fades: one frame after the change, part of the way.
    f.setColorFadeTime(400);
    f.setEyeExpression(Angry);
    frame(f);
    frame(f);
    const uint16_t mid = f.eyeColor(LEFT).c0;
    CHECK(mid != WHITE && mid != RED && f.colorFading());
    settle(f, 20);
    CHECK(f.eyeColor(LEFT).c0 == RED);
    f.setColorFadeTime(300);

    // The base follows the sketch: a colour (or gradient) set while uncoloured comes back.
    show(Normal);
    f.setEyeColor(CYAN);
    settle(f, 20);
    CHECK(show(Sad) == BLUE);
    CHECK(show(Normal) == CYAN);
    f.setEyeColor(FaceGradient::vertical(WHITE, MAGENTA));
    settle(f, 20);
    CHECK(show(Happy) == YELLOW && f.eyeColor(LEFT).isSolid());
    show(Tired);
    CHECK(f.eyeColor(LEFT).kind == FaceGradient::Vertical && f.eyeColor(LEFT).c0 == WHITE && f.eyeColor(LEFT).c1 == MAGENTA);

    // Changing the table.
    ec.setColor(Focused, MAGENTA).clearColor(Angry);
    CHECK(ec.hasColor(Focused) && !ec.hasColor(Angry) && ec.color(Sad) == BLUE);
    CHECK(show(Focused) == MAGENTA);
    CHECK(show(Angry) == WHITE); // no colour now: back to the base (the gradient)
    CHECK(f.eyeColor(LEFT).c1 == MAGENTA);

    // A fixed base colour.
    ec.setBaseColor(GREEN);
    CHECK(show(Normal) == GREEN);

    // Worried is an expression of its own, with the frown.
    CHECK(f.expression() == Normal);
    f.setEyeExpression(Worried);
    CHECK(f.expression() == Worried && f.mouthShape() == MouthShape::Frown);
}

// Colour of the pixel at the centre of the left eye, after a full render.
static uint16_t leftEyePixel(RGBroboFace &f, std::vector<color_t> &px)
{
    Canvas c(px.data(), SCR_W, SCR_H);
    ZgfxCanvas fc(c);
    f.render(fc);
    int x, y, w, h;
    eyeBox(px, f.backgroundColor(), LEFT, x, y, w, h);
    return px[(y + h / 2) * SCR_W + x + w / 2];
}

// Colour changes fading over setColorFadeTime() (lerp / get_color_gradient are private, so
// they are checked through what gets drawn).
static void testColorFades()
{

    std::vector<color_t> px(SCR_W * SCR_H);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeColor(GREEN); // before the first tick: no fade
    settle(f);
    CHECK(leftEyePixel(f, px) == GREEN);

    f.setColorFadeTime(400);
    f.setEyeColor(RED);
    CHECK(f.colorFading());
    CHECK(leftEyePixel(f, px) == GREEN); // nothing until the next step
    g_millis += 200;
    f.tick();
    const uint16_t mid = leftEyePixel(f, px);
    CHECK(mid != GREEN && mid != RED);
    // halfway from GREEN (0, 63, 0) to RED (31, 0, 0), per channel and rounded: (16, 32, 0)
    CHECK(mid == (uint16_t)((16 << 11) | (32 << 5)));
    settle(f, 20);
    CHECK(!f.colorFading());
    CHECK(leftEyePixel(f, px) == RED);

    // A background change repaints the whole screen, not just the face.
    FaceRect d[Animated_Face::MAX_DIRTY];
    f.takeDirty(d);
    f.setColorFadeTime(0); // instant
    f.setBGColor(BLUE);
    CHECK(!f.colorFading());
    g_millis += FRAME_MS;
    f.tick();
    CHECK(f.takeDirty(d) == 1 && d[0] == (FaceRect{0, 0, SCR_W, SCR_H}));
    Canvas c(px.data(), SCR_W, SCR_H);
    ZgfxCanvas fc(c);
    f.render(fc);
    CHECK(px[0] == BLUE && px[SCR_W * SCR_H - 1] == BLUE);
}

// A canvas with no gradient fill of its own (like GfxCanvas): records the round-rect colours.
struct SolidOnlyCanvas : FaceCanvas
{
    std::vector<uint16_t> fills;
    void clear(uint16_t) override {}
    void fillRoundRect(int, int, int, int, int, uint16_t color) override { fills.push_back(color); }
    void drawLine(int, int, int, int, uint16_t) override {}
};

// Gradient eyes: drawn as a gradient through ZgfxCanvas, as the halfway blend elsewhere,
// faded like solid colours, and repainted when they change.
static void testGradientEyes()
{
    std::vector<color_t> px(SCR_W * SCR_H);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    settle(f);
    CHECK(f.eyeColor(LEFT).kind == FaceGradient::Solid);

    auto at = [&](int px_x, int px_y) { return px[px_y * SCR_W + px_x]; };
    auto draw = [&]() { Canvas c(px.data(), SCR_W, SCR_H); ZgfxCanvas fc(c); f.render(fc); };
    draw();
    int x, y, w, h;
    eyeBox(px, f.backgroundColor(), LEFT, x, y, w, h);
    CHECK(w == EYE_W && h == EYE_H);
    const int cx = x + w / 2;
    auto red = [](uint16_t c) { return (c >> 11) & 0x1F; };
    auto blue = [](uint16_t c) { return c & 0x1F; };

    // Vertical: RED at the top of the eye, BLUE at the bottom, a blend in between.
    FaceRect d[Animated_Face::MAX_DIRTY];
    f.takeDirty(d);
    CHECK(f.takeDirty(d) == 0);
    f.setColorFadeTime(0);
    f.setEyeColor(FaceGradient::vertical(RED, BLUE));
    settle(f, 1);
    CHECK(f.takeDirty(d) > 0); // the change is repainted
    CHECK(f.eyeColor(LEFT).kind == FaceGradient::Vertical && f.eyeColor(RIGHT).c1 == BLUE);
    draw();
    const uint16_t top = at(cx, y + 3), bottom = at(cx, y + h - 4), mid = at(cx, y + h / 2);
    CHECK(red(top) > 25 && blue(top) < 6);
    CHECK(blue(bottom) > 25 && red(bottom) < 6);
    CHECK(red(mid) > 8 && red(mid) < 24 && blue(mid) > 8 && blue(mid) < 24);

    // Radial: the centre is exactly the centre colour; per-eye gradients.
    f.setEyeColor(FaceGradient::radial(GREEN, BLUE), FaceGradient::horizontal(RED, GREEN));
    settle(f, 1);
    draw();
    CHECK(at(cx, y + h / 2) == GREEN);
    CHECK(f.eyeColor(RIGHT).kind == FaceGradient::Horizontal);
    CHECK(at(x + 2, y + h / 2) != at(x + w - 3, y + h / 2));

    // Without gradient fills: one solid colour, the halfway blend.
    SolidOnlyCanvas solid;
    f.setEyeColor(FaceGradient::vertical(GREEN, RED));
    settle(f, 1);
    f.render(solid);
    const uint16_t half = FaceGradient::vertical(GREEN, RED).midpoint();
    CHECK(half == (uint16_t)((16 << 11) | (32 << 5)));
    bool found = false;
    for (uint16_t c : solid.fills) found |= c == half;
    CHECK(found);

    // Back to a solid colour, faded: both gradient colours blend into it.
    f.setColorFadeTime(400);
    f.setEyeColor(WHITE);
    g_millis += 200;
    f.tick();
    const FaceGradient fading = f.eyeColor(LEFT);
    CHECK(fading.kind == FaceGradient::Vertical && fading.c0 != WHITE && fading.c1 != WHITE);
    settle(f, 20);
    CHECK(f.eyeColor(LEFT).kind == FaceGradient::Solid && f.eyeColor(LEFT).c0 == WHITE);
    draw();
    CHECK(at(cx, y + 3) == WHITE && at(cx, y + h - 4) == WHITE);
}

int main()
{
    testSpriteAdapter();
    testStillFaceSize();
    testDoubleBufferedAnimation();
    testInteractions();
    testAngerAfterEyeTouch();
    testSadnessAfterEyeTouch();
    testEmotionColor();
    testColorFades();
    testGradientEyes();

    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
