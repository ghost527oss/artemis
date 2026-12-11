#pragma once
#include <cmath>

namespace wc {

/* Virtual joystick, look drag and two buttons for phones.
   Screen space is pixels, origin at the top left. */
struct TouchControls {
    static constexpr float JOY_R = 66.0f;
    static constexpr float KNOB_R = 28.0f;
    static constexpr float BTN_R = 34.0f;
    static constexpr float LOOK_SENS = 0.0032f;

    /* results for this frame */
    float moveX = 0.0f;     // -1 left .. +1 right
    float moveY = 0.0f;     // +1 forward
    float lookX = 0.0f;     // yaw delta
    float lookY = 0.0f;     // pitch delta
    bool jump = false;
    bool mine = false;

    /* state for drawing */
    bool visible = false;
    bool joyActive = false;
    float knobX = 0.0f, knobY = 0.0f;
    bool jumpDown = false, mineDown = false;

    float joyCX(float /*w*/) const { return 118.0f; }
    float joyCY(float h) const { return h - 132.0f; }
    float jumpX(float w) const { return w - 74.0f; }
    float jumpY(float h) const { return h - 208.0f; }
    float mineX(float w) const { return w - 74.0f; }
    float mineY(float h) const { return h - 120.0f; }

    void beginFrame() {
        lookX = 0.0f;
        lookY = 0.0f;
        jump = false;
        mine = false;
    }

    /* returns true when the touch belongs to the controls */
    bool down(int id, float x, float y, float w, float h) {
        visible = true;
        float jx = joyCX(w), jy = joyCY(h);
        if ((x - jx) * (x - jx) + (y - jy) * (y - jy) <= (JOY_R + 30.0f) * (JOY_R + 30.0f)) {
            joyId = id;
            joyActive = true;
            setKnob(x - jx, y - jy);
            return true;
        }
        float bx = jumpX(w), by = jumpY(h);
        if ((x - bx) * (x - bx) + (y - by) * (y - by) <= (BTN_R + 12.0f) * (BTN_R + 12.0f)) {
            jumpId = id;
            jumpDown = true;
            jump = true;
            return true;
        }
        bx = mineX(w); by = mineY(h);
        if ((x - bx) * (x - bx) + (y - by) * (y - by) <= (BTN_R + 12.0f) * (BTN_R + 12.0f)) {
            mineId = id;
            mineDown = true;
            mine = true;
            return true;
        }
        if (x > w * 0.42f) {
            lookId = id;
            lastX = x;
            lastY = y;
            return true;
        }
        return false;
    }

    void motion(int id, float x, float y, float w, float h) {
        if (id == joyId) {
            float jx = joyCX(w), jy = joyCY(h);
            setKnob(x - jx, y - jy);
        } else if (id == lookId) {
            lookX += (x - lastX) * LOOK_SENS;
            lookY += (y - lastY) * LOOK_SENS;
            lastX = x;
            lastY = y;
        }
    }

    void up(int id) {
        if (id == joyId) { joyId = -1; joyActive = false; knobX = knobY = 0.0f; moveX = moveY = 0.0f; }
        if (id == lookId) lookId = -1;
        if (id == jumpId) { jumpId = -1; jumpDown = false; }
        if (id == mineId) { mineId = -1; mineDown = false; }
    }

    /* short press from a mouse click, used on desktop */
    void click(float x, float y, float w, float h) {
        float bx = jumpX(w), by = jumpY(h);
        if ((x - bx) * (x - bx) + (y - by) * (y - by) <= BTN_R * BTN_R) { jump = true; return; }
        bx = mineX(w); by = mineY(h);
        if ((x - bx) * (x - bx) + (y - by) * (y - by) <= BTN_R * BTN_R) mine = true;
    }

private:
    int joyId = -1, lookId = -1, jumpId = -1, mineId = -1;
    float lastX = 0.0f, lastY = 0.0f;

    void setKnob(float dx, float dy) {
        float len = std::sqrt(dx * dx + dy * dy);
        if (len > JOY_R) { dx = dx / len * JOY_R; dy = dy / len * JOY_R; }
        knobX = dx;
        knobY = dy;
        float nx = dx / JOY_R, ny = dy / JOY_R;
        moveX = std::fabs(nx) < 0.16f ? 0.0f : nx;
        moveY = std::fabs(ny) < 0.16f ? 0.0f : -ny;   // screen y grows downward
    }
};

} // namespace wc
