// Host-side test for the face: drawn through ZGFX (ZgfxCanvas), through a TFT_eSPI sprite
// (GfxCanvas), and the interactions. ZGFX is only a test dependency: the library has none.
// No framework, no firmware. From the library root, with ZGFX checked out next to it:
//   g++ -std=c++17 -Wall -fsanitize=address,undefined -I test/stub -I src -I ../ZGFX/src test/face_host_test.cpp src/*.cpp src/canvas/*.cpp $(find ../ZGFX/src -name '*.cpp') -o face_test && ./face_test
//
// Not part of the PlatformIO build (only src/ is).
//
// The face is built in memory pre-filled with junk, the way `new` hands it out on the
// device, so a member left uninitialised shows up here instead of as stretched or
// flickering eyes on the panel.

#include "RGBRoboFace.h"
#include "canvas/ZgfxCanvas.h"
#include "interactions/Interactions.h"
#include "interactions/ex/EyeTouchBlink.h"
#include "interactions/ex/AngerAfterEyeTouch.h"
#include "interactions/ex/SadnessAfterEyeTouch.h"
#include "interactions/ex/EmotionColor.h"
#include "interactions/ex/DizzyAfterShaking.h"
#include "interactions/ex/PetToSleep.h"
#include "interactions/ex/HappyOnGentleTap.h"
#include "interactions/ex/LookAtFinger.h"
#include "interactions/ex/TickleToLaugh.h"
#include "interactions/ex/SurprisedWhenPickedUp.h"
#include "interactions/ex/WorriedWhenTilted.h"
#include "interactions/ex/ScaredWhenFalling.h"
#include "interactions/ex/SleepWhenFaceDown.h"
#include "interactions/ex/LookWhereTurning.h"
#include "interactions/ex/TalkingMouth.h"
#include "interactions/ex/StartledByLoudNoise.h"
#include "interactions/ex/WakeOnVoice.h"
#include "interactions/ex/SquintInBrightLight.h"
#include "interactions/ex/NoticeSomeoneClose.h"
#include "interactions/ex/LowBatteryTired.h"
#include "interactions/ex/Boredom.h"
#include "interactions/ex/NightMode.h"
#include "interactions/ex/MoodDrift.h"
#include "marionette/FaceMarionette.h"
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

// The same without counting each pass, for checks inside long loops.
#define CHECK_QUIET(...)           \
    do                             \
    {                              \
        if (!(__VA_ARGS__))        \
            CHECK(!#__VA_ARGS__);  \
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
    bool check() override { checks++; lastNow = now(); return fire; }
    void perform() override { performs++; }
};

static void frame(RGBroboFace &f)
{
    g_millis += FRAME_MS;
    CHECK(f.tick());
}

// The interaction list: add/attach, capacity, enable, order, and EyeTouchBlink driven
// through a FaceTouch.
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

    // add() then attach(), chained; touches through a FaceTouch.
    FaceTouch touch;
    touch.press(lx, ly); // before attach: not ours
    touch.release();
    EyeTouchBlink eyeTouch;
    CHECK(&list.add(eyeTouch).attach(&touch) == &eyeTouch);
    CHECK(eyeTouch.added() && list.count() == 1);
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
    Counter a, b, c;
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
    CHECK(b.added() && !c.added() && list.count() == 3);
    list.add(a);
    CHECK(list.count() == 3);
    {
        Interactions<2> other(f); // the face runs one list: the newest
        CHECK(f.frameHook() == &other);
        other.add(b); // already in a list
        CHECK(other.count() == 0);
        other.add(c);
        CHECK(other.count() == 1 && c.added());
    }
    CHECK(f.frameHook() == nullptr); // a list destroyed lets go of the face
    f.setFrameHook(&list);

    // In the order added: eyeTouch, a, b. All enabled ones run every frame.
    const int aChecks = a.checks, bChecks = b.checks;
    frame(f);
    CHECK(a.checks == aChecks + 1 && b.checks == bChecks + 1);

    // An interaction can drive the rest of the face, e.g. expressions.
    struct MakeHappy : InteractionBase
    {
        bool check() override { return face().expression() != Happy; }
        void perform() override { face().setEyeExpression(Happy); }
    } happy;
    Interactions<2> list2(f);
    list2.add(happy);
    CHECK(f.expression() == Normal);
    frame(f);
    CHECK(f.expression() == Happy);

    // Added, attached and switched off in one line: in the list, never run.
    Counter off;
    list2.add(off).isEnabled(false);
    frame(f);
    CHECK(off.added() && !off.isEnabled() && off.checks == 0 && list2.count() == 2);
}

// Tap (press and lift) at x, y, then run one frame.
static void tap(RGBroboFace &f, FaceTouch &touch, int x, int y)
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
    FaceTouch touch;
    AngerAfterEyeTouch anger;
    CHECK(anger.touches() == 3); // the default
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
    FaceTouch touch;
    SadnessAfterEyeTouch sadness;
    CHECK(sadness.touches() == 3); // the default
    list.add(sadness).attach(&touch).setCryTime(2000);
    sadness.setTouches(2);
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

// FaceIMU: update() stores a sample and counts it; accel() / rotation() are the totals;
// orientation and heading.
static void testFaceIMU()
{
    FaceIMU imu;
    CHECK(imu.samples == 0 && imu.accel() == 0 && imu.rotation() == 0);
    imu.update(0, 0, 1, 0, 0, 0); // lying flat, still
    CHECK(imu.samples == 1 && imu.az == 1 && fabsf(imu.accel() - 1) < 1e-6f && imu.rotation() == 0);
    imu.update(3, 4, 0, 0, 30, 40); // a bump while turning
    CHECK(imu.samples == 2 && imu.ax == 3 && imu.gz == 40);
    CHECK(fabsf(imu.accel() - 5) < 1e-5f && fabsf(imu.rotation() - 50) < 1e-4f);

    // Orientation and heading are set on their own and do not count as samples.
    CHECK(imu.roll == 0 && imu.pitch == 0 && imu.yaw == 0 && imu.heading == 0);
    imu.setOrientation(10, -20, 90);
    CHECK(imu.roll == 10 && imu.pitch == -20 && imu.yaw == 90 && imu.samples == 2);
    imu.setHeading(370); // wrapped into 0..360
    CHECK(fabsf(imu.heading - 10) < 1e-4f);
    imu.setHeading(-90);
    CHECK(fabsf(imu.heading - 270) < 1e-4f);
}

