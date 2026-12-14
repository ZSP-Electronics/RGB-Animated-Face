#pragma once
// "I can hear you": a dot at the top of the face that is lit while microphone audio is
// streaming to the phone and flares outward with how loud that audio is.
//
// ListenMeter is the logic (plain C++, host-tested); ListeningIndicator draws it.
// Both are fed from EventType::MicLevel, which BLE_Module publishes only for audio it
// actually sent, so the dot is dark while the robot talks (the mic is gated then).
#include <stdint.h>
#include "zGFX.h"

class ListenMeter
{
public:
    static constexpr int NOISE = 6;              // level at or below = room noise (peak < ~400)
    static constexpr int FULL = 48;              // level for the biggest flare (peak ~3000)
    static constexpr int STEPS = 16;             // flare sizes; one step = one pixel of growth
    static constexpr uint32_t RELEASE_MS = 240;  // a full flare dies away in this long
    static constexpr uint32_t STALE_MS = 400;    // no MicLevel this long = stopped (lost event)

    // A MicLevel event: level 0..255, live = audio is being sent.
    void input(int level, bool live, uint32_t now)
    {
        _live = live;
        _lastInput = now;
        if (!live) { _env = 0; return; }
        const int t = level <= NOISE ? 0 : level >= FULL ? 255 : (level - NOISE) * 255 / (FULL - NOISE);
        if (t > _env) _env = t; // instant attack: the flare answers the first syllable
    }

    // The phone is working on a reply and ignores the mic meanwhile: do not claim to listen.
    void setSuppressed(bool s) { _suppressed = s; }
    void reset() { _live = false; _env = 0; }

    // Advance to `now`. True if what draw() would produce changed.
    bool tick(uint32_t now)
    {
        if (_live && now - _lastInput > STALE_MS) reset();
        const uint32_t dt = _lastTick ? now - _lastTick : 0;
        _lastTick = now;
        if (_env > 0 && dt)
        {
            const int fall = (int)(dt * 255 / RELEASE_MS);
            _env = fall >= _env ? 0 : _env - fall;
        }
        const bool s = shown();
        const int st = s ? step() : 0;
        const bool changed = s != _drawnShown || st != _drawnStep;
        _drawnShown = s;
        _drawnStep = st;
        return changed;
    }

    bool shown() const { return _live && !_suppressed; }
    int step() const { return (_env * STEPS + 254) / 255; } // 0..STEPS; any sound shows
    int envelope() const { return _env; }

private:
    bool _live = false;
    bool _suppressed = false;
    int _env = 0; // 0..255
    uint32_t _lastInput = 0;
    uint32_t _lastTick = 0;
    bool _drawnShown = false;
    int _drawnStep = 0;
};

// Draws a ListenMeter centred on (cx, cy). Assumes a black background (the face's).
class ListeningIndicator : public zgfx::Widget
{
public:
    static constexpr int CORE = 6;            // radius of the dot
    static constexpr int GROW = ListenMeter::STEPS; // flare adds up to this many pixels
    static constexpr int R = CORE + GROW + 1;

    ListeningIndicator(int cx, int cy, zgfx::color_t color)
        : zgfx::Widget(zgfx::Rect{(int16_t)(cx - R), (int16_t)(cy - R), (int16_t)(2 * R + 1), (int16_t)(2 * R + 1)}),
          _cx(cx), _cy(cy), _color(color)
    {
    }

    ListenMeter &meter() { return _meter; }

    void tick(uint32_t now)
    {
        if (_meter.tick(now)) invalidate();
    }

    void draw(zgfx::Canvas &c) override
    {
        if (!_meter.shown()) return;
        const int f = _meter.step(); // 0..STEPS
        if (f > 0)
        {
            c.fillCircle(_cx, _cy, CORE + GROW * f / ListenMeter::STEPS, scale(_color, 25 * f / ListenMeter::STEPS));
            c.fillCircle(_cx, _cy, CORE + GROW * f / (2 * ListenMeter::STEPS), scale(_color, 55 * f / ListenMeter::STEPS));
        }
        c.fillCircle(_cx, _cy, CORE, scale(_color, 45 + 55 * f / ListenMeter::STEPS));
    }

    // Colour at pct percent brightness (over black).
    static zgfx::color_t scale(zgfx::color_t c, int pct)
    {
        const int r = ((c >> 11) & 0x1F) * pct / 100;
        const int g = ((c >> 5) & 0x3F) * pct / 100;
        const int b = (c & 0x1F) * pct / 100;
        return (zgfx::color_t)((r << 11) | (g << 5) | b);
    }

private:
    ListenMeter _meter;
    int _cx, _cy;
    zgfx::color_t _color;
};
