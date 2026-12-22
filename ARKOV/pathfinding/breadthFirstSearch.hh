#ifndef BREADTHFIRSTSEARCH_HH
#define BREADTHFIRSTSEARCH_HH

#include "types.hh"
#include <vector>

class bfsSolver{
public:    
     // Calculate shortest path between two grid coordinates
    std::vector<GridCoord> solve(const PathGrid& map, GridCoord start, GridCoord target) const;

};



#endif