// DizzyAfterShaking: a bump does nothing, a second of shaking makes it Confused and wobbling,
// a pause in the shaking starts the count over, and it recovers to the earlier expression.
static void testDizzyAfterShaking()
{
    srand(9);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    f.setAutoblinker(false);
    f.addMouth(true);
    settle(f);

    Interactions<1> list(f);
    FaceIMU imu;
    imu.update(0, 0, 3, 0, 0, 0); // before attach: not ours
    DizzyAfterShaking dizzy;
    list.add(dizzy).attach(&imu);
    frame(f);
    CHECK(!dizzy.shaking() && !dizzy.dizzy());

    // Shaking: a hard sample every other frame (92 ms apart, inside the 300 ms gap).
    auto shakeFor = [&](int ms) {
        for (int t = 0, k = 0; t < ms; t += FRAME_MS, k++)
        {
            if (k % 2 == 0) imu.update(k % 4 ? -2.5f : 2.5f, 0, 1, 0, 0, 0);
            else imu.update(0, 0, 1, 0, 0, 0); // passing through rest
            frame(f);
        }
    };
    auto still = [&](int ms) {
        for (int t = 0; t < ms; t += FRAME_MS)
        {
            imu.update(0, 0, 1, 0, 0, 0);
            frame(f);
        }
    };

    // Lying still, and a single bump: nothing.
    still(500);
    CHECK(!dizzy.shaking());
    imu.update(0, 0, 3, 0, 0, 0);
    frame(f);
    CHECK(dizzy.shaking());
    still(500);
    CHECK(!dizzy.shaking() && !dizzy.dizzy() && f.expression() == Normal);

    // Shaken for 0.6 s, a pause, 0.6 s again: never a whole second in one go.
    shakeFor(600);
    CHECK(dizzy.shaking() && !dizzy.dizzy());
    still(400);
    CHECK(!dizzy.shaking());
    shakeFor(600);
    CHECK(!dizzy.dizzy() && f.expression() == Normal);

    // Keep going past a second: dizzy.
    f.setEyeExpression(Happy);
    still(400);
    shakeFor(1200);
    CHECK(dizzy.dizzy() && f.expression() == Confused && f.mouthShape() == MouthShape::Neutral);
    CHECK(f.shaking());

    // More shaking while dizzy is ignored.
    shakeFor(500);
    CHECK(dizzy.dizzy() && !dizzy.shaking());

    // Recovers after the confused time (3 s from when it got dizzy), to Happy.
    still(3000);
    CHECK(!dizzy.dizzy() && f.expression() == Happy);

    // A fast spin on its own (gyro only) also counts as shaking.
    imu.update(0, 0, 1, 0, 400, 0);
    frame(f);
    CHECK(dizzy.shaking());
    still(500);

    // If the sketch changes the expression meanwhile, recovering leaves it alone.
    dizzy.setConfusedTime(1000);
    shakeFor(1200);
    CHECK(dizzy.dizzy());
    f.setEyeExpression(Sad);
    still(1200);
    CHECK(!dizzy.dizzy() && f.expression() == Sad);
}

// ---- The interaction ideas: one test each ---------------------------------------------------

// A face for an interaction test, settled and with nothing moving on its own.
static void quietFace(RGBroboFace &f, unsigned seed)
{
    srand(seed);
    g_millis = 0;
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    f.setAutoblinker(false);
    f.setCuriosity(false);
    f.addMouth(true);
    settle(f);
}

// Frames for about ms milliseconds.
static void run(RGBroboFace &f, int ms)
{
    for (int t = 0; t < ms; t += FRAME_MS)
        frame(f);
}

static void testPetToSleep()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 11);
    Interactions<1> list(f);
    FaceTouch touch;
    PetToSleep pet;
    list.add(pet).attach(&touch).setDrowseTime(1000);
    CHECK(pet.strokes() == 3);

    // A slow stroke: 6 frames (276 ms), 20 px a frame.
    auto stroke = [&](int frames) {
        touch.press(100, 400);
        frame(f);
        for (int k = 1; k <= frames; k++)
        {
            touch.press(100 + 20 * k, 400);
            frame(f);
        }
        touch.release();
        frame(f);
    };
    stroke(6);
    CHECK(pet.count() == 1);
    tap(f, touch, 100, 400); // a tap is not a stroke
    stroke(2);               // nor a quick flick (40 px, 92 ms)
    CHECK(pet.count() == 1);
    stroke(6);
    stroke(6);
    CHECK(pet.drowsy() && pet.count() == 0 && f.expression() == Tired);
    run(f, 1100);
    CHECK(!pet.drowsy() && f.expression() == Sleep);
    stroke(6); // asleep: strokes do nothing
    CHECK(pet.count() == 0 && f.expression() == Sleep);
}

static void testHappyOnGentleTap()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 12);
    Interactions<1> list(f);
    FaceTouch touch;
    HappyOnGentleTap gentle;
    list.add(gentle).attach(&touch);
    const FaceRect L = f.eyeBounds(LEFT);

    tap(f, touch, L.x + L.w / 2, L.y + L.h / 2); // on an eye: not for this one
    CHECK(!gentle.happy() && f.expression() == Normal);
    f.setEyeExpression(Focused);
    tap(f, touch, 5, 5); // a corner
    CHECK(gentle.happy() && f.expression() == Happy);
    run(f, 1500);
    tap(f, touch, 5, 5); // again: happy for longer
    run(f, 1500);
    CHECK(gentle.happy());
    run(f, 700);
    CHECK(!gentle.happy() && f.expression() == Focused);
}

