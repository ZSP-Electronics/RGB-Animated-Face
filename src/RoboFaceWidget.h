#pragma once

#include "RGBRoboFace.h"

#if ZGFX_AVAILABLE

// The animated robot face as a zgfx widget. Give it the whole screen: render() clears the
// clip to the face background, so it is meant to fill what it draws into. The
// zgfx::Screen repaints only the parts of the face that moved.
//
// Call tick() once per UI frame. It advances the animation and marks the changed areas
// dirty; draw() is then called by the Screen for those areas only. Tapping an eye blinks
// it (and reports the tap through the optional callback).
class RoboFaceWidget : public zgfx::Widget
{
public:
    using EyeTapFn = void (*)(int eye, void *ctx); // eye = LEFT or RIGHT

    explicit RoboFaceWidget(const zgfx::Rect &area) : zgfx::Widget(area), _face(area.w, area.h)
    {
        _face.begin(area.w, area.h);
    }

    RGBroboFace &face() { return _face; }
    void setOnEyeTap(EyeTapFn fn, void *ctx) { _tapFn = fn; _tapCtx = ctx; }

    void tick()
    {
        _face.tick();
        zgfx::Rect dirty[Animated_Face::MAX_DIRTY];
        uint8_t n = _face.takeDirty(dirty);
        for (uint8_t i = 0; i < n; i++)
        {
            // The face works in its own 0,0-based space; the widget may sit elsewhere.
            dirty[i].x += _bounds.x;
            dirty[i].y += _bounds.y;
            invalidate(dirty[i]);
        }
    }

    void draw(zgfx::Canvas &c) override { _face.render(c, _bounds.x, _bounds.y); }
    // render() clears its clip to the face background first, so every pixel is painted.
    bool opaque() const override { return true; }

    bool onTouch(const zgfx::TouchEvent &e) override
    {
        if (e.type != zgfx::TouchEvent::Down)
            return true; // keep the finger captured, nothing else to do
        const int eye = _face.eyeAt(e.x - _bounds.x, e.y - _bounds.y);
        if (eye < 0)
            return false;
        _face.blinkEye(eye == LEFT, eye == RIGHT);
        if (_tapFn)
            _tapFn(eye, _tapCtx);
        return true;
    }

private:
    RGBroboFace _face;
    EyeTapFn _tapFn = nullptr;
    void *_tapCtx = nullptr;
};

#endif
