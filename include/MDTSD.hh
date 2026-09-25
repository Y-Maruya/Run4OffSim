#ifndef SIMCAL_MDT_SD_HH
#define SIMCAL_MDT_SD_HH
#include "G4VSensitiveDetector.hh"
#include "MDTHit.hh"
#include "MuonSpectrometerConfig.hh"
#include <map>
#include <tuple>
#include <vector>
namespace SimCalModule {
class MDTSD : public G4VSensitiveDetector {
public:
    MDTSD(const G4String& name, MuonSpectrometerConfig config);
    void Initialize(G4HCofThisEvent*) override;
    G4bool ProcessHits(G4Step*, G4TouchableHistory*) override;
    void EndOfEvent(G4HCofThisEvent*) override;
    const std::vector<MDTHit>& Hits() const { return hits_; }
private:
    MuonSpectrometerConfig config_;
    std::vector<MDTHit> hits_;
    std::map<std::tuple<int,int,int,int>, size_t> lookup_;
};
}
#endif
