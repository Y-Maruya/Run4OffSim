#include "MDTTrackFitter.hh"
#include "TruthMDTTrackBuilder.hh"
#include <TFile.h>
#include <TTree.h>
#include <TObjString.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace SimCalModule;
namespace {
double Scalar(const std::string& json,const std::string& key) {
    const std::regex pattern("\\\""+key+"\\\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]*)?(?:[eE][+-]?[0-9]+)?)");
    std::smatch match;
    if (!std::regex_search(json,match,pattern)) throw std::runtime_error("missing geometry key "+key);
    return std::stod(match[1]);
}
std::vector<double> Array(const std::string& json,const std::string& key) {
    const auto label=json.find("\""+key+"\"");
    if (label==std::string::npos) throw std::runtime_error("missing geometry array "+key);
    const auto begin=json.find('[',label), end=json.find(']',begin);
    if (begin==std::string::npos || end==std::string::npos) throw std::runtime_error("invalid geometry array "+key);
    std::vector<double> result; std::stringstream stream(json.substr(begin+1,end-begin-1)); std::string part;
    while (std::getline(stream,part,',')) if (!part.empty()) result.push_back(std::stod(part));
    return result;
}
}
int main(int argc,char** argv) {
    if (argc!=3) { std::cerr << "Usage: MDTReco simulation.root reconstruction.root\n"; return 2; }
    try {
        TFile input(argv[1],"READ");
        if (input.IsZombie()) throw std::runtime_error("cannot open simulation file");
        auto* metadata=input.Get<TObjString>("Run4GeometryConfig");
        auto* events=input.Get<TTree>("treeEvt");
        if (!metadata || !events) throw std::runtime_error("missing geometry metadata or treeEvt");
        const std::string json=metadata->GetString().Data();
        if (json.find("\"mode\":\"run4\"")==std::string::npos) throw std::runtime_error("input is not Run-4 geometry");
        MuonFieldGeometry geometry;
        geometry.magnitudeTesla=Scalar(json,"fieldTesla");
        geometry.magnetLengthMm=Scalar(json,"magnetLength_mm");
        geometry.magnetHalfExtentMm=Scalar(json,"magnetHalfExtent_mm");
        geometry.slitHalfWidthMm=Scalar(json,"slitHalfWidth_mm");
        geometry.slitHalfHeightMm=Scalar(json,"slitHalfHeight_mm");
        geometry.slitPositionYMm=Scalar(json,"slitPositionY_mm");
        geometry.magnetCentersMm=Array(json,"magnetCenters_mm");
        auto origin=Array(json,"assemblyOrigin_mm");
        if (origin.size()!=3) throw std::runtime_error("assembly origin must have three coordinates");
        std::vector<double> localToWorld;
        if (json.find("\"assemblyLocalToWorld\"") != std::string::npos) {
            localToWorld=Array(json,"assemblyLocalToWorld");
        } else {
            // Earlier files store only the FASER-style G4PVPlacement tilt.
            const double tilt=Scalar(json,"assemblyTiltY_rad"), c=std::cos(tilt), s=std::sin(tilt);
            localToWorld={c,0,-s, 0,1,0, s,0,c};
        }
        if (localToWorld.size()!=9) throw std::runtime_error("assembly rotation must have nine entries");
        MDTTrackFitter fitter(geometry);
        TruthMDTTrackBuilder builder;
        int evtID=0;
        std::vector<int>* station=nullptr;std::vector<int>* plane=nullptr;std::vector<int>* tube=nullptr;std::vector<int>* trackID=nullptr;
        std::vector<double>* tubeX=nullptr;std::vector<double>* tubeY=nullptr;std::vector<double>* tubeZ=nullptr;std::vector<double>* radius=nullptr;
        events->SetBranchAddress("EvtID",&evtID);
        events->SetBranchAddress("vecMDTStation",&station);events->SetBranchAddress("vecMDTPlane",&plane);
        events->SetBranchAddress("vecMDTTube",&tube);events->SetBranchAddress("vecMDTTrackID",&trackID);
        events->SetBranchAddress("vecMDTTubeX",&tubeX);events->SetBranchAddress("vecMDTTubeY",&tubeY);
        events->SetBranchAddress("vecMDTTubeZ",&tubeZ);events->SetBranchAddress("vecMDTDriftRadius",&radius);
        TFile output(argv[2],"RECREATE");
        if (output.IsZombie()) throw std::runtime_error("cannot open reconstruction output");
        metadata->Write("Run4GeometryConfig");
        TObjString note("Truth-assisted candidate building by Geant4 trackID. Fitter uses measured radii and wire geometry only.");
        note.Write("MDTRecoMethod");
        TTree reco("treeMDTReco","Standalone MDT reconstruction");
        std::vector<int> ids,charge,ndf,converged,nHits;
        std::vector<double> momentum,chi2,analyticQOverP;
        reco.Branch("EvtID",&evtID,"EvtID/I");
        reco.Branch("vecMDTRecoTrackID",&ids);reco.Branch("vecMDTRecoCharge",&charge);
        reco.Branch("vecMDTRecoNDF",&ndf);reco.Branch("vecMDTRecoConverged",&converged);
        reco.Branch("vecMDTRecoNHits",&nHits);reco.Branch("vecMDTRecoMomentumGeV",&momentum);
        reco.Branch("vecMDTRecoChi2",&chi2);reco.Branch("vecMDTRecoAnalyticQOverP",&analyticQOverP);
        for (Long64_t entry=0;entry<events->GetEntries();++entry) {
            events->GetEntry(entry);
            ids.clear();charge.clear();ndf.clear();converged.clear();nHits.clear();momentum.clear();chi2.clear();analyticQOverP.clear();
            const auto n=station->size();
            if (plane->size()!=n || tube->size()!=n || trackID->size()!=n || tubeX->size()!=n || tubeY->size()!=n || tubeZ->size()!=n || radius->size()!=n)
                throw std::runtime_error("MDT branch vector lengths differ in event "+std::to_string(evtID));
            std::vector<TruthTaggedMDTMeasurement> taggedHits;
            taggedHits.reserve(n);
            for (size_t i=0;i<n;++i) {
                const double dx=tubeX->at(i)-origin[0],dy=tubeY->at(i)-origin[1],dz=tubeZ->at(i)-origin[2];
                MDTMeasurement m;
                m.station=station->at(i);m.plane=plane->at(i);m.tube=tube->at(i);
                // For an orthogonal local-to-world matrix, its transpose maps world to local.
                m.wireXmm=localToWorld[0]*dx+localToWorld[3]*dy+localToWorld[6]*dz;
                m.wireYmm=localToWorld[1]*dx+localToWorld[4]*dy+localToWorld[7]*dz;
                m.wireZmm=localToWorld[2]*dx+localToWorld[5]*dy+localToWorld[8]*dz;
                m.radiusMm=radius->at(i);
                taggedHits.push_back({trackID->at(i),m});
            }
            auto candidates=builder.Build(taggedHits);
            for (auto& [id,candidate]:candidates) {
                std::set<int> crossed;
                for (const auto& m:candidate.measurements) crossed.insert(m.station);
                if (candidate.measurements.size()<6 || crossed.size()<2) continue;
                std::sort(candidate.measurements.begin(),candidate.measurements.end(),[](const auto& a,const auto& b){return a.wireZmm<b.wireZmm;});
                auto result=fitter.Fit(candidate);
                ids.push_back(id);charge.push_back(result.charge);ndf.push_back(result.ndf);
                converged.push_back(result.converged);nHits.push_back(result.nHits);
                momentum.push_back(result.momentumGeV);chi2.push_back(result.chi2);
                analyticQOverP.push_back(result.analyticQOverP);
            }
            reco.Fill();
        }
        output.cd();reco.Write();output.Close();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "MDTReco: " << error.what() << '\n';
        return 1;
    }
}
