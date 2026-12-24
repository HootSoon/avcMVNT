#ifndef TYPES_HH
#define TYPES_HH
#include <vector>
#include <cstdint>

// OdometryDelta is returned from the encoder classes representing the
// change in distance, angle, total distance travelled, left , and right
// velocities of the wheels.
struct OdometryDelta{
    double deltaDist;
    double deltaAngle;
    double totalDistance;
    double leftVelocity;
    double rightVelocity;
};

// This represents any position in a 3d map in meters
// For example its used as a target position in pathfinding
struct Point {
    double x, y, z;
};

// Represents a discrete grid coordinate of the voxel map
// This is the same as a point but with integers for discrete positions
struct GridCoord {
    int x, y, z;
};

// Particles are used in the particle filter for the slam localization
// just represent a generated position with a weight which 
// relates its percentage of it being true
struct Particle {
    double x, y, z, theta;
    float weight; // Added to fix compile error in particleFilter.cpp
};

// Packet represents the left and right counts from the microcontroller
// communication packet
struct Packet{
    int leftCount, rightCount;
};

// LIDARPOINT is a representation of the 4dLidars scan with an 
// X,Y,Z and an intensity. I dont beleive this is used anymore
struct LiDARPoint {
    float x, y, z;
    float intensity;
};

// Path Grid is for the pathfinding: representing a 2d matrix 
// with some helper functions like getIndex and inside checks.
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

// DriveCommand is simply a struct for the command to send a left
// and right velocity
struct DriveCommand{
    double leftVelocity;
    double rightVelocity;
};

#endif