#include "MuonSpectrometer.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4SubtractionSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4RotationMatrix.hh"
#include "G4ThreeVector.hh"
#include <algorithm>
#include <stdexcept>
namespace SimCalModule {
void MuonSpectrometer::Construct(G4LogicalVolume* mother, double frontZ, bool checkOverlaps) {
    if (config_.nStations != 4 || config_.nLayers != 3 || config_.nTubesPerLayer != 34 ||
        config_.tubeWallThickness <= 0 || config_.tubeWallThickness >= config_.tubeOuterDiameter/2)
        throw std::invalid_argument("Unsupported MDT baseline geometry");
    frontZ_ = frontZ;
    stations_.clear(); magnets_.clear();
    auto nist = G4NistManager::Instance();
    auto air = nist->FindOrBuildMaterial("G4_AIR");
    auto aluminium = nist->FindOrBuildMaterial("G4_Al");
    auto argon = nist->FindOrBuildMaterial("G4_Ar");
    auto iron = nist->FindOrBuildMaterial("G4_Fe");
    const double radius = config_.tubeOuterDiameter/2;
    const double inner = radius-config_.tubeWallThickness;
    const double halfX = std::max(config_.tubeLength/2, config_.magnetHalfExtent)+10*mm;
    const double halfY = std::max((config_.nTubesPerLayer-1)*config_.tubeYPitch()/2+radius+radius/2,
                                  config_.magnetHalfExtent)+20*mm;
    auto envelope = new G4LogicalVolume(new G4Box("MuonSpectrometerSolid", halfX, halfY, config_.totalLength()/2),
                                        air, "MuonSpectrometerLV");
    new G4PVPlacement(nullptr, G4ThreeVector(0,0,frontZ+config_.totalLength()/2), envelope,
                      "MuonSpectrometerPV", mother, false, 0, checkOverlaps);
    auto outer = new G4LogicalVolume(new G4Tubs("MDTOuterSolid",0,radius,config_.tubeLength/2,0,360*deg),
                                     aluminium,"MDTOuterLV");
    gas_ = new G4LogicalVolume(new G4Tubs("MDTGasSolid",0,inner,config_.tubeLength/2,0,360*deg),argon,"MDTGasLV");
    new G4PVPlacement(nullptr,{},gas_,"MDTGasPV",outer,false,0,checkOverlaps);
    auto rotate = new G4RotationMatrix(); rotate->rotateY(90*deg);
    const double endplateHalfY = (config_.nTubesPerLayer-1)*config_.tubeYPitch()/2+radius+8*mm;
    auto endplate = new G4LogicalVolume(new G4Box("MDTEndplateSolid",config_.tubeLength/2,endplateHalfY,config_.endplateThickness/2),
                                        aluminium,"MDTEndplateLV");
    auto magnetBox = new G4Box("MDTMagnetBox",config_.magnetHalfExtent,config_.magnetHalfExtent,config_.magnetLength/2);
    auto slitBox = new G4Box("MDTSlitBox",config_.slitHalfWidth,config_.slitHalfHeight,config_.magnetLength/2);
    auto oneSlit = new G4SubtractionSolid("MDTOneSlit",magnetBox,slitBox,nullptr,G4ThreeVector(0,config_.slitPositionY,0));
    auto twoSlits = new G4SubtractionSolid("MDTTwoSlits",oneSlit,slitBox,nullptr,G4ThreeVector(0,-config_.slitPositionY,0));
    magnet_ = new G4LogicalVolume(twoSlits,iron,"MDTMagnetLV");
    double z = -config_.totalLength()/2;
    for (int station=0; station<config_.nStations; ++station) {
        stations_.push_back(frontZ+config_.totalLength()/2+z+config_.stationLength()/2);
        new G4PVPlacement(nullptr,G4ThreeVector(0,0,z+config_.endplateThickness/2),endplate,
                          "MDTEndplatePV",envelope,false,2*station,checkOverlaps);
        z += config_.endplateThickness;
        for (int layer=0; layer<config_.nLayers; ++layer) {
            const double layerZ = z+radius+layer*config_.layerZPitch();
            const double y0 = -(config_.nTubesPerLayer-1)*config_.tubeYPitch()/2+(layer%2 ? radius : 0);
            for (int tube=0; tube<config_.nTubesPerLayer; ++tube) {
                const int copy = (station+1)*10000+layer*1000+tube;
                new G4PVPlacement(rotate,G4ThreeVector(0,y0+tube*config_.tubeYPitch(),layerZ),outer,
                                  "MDTTubePV",envelope,false,copy,checkOverlaps);
            }
        }
        z += config_.tubeOuterDiameter+(config_.nLayers-1)*config_.layerZPitch();
        new G4PVPlacement(nullptr,G4ThreeVector(0,0,z+config_.endplateThickness/2),endplate,
                          "MDTEndplatePV",envelope,false,2*station+1,checkOverlaps);
        z += config_.endplateThickness;
        if (station == config_.nStations-1) break;
        z += config_.gapBeforeMagnet;
        magnets_.push_back(frontZ+config_.totalLength()/2+z+config_.magnetLength/2);
        new G4PVPlacement(nullptr,G4ThreeVector(0,0,z+config_.magnetLength/2),magnet_,
                          "MDTMagnetPV",envelope,false,station,checkOverlaps);
        z += config_.magnetLength+config_.gapAfterMagnet;
    }
}
}
