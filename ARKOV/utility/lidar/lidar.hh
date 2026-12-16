#ifndef LIDAR_HH
#define LIDAR_HH

#include "unitree_lidar_sdk.h"
#include "types.hh"
#include <string>

struct LiDARPoint {
    float x, y, z; // vehicle coordinates in meters
    float intensity;
};

class lidar{
public:

    explicit lidar(std::string port);
    ~lidar() {cleanup();}
    lidar(const lidar&) = delete;
    lidar& operator = (const lidar&) = delete;

    unilidar_sdk2::PointCloudUnitree get_pointcloud();
    bool getLatestScan(std::vector<LiDARPoint>& scan, double& stamp);

    bool initalize();

    void cleanup();


private:
    std::string p; 
    unilidar_sdk2::UnitreeLidarReader *ld;
    unilidar_sdk2::PointCloudUnitree cloud{};
    bool opened = false;

};


#endif