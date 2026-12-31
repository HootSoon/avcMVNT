#ifndef LIDARFRAME_HH
#define LIDARFRAME_HH

#include "types.hh"
#include <cmath>

/*
Lidar frame is an important component of oru code serving to convert coordinates from raw lidar readings
into vehicle relative coordinates and even vehicle coordinates into world coordinates.

Main difference between lidar and vehicle frame is just the offsets and pitch and yaw. But because the 
lidar is pointing towards the front of the robot, centered, and is only up from the base it is simply
just a Z offset.

*/
namespace lidarFrame{
    inline constexpr double offsetX = 0.0889; // 3.5 inches in meters
    inline constexpr double offsetY = 0.0;
    inline constexpr double offsetZ = 0.1524; // 6 inches in meters
    inline constexpr double pitch = 1.5707963267948966; // 90 degrees
    inline constexpr double yaw = 0.0;

    inline LiDARPoint toVehicle(float x, float y, float z, float intensity){
        static const double cp = std::cos(pitch), sp = std::sin(pitch);
        static const double cy = std::cos(yaw), sy = std::sin(yaw);
        double px = cp*x + sp*z;
        return {float(offsetX + cy*px - sy*y), float(offsetY + sy*px + cy*y), float(offsetZ - sp*x + cp*z), intensity};
    }

    struct World{
        double x, y, c, s;

        explicit World(const Particle& p)
            : x(p.x), y(p.y), c(std::cos(p.theta)), s(std::sin(p.theta)){}

        Point apply(double vx, double vy, double vz) const{
            return {x + c*vx - s*vy, y + s*vx + c*vy, vz};
        }

        Point origin() const{
            return apply(offsetX, offsetY, offsetZ);
        }
    };
}


#endif