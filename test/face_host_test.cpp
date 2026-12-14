// Host-side test for the face: drawn through ZGFX (ZgfxCanvas), through a TFT_eSPI sprite
// (GfxCanvas), and the interactions. ZGFX is only a test dependency: the library has none.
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

// An interaction that records what the manager hands it, and makes the protected helpers
// public so the test can look at the eyes.
struct Probe : InteractionBase
{
    Probe() : InteractionBase("probe") {}
    using InteractionBase::eyeAt;
    using InteractionBase::eyeBlinking;
    using InteractionBase::eyeBounds;
    int touches = 0, updates = 0, attaches = 0, detaches = 0, lastArg = 0;
    uint32_t lastNow = 0;
    TouchInput::Type lastType = TouchInput::Up;
    bool claim = false;
    bool onTouch(const TouchInput &t) override { touches++; lastType = t.type; return claim; }
    void onUpdate(uint32_t now) override { updates++; lastNow = now; }
    void onAttach() override { attaches++; }
    void onDetach() override { detaches++; }
    bool onActivate(int arg) override { lastArg = arg; return true; }
};

static void settle(RGBroboFace &f, int frames = 80)
{
    for (int i = 0; i < frames; i++)
    {
        g_millis += FRAME_MS;
        f.tick();
    }
}

static int g_tapEye = -2, g_tapCount = 0;
static void onTap(InteractionBase &, int eye, void *ctx)
{
    g_tapEye = eye;
    g_tapCount++;
    CHECK(ctx == &g_tapCount);
}

static void centreOf(Probe &p, int side, int &x, int &y)
{
    int w, h;
    p.eyeBounds(side, x, y, w, h);
    x += w / 2;
    y += h / 2;
}

