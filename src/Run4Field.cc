#include "Run4Field.hh"
#include "G4SystemOfUnits.hh"
#include <cmath>
namespace SimCalModule {
void Run4Geant4Field::GetFieldValue(const G4double point[4], G4double* field) const {
    const auto local = inverse_*(G4ThreeVector(point[0],point[1],point[2])-origin_);
    const auto values = model_.Evaluate({local.x()/mm,local.y()/mm,local.z()/mm});
    const auto globalField = rotation_*G4ThreeVector(values.x*tesla,values.y*tesla,values.z*tesla);
    field[0]=globalField.x(); field[1]=globalField.y(); field[2]=globalField.z();
}
}
