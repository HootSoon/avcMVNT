#include "breadthFirstSearch.hh"
#include <algorithm>
#include <queue>


std::vector<GridCoord> bfsSolver::solve(
    const PathGrid& map,
    GridCoord start,
    GridCoord target
) const{

    start.z = target.z = 0;

    // Check if start and target are inside the map
    if(!map.inside(start.x, start.y)) return {};
    if(!map.inside(target.x, target.y)) return {};
    if(map.blocked.size() != std::size_t(map.sizeX) * map.sizeY) return {};

    int startIndex = map.getIndex(start.x, start.y);
    int targetIndex = map.getIndex(target.x, target.y);

    // Check if start or target is an obstacle
    if(map.blocked[startIndex] || map.blocked[targetIndex]) return {};


    // Initialize queue with starting position, Que is like vector list with helper functions
    std::queue<GridCoord> que;
    que.push(start);


    // Store the previous coordinate of each cell
    // (-1, -1) represents a cell that hasn't been queued
    std::vector<GridCoord> came_from(
        map.blocked.size(), {-1, -1, 0}
    );

    came_from[startIndex] = start;


    // Possible directions to search
    const GridCoord directions[] = {
        { 1,  0, 0},  // Right
        { 0,  1, 0},  // Down
        {-1,  0, 0},  // Left
        { 0, -1, 0}   // Up
    };


    bool target_found = false;


    // BREADTH FIRST SEARCH
    while(!que.empty()){

        GridCoord current = que.front();
        que.pop(); // (Removes front element)


        // Check if target has been reached
        if(current.x == target.x && current.y == target.y){
            target_found = true;
            break;
        }


        // Check neighbors ( Reduces size by iterating across a list)
        for(const auto& direction : directions){

            int x = current.x + direction.x;
            int y = current.y + direction.y;

            // Check map boundaries
            if(!map.inside(x, y)) continue;

            int index = map.getIndex(x, y);

            // Check for obstacles
            if(map.blocked[index]) continue;

            // Check if already queued
            if(came_from[index].x != -1) continue;


            // Add neighbor to queue
            que.push({x, y, 0});

            // Record where we came from
            came_from[index] = current;
        }
    }


    // Queue empty, no path found
    if(!target_found) return {};


    // PATH RECONSTRUCTION
    std::vector<GridCoord> path;

    GridCoord current = target;


    // Loop backwards until we reach the starting position
    while(current.x != start.x || current.y != start.y){

        path.push_back(current);

        current = came_from[map.getIndex(current.x, current.y)];
    }

    path.push_back(start);


    // Reverse the list so it goes from Start -> End
    std::reverse(path.begin(), path.end());


    return path;
}