#include "pathfollowing.hh"
#include "continuousNode.hh"


void pathFollower::updatePath(const std::vector<Point>& path){

    currentPath = path;
    currentIndex = 0;
}


DriveCommand pathFollower::calculate(const Particle& pose, Method method){

    switch(method){

        case Method::WAYPOINT:
            return waypoint(pose);
    }

    return {0.0, 0.0};
}


DriveCommand pathFollower::waypoint(const Particle& pose){

    cnControl controller(wheelbase, maxSpeed, targetTolerance);

    return controller.calculate(pose, currentPath, currentIndex);
}


bool pathFollower::arrived() const{

    return !currentPath.empty() && currentIndex >= currentPath.size();
}