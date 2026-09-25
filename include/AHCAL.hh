#ifndef SIMCAL_AHCAL_HH
#define SIMCAL_AHCAL_HH
#include "AHCALGeometryConfig.hh"
#include <vector>
class G4LogicalVolume;
class G4Material;
namespace SimCalModule {
class AHCAL {
public:
    explicit AHCAL(const AHCALGeometryConfig& config) : config_(config) {}
    void Construct(G4LogicalVolume* mother, double frontZ, G4Material* scintillator,
                   G4Material* absorber, G4Material* pcb, G4Material* cover, bool checkOverlaps);
    double GetUpstreamFaceZ() const { return frontZ_; }
    double GetDownstreamFaceZ() const { return frontZ_ + config_.totalLength(); }
    double GetTotalLength() const { return config_.totalLength(); }
    double GetSizeX() const { return config_.sizeX; }
    double GetSizeY() const { return config_.sizeY; }
    int GetNCellsX() const { return config_.nCellsX(); }
    int GetNCellsY() const { return config_.nCellsY(); }
    const std::vector<G4LogicalVolume*>& SensitiveVolumes() const { return sensitive_; }
private:
    AHCALGeometryConfig config_;
    double frontZ_ = 0;
    std::vector<G4LogicalVolume*> sensitive_;
};
}
#endif
