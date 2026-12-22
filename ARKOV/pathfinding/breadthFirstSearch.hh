#ifndef BREADTHFIRSTSEARCH_HH
#define BREADTHFIRSTSEARCH_HH

class bfsSolver{
public:
    bfsSolver(int x, int y);
    
    // Update map computed by new scans
    void updateMap();
    void updateLocation();

    // Solve steps based on current map and location
    void solve();


private:
    int sizeX;
    int sizeY;

};



#endif