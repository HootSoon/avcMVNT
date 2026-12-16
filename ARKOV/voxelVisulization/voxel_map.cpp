#include "voxel_map.hh"
#include <cmath>
#include <cstdlib>

VoxelGrid::VoxelGrid(int x, int y, int z, double res) 
    : sizeX(x), sizeY(y), sizeZ(z), resolution(res), data(x * y * z, 0) {}

void VoxelGrid::setVoxel(int x, int y, int z, uint8_t value) {
    if (x >= 0 && x < sizeX && y >= 0 && y < sizeY && z >= 0 && z < sizeZ) {
        data[getIndex(x, y, z)] = value;
    }
}

void VoxelGrid::updateVoxelMiss(int x, int y, int z, uint8_t penalty) {
    if (x >= 0 && x < sizeX && y >= 0 && y < sizeY && z >= 0 && z < sizeZ) {
        uint8_t& voxel = data[getIndex(x, y, z)];
        voxel = (voxel > penalty) ? (voxel - penalty) : 0;
    }
}

void VoxelGrid::updateVoxelHit(int x, int y, int z, uint8_t reward) {
    if (x >= 0 && x < sizeX && y >= 0 && y < sizeY && z >= 0 && z < sizeZ) {
        uint8_t& voxel = data[getIndex(x, y, z)];
        voxel = (255 - voxel > reward) ? (voxel + reward) : 255;
    }
}

uint8_t VoxelGrid::getVoxel(int x, int y, int z) const {
    if (x >= 0 && x < sizeX && y >= 0 && y < sizeY && z >= 0 && z < sizeZ) {
        return data[getIndex(x, y, z)];
    }
    return 0;
}

void VoxelGrid::metricToGrid(double x, double y, double z, int& gridX, int& gridY, int& gridZ) const{
    gridX = static_cast<int>(std::floor(x / resolution)) + sizeX/2;
    gridY = static_cast<int>(std::floor(y / resolution)) + sizeY/2;
    gridZ = static_cast<int>(std::floor(z / resolution));
}

void VoxelGrid::bresenham3D(double x1, double y1, double z1, double x2, double y2, double z2) {
    int gx1, gy1, gz1, gx2, gy2, gz2;
    metricToGrid(x1, y1, z1, gx1, gy1, gz1);
    metricToGrid(x2, y2, z2, gx2, gy2, gz2);
    
    brensenhamsLineAlgorithm(gx1, gy1, gz1, gx2, gy2, gz2);
}

void VoxelGrid::brensenhamsLineAlgorithm(int x1, int y1, int z1, int x2, int y2, int z2) {
    int dx = (x2 - x1);
    int dy = (y2 - y1);
    int dz = (z2 - z1);
    int xs, ys, zs;
    
    if (dx > 0) xs = 1; else xs = -1;
    if (dy > 0) ys = 1; else ys = -1;
    if (dz > 0) zs = 1; else zs = -1;

    dx = std::abs(dx);
    dy = std::abs(dy);
    dz = std::abs(dz);



    if (dx >= dy && dx >= dz) {
        int p1 = 2 * dy - dx; 
        int p2 = 2 * dz - dx; 
        while (x2 != x1) {
            if(!inside({x1, y1, z1})) return;
            updateVoxelMiss(x1, y1, z1, 2);

            x1 += xs; 
            if (p1 >= 0) { y1 += ys; p1 -= 2 * dx; }
            if (p2 >= 0) { z1 += zs; p2 -= 2 * dx; }
            p1 += 2 * dy;
            p2 += 2 * dz;
            
        }
    } else if (dy >= dx && dy >= dz) {
        int p1 = 2 * dx - dy; 
        int p2 = 2 * dz - dy; 
        while (y2 != y1) { 
            if(!inside({x1, y1, z1})) return;
            updateVoxelMiss(x1, y1, z1, 2);

            y1 += ys; 
            if (p1 >= 0) { x1 += xs; p1 -= 2 * dy; }
            if (p2 >= 0) { z1 += zs; p2 -= 2 * dy; }
            p1 += 2 * dx;
            p2 += 2 * dz;
            
        }
    } else {
        int p1 = 2 * dx - dz; 
        int p2 = 2 * dy - dz; 
        while (z2 != z1) {
            if(!inside({x1, y1, z1})) return;
            updateVoxelMiss(x1, y1, z1, 2);

            z1 += zs; 
            if (p1 >= 0) { x1 += xs; p1 -= 2 * dz; }
            if (p2 >= 0) { y1 += ys; p2 -= 2 * dz; }
            p1 += 2 * dx;
            p2 += 2 * dy;
            
        }
    }

    updateVoxelHit(x2, y2, z2, 10);
}
//! @}