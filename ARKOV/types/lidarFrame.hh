#ifndef LIDARFRAME_HH
#define LIDARFRAME_HH

#include "types.hh"
#include <cmath>

namespace lidarFrame{
    inline constexpr double offsetX = 0.0;
    inline constexpr double offsetY = 0.0;
    inline constexpr double offsetZ = 0.15;
    inline constexpr double pitch = 0.0; // radians, positive tips +X down
    inline constexpr double yaw = 0.0;   // radians, positive turns +X left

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