#include "lidar.hh"
#include "types.hh"
#include "lidarFrame.hh"
#include <thread>
#include <chrono>
#include <cmath>

lidar::lidar(std::string port){
    ld = unilidar_sdk2::createUnitreeLidarReader();
    p = port;
}

bool lidar::initalize(){
    if(opened) return true;
    if(!ld || ld->initializeSerial(p) != 0) return false;
    opened = true;
    ld->setLidarWorkMode(8);
    ld->startLidarRotation();
    return true;
}

// Obsolete Function
unilidar_sdk2::PointCloudUnitree lidar::get_pointcloud(){
    ld->runParse();
    ld->getPointCloud(cloud);
    return(cloud);
}

bool lidar::getLatestScan(std::vector<LiDARPoint>& scan, double& stamp){
    scan.clear();
    if(!opened) return false;

    int packet = ld->runParse();
    if(packet == 0){
        std::this_thread::sleep_for(std::chrono::microseconds(100));
        return false;
    }
    if(packet != LIDAR_POINT_DATA_PACKET_TYPE) return false;
    if(!ld->getPointCloud(cloud) || cloud.points.empty()) return false;

    scan.reserve(cloud.points.size());
    for(const auto& pt : cloud.points){
        if(!std::isfinite(pt.x) || !std::isfinite(pt.y) || !std::isfinite(pt.z)) continue;
        if(pt.x == 0 && pt.y == 0 && pt.z == 0) continue;
        scan.push_back(lidarFrame::toVehicle(pt.x, pt.y, pt.z, pt.intensity));
    }

    stamp = cloud.stamp;
    return !scan.empty();
}

void lidar::cleanup(){
    if(!opened) return;
    ld->stopLidarRotation();
    ld->closeSerial();
    opened = false;
}

