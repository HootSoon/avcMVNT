#include "pathfinding.hh"
#include <iostream>
#include <memory>

/*
THIS IS AN INCREDIBLY SIMPLE TEST (worked)

12/21/2026 - HR
main purpose of this is to really just compile and run a pathfinding solution
it is an empty snapshot map so it should pretty much computer a straight shot 
to the target or somethign similar.
*/

PathFinder pf;
Point target = {2.0, 5.0, 0.0};

int main(){

    // (Centered)
    // Empty map with the vehicle at (0, 0)
    VoxelGrid map(120, 120, 10, 0.1);
    Particle pose{};

    // Simulate the snapshot normally provided by SLAM
    auto snapshot = std::make_shared<MapSnapshot>(
        MapSnapshot{map, pose, 0.0, {}, {}}
    );

    // Update pathfinder and solve
    pf.updateMap(snapshot);
    auto path = pf.solve(target);


    // Check if path was found
    if(path.empty()){
        std::cout << "No path found\n";
        return 1;
    }


    // Print calculated path
    std::cout << "Path contains " << path.size() << " points\n";

    for(const auto& point : path){
        std::cout << "(" << point.x << ", " << point.y << ")\n";
    }

    return 0;
}