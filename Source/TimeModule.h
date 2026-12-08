#pragma once
#include "Module.h"
#include <chrono>
class TimeModule : public Module
{
public:
    bool init() override;
    void update() override;

    float DeltaTime() const { return deltaTime; }
    float TotalTime() const { return totalTime; }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point lastFrame;
    float deltaTime = 0.0f;
    float totalTime = 0.0f;
};

