#ifndef PATHFINDING_HH
#define PATHFINDING_HH

#include "types.hh"
#include "slamManager.hh"
#include "breadthFirstSearch.hh"

#include <memory>
#include <vector>

class PathFinder{
public:

    // Available pathfinding algorithms
    enum class Algorithm{
        BFS
    };

    // Update map and vehicle position
    void updateMap(
        std::shared_ptr<const MapSnapshot> current
    );

    // Calculate path to target
    std::vector<Point> solve(
        Point target,
        Algorithm algorithm = Algorithm::BFS
    ) const;


private:

    // Current SLAM information
    std::shared_ptr<const MapSnapshot> snapshot;

    // 2D navigation map
    PathGrid grid{};

    // Pathfinding algorithms
    bfsSolver bfs;

    // Generate 2D map from voxel map
    void generateMap();

};

#endif