#include "RunAction.hh"
#include "DetectorConstruction.hh"

#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4UnitsTable.hh"

#include "TROOT.h"
#include "TObjString.h"

namespace SimCalModule
{
    RunAction::RunAction(PrimaryGenerator *PGA)
        : G4UserRunAction(), fPrimaryGen(PGA), fileRun(nullptr), treeEvt(nullptr)
    {
        ROOT::EnableThreadSafety();
    }

    RunAction::~RunAction()
    {
    }

    void RunAction::BeginOfRunAction(const G4Run *aRun)
    {
        if (G4RunManager::GetRunManager()->GetRunManagerType() != G4RunManager::workerRM)
        {
            G4cout << ">>> The Run " << aRun->GetRunID() << " has started. <<<" << G4endl;
        }
        if (G4RunManager::GetRunManager()->GetRunManagerType() != G4RunManager::masterRM)
        {
            G4String rootFileName = fPrimaryGen->GetOutputFileName();
            const bool explicitOutput = !rootFileName.empty();
            if (!explicitOutput) rootFileName = fPrimaryGen->GetInputFileName().substr(0,fPrimaryGen->GetInputFileName().find(".root"))+"_calo_s0003";
            else if (rootFileName.size() >= 5 && rootFileName.substr(rootFileName.size()-5) == ".root") rootFileName.erase(rootFileName.size()-5);
            if (G4RunManager::GetRunManager()->GetRunManagerType() == G4RunManager::workerRM)
                rootFileName += "_t" + std::to_string(G4Threading::G4GetThreadId());
            rootFileName += ".root";
            while (rootFileName.find(" ") != G4String::npos)
            {
                rootFileName.erase(rootFileName.find(" "), 1);
            }
            fileRun = TFile::Open(rootFileName, "RECREATE");
            treeEvt = new TTree("treeEvt", "Info stored at Event level");
            const auto* detector = static_cast<const DetectorConstruction*>(G4RunManager::GetRunManager()->GetUserDetectorConstruction());
            TObjString geometry(detector->GeometryJSON().c_str());
            geometry.Write("Run4GeometryConfig");
            treeEvt->Branch("vecAHCALLayer",&vecAHCALLayer);
            treeEvt->Branch("vecAHCALCellX",&vecAHCALCellX);
            treeEvt->Branch("vecAHCALCellY",&vecAHCALCellY);
            treeEvt->Branch("vecMDTStation",&mdt_.station);
            treeEvt->Branch("vecMDTPlane",&mdt_.plane);
            treeEvt->Branch("vecMDTTube",&mdt_.tube);
            treeEvt->Branch("vecMDTTrackID",&mdt_.trackID);
            treeEvt->Branch("vecMDTParentID",&mdt_.parentID);
            treeEvt->Branch("vecMDTPDG",&mdt_.pdg);
            treeEvt->Branch("vecMDTTubeX",&mdt_.tubeX);
            treeEvt->Branch("vecMDTTubeY",&mdt_.tubeY);
            treeEvt->Branch("vecMDTTubeZ",&mdt_.tubeZ);
            treeEvt->Branch("vecMDTClosestX",&mdt_.closestX);
            treeEvt->Branch("vecMDTClosestY",&mdt_.closestY);
            treeEvt->Branch("vecMDTClosestZ",&mdt_.closestZ);
            treeEvt->Branch("vecMDTTrueX",&mdt_.trueX);
            treeEvt->Branch("vecMDTTrueY",&mdt_.trueY);
            treeEvt->Branch("vecMDTTrueZ",&mdt_.trueZ);
            treeEvt->Branch("vecMDTTruePx",&mdt_.truePx);
            treeEvt->Branch("vecMDTTruePy",&mdt_.truePy);
            treeEvt->Branch("vecMDTTruePz",&mdt_.truePz);
            treeEvt->Branch("vecMDTDriftRadius",&mdt_.driftRadius);
            treeEvt->Branch("vecMDTTrueDriftRadius",&mdt_.trueDriftRadius);
            treeEvt->Branch("vecMDTHitX",&mdt_.hitX);
            treeEvt->Branch("vecMDTTime",&mdt_.time);
            treeEvt->Branch("vecMDTEdep",&mdt_.edep);
            treeEvt->Branch("EvtID", &EvtID, "EvtID/I");
            treeEvt->Branch("ParticleEnergy", &ParticleEnergy, "ParticleEnergy/D");
            treeEvt->Branch("Interaction_x", &Interaction_x, "Interaction_x/D");
            treeEvt->Branch("Interaction_y", &Interaction_y, "Interaction_y/D");
            treeEvt->Branch("Interaction_z", &Interaction_z, "Interaction_z/D");
            treeEvt->Branch("ftagNulabel", &ftagNulabel, "ftagNulabel/I");
            treeEvt->Branch("SecondaryEnergy",&SecondaryEnergy,"SecondaryEnergy/D");
            treeEvt->Branch("Secondarypdgid",&Secondarypdgid,"Secondarypdgid/I");
            treeEvt->Branch("SecondaryMomentum_px",&SecondaryMomentum_px,"SecondaryMomentum_px/D");
            treeEvt->Branch("SecondaryMomentum_py",&SecondaryMomentum_py,"SecondaryMomentum_py/D");
            treeEvt->Branch("SecondaryMomentum_pz",&SecondaryMomentum_pz,"SecondaryMomentum_pz/D");
            treeEvt->Branch("fNumuCClabel",&fNumuCClabel,"fNumuCClabel/I");
            treeEvt->Branch("D_id",&fD_id,"D_id/I");
            treeEvt->Branch("Primary_trackid",&fPrimary_trackid,"Primary_trackid/I");
            treeEvt->Branch("CaloEdepSum", &CaloEdepSum, "CaloEdepSum/D");
            treeEvt->Branch("CaloVisibleEdepSum", &CaloVisibleEdepSum, "CaloVisibleEdepSum/D");
            treeEvt->Branch("EcalEdepSum", &EcalEdepSum, "EcalEdepSum/D");
            treeEvt->Branch("EcalVisibleEdepSum", &EcalVisibleEdepSum, "EcalVisibleEdepSum/D");
            treeEvt->Branch("HcalEdepSum", &HcalEdepSum, "HcalEdepSum/D");
            treeEvt->Branch("HcalVisibleEdepSum", &HcalVisibleEdepSum, "HcalVisibleEdepSum/D");
            treeEvt->Branch("EcalMaxEdepCell", &EcalMaxEdepCell, "EcalMaxEdepCell/D");
            treeEvt->Branch("HcalMaxEdepCell", &HcalMaxEdepCell, "HcalMaxEdepCell/D");
            treeEvt->Branch("vecEcalCellID", &vecEcalCellID);
            treeEvt->Branch("vecEcalStepsCell", &vecEcalStepsCell);
            treeEvt->Branch("vecEcalEdepCell", &vecEcalEdepCell);
            treeEvt->Branch("vecEcalVisibleEdepCell", &vecEcalVisibleEdepCell);
            treeEvt->Branch("vecEcalHitTimeCell", &vecEcalHitTimeCell);
            treeEvt->Branch("vecEcalToaCell", &vecEcalToaCell);
            treeEvt->Branch("vecHcalCellID", &vecHcalCellID);
            treeEvt->Branch("vecHcalStepsCell", &vecHcalStepsCell);
            treeEvt->Branch("vecHcalEdepCell", &vecHcalEdepCell);
            treeEvt->Branch("vecHcalVisibleEdepCell", &vecHcalVisibleEdepCell);
            treeEvt->Branch("vecHcalHitTimeCell", &vecHcalHitTimeCell);
            treeEvt->Branch("vecHcalToaCell", &vecHcalToaCell);
            treeEvt->Branch("nstoredTruthParticles", &nstoredTruthParticles, "nstoredTruthParticles/I");
            treeEvt->Branch("vecTruth_pdgID", &vecTruth_pdgID);
            treeEvt->Branch("vecTruth_px", &vecTruth_px);
            treeEvt->Branch("vecTruth_py", &vecTruth_py);
            treeEvt->Branch("vecTruth_pz", &vecTruth_pz);
            treeEvt->Branch("vecTruth_x", &vecTruth_x);
            treeEvt->Branch("vecTruth_y", &vecTruth_y);
            treeEvt->Branch("vecTruth_z", &vecTruth_z);
            treeEvt->Branch("vecTruth_energy", &vecTruth_energy);
            treeEvt->Branch("vecTruth_vertexIndex", &vecTruth_vertexIndex);
            treeEvt->Branch("vecTruth_trackID", &vecTruth_trackID);
            treeEvt->Branch("nstoredPlaneParticles", &nstoredPlaneParticles, "nstoredPlaneParticles/I");
            treeEvt->Branch("vecPlane_pdgID", &vecPlane_pdgID);
            treeEvt->Branch("vecPlane_charge", &vecPlane_charge);
            treeEvt->Branch("vecPlane_globalTime", &vecPlane_globalTime);
            treeEvt->Branch("vecPlane_px", &vecPlane_px);
            treeEvt->Branch("vecPlane_py", &vecPlane_py);
            treeEvt->Branch("vecPlane_pz", &vecPlane_pz);
            treeEvt->Branch("vecPlane_x", &vecPlane_x);
            treeEvt->Branch("vecPlane_y", &vecPlane_y);
            treeEvt->Branch("vecPlane_z", &vecPlane_z);
            treeEvt->Branch("vecPlane_energy", &vecPlane_energy);
            treeEvt->Branch("vecPlane_vertexIndex", &vecPlane_vertexIndex);
            treeEvt->Branch("vecPlane_trackID", &vecPlane_trackID);
            treeEvt->Branch("vecPlane_primary_Dmeson", &vecPlane_primary_Dmeson);
        }
    }

