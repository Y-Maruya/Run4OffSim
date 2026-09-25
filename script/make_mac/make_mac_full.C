#include <TTree.h>
#include <TFile.h>
#include <TString.h>
#include <TSystem.h>
#include <TMath.h>
#include <iostream>
#include <fstream>
#include <vector>
int make_mac_full(){
    std::string base_pth = "/eos/project/f/faser-upgrade/AHCAL/Sim/genie/";
    std::string mac_path = "/afs/cern.ch/work/y/ymaruya/private/ahcal-simulation/mac/";
    std::string filename_base = "AHCAL_Run3_G0000_";
    int runnumber_base = 200000;
    std::string stag = "s0003";
    std::string model_light[3] = {"EPOSLHC","SIBYLL","QGSJET"};
    int model_light_runnumber[3] = {200000, 200001, 200002};
    std::string model_charm[3] = {"central","max","min"};
    int model_charm_runnumber[3] = {200003, 200004, 200005};
    std::ofstream ofs_master;
    ofs_master.open(Form("%s%ssub.txt", mac_path.c_str(), filename_base.c_str()), std::ios::out);
    for (int j = 0; j<3;j++){
        for( int i =0 ; i<10 ;i++){
            std::ofstream ofs(Form("%s%s_%s_%d.mac", mac_path.c_str(), filename_base.c_str(), model_charm[j].c_str(), i));
            ofs<<"/control/verbose 2"<<std::endl;
            ofs<<"/run/verbose 1"<<std::endl;
            ofs<<"/event/verbose 0"<<std::endl;
            ofs<<"/tracking/verbose 0"<<std::endl;
            ofs<<"/generator/inputFileName "<<base_pth<<model_charm_runnumber[j]<<"/"<<stag<<"/"<<filename_base<<"charm."<<model_charm[j]<<".1000ifb."<<i<<".gfaser.root"<<std::endl;
            ofs<<"/generator/FixedPrimaryVertexPosition false"<<std::endl;
            ofs<<"/run/initialize"<<std::endl;
            TFile * file = new TFile(Form("%s%d/%s/%scharm.%s.1000ifb.%d.gfaser.root",base_pth.c_str(),model_charm_runnumber[j],stag.c_str(),filename_base.c_str(),model_charm[j].c_str(),i),"READ");
            TTree * tree = (TTree*)file->Get("gFaser");
            int N = tree->GetEntriesFast();
            ofs<<"/run/beamOn "<<N<<std::endl;
            ofs_master<<mac_path<<filename_base<<"_"<<model_charm[j]<<"_"<<i<<".mac "<<i<<std::endl;
        }
    }
    for (int j = 0; j<3;j++){
        for( int i =0 ; i<10 ;i++){
            std::ofstream ofs(Form("%s%s_%s_%d.mac", mac_path.c_str(), filename_base.c_str(), model_light[j].c_str(), i));
            ofs<<"/control/verbose 2"<<std::endl;
            ofs<<"/run/verbose 1"<<std::endl;
            ofs<<"/event/verbose 0"<<std::endl;
            ofs<<"/tracking/verbose 0"<<std::endl;
            ofs<<"/generator/inputFileName "<<base_pth<<model_light_runnumber[j]<<"/"<<stag<<"/"<<filename_base<<"light."<<model_light[j]<<".1000ifb."<<i<<".gfaser.root"<<std::endl;
            ofs<<"/generator/FixedPrimaryVertexPosition false"<<std::endl;
            ofs<<"/run/initialize"<<std::endl;
            TFile * file = new TFile(Form("%s%d/%s/%slight.%s.1000ifb.%d.gfaser.root",base_pth.c_str(),model_light_runnumber[j],stag.c_str(),filename_base.c_str(),model_light[j].c_str(),i),"READ");
            TTree * tree = (TTree*)file->Get("gFaser");
            int N = tree->GetEntriesFast();
            ofs<<"/run/beamOn "<<N<<std::endl;
            ofs_master<<mac_path<<filename_base<<"_"<<model_light[j]<<"_"<<i<<".mac "<<i<<std::endl;
        }
    }
    return 0;
}