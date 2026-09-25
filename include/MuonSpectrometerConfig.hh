#ifndef SIMCAL_MUON_SPECTROMETER_CONFIG_HH
#define SIMCAL_MUON_SPECTROMETER_CONFIG_HH
#include "G4SystemOfUnits.hh"
#include <cmath>
namespace SimCalModule {
struct MuonSpectrometerConfig {
    int nStations = 4;
    int nLayers = 3;
    int nTubesPerLayer = 34;
    double tubeOuterDiameter = 30*mm;
    double tubeWallThickness = 0.4*mm;
    double tubeLength = 860*mm;
    double endplateThickness = 10*mm;
    double magnetLength = 400*mm;
    double gapBeforeMagnet = 15*mm;
    double gapAfterMagnet = 15*mm;
    double gapFromAHCAL = 250*mm;
    double magnetHalfExtent = 500*mm;
    double slitHalfWidth = 250*mm;
    double slitHalfHeight = 10*mm;
    double slitPositionY = 250*mm;
    double fieldMagnitude = 1.5*tesla;
    double driftVelocity = 0.025*mm/ns;
    double driftResolution = 0.080*mm;
    double tubeYPitch() const { return tubeOuterDiameter; }
    double layerZPitch() const { return tubeOuterDiameter*std::sqrt(3.0)/2.0; }
    double stationLength() const { return 2*endplateThickness + tubeOuterDiameter + (nLayers-1)*layerZPitch(); }
    double totalLength() const { return nStations*stationLength() + (nStations-1)*(gapBeforeMagnet+magnetLength+gapAfterMagnet); }
};
}
#endif