    void RunAction::EndOfRunAction(const G4Run *aRun)
    {
        if (G4RunManager::GetRunManager()->GetRunManagerType() != G4RunManager::workerRM)
            G4cout << "The run with RunID  " << aRun->GetRunID() << " is finished. " << G4endl;
        if (G4RunManager::GetRunManager()->GetRunManagerType() == G4RunManager::masterRM)
        {
            G4String rootFileName = fPrimaryGen->GetInputFileName().substr(0,fPrimaryGen->GetInputFileName().find(".root"))+"_calo_mab_Steel";
            if (G4RunManager::GetRunManager()->GetRunManagerType() == G4RunManager::workerRM)
                rootFileName += "_t" + std::to_string(G4Threading::G4GetThreadId());
            rootFileName += ".root";
            while (rootFileName.find(" ") != G4String::npos)
            {
                rootFileName.erase(rootFileName.find(" "), 1);
            }
            G4UImanager *UImanager = G4UImanager::GetUIpointer();
            UImanager->ApplyCommand(Form("/control/shell if [ -f %s.root ]; then rm %s.root; fi", rootFileName.data(), rootFileName.data()));
            UImanager->ApplyCommand(Form("/control/shell if [ `ls %s_* | wc -l` -eq 1 ]; then mv `ls %s_*` %s.root; fi", rootFileName.data(), rootFileName.data(), rootFileName.data()));
            UImanager->ApplyCommand(Form("/control/shell ls %s_* | xargs hadd %s.root", rootFileName.data(), rootFileName.data()));
            UImanager->ApplyCommand(Form("/control/shell ls %s_* | xargs rm", rootFileName.data()));
        }
        else
        {
            fileRun->cd();
            treeEvt->Write();
            delete treeEvt;
            fileRun->Close();
            delete fileRun;
        }
    }

