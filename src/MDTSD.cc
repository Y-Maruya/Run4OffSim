#include "MDTSD.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4Track.hh"
#include "G4TouchableHandle.hh"
#include "G4TouchableHistory.hh"
#include "G4ParticleDefinition.hh"
#include "Randomize.hh"
#include <algorithm>
#include <cmath>
namespace SimCalModule {
MDTSD::MDTSD(const G4String& name, MuonSpectrometerConfig config)
    : G4VSensitiveDetector(name), config_(config) {}
void MDTSD::Initialize(G4HCofThisEvent*) { hits_.clear(); lookup_.clear(); }
G4bool MDTSD::ProcessHits(G4Step* step, G4TouchableHistory*) {
    if (!step || step->GetTrack()->GetDefinition()->GetPDGCharge() == 0) return false;
    const auto pre = step->GetPreStepPoint();
    const auto post = step->GetPostStepPoint();
    const auto touch = pre->GetTouchableHandle();
    const int copy = touch->GetCopyNumber(1);
    const int station = copy/10000-1;
    const int plane = (copy/1000)%10;
    const int tube = copy%1000;
    if (station < 0 || station >= config_.nStations || plane < 0 || plane >= config_.nLayers || tube >= config_.nTubesPerLayer) return false;
    const auto transform = touch->GetHistory()->GetTopTransform().Inverse();
    const auto center = transform.TransformPoint(G4ThreeVector());
    const auto wire = transform.TransformAxis(G4ThreeVector(0,0,1)).unit();
    const auto p0 = pre->GetPosition(), p1 = post->GetPosition();
    const auto delta = p1-p0;
    const auto r0 = p0-center-wire*((p0-center)*wire);
    const auto rd = delta-wire*(delta*wire);
    const double t = rd.mag2() > 0 ? std::clamp(-(r0*rd)/rd.mag2(), 0.0, 1.0) : 0.0;
    const auto closest = p0+t*delta;
    const auto radial = closest-center-wire*((closest-center)*wire);
    const double radius = radial.mag();
    auto track = step->GetTrack();
    const auto key = std::make_tuple(track->GetTrackID(),station,plane,tube);
    auto found = lookup_.find(key);
    const bool isNew = found == lookup_.end();
    if (isNew) {
        MDTHit hit;
        hit.stationID=station; hit.planeID=plane; hit.tubeID=tube;
        hit.trackID=track->GetTrackID(); hit.parentID=track->GetParentID();
        hit.pdgID=track->GetDefinition()->GetPDGEncoding();
        hit.tubeCenter=center;
        hits_.push_back(hit);
        found=lookup_.emplace(key,hits_.size()-1).first;
    }
    auto& hit = hits_[found->second];
    if (isNew || radius < hit.trueDriftRadius) {
        hit.trueDriftRadius=radius;
        hit.closestPosition=closest;
        hit.truePosition=p0;
        hit.trueMomentum=pre->GetMomentum();
        hit.hitX=(closest-center)*wire;
    }
    hit.energyDeposit += step->GetTotalEnergyDeposit();
    return true;
}
void MDTSD::EndOfEvent(G4HCofThisEvent*) {
    for (auto& hit : hits_) {
        hit.measuredDriftRadius=std::clamp(G4RandGauss::shoot(hit.trueDriftRadius,config_.driftResolution),0.0,
                                          config_.tubeOuterDiameter/2-config_.tubeWallThickness);
        hit.driftTime=hit.measuredDriftRadius/config_.driftVelocity;
    }
}
}
