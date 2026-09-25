#ifndef SIMCAL_MUON_FIELD_MODEL_HH
#define SIMCAL_MUON_FIELD_MODEL_HH
#include <vector>
namespace SimCalModule {
struct FieldVector { double x=0, y=0, z=0; };
// Framework-neutral convention: position in mm, magnetic field in tesla.
struct MuonFieldGeometry {
    double magnitudeTesla=1.5;
    double magnetLengthMm=400;
    double magnetHalfExtentMm=500;
    double slitHalfWidthMm=250;
    double slitHalfHeightMm=10;
    double slitPositionYMm=250;
    std::vector<double> magnetCentersMm;
};
class MuonFieldModel {
public:
    explicit MuonFieldModel(MuonFieldGeometry geometry) : geometry_(geometry) {}
    FieldVector Evaluate(FieldVector localMm) const;
    const MuonFieldGeometry& Geometry() const { return geometry_; }
private:
    MuonFieldGeometry geometry_;
};
}
#endif