    void RunAction::SetMDTHits(const std::vector<MDTHit>& hits) {
        mdt_.station.clear();
        mdt_.plane.clear();
        mdt_.tube.clear();
        mdt_.trackID.clear();
        mdt_.parentID.clear();
        mdt_.pdg.clear();
        mdt_.tubeX.clear();
        mdt_.tubeY.clear();
        mdt_.tubeZ.clear();
        mdt_.closestX.clear();
        mdt_.closestY.clear();
        mdt_.closestZ.clear();
        mdt_.trueX.clear();
        mdt_.trueY.clear();
        mdt_.trueZ.clear();
        mdt_.truePx.clear();
        mdt_.truePy.clear();
        mdt_.truePz.clear();
        mdt_.driftRadius.clear();
        mdt_.trueDriftRadius.clear();
        mdt_.hitX.clear();
        mdt_.time.clear();
        mdt_.edep.clear();
        for (const auto& hit : hits) {
            mdt_.station.push_back(hit.stationID);
            mdt_.plane.push_back(hit.planeID);
            mdt_.tube.push_back(hit.tubeID);
            mdt_.trackID.push_back(hit.trackID);
            mdt_.parentID.push_back(hit.parentID);
            mdt_.pdg.push_back(hit.pdgID);
            mdt_.tubeX.push_back(hit.tubeCenter.x()/mm);
            mdt_.tubeY.push_back(hit.tubeCenter.y()/mm);
            mdt_.tubeZ.push_back(hit.tubeCenter.z()/mm);
            mdt_.closestX.push_back(hit.closestPosition.x()/mm);
            mdt_.closestY.push_back(hit.closestPosition.y()/mm);
            mdt_.closestZ.push_back(hit.closestPosition.z()/mm);
            mdt_.trueX.push_back(hit.truePosition.x()/mm);
            mdt_.trueY.push_back(hit.truePosition.y()/mm);
            mdt_.trueZ.push_back(hit.truePosition.z()/mm);
            mdt_.truePx.push_back(hit.trueMomentum.x()/GeV);
            mdt_.truePy.push_back(hit.trueMomentum.y()/GeV);
            mdt_.truePz.push_back(hit.trueMomentum.z()/GeV);
            mdt_.driftRadius.push_back(hit.measuredDriftRadius/mm);
            mdt_.trueDriftRadius.push_back(hit.trueDriftRadius/mm);
            mdt_.hitX.push_back(hit.hitX/mm);
            mdt_.time.push_back(hit.driftTime/ns);
            mdt_.edep.push_back(hit.energyDeposit/MeV);
        }
    }
    void RunAction::SetAHCALIndices(const std::vector<G4int>& ids, const AHCALGeometryConfig* config) {
        vecAHCALLayer.clear(); vecAHCALCellX.clear(); vecAHCALCellY.clear();
        if (!config) return;
        for (int id : ids) {
            const auto index = DecodeAHCALCellID(id,*config);
            vecAHCALLayer.push_back(index.layer);
            vecAHCALCellX.push_back(index.ix);
            vecAHCALCellY.push_back(index.iy);
        }
    }