static void testLookAtFinger()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 13);
    f.setPositionDistance(30);
    Interactions<1> list(f);
    FaceTouch touch;
    LookAtFinger look;
    list.add(look).attach(&touch);
    const FaceRect rest = f.eyeBounds(LEFT);

    touch.press(SCR_W - 10, rest.y + rest.h / 2); // far right, level with the eyes
    frame(f);
    CHECK(look.looking() == E);
    settle(f);
    CHECK(f.eyeBounds(LEFT).x > rest.x);
    touch.press(SCR_W / 2, 5); // straight up
    settle(f);
    CHECK(look.looking() == S && f.eyeBounds(LEFT).y < rest.y); // the face's S is up
    touch.press(5, SCR_H - 5); // down and left
    frame(f);
    CHECK(look.looking() == NW);
    touch.release();
    settle(f);
    // Straight ahead again (C is the exact centre; the start may round 1 px off it).
    CHECK(look.looking() == C && abs(f.eyeBounds(LEFT).x - rest.x) <= 1 && abs(f.eyeBounds(LEFT).y - rest.y) <= 1);
}

static void testTickleToLaugh()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 14);
    Interactions<1> list(f);
    FaceTouch touch;
    TickleToLaugh tickle;
    list.add(tickle).attach(&touch);

    for (int i = 0; i < 3; i++) tap(f, touch, 200, 400);
    CHECK(tickle.count() == 3 && !tickle.laughing());
    run(f, 1600); // too slow: the next tap starts a new run
    tap(f, touch, 200, 400);
    CHECK(tickle.count() == 1 && !tickle.laughing());
    for (int i = 0; i < 3; i++) tap(f, touch, 200, 400);
    CHECK(tickle.laughing() && f.expression() == Excited && f.shaking());
    run(f, 2100);
    CHECK(!tickle.laughing() && f.expression() == Normal);
}

static void testSurprisedWhenPickedUp()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 15);
    Interactions<1> list(f);
    FaceIMU imu;
    SurprisedWhenPickedUp up;
    list.add(up).attach(&imu);
    auto feed = [&](float az, int ms) {
        for (int t = 0; t < ms; t += FRAME_MS)
        {
            imu.update(0, 0, az, 0, 0, 0);
            frame(f);
        }
    };

    feed(1.6f, 46); // a jolt without resting first: nothing
    CHECK(!up.surprised());
    feed(1.0f, 500); // not rested long enough
    feed(1.6f, 46);
    CHECK(!up.surprised());
    f.setEyeExpression(Happy);
    feed(1.0f, 1100);
    CHECK(up.resting());
    feed(1.6f, 46); // lifted
    CHECK(up.surprised() && f.expression() == Surprised && !up.resting());
    feed(1.3f, 500); // carried about: no new surprise, and it stays surprised
    feed(1.0f, 1100);
    CHECK(!up.surprised() && f.expression() == Happy);
}

static void testWorriedWhenTilted()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 16);
    f.setPositionDistance(30);
    Interactions<1> list(f);
    FaceIMU imu;
    WorriedWhenTilted tilt;
    list.add(tilt).attach(&imu);
    const FaceRect rest = f.eyeBounds(LEFT);

    imu.setOrientation(20, 10, 0);
    run(f, 200);
    CHECK(!tilt.worried());
    imu.setOrientation(40, 0, 0); // right side down
    settle(f);
    CHECK(tilt.worried() && f.expression() == Worried && f.eyeBounds(LEFT).x > rest.x);
    imu.setOrientation(-40, 0, 0); // the other way: looks left
    settle(f);
    CHECK(tilt.worried() && f.eyeBounds(LEFT).x < rest.x);
    imu.setOrientation(0, 28, 0); // pitch, still past the level mark (25)
    settle(f);
    CHECK(tilt.worried());
    imu.setOrientation(0, 10, 0);
    settle(f);
    CHECK(!tilt.worried() && f.expression() == Normal && abs(f.eyeBounds(LEFT).x - rest.x) <= 1);
}

static void testScaredWhenFalling()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 17);
    Interactions<1> list(f);
    FaceIMU imu;
    ScaredWhenFalling fall;
    list.add(fall).attach(&imu);

    imu.update(0, 0, 1, 0, 0, 0);
    frame(f);
    imu.update(0, 0, 0.1f, 0, 0, 0); // weightless...
    frame(f);
    CHECK(fall.falling() && !fall.scared());
    imu.update(0.05f, 0, 0.1f, 0, 0, 0);
    frame(f);
    imu.update(0, 0.05f, 0.1f, 0, 0, 0);
    frame(f); // ...for 92 ms
    CHECK(fall.scared() && f.expression() == Surprised && f.shaking());
    imu.update(0, 0, 3, 0, 0, 0); // landed
    frame(f);
    CHECK(!fall.falling());
    run(f, 2100);
    CHECK(!fall.scared() && f.expression() == Normal);
}

static void testSleepWhenFaceDown()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 18);
    Interactions<1> list(f);
    FaceIMU imu;
    SleepWhenFaceDown down;
    list.add(down).attach(&imu).setFaceDownTime(1000);
    f.setEyeExpression(Happy);

    imu.update(0, 0, -1, 0, 0, 0);
    run(f, 500);
    CHECK(down.faceDown() && !down.asleep());
    imu.update(0, 0, 1, 0, 0, 0); // picked up before it slept
    frame(f);
    imu.update(0, 0, -1, 0, 0, 0);
    run(f, 1100);
    CHECK(down.asleep() && f.expression() == Sleep);
    imu.update(0, 0, -0.6f, 0, 0, 0); // tipping, not yet over
    frame(f);
    CHECK(down.asleep());
    imu.update(0, 0, 1, 0, 0, 0);
    frame(f);
    CHECK(!down.asleep() && f.expression() == Happy);
}

