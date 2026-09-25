#ifndef SIMCAL_MUON_SPECTROMETER_HH
#define SIMCAL_MUON_SPECTROMETER_HH
#include "MuonSpectrometerConfig.hh"
#include <vector>
class G4LogicalVolume;
namespace SimCalModule {
class MuonSpectrometer {
public:
    explicit MuonSpectrometer(const MuonSpectrometerConfig& config) : config_(config) {}
    void Construct(G4LogicalVolume* mother, double frontZ, bool checkOverlaps);
    G4LogicalVolume* GasVolume() const { return gas_; }
    G4LogicalVolume* MagnetVolume() const { return magnet_; }
    double GetFrontZ() const { return frontZ_; }
    double GetTotalLength() const { return config_.totalLength(); }
    const std::vector<double>& StationCenters() const { return stations_; }
    const std::vector<double>& MagnetCenters() const { return magnets_; }
private:
    MuonSpectrometerConfig config_;
    double frontZ_ = 0;
    G4LogicalVolume* gas_ = nullptr;
    G4LogicalVolume* magnet_ = nullptr;
    std::vector<double> stations_, magnets_;
};
}
#endif
