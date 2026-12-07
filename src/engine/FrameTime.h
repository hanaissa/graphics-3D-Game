#pragma once
#include <algorithm>

namespace stranger_things {
// One clock is updated by Application and passed to the other systems.
struct FrameTime {
    float deltaTime = 0.0f;
    float elapsedTime = 0.0f;
    double lastFrame;

    explicit FrameTime(double now) : lastFrame(now) {}
    void update(double now)
    {
        // Avoid a large jump after a breakpoint or a minimized window.
        deltaTime = static_cast<float>(std::clamp(now - lastFrame, 0.0, 0.1));
        elapsedTime += deltaTime;
        lastFrame = now;
    }
};
}
