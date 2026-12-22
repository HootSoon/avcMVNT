#ifndef PATHFOLLOWER_HH
#define PATHFOLLOWER_HH

#include "types.hh"
#include <vector>


class pathFollower{
public:

    enum class Method{
        WAYPOINT
    };

    // Update desired path
    void updatePath(const std::vector<Point>& path);

    // Calculate desired wheel velocities
    DriveCommand calculate(
        const Particle& pose,
        Method method = Method::WAYPOINT
    );

    // Check if final target has been reached
    bool arrived() const;


private:

    std::vector<Point> currentPath;

    std::size_t currentIndex = 0;

    // Vehicle parameters (meters)
    double wheelbase = 0.381;

    // Driving parameters (meters)
    double maxSpeed = 0.4;
    double lookaheadDistance = 0.4;
    double targetTolerance = 0.08;

    // Driving algorithms
    DriveCommand waypoint(const Particle& pose);
    //DriveCommand purePursuit(const Particle& pose);

};

#endif