    void RunAction::FillEvent()
    {
        treeEvt->Fill();
    }

    void RunAction::TransferData(G4int data, SimuData id)
    {
        switch (id)
        {
        case EvtID_Data:
            EvtID = data;
            break;
        case ftagNulabel_Data:
            ftagNulabel = data;
            break;
        case Secondarypdgid_Data:
            Secondarypdgid = data;
            break;
        case nstoredTruthParticles_Data:
            nstoredTruthParticles = data;
            break;
        case nstoredPlaneParticles_Data:
            nstoredPlaneParticles = data;
            break;
        case fNumuCClabel_Data:
            fNumuCClabel = data;
            break;
        case fD_id_Data:
            fD_id = data;
            break;
        case Primary_trackid_Data:
            fPrimary_trackid = data;
            break;
        default:
        {
            G4ExceptionDescription ed;
            ed << "RunAction::TransferData(): "
               << "Data error!" << G4endl;
            G4Exception("RunAction::TransferData()", "Expl02",
                        FatalException, ed,
                        "Something is wrong with data");
            break;
        }
        }
    }

    void RunAction::TransferData(G4double data, SimuData id)
    {
        switch (id)
        {
        case ParticleEnergy_Data:
            ParticleEnergy = data;
            break;
        case Interaction_x_Data:
            Interaction_x = data;
            break;
        case Interaction_y_Data:
            Interaction_y = data;
            break;
        case Interaction_z_Data:
            Interaction_z = data;
            break;
        case SecondaryEnergy_Data:
            SecondaryEnergy = data;
            break;
        case SecondaryMomentum_px_Data:
            SecondaryMomentum_px = data;
            break;
        case SecondaryMomentum_py_Data:
            SecondaryMomentum_py = data;
            break;
        case SecondaryMomentum_pz_Data:
            SecondaryMomentum_pz = data;
            break;
        case CaloEdepSum_Data:
            CaloEdepSum = data;
            break;
        case CaloVisibleEdepSum_Data:
            CaloVisibleEdepSum = data;
            break;
        case EcalEdepSum_Data:
            EcalEdepSum = data;
            break;
        case EcalVisibleEdepSum_Data:
            EcalVisibleEdepSum = data;
            break;
        case HcalEdepSum_Data:
            HcalEdepSum = data;
            break;
        case HcalVisibleEdepSum_Data:
            HcalVisibleEdepSum = data;
            break;
        case EcalMaxEdepCell_Data:
            EcalMaxEdepCell = data;
            break;
        case HcalMaxEdepCell_Data:
            HcalMaxEdepCell = data;
            break;
        default:
        {
            G4ExceptionDescription ed;
            ed << "RunAction::TransferData(): "
               << "Data error!" << G4endl;
            G4Exception("RunAction::TransferData()", "Expl02",
                        FatalException, ed,
                        "Something is wrong with data");
            break;
        }
        }
    }

