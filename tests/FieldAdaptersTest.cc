#include "MuonFieldModel.hh"
#include "Run4Field.hh"
#include "GenFitFieldAdapter.hh"
#include "G4SystemOfUnits.hh"
#include <cmath>
#include <iostream>
#include <vector>
using namespace SimCalModule;
int main() {
    MuonFieldGeometry geometry;
    geometry.magnetCentersMm={1000,2000,3000};
    MuonFieldModel model(geometry);
    const G4ThreeVector origin(20*mm,-30*mm,50*mm);
    G4RotationMatrix placementRotation;placementRotation.rotateY(10*deg);
    const auto localToWorld=placementRotation.inverse();
    Run4Geant4Field geant4(model,localToWorld,origin);
    GenFitFieldAdapter genfit(model);
    const std::vector<FieldVector> probes={{0,0,1000},{0,350,1000},{0,250,1000},
                                           {300,250,1000},{0,0,1500},{600,0,1000},
                                           {0,0,2000},{0,-350,3000}};
    for (const auto p:probes) {
        const G4ThreeVector local(p.x*mm,p.y*mm,p.z*mm);
        const auto world=localToWorld*local+origin;
        double point[4]={world.x(),world.y(),world.z(),0}, bG4[3]{};
        geant4.GetFieldValue(point,bG4);
        const auto bGF=genfit.get(TVector3(p.x/10,p.y/10,p.z/10));
        const auto expected=localToWorld*G4ThreeVector(bGF.X()/10*tesla,bGF.Y()/10*tesla,bGF.Z()/10*tesla);
        for (int axis=0;axis<3;++axis) if (std::abs(bG4[axis]-expected[axis])>1e-10*tesla) {
            std::cerr << "Field adapters disagree at probe " << p.x << "," << p.y << "," << p.z << '\n';
            return 1;
        }
    }
    if (model.Evaluate({0,0,1000}).x!=-1.5 || model.Evaluate({0,350,1000}).x!=1.5 || model.Evaluate({0,250,1000}).x!=0) return 2;
    return 0;
}
