#ifndef SLAM_MANAGER_HH
#define SLAM_MANAGER_HH

#include "voxel_map.hh"
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

class particleFilter;
class driveOdometry;
class lidar;

struct MapSnapshot{
    VoxelGrid map;
    Particle pose;
    double scanStamp;
    std::chrono::steady_clock::time_point received;
    std::vector<LiDARPoint> scan; // vehicle coordinates from this cloud
};

class slamManager {
public:
    slamManager(particleFilter* p_filter, driveOdometry* d_odom, VoxelGrid* v_map, lidar* l_sensor);
    ~slamManager(){ stopPolling(); }

    bool startPolling();
    void stopPolling();
    std::shared_ptr<const MapSnapshot> getMap() const;

private:
    void poll();

    particleFilter* pf;
    driveOdometry* driveOdom;
    VoxelGrid* map;
    lidar* ld;

    std::atomic<bool> running{false};
    std::thread worker;
    mutable std::mutex mapMutex;
    std::shared_ptr<const MapSnapshot> published;
};

#endif