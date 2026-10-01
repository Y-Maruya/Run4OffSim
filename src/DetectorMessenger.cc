#include "DetectorMessenger.hh"
#include "DetectorConstruction.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWith3VectorAndUnit.hh"

namespace SimCalModule
{
    DetectorMessenger::DetectorMessenger(DetectorConstruction *aCalDetector)
        : G4UImessenger(), calDetector(aCalDetector)
    {
        // Setup a command directory for detector controls with guidance
        fGeoDir = new G4UIdirectory("/cal/geo/");
        fGeoDir->SetGuidance("UI commands for geometry");

        fTimeDir = new G4UIdirectory("/cal/time/");
        fTimeDir->SetGuidance("UI commands for time");

        fHcalCellNumXCmd = new G4UIcmdWithAnInteger("/cal/geo/hcalCellNumX", this);
        fHcalCellNumXCmd->SetGuidance("Set number of cells of HCAL along X");
        fHcalCellNumXCmd->SetParameterName("hcalCellNumX", false);
        fHcalCellNumXCmd->SetToBeBroadcasted(false);
        fHcalCellNumXCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fHcalCellNumYCmd = new G4UIcmdWithAnInteger("/cal/geo/hcalCellNumY", this);
        fHcalCellNumYCmd->SetGuidance("Set number of cells of HCAL along Y");
        fHcalCellNumYCmd->SetParameterName("hcalCellNumY", false);
        fHcalCellNumYCmd->SetToBeBroadcasted(false);
        fHcalCellNumYCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fHcalLayerNumCmd = new G4UIcmdWithAnInteger("/cal/geo/hcalLayerNum", this);
        fHcalLayerNumCmd->SetGuidance("Set number of layers of HCAL");
        fHcalLayerNumCmd->SetParameterName("hcalLayerNum", false);
        fHcalLayerNumCmd->SetToBeBroadcasted(false);
        fHcalLayerNumCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fHcalSensitiveThickCmd = new G4UIcmdWithADoubleAndUnit("/cal/geo/hcalSensitiveThick", this);
        fHcalSensitiveThickCmd->SetGuidance("Set the thickness of an HCAL sensitive cell");
        fHcalSensitiveThickCmd->SetParameterName("hcalSensitiveThick", false);
        fHcalSensitiveThickCmd->SetDefaultUnit("mm");
        fHcalSensitiveThickCmd->SetToBeBroadcasted(false);
        fHcalSensitiveThickCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fHcalPassiveThickCmd = new G4UIcmdWithADoubleAndUnit("/cal/geo/hcalPassiveThick", this);
        fHcalPassiveThickCmd->SetGuidance("Set the thickness of an HCAL passive cell");
        fHcalPassiveThickCmd->SetParameterName("hcalPassiveThick", false);
        fHcalPassiveThickCmd->SetDefaultUnit("mm");
        fHcalPassiveThickCmd->SetToBeBroadcasted(false);
        fHcalPassiveThickCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fHcalAbsThickCmd = new G4UIcmdWithADoubleAndUnit("/cal/geo/hcalAbsThick", this);
        fHcalAbsThickCmd->SetGuidance("Set the thickness of an HCAL absorber plate");
        fHcalAbsThickCmd->SetParameterName("hcalAbsThick", false);
        fHcalAbsThickCmd->SetDefaultUnit("mm");
        fHcalAbsThickCmd->SetToBeBroadcasted(false);
        fHcalAbsThickCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fUpstreamObjThickCmd = new G4UIcmdWithADoubleAndUnit("/cal/geo/upstreamThick", this);
        fUpstreamObjThickCmd->SetGuidance("Set the thickness of a slab in the upstream");
        fUpstreamObjThickCmd->SetParameterName("upstreamThick", false);
        fUpstreamObjThickCmd->SetDefaultUnit("mm");
        fUpstreamObjThickCmd->SetToBeBroadcasted(false);
        fUpstreamObjThickCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fIntermediateObjThickCmd = new G4UIcmdWithADoubleAndUnit("/cal/geo/intermediateThick", this);
        fIntermediateObjThickCmd->SetGuidance("Set the thickness of the intermediate layer");
        fIntermediateObjThickCmd->SetParameterName("intermediateThick", false);
        fIntermediateObjThickCmd->SetDefaultUnit("mm");
        fIntermediateObjThickCmd->SetToBeBroadcasted(false);
        fIntermediateObjThickCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fConcreteCmd = new G4UIcmdWithABool("/cal/geo/concrete", this);
        fConcreteCmd->SetGuidance("Switch concrete geometry on/off");
        fConcreteCmd->SetParameterName("concrete", false);
        fConcreteCmd->SetToBeBroadcasted(false);
        fConcreteCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        fHcalStepTimeLimitCmd = new G4UIcmdWithADoubleAndUnit("/cal/time/hcalStepTimeLimit", this);
        fHcalStepTimeLimitCmd->SetGuidance("Set the time limit for the HCAL energy deposition");
        fHcalStepTimeLimitCmd->SetParameterName("hcalStepTimeLimit", false);
        fHcalStepTimeLimitCmd->SetDefaultUnit("ns");
        fHcalStepTimeLimitCmd->SetToBeBroadcasted(false);
        fHcalStepTimeLimitCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

        for (const char* path : {"/run4/", "/run4/ahcal/", "/run4/muon/", "/run4/assembly/"})
            run4Dirs_.push_back(new G4UIdirectory(path));
        auto addLength = [this](const char* path, double& value) {
            auto* cmd = new G4UIcmdWithADoubleAndUnit(path,this);
            cmd->SetDefaultUnit("mm");
            cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
            run4Commands_.push_back(cmd);
            run4Setters_[cmd] = [this,cmd,&value](G4String input) {
                value = cmd->GetNewDoubleValue(input);
                calDetector->NotifyGeometryChanged();
            };
        };
        auto* enable = new G4UIcmdWithABool("/run4/enable",this);
        enable->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(enable);
        run4Setters_[enable] = [this,enable](G4String input) { calDetector->SetRun4Enabled(enable->GetNewBoolValue(input)); };
        auto* muonEnable = new G4UIcmdWithABool("/run4/muon/enable",this);
        muonEnable->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(muonEnable);
        run4Setters_[muonEnable] = [this,muonEnable](G4String input) { calDetector->SetMuonEnabled(muonEnable->GetNewBoolValue(input)); };
        auto* layers = new G4UIcmdWithAnInteger("/run4/ahcal/nLayers",this);
        layers->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(layers);
        run4Setters_[layers] = [this,layers](G4String input) {
            calDetector->Run4AHCALConfig().nLayers=layers->GetNewIntValue(input);
            calDetector->NotifyGeometryChanged();
        };
        auto& a = calDetector->Run4AHCALConfig();
        addLength("/run4/ahcal/sizeX",a.sizeX);
        addLength("/run4/ahcal/sizeY",a.sizeY);
        addLength("/run4/ahcal/cellSizeX",a.cellSizeX);
        addLength("/run4/ahcal/cellSizeY",a.cellSizeY);
        addLength("/run4/ahcal/scintillatorThickness",a.uniformLayer.scintillatorThickness);
        addLength("/run4/ahcal/absorberThickness",a.uniformLayer.absorberThickness);
        auto* layer0Absorber = new G4UIcmdWithABool("/run4/ahcal/layer0Absorber",this);
        layer0Absorber->SetGuidance("Place an absorber before the layer 0 scintillator (true/false)");
        layer0Absorber->SetParameterName("layer0Absorber", false);
        layer0Absorber->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(layer0Absorber);
        run4Setters_[layer0Absorber] = [this,layer0Absorber,&a](G4String input) {
            a.layer0Absorber = layer0Absorber->GetNewBoolValue(input);
            calDetector->NotifyGeometryChanged();
        };
        addLength("/run4/ahcal/pcbThickness",a.uniformLayer.pcbThickness);
        addLength("/run4/ahcal/coverThickness",a.uniformLayer.coverThickness);
        addLength("/run4/ahcal/interLayerGap",a.uniformLayer.gap);
        auto& m = calDetector->Run4MuonConfig();
        addLength("/run4/muon/gapFromAHCAL",m.gapFromAHCAL);
        auto* field = new G4UIcmdWithADoubleAndUnit("/run4/muon/field",this);
        field->SetDefaultUnit("tesla");
        field->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(field);
        run4Setters_[field] = [this,field,&m](G4String input) { m.fieldMagnitude=field->GetNewDoubleValue(input); calDetector->NotifyGeometryChanged(); };
        auto* position = new G4UIcmdWith3VectorAndUnit("/run4/assembly/position",this);
        position->SetDefaultUnit("mm");
        position->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(position);
        run4Setters_[position] = [this,position](G4String input) { calDetector->SetRun4Origin(position->GetNew3VectorValue(input)); };
        auto* tilt = new G4UIcmdWithADoubleAndUnit("/run4/assembly/tiltY",this);
        tilt->SetDefaultUnit("deg");
        tilt->AvailableForStates(G4State_PreInit,G4State_Idle);
        run4Commands_.push_back(tilt);
        run4Setters_[tilt] = [this,tilt](G4String input) { calDetector->SetRun4TiltY(tilt->GetNewDoubleValue(input)); };

    }

