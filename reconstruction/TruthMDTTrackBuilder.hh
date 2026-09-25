#ifndef SIMCAL_TRUTH_MDT_TRACK_BUILDER_HH
#define SIMCAL_TRUTH_MDT_TRACK_BUILDER_HH
#include "MDTTrackFitter.hh"
#include <map>
#include <vector>
namespace SimCalModule {
struct TruthTaggedMDTMeasurement {
    int trackID = 0;
    MDTMeasurement measurement;
};
// Candidate building uses Geant4 truth IDs; MDTTrackFitter receives no truth data.
class TruthMDTTrackBuilder {
public:
    std::map<int,MDTTrackCandidate> Build(const std::vector<TruthTaggedMDTMeasurement>& hits) const;
};
}
#endif
