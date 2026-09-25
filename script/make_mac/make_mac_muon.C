#include <TTree.h>
#include <TFile.h>
#include <TString.h>
#include <TSystem.h>
#include <TMath.h>
#include <iostream>
#include <fstream>
#include <vector>
int make_mac_muon(){
    // for( int i =0 ; i<400 ;i++){
        std::ofstream ofs("../../mac/run_muon.mac");
        ofs<<"/control/verbose 2"<<std::endl;
        ofs<<"/run/verbose 1"<<std::endl;
        ofs<<"/event/verbose 0"<<std::endl;
        ofs<<"/tracking/verbose 0"<<std::endl;
        std::string fileName = "/eos/project/f/faser-upgrade/AHCAL/Sim/Fluka/muon_onepos/muon_flux_vtx750_350_5000_1000000.gfaser.root";
        ofs<<"/generator/inputFileName "<<fileName<<std::endl;
        ofs<<"/generator/FixedPrimaryVertexPosition false"<<std::endl;
        TFile * file = new TFile(fileName.c_str(),"READ");
        TTree * tree = (TTree*)file->Get("gFaser");
        int N = tree->GetEntriesFast();
        ofs<<"/run/initialize"<<std::endl;
        ofs<<"/run/beamOn "<<N<<std::endl;
    // }
    return 0;
}