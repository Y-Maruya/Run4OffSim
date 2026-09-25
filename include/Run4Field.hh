#ifndef SIMCAL_RUN4_FIELD_HH
#define SIMCAL_RUN4_FIELD_HH
#include "MuonFieldModel.hh"
#include "G4MagneticField.hh"
#include "G4RotationMatrix.hh"
#include "G4ThreeVector.hh"
#include <vector>
namespace SimCalModule {
// All inputs use Geant4 mm/T units in detector-local coordinates.
class Run4Geant4Field : public G4MagneticField {
public:
    Run4Geant4Field(MuonFieldModel model, G4RotationMatrix rotation, G4ThreeVector origin)
        : model_(std::move(model)), rotation_(rotation), inverse_(rotation.inverse()), origin_(origin) {}
    void GetFieldValue(const G4double point[4], G4double* field) const override;
private:
    MuonFieldModel model_;
    G4RotationMatrix rotation_, inverse_;
    G4ThreeVector origin_;
};
}
#endif
