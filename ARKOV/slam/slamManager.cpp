#include "slamManager.hh"
#include "particleFilter.hh"
#include "lidar.hh"
#include "lidarFrame.hh"
#include "driveOdometry.hh"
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

        // Initial vehicle position
        Particle pose = pf->getBestPose();


        while(running){

            // Get the latest LiDAR scan
            if(!ld->getLatestScan(scan, stamp)) continue;

            auto received = Clock::now();


            // Get accumulated encoder movement
            double distance = 0.0;
            double angle = 0.0;

            if(driveOdom){

                std::lock_guard<std::mutex> lock(driveOdom->motionMutex);

                // Wait for initial encoder data
                if(driveOdom->lastUpdate == Clock::time_point{}){
                    continue;
                }

                // Ignore scans when encoder data is outdated
                if(received - driveOdom->lastUpdate >
                   std::chrono::milliseconds(250)){
                    continue;
                }

                distance = driveOdom->pendingDist;
                angle = driveOdom->pendingAngle;

                // Reset accumulated movement
                driveOdom->pendingDist = 0.0;
                driveOdom->pendingAngle = 0.0;
            }


            // Particle filter localization
            if(distance != 0.0 || angle != 0.0){

                // Predict where the vehicle moved
                pf->predict(distance, 0.0f, angle);

                // Compare LiDAR scan against existing map
                pf->updateWeights(*map, scan);

                // Get most likely vehicle position
                pose = pf->getBestPose();

                // Generate next particle distribution
                pf->resample();
            }


            // Update vehicle world coordinates
            lidarFrame::World world(pose);

            // Update LiDAR starting position
            GridCoord start = map->cell(world.origin());


            if(!map->inside(start)){
                // Currently this breaks the whole slam if the LiDAR origin is outside the map. We should probably figure 
                // out a better way to handle this
                std::cerr << "LiDAR origin is outside the grid"
                          << std::endl;

                running = false;
                return;
            }


            // Update occupancy map using Bresenham
            for(const auto& pt : scan){

                Point hit = world.apply(pt.x, pt.y, pt.z);

                GridCoord end = map->cell(hit);

                map->brensenhamsLineAlgorithm(
                    start.x, start.y, start.z,
                    end.x, end.y, end.z
                );
            }


            // Limit map publishing frequency
            if(Clock::now() < nextPublish) continue;


            // Create map snapshot outside the mutex
            std::shared_ptr<const MapSnapshot> next =
                std::make_shared<MapSnapshot>(
                    MapSnapshot{*map, pose, stamp, received, scan}
                );


            // Publish updated map
            {
                std::lock_guard<std::mutex> lock(mapMutex);
                published.swap(next);
            }


            nextPublish = Clock::now()
                        + std::chrono::milliseconds(100);
        }
    }

    catch(const std::exception& e){

        std::cerr << "LiDAR worker stopped - "
                  << e.what() << std::endl;

        running = false;
    }
}