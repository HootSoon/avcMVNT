#pragma once
#include "types.hh"
#include <mutex>
#include <chrono>

/*!
    \defgroup MOVEMENT
    @{
*/

class driveOdometry{
private:
    static constexpr float PI = 3.14159265f;
    static constexpr float DIAMETER = 0.00635f;       
    static constexpr float WHEELBASE = 0.381f;
    static constexpr float CIRCUMFERENCE = PI * DIAMETER;
    static constexpr int TICKS_PER_REVOLUTION = 2376;

    int lastTicsL = 0;
    int lastTicsR = 0;
    float rDist,lDist;
    float deltaDist;
    float deltaAngle;

    float totalDistanceTraveled = 0.0f;
    float leftVelocity;
    float rightVelocity;
public:
    
    std::mutex motionMutex;

    double pendingDist = 0.0;
    double pendingAngle = 0.0;

    std::chrono::steady_clock::time_point lastUpdate{};

    driveOdometry() = default;

    OdometryDelta calcDistanceTraveled(
        int curTicsL,
        int curTicsR,
        float deltaTime
    );
};
//! @}