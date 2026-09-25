#include "MuonFieldModel.hh"
#include <cmath>
namespace SimCalModule {
FieldVector MuonFieldModel::Evaluate(FieldVector p) const {
    const auto& g=geometry_;
    if (g.magnitudeTesla==0 || std::abs(p.x)>g.magnetHalfExtentMm || std::abs(p.y)>g.magnetHalfExtentMm) return {};
    bool inMagnet=false;
    for (double z : g.magnetCentersMm) if (std::abs(p.z-z)<g.magnetLengthMm/2) { inMagnet=true; break; }
    if (!inMagnet) return {};
    if (std::abs(p.x)<g.slitHalfWidthMm && std::abs(std::abs(p.y)-g.slitPositionYMm)<g.slitHalfHeightMm) return {};
    return {std::abs(p.y)<g.slitPositionYMm ? -g.magnitudeTesla : g.magnitudeTesla,0,0};
}
}