    DetectorMessenger::~DetectorMessenger()
    {
        for (auto* command : run4Commands_) delete command;
        for (auto* directory : run4Dirs_) delete directory;
        delete fHcalSensitiveThickCmd;
        delete fHcalPassiveThickCmd;
        delete fHcalCellNumXCmd;
        delete fHcalCellNumYCmd;
        delete fHcalLayerNumCmd;
        delete fHcalAbsThickCmd;
        delete fUpstreamObjThickCmd;
        delete fIntermediateObjThickCmd;
        delete fConcreteCmd;
        delete fHcalStepTimeLimitCmd;
        delete fGeoDir;
        delete fTimeDir;
    }

    void DetectorMessenger::SetNewValue(G4UIcommand *cmd, G4String newValue)
    {
        auto run4 = run4Setters_.find(cmd);
        if (run4 != run4Setters_.end()) { run4->second(newValue); return; }
        if (cmd == fHcalCellNumXCmd)
        {
            calDetector->SetHcalCellNumberX(fHcalCellNumXCmd->GetNewIntValue(newValue));
        }
        else if (cmd == fHcalCellNumYCmd)
        {
            calDetector->SetHcalCellNumberY(fHcalCellNumYCmd->GetNewIntValue(newValue));
        }
        else if (cmd == fHcalLayerNumCmd)
        {
            calDetector->SetHcalLayerNumber(fHcalLayerNumCmd->GetNewIntValue(newValue));
        }
        else if (cmd == fHcalSensitiveThickCmd)
        {
            calDetector->SetHcalSensitiveThick(fHcalSensitiveThickCmd->GetNewDoubleValue(newValue));
        }
        else if (cmd == fHcalPassiveThickCmd)
        {
            calDetector->SetHcalPassiveThick(fHcalPassiveThickCmd->GetNewDoubleValue(newValue));
        }
        else if (cmd == fHcalAbsThickCmd)
        {
            calDetector->SetHcalAbsThick(fHcalAbsThickCmd->GetNewDoubleValue(newValue));
        }
        else if (cmd == fUpstreamObjThickCmd)
        {
            calDetector->SetUpstreamObjThick(fUpstreamObjThickCmd->GetNewDoubleValue(newValue));
        }
        else if (cmd == fIntermediateObjThickCmd)
        {
            calDetector->SetIntermediateObjThick(fIntermediateObjThickCmd->GetNewDoubleValue(newValue));
        }
        else if (cmd == fConcreteCmd)
        {
            calDetector->SetConcrete(fConcreteCmd->GetNewBoolValue(newValue));
        }
        else if (cmd == fHcalStepTimeLimitCmd)
        {
            calDetector->SetHcalStepTimeLimit(fHcalStepTimeLimitCmd->GetNewDoubleValue(newValue));
        }
    }
}
