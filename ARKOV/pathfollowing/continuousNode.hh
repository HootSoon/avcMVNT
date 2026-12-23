#ifndef CONTINUOUSNODE_HH
#define CONTINUOUSNODE_HH

#include "types.hh"
#include <cstddef>
#include <vector>


class cnControl{
public:

    cnControl(double wheelbase, double maxSpeed, double targetTolerance);

    // Update the waypoint index and return wheel speeds in m/s
    DriveCommand calculate(
        const Particle& pose,
        const std::vector<Point>& path,
        std::size_t& currentIndex
    ) const;


private:

    double wheelbase;
    double maxSpeed;
    double targetTolerance;

    // Heading error (rad) to turn rate (rad/s)
    double headingKp = 3.0;

    // Remaining distance (m) to final approach speed (m/s)
    double approachKp = 1.5;
};

#endif