#ifndef SIMCAL_AHCAL_GEOMETRY_CONFIG_HH
#define SIMCAL_AHCAL_GEOMETRY_CONFIG_HH

#include "G4SystemOfUnits.hh"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace SimCalModule {
struct AHCALLayerConfig {
    double absorberThickness = 20.0 * mm;
    double scintillatorThickness = 3.0 * mm;
    double pcbThickness = 2.5 * mm;
    double coverThickness = 0.065 * mm;
    double gap = 4.5 * mm;
    bool active = true;
};

struct AHCALGeometryConfig {
    int nLayers = 40;
    double sizeX = 720.0 * mm;
    double sizeY = 720.0 * mm;
    double cellSizeX = 40.0 * mm;
    double cellSizeY = 40.0 * mm;
    bool layer0Absorber = true;
    AHCALLayerConfig uniformLayer;
    std::vector<AHCALLayerConfig> layers;

    static int Cells(double size, double cellSize) {
        if (!(size > 0) || !(cellSize > 0)) throw std::invalid_argument("AHCAL size and cell size must be positive");
        const double ratio = size / cellSize;
        const auto rounded = std::llround(ratio);
        if (rounded < 1 || std::abs(ratio - rounded) > 1e-9 * std::max(1.0, ratio))
            throw std::invalid_argument("AHCAL size must be an integer multiple of cell size");
        return static_cast<int>(rounded);
    }
    int nCellsX() const { return Cells(sizeX, cellSizeX); }
    int nCellsY() const { return Cells(sizeY, cellSizeY); }
    AHCALLayerConfig layer(int i) const { return layers.empty() ? uniformLayer : layers.at(i); }
    double layerPitch(int i) const {
        const auto l = layer(i);
        return ((i == 0 && !layer0Absorber) ? 0.0 : l.absorberThickness)
            + l.scintillatorThickness + l.pcbThickness + 2*l.coverThickness + l.gap;
    }
    double totalLength() const {
        if (nLayers <= 0 || (!layers.empty() && static_cast<int>(layers.size()) != nLayers))
            throw std::invalid_argument("AHCAL layer count is invalid");
        double length = 0;
        for (int i=0; i<nLayers; ++i) {
            const auto l = layer(i);
            if (l.absorberThickness < 0 || l.scintillatorThickness <= 0 || l.pcbThickness < 0 || l.coverThickness < 0 || l.gap < 0)
                throw std::invalid_argument("AHCAL layer thickness is invalid");
            length += layerPitch(i) - (i == nLayers-1 ? l.gap : 0);
        }
        nCellsX(); nCellsY();
        return length;
    }
};

struct AHCALCellIndex { int layer; int ix; int iy; };

inline int EncodeAHCALCellID(const AHCALCellIndex& cell, const AHCALGeometryConfig& config) {
    const auto nx = config.nCellsX(), ny = config.nCellsY();
    if (cell.layer < 0 || cell.layer >= config.nLayers || cell.ix < 0 || cell.ix >= nx || cell.iy < 0 || cell.iy >= ny)
        throw std::out_of_range("AHCAL cell index outside configured detector");
    const auto id = 1LL + (static_cast<long long>(cell.layer)*ny + cell.iy)*nx + cell.ix;
    if (id > 2147483647LL) throw std::overflow_error("AHCAL cell ID exceeds ROOT int branch range");
    return static_cast<int>(id);
}
inline AHCALCellIndex DecodeAHCALCellID(int id, const AHCALGeometryConfig& config) {
    const int nx = config.nCellsX(), ny = config.nCellsY();
    const int zero = id - 1;
    return {zero/(nx*ny), zero%nx, (zero/nx)%ny};
}
}
#endif