    void RunAction::TransferData(std::vector<G4int> data, SimuData id)
    {
        switch (id)
        {
        case vecEcalCellID_Data:
            vecEcalCellID = data;
            break;
        case vecEcalStepsCell_Data:
            vecEcalStepsCell = data;
            break;
        case vecHcalCellID_Data:
            vecHcalCellID = data;
            break;
        case vecHcalStepsCell_Data:
            vecHcalStepsCell = data;
            break;
        case vecTruth_pdgID_Data:
            vecTruth_pdgID = data;
            break;
        case vecTruth_vertexIndex_Data:
            vecTruth_vertexIndex = data;
            break;
        case vecTruth_trackID_Data:
            vecTruth_trackID = data;
            break;
        case vecPlane_pdgID_Data:
            vecPlane_pdgID = data;
            break;
        case vecPlane_vertexIndex_Data:
            vecPlane_vertexIndex = data;
            break;
        case vecPlane_trackID_Data:
            vecPlane_trackID = data;
            break;
        case vecPlane_primary_Dmeson_Data:
            vecPlane_primary_Dmeson = data;
            break;
        
        default:
        {
            G4ExceptionDescription ed;
            ed << "RunAction::TransferData(): "
               << "Data error!" << G4endl;
            G4Exception("RunAction::TransferData()", "Expl02",
                        FatalException, ed,
                        "Something is wrong with data");
            break;
        }
        }
    }

    void RunAction::TransferData(std::vector<G4double> data, SimuData id)
    {
        switch (id)
        {
        case vecEcalEdepCell_Data:
            vecEcalEdepCell = data;
            break;
        case vecEcalVisibleEdepCell_Data:
            vecEcalVisibleEdepCell = data;
            break;
        case vecEcalHitTimeCell_Data:
            vecEcalHitTimeCell = data;
            break;
        case vecEcalToaCell_Data:
            vecEcalToaCell = data;
            break;
        case vecHcalEdepCell_Data:
            vecHcalEdepCell = data;
            break;
        case vecHcalVisibleEdepCell_Data:
            vecHcalVisibleEdepCell = data;
            break;
        case vecHcalHitTimeCell_Data:
            vecHcalHitTimeCell = data;
            break;
        case vecHcalToaCell_Data:
            vecHcalToaCell = data;
            break;
        case vecTruth_px_Data:
            vecTruth_px = data;
            break;
        case vecTruth_py_Data:
            vecTruth_py = data;
            break;
        case vecTruth_pz_Data:
            vecTruth_pz = data;
            break;
        case vecTruth_x_Data:
            vecTruth_x = data;
            break;
        case vecTruth_y_Data:
            vecTruth_y = data;
            break;
        case vecTruth_z_Data:
            vecTruth_z = data;
            break;
        case vecTruth_energy_Data:
            vecTruth_energy = data;
            break;
        case vecPlane_charge_Data:
            vecPlane_charge = data;
            break;
        case vecPlane_globalTime_Data:
            vecPlane_globalTime = data;
            break;
        case vecPlane_px_Data:
            vecPlane_px = data;
            break;
        case vecPlane_py_Data:
            vecPlane_py = data;
            break;
        case vecPlane_pz_Data:
            vecPlane_pz = data;
            break;
        case vecPlane_x_Data:
            vecPlane_x = data;
            break;
        case vecPlane_y_Data:
            vecPlane_y = data;
            break;
        case vecPlane_z_Data:
            vecPlane_z = data;
            break;
        case vecPlane_energy_Data:
            vecPlane_energy = data;
            break;
        
        default:
        {
            G4ExceptionDescription ed;
            ed << "RunAction::TransferData(): "
               << "Data error!" << G4endl;
            G4Exception("RunAction::TransferData()", "Expl02",
                        FatalException, ed,
                        "Something is wrong with data");
            break;
        }
        }
    }
}