#pragma once
#include <algorithm>
#include <deque>
namespace cps {
enum class Phase { Ready, Running, Passed, Failed, Complete };
struct Trainer {
    static constexpr int maxStage = 21;
    static constexpr double duration = 3.0;
    int stage = 1;
    int clicks = 0;
    double elapsed = 0;
    double best = 0;
    Phase phase = Phase::Ready;
    std::deque<double> recent;
    void reset() {
        clicks = 0; elapsed = 0; recent.clear();
        phase = Phase::Ready;
    }
    void start() { reset(); phase = Phase::Running; }
    void update(double time) {
        if (phase != Phase::Running) return;
        elapsed = std::clamp(time, elapsed, duration);
        while (!recent.empty() && recent.front() <= elapsed - 1.0)
            recent.pop_front();
        if (elapsed >= duration) {
            best = std::max(best, average());
            phase = clicks >= stage * static_cast<int>(duration)
                ? (stage == maxStage ? Phase::Complete : Phase::Passed)
                : Phase::Failed;
        }
    }
    void click(double time) {
        update(time);
        if (phase == Phase::Running) { ++clicks; recent.push_back(elapsed); }
    }
    void next() {
        if (phase == Phase::Passed) { ++stage; reset(); }
    }
    double average() const { return clicks / (elapsed > 0 ? elapsed : duration); }
    int liveCps() const { return static_cast<int>(recent.size()); }
};
}
