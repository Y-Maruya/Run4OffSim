#ifndef SIMCAL_MDT_HIT_HH
#define SIMCAL_MDT_HIT_HH
#include "G4ThreeVector.hh"
namespace SimCalModule {
struct MDTHit {
    int stationID = -1, planeID = -1, tubeID = -1;
    int trackID = -1, parentID = -1, pdgID = 0;
    G4ThreeVector tubeCenter, closestPosition, truePosition, trueMomentum;
    double hitX = 0, trueDriftRadius = 0, measuredDriftRadius = 0, driftTime = 0, energyDeposit = 0;
};
}
#endif
