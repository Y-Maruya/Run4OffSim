#include "TruthMDTTrackBuilder.hh"
namespace SimCalModule {
std::map<int,MDTTrackCandidate> TruthMDTTrackBuilder::Build(const std::vector<TruthTaggedMDTMeasurement>& hits) const {
    std::map<int,MDTTrackCandidate> candidates;
    for (const auto& hit : hits)
        candidates[hit.trackID].measurements.push_back(hit.measurement);
    return candidates;
}
}
