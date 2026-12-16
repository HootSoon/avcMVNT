#include "slamManager.hh"
#include "particleFilter.hh"
#include "lidar.hh"
#include "lidarFrame.hh"
#include <iostream>

slamManager::slamManager(particleFilter* p_filter, driveOdometry* d_odom, VoxelGrid* v_map, lidar* l_sensor)
    : pf(p_filter), driveOdom(d_odom), map(v_map), ld(l_sensor){}

bool slamManager::startPolling(){
    if(worker.joinable() || !map || !ld || !pf) return false;
    if(!ld->initalize()) return false;

    {
        std::lock_guard<std::mutex> lock(mapMutex);
        published.reset();
    }

    running = true;
    try{
        worker = std::thread(&slamManager::poll, this);
    }catch(...){
        running = false;
        ld->cleanup();
        throw;
    }

    return true;
}

void slamManager::stopPolling(){
    running = false;
    if(worker.joinable()){
        worker.join();
        ld->cleanup();
    }
}

std::shared_ptr<const MapSnapshot> slamManager::getMap() const{
    std::lock_guard<std::mutex> lock(mapMutex);
    return published;
}

void slamManager::poll(){
    using Clock = std::chrono::steady_clock;
    auto nextPublish = Clock::now();

    std::vector<LiDARPoint> scan;
    double stamp = 0;

    try{
        // Stationary test only. All particles start at the same pose.
        Particle pose = pf->getBestPose();
        lidarFrame::World world(pose);
        GridCoord start = map->cell(world.origin());

        if(!map->inside(start)){
            std::cerr << "LiDAR origin is outside the grid" << std::endl;
            running = false;
            return;
        }

        while(running){
            if(!ld->getLatestScan(scan, stamp)) continue;
            auto received = Clock::now();

            for(const auto& pt : scan){
                Point hit = world.apply(pt.x, pt.y, pt.z);
                GridCoord end = map->cell(hit);

                map->brensenhamsLineAlgorithm(start.x, start.y, start.z,
                                             end.x, end.y, end.z);
            }

            if(Clock::now() < nextPublish) continue;

            // Copy outside the lock. Publish the pose, cloud and grid together.
            std::shared_ptr<const MapSnapshot> next =
                std::make_shared<MapSnapshot>(MapSnapshot{*map, pose, stamp, received, scan});

            {
                std::lock_guard<std::mutex> lock(mapMutex);
                published.swap(next);
            }
            nextPublish = Clock::now() + std::chrono::milliseconds(100);
        }
    }
    catch(const std::exception& e){
        std::cerr << "LiDAR worker stopped - " << e.what() << std::endl;
        running = false;
    }
}