// The interaction list (add/find/remove/lifetime) and EyeTouchBlink: touching an eye blinks
// that eye only, touches elsewhere fall through, and the face itself no longer knows about touch.
static void testInteractions()
{
    srand(3);
    g_millis = 0;
    RGBroboFace f(SCR_W, SCR_H);
    f.begin(SCR_W, SCR_H);
    f.setEyeWidth(EYE_W);
    f.setEyeHeight(EYE_H);
    f.setEyeSpacebetween(20);
    settle(f);

    InteractionManager m(f);
    EyeTouchBlink eyeTouch;
    Probe probe;
    eyeTouch.setCallback(onTap, &g_tapCount);
    CHECK(!eyeTouch.attached());
    CHECK(!eyeTouch.activate()); // not on a face yet
    CHECK(m.add(eyeTouch));
    CHECK(m.add(probe));
    CHECK(!m.add(eyeTouch)); // already in the list
    CHECK(m.count() == 2);
    CHECK(m.at(0) == &eyeTouch && m.at(1) == &probe && m.at(2) == nullptr);
    CHECK(m.find(EyeTouchBlink::NAME) == &eyeTouch);
    CHECK(m.find("probe") == &probe && m.find("nope") == nullptr);
    CHECK(probe.attaches == 1);

    // Geometry: the eyes sit either side of the centre, and eyeAt finds them.
    int lx, ly, rx, ry;
    centreOf(probe, LEFT, lx, ly);
    centreOf(probe, RIGHT, rx, ry);
    CHECK(lx < SCR_W / 2 && rx > SCR_W / 2);
    CHECK(ly > SCR_H / 2 - 10 && ly < SCR_H / 2 + 10);
    CHECK(probe.eyeAt(lx, ly) == LEFT && probe.eyeAt(rx, ry) == RIGHT);
    CHECK(probe.eyeAt(0, 0) == -1);
    CHECK(!probe.eyeBlinking(LEFT) && !probe.eyeBlinking(RIGHT));

    // Touch the left eye: it blinks, the right does not, the tap is reported and consumed.
    CHECK(m.touch(TouchInput::Down, lx, ly));
    CHECK(probe.eyeBlinking(LEFT) && !probe.eyeBlinking(RIGHT));
    CHECK(g_tapEye == LEFT && g_tapCount == 1);
    CHECK(probe.touches == 0);
    // The rest of that finger stays with EyeTouchBlink.
    CHECK(m.touch(TouchInput::Move, 0, 0));
    CHECK(m.touch(TouchInput::Up, 0, 0));
    CHECK(probe.touches == 0);
    settle(f);
    CHECK(!probe.eyeBlinking(LEFT)); // and it reopened

    // The right eye, touched just outside its edge (within the 20 px margin).
    int ex, ey, ew, eh;
    probe.eyeBounds(RIGHT, ex, ey, ew, eh);
    CHECK(m.touch(TouchInput::Down, ex + ew + 10, ey + eh / 2));
    CHECK(probe.eyeBlinking(RIGHT) && !probe.eyeBlinking(LEFT));
    CHECK(g_tapEye == RIGHT && g_tapCount == 2);
    m.touch(TouchInput::Up, 0, 0);
    settle(f);
    // Beyond the margin it misses.
    CHECK(!m.touch(TouchInput::Down, ex + ew + 30, ey + eh / 2));
    CHECK(!probe.eyeBlinking(RIGHT));

    // A touch off the eyes falls through to the next interaction.
    probe.touches = 0;
    CHECK(!m.touch(TouchInput::Down, 0, 0));
    CHECK(probe.touches == 1);
    probe.claim = true;
    CHECK(m.touch(TouchInput::Down, 0, 0)); // the probe takes it now...
    CHECK(m.touch(TouchInput::Up, lx, ly)); // ...and the Up over an eye goes to the probe
    CHECK(probe.touches == 3 && probe.lastType == TouchInput::Up);
    CHECK(!probe.eyeBlinking(LEFT));
    probe.claim = false;

    // Disabled: no touches, no activation.
    eyeTouch.setEnabled(false);
    CHECK(!m.touch(TouchInput::Down, lx, ly));
    CHECK(!probe.eyeBlinking(LEFT));
    CHECK(!eyeTouch.activate());
    eyeTouch.setEnabled(true);

    // activate(): by name, one eye or both; bad arguments are refused.
    CHECK(m.activate(EyeTouchBlink::NAME, RIGHT));
    CHECK(probe.eyeBlinking(RIGHT) && !probe.eyeBlinking(LEFT));
    settle(f);
    CHECK(eyeTouch.activate());
    CHECK(probe.eyeBlinking(LEFT) && probe.eyeBlinking(RIGHT));
    settle(f);
    CHECK(!eyeTouch.activate(7));
    CHECK(!m.activate("nope"));
    CHECK(m.activate("probe", 42) && probe.lastArg == 42);

    // setBlinkBoth: touching one eye blinks both.
    eyeTouch.setBlinkBoth(true);
    CHECK(m.touch(TouchInput::Down, rx, ry));
    CHECK(probe.eyeBlinking(LEFT) && probe.eyeBlinking(RIGHT));
    m.touch(TouchInput::Up, 0, 0);
    settle(f);

    // update() reaches enabled interactions only.
    m.update(1234);
    CHECK(probe.updates == 1 && probe.lastNow == 1234);
    probe.setEnabled(false);
    m.update(1300);
    CHECK(probe.updates == 1);
    probe.setEnabled(true);

    // remove(), and an interaction destroyed while still in the list.
    CHECK(m.remove(probe));
    CHECK(!m.remove(probe));
    CHECK(probe.detaches == 1 && !probe.attached());
    CHECK(m.count() == 1);
    {
        EyeTouchBlink temp;
        CHECK(m.add(temp));
        CHECK(m.count() == 2);
    }
    CHECK(m.count() == 1);

    // A manager destroyed first lets go of its interactions.
    {
        InteractionManager m2(f);
        CHECK(m2.add(probe));
        CHECK(!m.add(probe)); // only one manager at a time
    }
    CHECK(!probe.attached());
    CHECK(m.add(probe));
}

int main()
{
    testSpriteAdapter();
    testStillFaceSize();
    testDoubleBufferedAnimation();
    testInteractions();

    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
