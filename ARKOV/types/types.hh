#ifndef TYPES_HH
#define TYPES_HH
#include <vector>
#include <cstdint>

struct OdometryDelta{
    double deltaDist;
    double deltaAngle;
    double totalDistance;
    double leftVelocity;
    double rightVelocity;
};

struct Point {
    double x, y, z;
};

struct GridCoord {
    int x, y, z;
};

struct Particle {
    double x, y, z, theta;
    float weight; // Added to fix compile error in particleFilter.cpp
};

struct Packet{
    int leftCount, rightCount;
};

struct LiDARPoint {
    float x, y, z;
    float intensity;
};

struct PathGrid{
    int sizeX, sizeY;

    std::vector<uint8_t> blocked;

    int getIndex(int x, int y) const{
        return x * sizeY + y;
    }

    bool inside(int x, int y) const{
        return x >= 0 && x < sizeX && y >= 0 && y < sizeY;
    }
};

struct DriveCommand{
    double leftVelocity;
    double rightVelocity;
};

#endif