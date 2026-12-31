#include "pathfinding.hh"
#include <algorithm>


void pathFinder::updateMap(std::shared_ptr<const MapSnapshot> current){

    // Only rebuild the grid when SLAM publishes a new map
    if(current == snapshot) return;

    snapshot = current;

    if(snapshot) generateMap();
}


void pathFinder::generateMap(){

    const VoxelGrid& map = snapshot->map;

    grid.sizeX = map.sizeX;
    grid.sizeY = map.sizeY;

    // Reset the 2D map before checking for obstacles
    grid.blocked.assign(grid.sizeX * grid.sizeY, 0);

    // Check layers 1 through 5 (10-60 cm at 0.1 m resolution)
    const int minZ = 1;
    const int maxZ = std::min(6, map.sizeZ);

    for(int x = 0; x < grid.sizeX; x++){
        for(int y = 0; y < grid.sizeY; y++){

            // One occupied voxel blocks the entire cell
            for(int z = minZ; z < maxZ; z++){

                if(map.getVoxel(x, y, z) > 127){
                    grid.blocked[grid.getIndex(x, y)] = 1;
                    break;
                }
            }
        }
    }
}


std::vector<Point> pathFinder::solve(Point target, Algorithm algorithm) const{

    if(!snapshot) return {};

    const VoxelGrid& map = snapshot->map;
    const Particle& pose = snapshot->pose;

    // Convert vehicle and target positions to grid coordinates
    GridCoord start = map.cell({pose.x, pose.y, 0.0});
    GridCoord end = map.cell({target.x, target.y, 0.0});

    std::vector<GridCoord> gridPath;

    // Select pathfinding algorithm
    switch(algorithm){

        case Algorithm::BFS:
            gridPath = bfs.solve(grid, start, end);
            break;
    }

    // Convert the path back to world coordinates in meters
    std::vector<Point> path;
    path.reserve(gridPath.size());

    for(const auto& cell : gridPath){

        Point position = map.center(cell);
        position.z = 0.0;

        path.push_back(position);
    }

    // Use actual starting position and target coordinates for beginning and end
    if(!path.empty()){

        path.front() = {pose.x, pose.y, 0.0};
        path.back() = target;
    }

    return path;
}