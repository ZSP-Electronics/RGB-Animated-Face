// Host-side test for the listening indicator. From the library root, with ZGFX next to it:
//   g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -I src -I ../ZGFX/src test/listen_host_test.cpp ../ZGFX/src/*.cpp -o listen_test && ./listen_test
//
// Not part of the PlatformIO build (only src/ is).

#include "ListeningIndicator.h"
#include <stdio.h>
#include <string.h>
#include <vector>

using namespace zgfx;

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

static void testMeter()
{
    ListenMeter m;
    uint32_t t = 1000;
    CHECK(!m.shown());
    CHECK(!m.tick(t));

    // Streaming room noise: lit, but no flare.
    m.input(ListenMeter::NOISE, true, t);
    CHECK(m.tick(t += 16));
    CHECK(m.shown() && m.step() == 0);
    CHECK(!m.tick(t += 16)); // nothing changed: no redraw

    // A loud syllable flares at once to full size.
    m.input(ListenMeter::FULL, true, t);
    CHECK(m.tick(t += 1));
    CHECK(m.step() == ListenMeter::STEPS);

    // ...a quiet one flares only a little...
    ListenMeter q;
    q.input((ListenMeter::NOISE + ListenMeter::FULL) / 2, true, t);
    q.tick(t);
    CHECK(q.step() > 0 && q.step() < ListenMeter::STEPS);

    // ...and the full flare dies away within RELEASE_MS, through the sizes in between.
    m.tick(t += ListenMeter::RELEASE_MS / 2);
    CHECK(m.step() > 0 && m.step() < ListenMeter::STEPS);
    m.input(ListenMeter::NOISE, true, t); // the next quiet packet does not cut it short
    CHECK(m.step() > 0);
    m.tick(t += ListenMeter::RELEASE_MS);
    CHECK(m.shown() && m.step() == 0);

    // Thinking: the phone is not listening, so the dot goes out; and comes back after.
    m.setSuppressed(true);
    CHECK(m.tick(t += 16));
    CHECK(!m.shown());
    m.setSuppressed(false);
    CHECK(m.tick(t += 16));
    CHECK(m.shown());

    // The stop event turns it off.
    m.input(0, false, t);
    CHECK(m.tick(t += 16));
    CHECK(!m.shown());

    // A lost stop event: off anyway once MicLevel goes quiet for STALE_MS.
    m.input(ListenMeter::FULL, true, t);
    m.tick(t);
    CHECK(m.shown());
    m.tick(t += ListenMeter::STALE_MS - 50);
    CHECK(m.shown());
    m.tick(t += 100);
    CHECK(!m.shown());

    // A disconnect resets it.
    m.input(ListenMeter::FULL, true, t);
    m.reset();
    m.tick(t += 16);
    CHECK(!m.shown() && m.envelope() == 0);
}

// Draws the indicator into a canary-guarded 64x64 buffer, the way the Screen would.
struct Fb
{
    static const int W = 64, H = 64, GUARD = 256;
    std::vector<color_t> mem = std::vector<color_t>(W * H + 2 * GUARD, 0xBEEF);
    Canvas c{mem.data() + GUARD, W, H};
    Fb() { c.clear(colors::Black); }
    color_t at(int x, int y) const { return mem[GUARD + y * W + x]; }
    bool guardsIntact() const
    {
        for (int i = 0; i < GUARD; i++)
            if (mem[i] != 0xBEEF || mem[GUARD + W * H + i] != 0xBEEF) return false;
        return true;
    }
};

static void testDraw()
{
    const color_t eye = rgb(120, 220, 255);
    const int cx = 32, cy = 32;
    uint32_t t = 5000;

    {
        Fb fb;
        ListeningIndicator w(cx, cy, eye);
        w.tick(t);
        w.draw(fb.c);
        CHECK(fb.at(cx, cy) == colors::Black); // not streaming: draws nothing
    }
    {
        Fb fb;
        ListeningIndicator w(cx, cy, eye);
        w.meter().input(0, true, t);
        w.tick(t);
        w.draw(fb.c);
        const color_t dim = fb.at(cx, cy);
        CHECK(dim != colors::Black && dim != eye);                                  // lit, dimmed
        CHECK(fb.at(cx + ListeningIndicator::CORE + 3, cy) == colors::Black);       // no halo
        CHECK(fb.guardsIntact());
    }
    {
        Fb fb;
        ListeningIndicator w(cx, cy, eye);
        w.meter().input(255, true, t);
        w.tick(t);
        w.draw(fb.c);
        CHECK(fb.at(cx, cy) == eye);                                                  // full brightness
        CHECK(fb.at(cx + ListeningIndicator::CORE + ListeningIndicator::GROW - 1, cy) != colors::Black); // flared
        CHECK(fb.at(cx + ListeningIndicator::R + 1, cy) == colors::Black);            // stays in bounds
        const Rect b = w.bounds();
        CHECK(b.x == cx - ListeningIndicator::R && b.w == 2 * ListeningIndicator::R + 1);
        CHECK(fb.guardsIntact());
    }
    CHECK(ListeningIndicator::scale(rgb(255, 255, 255), 0) == colors::Black);
    CHECK(ListeningIndicator::scale(eye, 100) == eye);
}

int main()
{
    testMeter();
    testDraw();
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
