#include "MDTTrackFitter.hh"
#include "GenFitFieldAdapter.hh"
#include <AbsBField.h>
#include <FieldManager.h>
#include <MaterialEffects.h>
#include <RKTrackRep.h>
#include <Track.h>
#include <TrackPoint.h>
#include <PlanarMeasurement.h>
#include <DetPlane.h>
#include <KalmanFitterRefTrack.h>
#include <FitStatus.h>
#include <MeasuredStateOnPlane.h>
#include <Exception.h>
#include <TVector3.h>
#include <TVectorD.h>
#include <TMatrixDSym.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
namespace SimCalModule {
namespace {
bool Solve3(double a[3][4],double x[3]) {
    for (int c=0;c<3;++c) {
        int pivot=c;
        for (int r=c+1;r<3;++r) if (std::abs(a[r][c])>std::abs(a[pivot][c])) pivot=r;
        if (std::abs(a[pivot][c])<1e-12) return false;
        for (int k=c;k<4;++k) std::swap(a[c][k],a[pivot][k]);
        double scale=a[c][c];
        for (int k=c;k<4;++k) a[c][k]/=scale;
        for (int r=0;r<3;++r) if (r!=c) {
            double f=a[r][c];
            for (int k=c;k<4;++k) a[r][k]-=f*a[c][k];
        }
    }
    for (int i=0;i<3;++i) x[i]=a[i][3];
    return true;
}
struct Choice { std::vector<double> y; double score=0; };
std::vector<Choice> StationChoices(const std::vector<MDTMeasurement>& hits) {
    std::vector<Choice> choices;
    if (hits.size()>8) return choices;
    const int n=static_cast<int>(hits.size());
    const double z0=hits.front().wireZmm;
    for (int mask=0;mask<(1<<n);++mask) {
        Choice c;
        double sz=0,sy=0,szz=0,szy=0;
        for (int i=0;i<n;++i) {
            double y=hits[i].wireYmm+((mask>>i)&1 ? 1 : -1)*hits[i].radiusMm;
            c.y.push_back(y);
            double z=hits[i].wireZmm-z0;
            sz+=z; sy+=y; szz+=z*z; szy+=z*y;
        }
        double slope=(n*szz-sz*sz)>1e-9 ? (n*szy-sz*sy)/(n*szz-sz*sz) : 0;
        double intercept=(sy-slope*sz)/n;
        for (int i=0;i<n;++i) {
            double residual=c.y[i]-intercept-slope*(hits[i].wireZmm-z0);
            c.score+=residual*residual;
        }
        choices.push_back(c);
    }
    std::sort(choices.begin(),choices.end(),[](const Choice& a,const Choice& b){return a.score<b.score;});
    if (choices.size()>4) choices.resize(4);
    return choices;
}
struct AnalyticFit { double chi2=std::numeric_limits<double>::infinity(); double y0=0,slope=0,qop=0; std::vector<std::array<double,3>> assigned; };
AnalyticFit FindAnalytic(const MDTTrackCandidate& candidate,const MuonFieldModel& field) {
    std::map<int,std::vector<MDTMeasurement>> stationHits;
    for (const auto& h:candidate.measurements) stationHits[h.station].push_back(h);
    if (stationHits.size()<2) return {};
    std::vector<std::vector<MDTMeasurement>> groups;
    std::vector<std::vector<Choice>> options;
    for (auto& [station,hits]:stationHits) {
        std::sort(hits.begin(),hits.end(),[](auto& a,auto& b){return a.wireZmm<b.wireZmm;});
        auto choices=StationChoices(hits);
        if (choices.empty()) return {};
        groups.push_back(hits); options.push_back(choices);
    }
    const double z0=candidate.measurements.front().wireZmm;
    auto bend=[&](double z) {
        double result=0;
        const auto& geometry=field.Geometry();
        for (double center:geometry.magnetCentersMm) {
            const double lo=std::max(z0,center-geometry.magnetLengthMm/2);
            const double hi=std::min(z,center+geometry.magnetLengthMm/2);
            if (hi<=lo) continue;
            const double bx=field.Evaluate({0,0,center}).x;
            result += 0.000299792458*bx*(z*(hi-lo)-(hi*hi-lo*lo)/2);
        }
        return result;
    };
    AnalyticFit best;
    std::vector<int> selection(groups.size(),0);
    auto evaluate=[&]() {
        double system[3][4]{};
        std::vector<std::array<double,3>> points;
        for (size_t g=0;g<groups.size();++g) for (size_t i=0;i<groups[g].size();++i) {
            const double z=groups[g][i].wireZmm, y=options[g][selection[g]].y[i];
            const std::array<double,3> row={1.0,z-z0,bend(z)};
            for (int a=0;a<3;++a) { for (int b=0;b<3;++b) system[a][b]+=row[a]*row[b]; system[a][3]+=row[a]*y; }
            points.push_back({z,y,groups[g][i].wireXmm});
        }
        double params[3]; if (!Solve3(system,params) || std::abs(params[1])>1) return;
        double chi2=0;
        for (auto p:points) { double residual=p[1]-params[0]-params[1]*(p[0]-z0)-params[2]*bend(p[0]); chi2+=residual*residual/(0.080*0.080); }
        if (chi2<best.chi2) { best.chi2=chi2;best.y0=params[0];best.slope=params[1];best.qop=params[2];best.assigned=points; }
    };
    auto visit=[&](auto&& self,size_t g)->void {
        if (g==groups.size()) { evaluate(); return; }
        for (size_t i=0;i<options[g].size();++i) { selection[g]=static_cast<int>(i);self(self,g+1); }
    };
    visit(visit,0);
    return best;
}
MDTRecoTrack FitHypothesis(const AnalyticFit& analytic,int pdg,double z0) {
    MDTRecoTrack result;
    result.nHits=static_cast<int>(analytic.assigned.size());
    if (!std::isfinite(analytic.chi2)) return result;
    double seedP=std::clamp(1.0/std::max(1e-5,std::abs(analytic.qop)),0.5,10000.0);
    const TVector3 seedPosition(0,analytic.y0/10,z0/10);
    const TVector3 seedDirection=TVector3(0,analytic.slope,1).Unit();
    TVectorD state(6); state[0]=seedPosition.X();state[1]=seedPosition.Y();state[2]=seedPosition.Z();
    state[3]=seedDirection.X()*seedP;state[4]=seedDirection.Y()*seedP;state[5]=seedDirection.Z()*seedP;
    TMatrixDSym cov(6); cov.Zero();
    cov(0,0)=1000;cov(1,1)=1;cov(2,2)=1;cov(3,3)=100;cov(4,4)=100;cov(5,5)=seedP*seedP;
    auto* rep=new genfit::RKTrackRep(pdg);
    genfit::Track track(rep,state,cov);
    TMatrixDSym measurementCov(1);measurementCov(0,0)=0.008*0.008;
    int index=0;
    for (auto point:analytic.assigned) {
        TVectorD coordinate(1); coordinate[0]=0;
        auto* measurement=new genfit::PlanarMeasurement(coordinate,measurementCov,0,index,nullptr);
        TVector3 origin(0,point[1]/10,point[0]/10);
        measurement->setPlane(genfit::SharedPlanePtr(new genfit::DetPlane(origin,TVector3(0,1,0),TVector3(1,0,0))),index);
        track.insertPoint(new genfit::TrackPoint(measurement,&track));
        ++index;
    }
    genfit::KalmanFitterRefTrack fitter;
    fitter.setMaxIterations(30);fitter.setDeltaPval(0.05);fitter.setRelChi2Change(0.05);
    try {
        fitter.processTrack(&track);
        auto* status=track.getFitStatus(rep);
        if (!status || status->getNdf()<=0) return result;
        const auto fitted=track.getFittedState();
        result.chi2=status->getChi2(); result.ndf=static_cast<int>(status->getNdf());
        result.momentumGeV=fitted.getMom().Mag();
        // GenFit can change the sign of q/p during a fit, even with a fixed PDG hypothesis.
        result.charge=static_cast<int>(std::lround(fitted.getCharge()));
        result.converged=status->isFitConverged() && std::isfinite(result.momentumGeV)
                         && result.momentumGeV>0.1 && result.momentumGeV<100000
                         && result.chi2/result.ndf<100;
    } catch (const genfit::Exception&) { return result; }
    return result;
}
}
MDTTrackFitter::MDTTrackFitter(MuonFieldGeometry geometry) : field_(geometry) {
    static std::unique_ptr<GenFitFieldAdapter> adapter;
    adapter=std::make_unique<GenFitFieldAdapter>(field_);
    genfit::FieldManager::getInstance()->init(adapter.get());
    genfit::MaterialEffects::getInstance()->setNoEffects(true);
}
MDTRecoTrack MDTTrackFitter::Fit(const MDTTrackCandidate& candidate) const {
    MDTRecoTrack failure; failure.nHits=static_cast<int>(candidate.measurements.size());
    if (candidate.measurements.size()<6) return failure;
    auto analytic=FindAnalytic(candidate,field_);
    if (!std::isfinite(analytic.chi2)) return failure;
    const double z0=candidate.measurements.front().wireZmm;
    auto minus=FitHypothesis(analytic,13,z0);
    auto plus=FitHypothesis(analytic,-13,z0);
    auto best=(!plus.converged || (minus.converged && minus.chi2<=plus.chi2)) ? minus : plus;
    best.analyticQOverP=analytic.qop;
    return best;
}
}
