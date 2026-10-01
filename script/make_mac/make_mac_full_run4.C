#include <TTree.h>
#include <TFile.h>
#include <TString.h>
#include <TSystem.h>
#include <TMath.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>

const std::string SimMain="/afs/cern.ch/work/y/ymaruya/private/Run4OffSim/";
const std::string gfaserdir = "/eos/project/f/faser-upgrade/AHCAL/Run4/genie/";
int make_mac(
    std::string flavor,
    int pool,
    std::string GeometryTag,
    std::string luminosity)
{
    std::string geometrypath = SimMain + "configs/GeometryMac/" + GeometryTag +".mac";
    std::string outputpath = SimMain + "configs/OutputMac/" +GeometryTag +"/" + flavor + "_" + luminosity + "_pool" + std::to_string(pool) + ".mac";
    std::string gfaserpath = gfaserdir + "/" + GeometryTag + "/" + "faser_AHCAL_Run4_" + GeometryTag + "." + flavor + "." + luminosity + "ifb." + std::to_string(pool) + ".gfaser.root";
    std::string simoutpath = gfaserdir + "/" + GeometryTag + "/" + "faser_AHCAL_Run4_" + GeometryTag + "." + flavor + "." + luminosity + "ifb." + std::to_string(pool) + ".sim.root";
    //copy geometry mac
    std::ifstream src(geometrypath, std::ifstream::in);
    std::ofstream ofs(outputpath, std::ofstream::out);
    if (!src.is_open() || !ofs.is_open()) {
        std::cerr << "Error opening file: " << geometrypath << " or " << outputpath << std::endl;
        return 1;
    }
    ofs << src.rdbuf() << std::endl;
    ofs<<"/control/verbose 2"<<std::endl;
    ofs<<"/run/verbose 1"<<std::endl;
    ofs<<"/event/verbose 0"<<std::endl;
    ofs<<"/tracking/verbose 0"<<std::endl;
    ofs<<"/generator/mode root"<<std::endl;
    ofs<<"/generator/inputFileName "<<gfaserpath<<std::endl;
    ofs<<"/generator/FixedPrimaryVertexPosition false"<<std::endl;
    ofs<<"/generator/outputFileName "<<simoutpath<<std::endl;
    ofs<<"/run/initialize"<<std::endl;
    TFile * file = new TFile(gfaserpath.c_str(),"READ");
    TTree * tree = (TTree*)file->Get("gFaser");
    int N = tree->GetEntriesFast();
    ofs<<"/run/beamOn "<<N<<std::endl;
    src.close();
    file->Close();
    delete file;
    ofs.close();
    return 0;
}

int main(int argc, char** argv) {
    if (argc != 5) {
        std::cerr << "Usage: " << argv[0] << " <flavor> <pool> <GeometryTag> <luminosity>" << std::endl;
        return 1;
    }
    std::string flavor = argv[1];
    int pool = std::stoi(argv[2]);
    std::string GeometryTag = argv[3];
    std::string luminosity = argv[4];

    return make_mac(flavor, pool, GeometryTag, luminosity);
}