static void testLookWhereTurning()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 19);
    Interactions<1> list(f);
    FaceIMU imu;
    LookWhereTurning turn;
    list.add(turn).attach(&imu);

    imu.update(0, 0, 1, 0, 40, 0); // slow: no
    frame(f);
    CHECK(turn.looking() == C);
    imu.update(0, 0, 1, 0, 120, 0);
    frame(f);
    CHECK(turn.looking() == E);
    imu.update(0, 0, 1, 0, 0, 0);
    run(f, 400);
    CHECK(turn.looking() == E); // still holding
    run(f, 300);
    CHECK(turn.looking() == C);
    turn.setReverse(true);
    imu.update(0, 0, 1, 0, 120, 0);
    frame(f);
    CHECK(turn.looking() == W);
}

static void testTalkingMouth()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 20);
    Interactions<1> list(f);
    int level = 0;
    TalkingMouth talk;
    list.add(talk).attach(&level);

    frame(f);
    CHECK(talk.open() == 0);
    level = 128;
    frame(f);
    CHECK(talk.open() == 128);
    level = 999;
    frame(f);
    CHECK(talk.open() == 255);
    talk.setRange(100, 200);
    level = 150;
    frame(f);
    CHECK(talk.open() == 127);
    level = 50;
    frame(f);
    CHECK(talk.open() == 0);
}

static void testStartledByLoudNoise()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 21);
    Interactions<1> list(f);
    int level = 50;
    StartledByLoudNoise startle;
    list.add(startle).attach(&level);

    run(f, 500);
    CHECK(!startle.startled() && startle.average() == 50);
    level = 120; // louder, but not a bang
    frame(f);
    CHECK(!startle.startled());
    level = 50;
    run(f, 500);
    level = 300; // bang
    frame(f);
    CHECK(startle.startled() && f.expression() == Surprised && f.eyeBlinking(LEFT));
    run(f, 1600); // the sound goes on: the average catches up, no new start
    CHECK(!startle.startled() && f.expression() == Normal && startle.average() > 250);
    run(f, 500);
    CHECK(!startle.startled());
}

static void testWakeOnVoice()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 22);
    Interactions<1> list(f);
    int level = 300;
    WakeOnVoice wake;
    list.add(wake).attach(&level);

    frame(f); // awake already: nothing
    CHECK(f.expression() == Normal);
    f.setEyeExpression(Sleep);
    level = 100;
    run(f, 200);
    CHECK(f.expression() == Sleep);
    wake.setWakeExpression(Happy);
    level = 200;
    frame(f);
    CHECK(f.expression() == Happy && f.eyeBlinking(LEFT));
}

static void testSquintInBrightLight()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 23);
    Interactions<1> list(f);
    int light = 400;
    SquintInBrightLight squint;
    list.add(squint).attach(&light);
    f.setEyeExpression(Happy);

    light = 900; // a flash: too short
    run(f, 200);
    light = 400;
    run(f, 600);
    CHECK(squint.light() == SquintInBrightLight::Ok && f.expression() == Happy);
    light = 900;
    run(f, 600);
    CHECK(squint.light() == SquintInBrightLight::Bright && f.expression() == Focused);
    light = 50; // straight to dark
    run(f, 600);
    CHECK(squint.light() == SquintInBrightLight::Dark && f.expression() == Tired);
    light = 400;
    run(f, 600);
    CHECK(squint.light() == SquintInBrightLight::Ok && f.expression() == Happy);
}

static void testNoticeSomeoneClose()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 24);
    f.setPositionDistance(30);
    Interactions<1> list(f);
    int distance = 0; // nothing measured
    NoticeSomeoneClose notice;
    list.add(notice).attach(&distance);
    const FaceRect rest = f.eyeBounds(LEFT);
    f.setEyeExpression(Focused);

    run(f, 200);
    CHECK(!notice.someoneClose());
    distance = 1000;
    run(f, 200);
    CHECK(!notice.someoneClose());
    distance = 250;
    frame(f);
    CHECK(notice.someoneClose() && f.expression() == Happy);
    distance = 400; // between near and far: still here
    run(f, 300);
    CHECK(notice.someoneClose());
    distance = 800;
    frame(f);
    CHECK(!notice.someoneClose() && notice.lookingAround() && f.expression() == Focused);
    settle(f, 10);
    CHECK(f.eyeBounds(LEFT).x < rest.x); // glancing left first
    run(f, 1200);
    CHECK(!notice.lookingAround());
    settle(f);
    CHECK(abs(f.eyeBounds(LEFT).x - rest.x) <= 1);
}

static void testLowBatteryTired()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 25);
    Interactions<1> list(f);
    int battery = -1; // unknown
    LowBatteryTired low;
    list.add(low).attach(&battery);
    f.setEyeColor(CYAN);
    settle(f, 20);

    run(f, 200);
    CHECK(!low.low());
    battery = 50;
    run(f, 200);
    CHECK(!low.low());
    battery = 15;
    frame(f);
    settle(f, 20);
    CHECK(low.low() && f.expression() == Tired && f.eyeColor(LEFT).c0 == 0x7800);
    battery = 22; // charging, not there yet
    run(f, 200);
    CHECK(low.low());
    battery = 30;
    frame(f);
    settle(f, 20);
    CHECK(!low.low() && f.expression() == Normal && f.eyeColor(LEFT).c0 == CYAN);
}

static void testBoredom()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 26);
    Interactions<1> list(f);
    FaceTouch touch;
    Boredom bored;
    list.add(bored).attach(&touch).setBoredTime(2000);
    bored.setTiredTime(2000);

    run(f, 1500);
    f.setEyeExpression(Happy); // something happened: the clock starts over
    run(f, 1500);
    CHECK(bored.stage() == 0);
    run(f, 600);
    CHECK(bored.stage() == 1 && f.expression() == Skeptic);
    run(f, 2100);
    CHECK(bored.stage() == 2 && f.expression() == Tired);
    tap(f, touch, 10, 10); // someone is back
    CHECK(bored.stage() == 0 && f.expression() == Happy);
    f.setEyeExpression(Sleep); // asleep: never bored
    run(f, 5000);
    CHECK(bored.stage() == 0 && f.expression() == Sleep);
}

