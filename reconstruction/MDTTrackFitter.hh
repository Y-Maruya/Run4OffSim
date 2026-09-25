#ifndef SIMCAL_MDT_TRACK_FITTER_HH
#define SIMCAL_MDT_TRACK_FITTER_HH
#include "MuonFieldModel.hh"
#include <vector>
namespace SimCalModule {
struct MDTMeasurement {
    int station=0, plane=0, tube=0;
    double wireXmm=0, wireYmm=0, wireZmm=0, radiusMm=0;
};
struct MDTTrackCandidate { std::vector<MDTMeasurement> measurements; };
struct MDTRecoTrack {
    bool converged=false;
    int charge=0, ndf=0, nHits=0;
    double momentumGeV=0, chi2=0, analyticQOverP=0;
};
class MDTTrackFitter {
public:
    explicit MDTTrackFitter(MuonFieldGeometry fieldGeometry);
    MDTRecoTrack Fit(const MDTTrackCandidate& candidate) const;
private:
    MuonFieldModel field_;
};
}
#endif
