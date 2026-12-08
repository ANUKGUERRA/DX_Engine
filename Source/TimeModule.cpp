#include "Globals.h"
#include "TimeModule.h"

#include "TimeModule.h"
#include <algorithm>

bool TimeModule::init()
{
    lastFrame = Clock::now();
    return true;
}

void TimeModule::update()
{
    auto now = Clock::now();
    deltaTime = std::chrono::duration<float>(now - lastFrame).count();
    lastFrame = now;

    deltaTime = std::min(deltaTime, 0.1f);  // avoid huge jumps (breakpoints, window drag)
    totalTime += deltaTime;
}