static void testNightMode()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 27);
    Interactions<1> list(f);
    int hour = -1;
    NightMode night;
    list.add(night).attach(&hour);
    f.setEyeExpression(Happy);

    run(f, 100);
    hour = 12;
    run(f, 100);
    CHECK(!night.night());
    hour = 23;
    frame(f);
    settle(f, 20);
    CHECK(night.night() && f.expression() == Sleep && f.eyeColor(LEFT).c0 == 0x4208);
    f.setEyeExpression(Surprised); // woken in the night: it stays awake
    hour = 3;
    run(f, 200);
    CHECK(f.expression() == Surprised);
    f.setEyeExpression(Sleep);
    hour = 7; // morning
    frame(f);
    settle(f, 20);
    CHECK(!night.night() && f.expression() == Happy && f.eyeColor(LEFT).c0 == WHITE);
    night.setNight(1, 5); // a night that does not wrap midnight
    hour = 23;
    run(f, 100);
    CHECK(!night.night());
    hour = 2;
    run(f, 100);
    CHECK(night.night());
}

static void testMoodDrift()
{
    RGBroboFace f(SCR_W, SCR_H);
    quietFace(f, 28);
    Interactions<1> list(f);
    MoodDrift drift;
    list.add(drift).setInterval(1000, 1000);
    drift.setMoodTime(500, 500);

    run(f, 900);
    CHECK(!drift.drifting() && f.expression() == Normal);
    run(f, 200);
    const eEmotions m = drift.mood();
    CHECK(drift.drifting() && f.expression() == m);
    CHECK(m == Happy || m == Focused || m == Skeptic || m == Excited);
    run(f, 600);
    CHECK(!drift.drifting() && f.expression() == Normal);

    // Only from home: with another expression showing it waits.
    const eEmotions only[] = {Excited};
    drift.setMoods(only, 1);
    f.setEyeExpression(Sad);
    run(f, 1200);
    CHECK(!drift.drifting() && f.expression() == Sad);
    f.setEyeExpression(Normal);
    bool drifted = false; // within the next wait (1 s), for its 0.5 s
    for (int t = 0; t < 1100; t += FRAME_MS)
    {
        frame(f);
        drifted |= drift.drifting() && f.expression() == Excited;
    }
    CHECK(drifted);
}

