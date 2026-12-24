#include "continuousNode.hh"
#include <algorithm>
#include <cmath>

/*
12/22/2026 - HR

Simply computes speed of wheels based on distance and angle error to get from current pose to next node
and once the robot is within a threshold it moves onto the next and next, giving motor velocity commands.

12/24/2026 - HR 

Added some comments
*/


cnControl::cnControl(double wheelbase, double maxSpeed, double targetTolerance)
    : wheelbase(wheelbase), maxSpeed(maxSpeed), targetTolerance(targetTolerance){}


DriveCommand cnControl::calculate(
    const Particle& pose,
    const std::vector<Point>& path,
    std::size_t& currentIndex
) const{

    if(!std::isfinite(pose.x) || !std::isfinite(pose.y) || !std::isfinite(pose.theta)) return {0.0, 0.0};


    // Skip nodes already reached, including the start of the BFS path
    while(currentIndex < path.size()){

        const Point& target = path[currentIndex];

        /*
        Computes the distance to the target position
        and the total distance using hypot. total dist is used
        to compare against our tolerance for how close we need to be.

        The total distance also allows us to scale the speed down towards
        the end as we get close the last node.

        */
        double dx = target.x - pose.x;
        double dy = target.y - pose.y;
        double distance = std::hypot(dx, dy);

        if(!std::isfinite(distance)) return {0.0, 0.0};


        if(distance <= targetTolerance){
            currentIndex++;
            continue; // Returns to start of while loop
        }


        // Find the shortest turn to the current node
        double desiredAngle = std::atan2(dy, dx);
        double angleError = desiredAngle - pose.theta;

        // This normalizes the angle , meaning it will always take the path that results in the shortest rotation
        angleError = std::atan2(std::sin(angleError), std::cos(angleError));


        // Slow down on the final approach
        double speed = maxSpeed;

        if(currentIndex == path.size() - 1){
            speed = std::min(maxSpeed, approachKp * distance);
        }


        // Reduce forward speed while turning. Pivot if the node is behind us.
        speed *= std::max(0.0, std::cos(angleError));

        double angularVelocity = headingKp * angleError;
        double correction = angularVelocity * wheelbase / 2.0;

        double left = speed - correction;
        double right = speed + correction;


        // Scale both wheels together to keep the same turning radius
        double peak = std::max(std::abs(left), std::abs(right));

        // This scales the wheels accordingly if the peak speed would go higher than the maximum
        if(peak > maxSpeed){
            double scale = maxSpeed / peak;
            left *= scale;
            right *= scale;
        }

        return {left, right};
    }


    // Empty path or final node reached
    return {0.0, 0.0};
}