#include "driveOdometry.hh"
#include <cmath>

/*! \addtogroup MOVEMENT */
OdometryDelta driveOdometry::calcDistanceTraveled(
    int curTicsL, int curTicsR, float deltaTime){

    std::lock_guard<std::mutex> lock(motionMutex);

    // Establish initial encoder counts
    if(lastUpdate == std::chrono::steady_clock::time_point{}){
        lastTicsL = curTicsL;
        lastTicsR = curTicsR;
    }

    // Calculate distance traveled by each wheel
    lDist = (CIRCUMFERENCE * static_cast<float>(curTicsL - lastTicsL)) / TICKS_PER_REVOLUTION;

    rDist = (CIRCUMFERENCE * static_cast<float>(curTicsR - lastTicsR)) / TICKS_PER_REVOLUTION;


    // Calculate vehicle movement
    deltaDist = (lDist + rDist) / 2.0f;
    deltaAngle = (rDist - lDist) / WHEELBASE;


    // Accumulate movement for SLAM
    pendingDist += deltaDist;
    pendingAngle += deltaAngle;

    lastUpdate = std::chrono::steady_clock::now();


    // Save previous encoder counts
    lastTicsL = curTicsL;
    lastTicsR = curTicsR;


    // Calculate total distance and velocity
    totalDistanceTraveled += deltaDist;

    leftVelocity = lDist / deltaTime;
    rightVelocity = rDist / deltaTime;


    return OdometryDelta{
        deltaDist,
        deltaAngle,
        totalDistanceTraveled,
        leftVelocity,
        rightVelocity
    };
}