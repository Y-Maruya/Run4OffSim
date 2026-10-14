// Run with ROOT available: instructions in README.md.
#include <TFile.h>
#include <TTree.h>
#include <TObjString.h>
#include <vector>
#include <cmath>
#include <stdexcept>
#include <string>
int main(int argc,char** argv) {
    if(argc!=3) return 2;
    const std::string mode=argv[1];
    if(mode=="make") {
        TFile file(argv[2],"RECREATE");TTree tree("treeEvt","fixture");
        int id=7; double extra_truth=42;
        std::vector<int> ids{1,2,3},layers{0,1,2},xs{0,0,0},ys{0,0,0};
        std::vector<double> energy{0,0.4505,45050};
        tree.Branch("EvtID",&id);tree.Branch("ExtraTruth",&extra_truth);
        tree.Branch("vecHcalCellID",&ids);tree.Branch("vecAHCALLayer",&layers);
        tree.Branch("vecAHCALCellX",&xs);tree.Branch("vecAHCALCellY",&ys);
        tree.Branch("vecHcalVisibleEdepCell",&energy);
        tree.Fill();id=8;energy.clear();ids.clear();layers.clear();xs.clear();ys.clear();tree.Fill();
        tree.Write();TObjString geometry("fixture");geometry.Write("Run4GeometryConfig");
    } else if(mode=="check") {
        TFile file(argv[2],"READ");TTree* tree=nullptr;file.GetObject("treeEvt",tree);
        if(!tree || tree->GetEntries()!=2 || !tree->GetBranch("ExtraTruth"))throw std::runtime_error("Input truth not preserved");
        std::vector<double> *true_mip=nullptr,*reco=nullptr;int clipped;double extra;
        tree->SetBranchAddress("vecHcalTrueMIP",&true_mip);tree->SetBranchAddress("vecHcalAssumedMIP",&reco);
        tree->SetBranchAddress("HcalClippedCellCount",&clipped);tree->SetBranchAddress("ExtraTruth",&extra);
        tree->GetEntry(0);
        const double plateau=320000/(360000*1.602176634e-4*13);
        if(true_mip->size()!=3 || std::abs(true_mip->at(1)-1)>1e-10 || std::abs(reco->at(2)-plateau)>1e-8 || clipped!=1 || extra!=42)
            throw std::runtime_error("Digitization values differ");
        tree->GetEntry(1);if(!reco->empty())throw std::runtime_error("Empty event not handled");
        if(!file.Get("DigitizationConfig") || !file.Get("Run4GeometryConfig"))throw std::runtime_error("Metadata missing");
    } else return 2;
}
