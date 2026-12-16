#ifndef SLAM_MANAGER_HH
#define SLAM_MANAGER_HH

#include <vector>

// Forward declarations with exact class names
class particleFilter;
class driveOdometry;
class VoxelGrid;
class lidar;

struct MapSnapshot{
    VoxelGrid map;
    Paticle pose;
    double scanStamp;
    std::chrono::steady_clock::time_point received;
};

class slamManager {
public:
    slamManager(particleFilter* p_filter, driveOdometry* d_odom, VoxelGrid* v_map, lidar* l_sensor);
    !slamManager(){ stopPolling(); }

    void startUp();
    void update();

    float curx;
    float cury;
    float heading;

    bool startPolling();
    void stopPolling();
    std::shared_ptr<const MapSnapshot> getMap() const;

private:
    void poll();

    particleFilter* pf;
    driveOdometry* driveOdom;
    VoxelGrid* map;
    lidar* ld;
};

#endif