// Fixed update steps: the simulation always advances by the same amount of time,
// however fast or slow the screen is.
#pragma once
#include <algorithm>
#include <chrono>

namespace engine {

class FixedClock {
public:
    explicit FixedClock(double stepsPerSecond) : step_(1.0 / stepsPerSecond) {}

    // Call once per frame. Returns how many update steps are due.
    int advance() {
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - last_).count();
        last_ = now;
        // After a long stall (a breakpoint, dragging the window) skip the lost time.
        // Otherwise catching up takes so long that we fall even further behind.
        saved_ += std::min(elapsed, 0.25);
        const int steps = int(saved_ / step_);
        saved_ -= steps * step_;
        return steps;
    }

    double step() const { return step_; } // seconds per update

    // How far we are between the last update and the next, from 0 to 1.
    // Rendering will use it to blend positions, so movement looks smooth.
    double blend() const { return saved_ / step_; }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point last_ = Clock::now();
    double step_, saved_ = 0;
};

} // namespace engine