// Confused is an expression of its own: lopsided eyes, neutral mouth.
static void testConfused()
{
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.addMouth(true);
    f.setEyeExpression(Confused);
    CHECK(f.expression() == Confused && f.mouthShape() == MouthShape::Neutral);
    CHECK(Confused == Worried + 1 && Tired == Confused + 1 && EMOTIONS_COUNT == 15);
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

// Reaches the protected eye state, for what the public API does not report.
struct OpenFace : RGBroboFace
{
    OpenFace()
    {
        begin(SCR_W, SCR_H);
        setEyeWidth(EYE_W);
        setEyeHeight(EYE_H);
        setEyeBorderradius(40);
        setEyeSpacebetween(20);
    }
    const eyelid &lid(int eye, int side) const { return _eyes[eye].lids[side]; }
    int height(int eye) const { return _eyes[eye].height; }
    void run(int ms, int step = 20)
    {
        for (int t = 0; t < ms; t += step)
        {
            g_millis += step;
            tick();
        }
    }
    std::vector<color_t> draw()
    {
        std::vector<color_t> px(SCR_W * SCR_H);
        Canvas c(px.data(), SCR_W, SCR_H);
        ZgfxCanvas fc(c);
        render(fc);
        return px;
    }
    // Background rows above the lit part of an eye, u px from its left side.
    int gapAbove(const std::vector<color_t> &px, int eye, int u) const
    {
        const FaceRect b = eyeBounds(eye);
        int d = 0;
        while (d < b.h && px[(b.y + d) * SCR_W + b.x + u] == BLACK) d++;
        return d;
    }
};

// Setting the eyes' height, even every frame, must not reopen an eye that is closing.
static void testHeightDuringBlink()
{
    g_millis = 0;
    OpenFace f;
    f.run(1000);
    f.closeEyes(true, false);
    for (int i = 0; i < 30; i++)
    {
        f.setEyeHeight(EYE_H);
        f.run(20);
    }
    CHECK(f.height(LEFT) == 1 && f.height(RIGHT) == EYE_H);
    f.setEyeHeight(120, 140); // shut: the new height is the one it reopens to
    f.run(500);
    CHECK(f.height(LEFT) == 1 && f.height(RIGHT) == 140);
    f.openEyes();
    f.run(1000);
    CHECK(f.height(LEFT) == 120 && f.height(RIGHT) == 140);

    f.blinkEyes(); // a whole blink with the height written every frame
    int low = EYE_H;
    for (int i = 0; i < 50; i++)
    {
        f.setEyeHeight(EYE_H);
        f.run(20);
        if (f.height(LEFT) < low) low = f.height(LEFT);
    }
    CHECK(low < 20 && f.height(LEFT) == EYE_H);
}

// An expression chosen mid-blink ends up exactly as one chosen with the eyes open.
static void testExpressionDuringBlink()
{
    for (int e = 0; e < EMOTIONS_COUNT; e++)
    {
        g_millis = 0;
        OpenFace a, b;
        a.run(1000);
        a.setEyeExpression((eEmotions)e);
        a.run(2000);
        b.run(1000);
        b.blinkEyes();
        b.run(80);
        CHECK(b.height(LEFT) < EYE_H / 2);
        b.setEyeExpression((eEmotions)e);
        b.run(2000);
        CHECK(a.draw() == b.draw());
    }
}

// A slant that turns round (Angry to Sad and back) stays a straight edge on the way: the
// middle of the lid is never deeper than its deeper end.
static void testSlantStaysStraight()
{
    g_millis = 0;
    OpenFace f;
    f.setEyeBorderradius(0);
    f.setEyeExpression(Angry);
    f.run(2000);
    const eEmotions next[] = {Sad, Angry, Normal, Sad, Disgust, Worried, Furious};
    for (eEmotions e : next)
    {
        f.setEyeExpression(e);
        for (int i = 0; i < 60; i++)
        {
            f.run(10, 10);
            const std::vector<color_t> px = f.draw();
            for (int eye = LEFT; eye <= RIGHT; eye++)
            {
                const int l = f.gapAbove(px, eye, 2), m = f.gapAbove(px, eye, EYE_W / 2), r = f.gapAbove(px, eye, EYE_W - 3);
                CHECK(abs(2 * m - (l + r)) <= 4);
            }
        }
    }
}

static void testSetEyelid()
{
    g_millis = 0;
    OpenFace a, b;
    a.setEyeExpression(Angry);
    b.setEyelid(LEFT, TOP, 0, 0.5f);
    b.setEyelid(RIGHT, TOP, 0, 0.5f);
    a.run(2000);
    b.run(2000);
    CHECK(a.draw() == b.draw()); // inner is the nose side on both eyes

    a.setEyeExpression(Excited);
    b.setEyelid(LEFT, TOP, 0, 0);
    b.setEyelid(RIGHT, TOP, 0, 0);
    b.setEyelid(LEFT, BOTTOM, 0, 0, 0.5f, 2);
    b.setEyelid(RIGHT, BOTTOM, 0, 0, 0.5f, 2);
    a.run(2000);
    b.run(2000);
    CHECK(a.draw() == b.draw());

    b.setEyelid(LEFT, TOP, -3, NAN, 7, INFINITY); // clamped
    b.setEyelid(2, TOP, 1, 1, 1);                 // no such eye or lid: ignored
    b.setEyelid(LEFT, 2, 1, 1, 1);
    b.run(2000);
    CHECK(b.lid(LEFT, TOP).y1 == 0 && b.lid(LEFT, TOP).y2 == 0 && b.lid(LEFT, TOP).height == EYE_H);
    CHECK(b.lid(RIGHT, TOP).height == 0);
    b.draw();
}

static void testMouthCurve()
{
    g_millis = 0;
    OpenFace f;
    f.addMouth(true, 40);
    f.setMouthWidth(140);
    f.setMouthHeight(60);
    f.run(2000);
    const std::vector<color_t> shape = f.draw();
    CHECK(!f.mouthCurved());

    // The lit rows of the mouth in one column, u px from its middle. The eyes end at y = 240.
    auto rows = [&](int u, int &y0, int &y1) {
        const std::vector<color_t> px = f.draw();
        y0 = y1 = -1;
        for (int y = 250; y < SCR_H; y++)
            if (px[y * SCR_W + SCR_W / 2 + u] != BLACK)
            {
                if (y0 < 0) y0 = y;
                y1 = y;
            }
    };
    int c0, c1, e0, e1, last = 1000;
    for (int i = -4; i <= 4; i++) // the ends rise steadily against the middle, frown to smile
    {
        f.setMouthCurve(i / 4.0f);
        f.run(1500);
        rows(0, c0, c1);
        rows(60, e0, e1);
        CHECK(c0 > 0 && e0 > 0 && e0 - c0 < last);
        CHECK(i < 0 ? e0 > c0 : i > 0 ? e0 < c0 : abs(e0 - c0) <= 2);
        last = e0 - c0;
    }
    CHECK(f.mouthCurved() && f.mouthCurve() == 1.0f);

    const int thin = c1 - c0; // a smile opens too
    f.setMouthOpen(255);
    f.run(1500);
    rows(0, c0, c1);
    CHECK(thin <= 14 && c1 - c0 >= 55);

    f.setMouthCurve(-9);
    CHECK(f.mouthCurve() == -1.0f);
    f.setMouthCurve(NAN);
    CHECK(f.mouthCurve() == 0.0f);

    // Repainting only the dirty areas gives the same picture as repainting everything.
    std::vector<color_t> px = f.draw();
    FaceRect d[Animated_Face::MAX_DIRTY];
    f.takeDirty(d);
    px = f.draw();
    srand(3);
    for (int i = 0; i < 400; i++)
    {
        if (i % 10 == 0)
        {
            f.setMouthCurve((rand() % 201 - 100) / 100.0f);
            f.setMouthOpen(rand() % 256);
        }
        if (i % 97 == 96) f.setMouthShape((MouthShape)(rand() % 4));
        f.run(20);
        const uint8_t n = f.takeDirty(d);
        for (uint8_t k = 0; k < n; k++)
        {
            Canvas c(px.data(), SCR_W, SCR_H);
            c.setClip(toZgfx(d[k]));
            ZgfxCanvas fc(c);
            f.render(fc);
        }
        CHECK(px == f.draw());
    }

    f.setMouthOpen(0); // back to a shape: as if the curve had never been there
    f.setMouthCurve(1);
    f.setMouthShape(MouthShape::Neutral);
    f.run(2000);
    CHECK(!f.mouthCurved() && f.draw() == shape);
}

struct PuppetFace : OpenFace
{
    Interactions<2> list;
    FaceMarionette m;
    PuppetFace() : list(*this)
    {
        FaceSize s;
        s.eyeWidth = EYE_W;
        s.eyeHeight = EYE_H;
        s.eyeRadius = 40;
        s.eyeSpacing = 20;
        s.mouthWidth = 140;
        s.mouthHeight = 60;
        addMouth(true, 40);
        list.add(m).setSize(s);
    }
};

static bool near(float a, float b) { return fabsf(a - b) < 0.01f; }

static void testMarionetteMoods()
{
    CHECK(sizeof(FacePose) == FacePose::COUNT * sizeof(float));
    FacePose q;
    for (int i = 0; i < FacePose::COUNT; i++) q.set(i, (float)i);
    CHECK(q.eye[LEFT].width == 0 && q.eye[RIGHT].botRound == 19 && q.gazeX == 20 && q.blink == 27);

    // One full mood has the eyes of that expression (to the pixel of rounding).
    for (int e = 0; e < EMOTIONS_COUNT; e++)
    {
        if (e == Surprised) continue; // its own proportions
        g_millis = 0;
        OpenFace a;
        a.addMouth(true, 40);
        a.setEyeExpression((eEmotions)e);
        a.run(3000);
        PuppetFace b;
        b.m.setOnlyMood((eEmotions)e);
        b.run(3000);
        const std::vector<color_t> pa = a.draw(), pb = b.draw();
        int diff = 0;
        for (int i = 0; i < SCR_W * 245; i++) diff += pa[i] != pb[i];
        CHECK(diff <= 4 * EYE_W);
    }

    g_millis = 0;
    PuppetFace f;
    f.m.setMood(Angry, 0.5f).setMood(Happy, 0.25f);
    f.run(3000);
    CHECK(near(f.m.pose().eye[LEFT].topInner, 0.25f) && near(f.m.pose().eye[LEFT].botCover, 0.25f / 3));
    f.m.setMood(Angry, 1).setMood(Sad, 1).setMood(Happy, 0); // more than 1: shared
    f.run(3000);
    CHECK(near(f.m.pose().eye[RIGHT].topInner, 0.25f) && near(f.m.pose().eye[RIGHT].topOuter, 0.25f));
    CHECK(near(f.m.pose().mouthCurve, -0.7f));

    f.m.clearMoods(); // eases there, no jump
    f.run(20);
    CHECK(f.m.mood(Angry) > 0.8f);
    f.run(3000);
    CHECK(f.m.mood(Angry) == 0 && near(f.m.pose().mouthCurve, 0.2f));

    const int x = f.eyeBounds(LEFT).x, y = f.eyeBounds(LEFT).y;
    f.m.lookAt(1, 1);
    f.run(1500);
    CHECK(abs(f.eyeBounds(LEFT).x - x - 15) <= 1 && abs(f.eyeBounds(LEFT).y - y + 15) <= 1);
    f.m.lookAt(0, 0).setSpeech(0.8f);
    f.run(100);
    CHECK(near(f.m.pose().mouthOpen, 0.8f));

    f.setEyeExpression(Surprised); // from elsewhere: undone
    f.run(40);
    CHECK(f.expression() == Normal);
    f.m.setMood((eEmotions)99, 1).setMood(Happy, NAN).lookAt(NAN, INFINITY);
    f.run(100);
    CHECK(f.m.pose().valid());
}

static void testMarionettePoses()
{
    g_millis = 0;
    PuppetFace f;
    f.m.setOnlyMood(Sad);
    f.run(3000);
    FacePose p;
    p.mouthCurve = 0.5f;
    p.eye[LEFT].height = 50; // clamped
    CHECK(f.m.setPose(p));
    f.run(20);
    CHECK(f.m.posed() && f.m.pose().mouthCurve == 0.5f && near(f.m.pose().eye[LEFT].height, 1.6f));
    for (int i = 0; i < FacePose::COUNT; i++) // any bad number: the pose is refused
    {
        FacePose bad;
        bad.set(i, i % 2 ? NAN : -INFINITY);
        CHECK(!f.m.setPose(bad));
    }
    f.run(400);
    CHECK(f.m.posed() && f.m.pose().mouthCurve == 0.5f);
    f.run(200); // no new pose for 500 ms: back to sad
    CHECK(!f.m.posed() && near(f.m.pose().mouthCurve, -0.8f));

    // Blinks work while poses arrive 30 times a second, one for each rise past 0.5.
    int low = EYE_H, blinks = 0;
    bool down = false;
    for (int t = 0; t < 2000; t += 10)
    {
        if (t % 30 == 0)
        {
            FacePose b;
            b.blink = t >= 500 && t < 1500 ? 1 : 0;
            f.m.setPose(b);
        }
        f.run(10, 10);
        const int h = f.height(LEFT);
        if (t > 400 && h < low) low = h;
        if (t > 400 && !down && h < EYE_H / 2) { down = true; blinks++; }
        if (h > EYE_H * 9 / 10) down = false;
    }
    CHECK(low < 20 && blinks == 1 && f.height(LEFT) == EYE_H);

    // Any stream of poses: drawing stays in bounds, and an abrupt one still moves smoothly.
    srand(11);
    for (int i = 0; i < 300; i++)
    {
        FacePose r;
        for (int k = 0; k < FacePose::COUNT; k++) r.set(k, (rand() % 2001 - 1000) / 250.0f);
        CHECK(f.m.setPose(r));
        f.run(20);
        if (i % 10 == 0) f.draw();
    }
    f.m.setPose(FacePose());
    f.m.setPoseTimeout(5000);
    f.run(2000);
    FacePose tall;
    tall.eye[LEFT].height = tall.eye[RIGHT].height = 1.5f;
    f.m.setPose(tall);
    int step = 0, y = f.eyeBounds(LEFT).y + f.eyeBounds(LEFT).h / 2; // the eye's middle
    for (int i = 0; i < 100; i++)
    {
        f.run(10, 10);
        const int n = f.eyeBounds(LEFT).y + f.eyeBounds(LEFT).h / 2;
        if (abs(n - y) > step) step = abs(n - y);
        y = n;
    }
    CHECK(step <= 8);
}

// The network against sums done by hand, and the marionette using it.
static void testFaceModel()
{
    const int H = 2;
    std::vector<float> w(FaceModel::weightCount(H), 0.0f);
    CHECK(w.size() == (size_t)(2 * 31 + 2 * 3 + 28 * 3));
    const int IN = FaceModel::INPUTS, L2 = H * (IN + 1), L3 = L2 + H * (H + 1);
    w[Happy - 1] = 1;                             // unit 0 = tanh(happy + 0.1)
    w[H * IN] = 0.1f;
    w[IN + FaceModel::MOODS + 4] = 2;             // unit 1 = tanh(2 * touched)
    w[L2] = 1;                                    // second layer: 0 <- 0, 1 <- 1
    w[L2 + 3] = 1;
    w[L3 + 23 * H] = 0.25f;                       // mouthCurve += range 2 * (0.25 * unit 0 ...
    w[L3 + 23 * H + 1] = -0.5f;                   //                       - 0.5 * unit 1 + 0.05)
    w[L3 + 28 * H + 23] = 0.05f;
    w[L3 + 28 * H + 27] = 1;                      // blink: never corrected
    const FaceModel model(w.data(), (long)w.size(), H);
    CHECK(model.ready() && !FaceModel(w.data(), (long)w.size() - 1, H).ready() && !FaceModel(nullptr, 0, H).ready());

    g_millis = 0;
    PuppetFace f;
    FaceInputs in;
    in.touched = 1;
    CHECK(f.m.setModel(&model));
    f.m.setMood(Happy, 0.5f).setInputs(in);
    f.run(3000);
    const float want = 0.45f + 2 * (0.25f * tanhf(tanhf(0.6f)) - 0.5f * tanhf(tanhf(2)) + 0.05f);
    CHECK(fabsf(f.m.pose().mouthCurve - want) < 1e-4f && f.m.pose().blink == 0);
    CHECK(near(f.m.rules().mouthCurve, 0.45f));

    in = FaceInputs(); // the person's place and the voice work without a model
    in.personSeen = 1;
    in.personX = -0.5f;
    in.speech = 0.6f;
    in.roll = NAN;
    f.m.setInputs(in);
    CHECK(f.m.setModel(nullptr));
    f.run(100);
    CHECK(near(f.m.pose().gazeX, -0.5f) && near(f.m.pose().mouthOpen, 0.6f));

    w[L3] = NAN; // a broken model: the moods carry on
    f.m.setModel(&model);
    f.run(100);
    CHECK(f.m.pose().valid() && near(f.m.pose().mouthCurve, 0.45f));
    const FaceModel wrong(w.data(), 5, H);
    CHECK(!f.m.setModel(&wrong));
}

static void testMoodColors()
{
    g_millis = 0;
    PuppetFace f;
    f.setEyeColor(GREEN);
    f.m.setMood(Angry, 1);
    f.run(3000);
    CHECK(f.eyeColor(LEFT).c0 == GREEN); // off until asked for

    f.m.setMoodColor(Angry, RED).setMoodColor(Sad, BLUE).useMoodColors();
    f.run(40);
    CHECK(f.eyeColor(LEFT).isSolid() && f.eyeColor(LEFT).c0 == RED && f.eyeColor(RIGHT).c0 == RED);
    const std::vector<color_t> px = f.draw();
    int mouth = 0;
    for (int i = SCR_W * 250; i < SCR_W * SCR_H; i++)
    {
        CHECK_QUIET(px[i] == BLACK || px[i] == RED);
        mouth += px[i] == RED;
    }
    CHECK(mouth > 500);

    f.m.setMood(Sad, 1); // shared: half red, half blue
    f.run(3000);
    CHECK(f.m.color() == RGB565(128, 0, 128) && f.eyeColor(LEFT).c0 == f.m.color());
    f.m.clearMoods().setMood(Sad, 0.5f); // half of the way from white
    f.run(3000);
    CHECK(f.m.color() == (16 << 11 | 32 << 5 | 31));

    // It keeps up with the mood, with no big step, and leaves the face's own fade time alone.
    f.m.setOnlyMood(Angry);
    int last = f.eyeColor(LEFT).c0 >> 5 & 0x3F, step = 0;
    for (int i = 0; i < 100; i++)
    {
        f.run(10, 10);
        CHECK_QUIET(f.eyeColor(LEFT).c0 == f.m.color());
        const int g = f.eyeColor(LEFT).c0 >> 5 & 0x3F;
        if (abs(g - last) > step) step = abs(g - last);
        last = g;
    }
    CHECK(step <= 3 && last <= 2 && f.colorFadeTime() == 300);

    f.m.setPose(FacePose()); // the moods still colour a pose from outside
    f.run(100);
    CHECK(f.m.posed() && f.eyeColor(LEFT).c0 == f.m.color());
    f.m.useMoodColors(false);
    f.setEyeColor(GREEN);
    f.run(1000);
    CHECK(f.eyeColor(LEFT).c0 == GREEN);
    f.m.setMoodColor((eEmotions)99, 1);
    CHECK(f.m.moodColor(Angry) == RED);
}

int main()
{
    testMoodColors();
    testFaceModel();
    testMarionetteMoods();
    testMarionettePoses();
    testHeightDuringBlink();
    testExpressionDuringBlink();
    testSlantStaysStraight();
    testSetEyelid();
    testMouthCurve();
    testSpriteAdapter();
    testStillFaceSize();
    testDoubleBufferedAnimation();
    testInteractions();
    testAngerAfterEyeTouch();
    testSadnessAfterEyeTouch();
    testEmotionColor();
    testFaceIMU();
    testDizzyAfterShaking();
    testConfused();
    testPetToSleep();
    testHappyOnGentleTap();
    testLookAtFinger();
    testTickleToLaugh();
    testSurprisedWhenPickedUp();
    testWorriedWhenTilted();
    testScaredWhenFalling();
    testSleepWhenFaceDown();
    testLookWhereTurning();
    testTalkingMouth();
    testStartledByLoudNoise();
    testWakeOnVoice();
    testSquintInBrightLight();
    testNoticeSomeoneClose();
    testLowBatteryTired();
    testBoredom();
    testNightMode();
    testMoodDrift();
    testColorFades();
    testGradientEyes();

    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
