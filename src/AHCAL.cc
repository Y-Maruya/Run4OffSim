#include "AHCAL.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4PVPlacement.hh"
#include "G4ThreeVector.hh"
#include "G4UserLimits.hh"
#include <algorithm>
#include <string>
namespace SimCalModule {
void AHCAL::Construct(G4LogicalVolume* mother, double frontZ, G4Material* scintillator,
                      G4Material* absorber, G4Material* pcb, G4Material* cover, bool checkOverlaps) {
    config_.totalLength();
    frontZ_ = frontZ;
    sensitive_.clear();
    double z = frontZ;
    auto place = [&](const std::string& name, double thickness, G4Material* material, int copy) {
        if (thickness <= 0) return static_cast<G4LogicalVolume*>(nullptr);
        auto solid = new G4Box(name+"Solid", config_.sizeX/2, config_.sizeY/2, thickness/2);
        auto logical = new G4LogicalVolume(solid, material, name+"LV");
        new G4PVPlacement(nullptr, G4ThreeVector(0,0,z+thickness/2), logical,
                          name+"PV", mother, false, copy, checkOverlaps);
        z += thickness;
        return logical;
    };
    for (int i=0; i<config_.nLayers; ++i) {
        const auto layer = config_.layer(i);
        const auto suffix = std::to_string(i);
        if (i != 0 || config_.layer0Absorber)
            place("AHCALAbsorber"+suffix, layer.absorberThickness, absorber, i);
        place("AHCALFrontCover"+suffix, layer.coverThickness, cover, i);
        if (layer.active) {
            auto* scint = place("AHCALScintillator"+suffix, layer.scintillatorThickness, scintillator, i);
            scint->SetUserLimits(new G4UserLimits(std::min(config_.cellSizeX,config_.cellSizeY)/2));
            sensitive_.push_back(scint);
        }
        else z += layer.scintillatorThickness;
        place("AHCALBackCover"+suffix, layer.coverThickness, cover, i);
        place("AHCALPCB"+suffix, layer.pcbThickness, pcb, i);
        if (i != config_.nLayers-1) z += layer.gap;
    }
}
}
