#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

#include "globals.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
#include "CaloUnitVolume.hh"
#include "HcalUnitSD.hh"
#include "G4Cache.hh"

#include <vector>

class G4LogicalVolume;
class G4VPhysicalVolume;
class G4Material;
class G4GlobalMagFieldMessenger;

namespace SimCalModule
{
    class DetectorMessenger;
    class CaloUnitVolume;

    enum MaterialIndex
    {
        Vacuum,
        Air,
        Al,
        Si,
        Fe,
        W,
        Cu,
        CuW,
        Steel,
        Quartz,
        Epoxy,
        FR4,
        ESR,
        PWO,
        BGO,
        PlasticSciHCAL,
        SciGlass,
        Graphite,
        Concrete
    };

    struct CaloUnitParameter
    {
        G4bool ifDoubleSidedReadout;
        G4double SensitiveLength;
        G4double SensitiveX;
        G4double SensitiveY;
        G4double PassiveSideThick;
        G4double PassiveCoverThick;
        G4double AttachThick;
        G4double Sensitive_dig_out_X;
        G4double Sensitive_dig_out_Y;
        G4double Sensitive_dig_out_Z;
        G4double House_X;
        G4double House_Y;
        G4double House_Z;
        MaterialIndex SensitiveMatIndex;
        MaterialIndex Sensitive_dig_out_MatIndex;
        MaterialIndex PassiveMatIndex;
        MaterialIndex AttachMatIndex;
    };

    class DetectorConstruction : public G4VUserDetectorConstruction
    {
    public:
        DetectorConstruction();
        ~DetectorConstruction() override;
        G4VPhysicalVolume *Construct() override;
        void ConstructSDandField() override;
        void SetDefaults();
        void ResetCaloLogical();
        void SetHcalCellNumberX(G4int);
        void SetHcalCellNumberY(G4int);
        void SetHcalLayerNumber(G4int);
        void SetHcalSensitiveThick(G4double);
        void SetHcalPassiveThick(G4double);
        void SetHcalAbsThick(G4double);
        void SetUpstreamObjThick(G4double);
        void SetIntermediateObjThick(G4double);
        void SetCaloLogicalVolume(G4LogicalVolume *&, G4LogicalVolume *);
        void SetHcalStepTimeLimit(G4double);
        void SetConcrete(G4bool);
        G4int GetHcalModuleType() const { return HcalModuleType; }
        G4double GetHcalStepTimeLimit() const { return HcalStepTimeLimit; }
        G4Material *GetCaloMaterial(MaterialIndex fIndex) const { return MaterialStore[fIndex]; }

    private:
        void DefineMaterials();
        void ConstructConcrete(G4LogicalVolume *);
        void ConstructDetectorPackage(G4LogicalVolume *);
        void ConstructUpstreamPackage(G4LogicalVolume *);
        void ConstructIntermediatePackage(G4LogicalVolume *);
        void ConstructAHCALPackage(G4LogicalVolume *);
        void ConstructVetoScintillatorPackage(G4LogicalVolume *, G4double &, G4double, G4double);
        void ConstructSupportStructurePackage(G4LogicalVolume *, G4double, G4double);
        void ConstructSensitiveLayerPackage(G4LogicalVolume *, G4RotationMatrix *, G4double &, G4double, G4double,
                                            G4int, G4int, G4int &, G4LogicalVolume *, G4LogicalVolume *, G4LogicalVolume *);
        void ConstructAbsorberLayerPackage(G4LogicalVolume *, G4double &, G4double, G4int, G4int, G4int, G4LogicalVolume *);
        void ApplyMeasuredAHCALPlacement();
        DetectorMessenger *fDetectorMessenger;
        CaloUnitParameter HcalUnitParameter;
        G4bool ifcheckOverlaps;
        G4bool ifConstructConcrete;
        G4ThreeVector Initial_pos;
        G4ThreeVector firstCover;
        G4ThreeVector lastCover;
        G4RotationMatrix DetectorRotation;
        G4double Angle_x;
        G4double Angle_y;
        G4double HcalXsize;
        G4double HcalYsize;
        G4double HcalAbsorberThick;
        G4double HcalAbsorberInSensitiveThick;
        G4double HcalVetoThick;
        G4double HcalVetoGap;
        G4double HcalVetoXsize;
        G4double HcalVetoYsize;
        std::vector<G4double> HcalVetoCenterX;
        std::vector<G4double> HcalVetoCenterY;
        G4double HcalPCBThick;
        G4double HcalPCB_Cu_Thick;
        G4double HcalPCB_Abs_gap;
        G4double UpstreamSizeX;
        G4double UpstreamSizeY;
        G4double UpstreamSizeZ;
        G4double IntermediateSizeX;
        G4double IntermediateSizeY;
        G4double IntermediateSizeZ;
        G4double HcalStepTimeLimit;
        MaterialIndex HcalVetoIndex;
        MaterialIndex WorldMatIndex;
        MaterialIndex HcalAbsorberMatIndex;
        MaterialIndex HcalPCBMatIndex;
        MaterialIndex HcalPCB_Cu_MatIndex;
        MaterialIndex UpstreamMatIndex;
        MaterialIndex IntermediateMatIndex;
        G4int HcalModuleType;
        G4int HcalCellNumberX;
        G4int HcalCellNumberY;
        G4int HcalLayerNumber;
        G4int HcalVetonplane;
        G4double DownstreamSizeZ;
        G4int DownstreamNum;
        G4double DetectorPackageZ;
        MaterialIndex DownstreamMatIndex;
        G4LogicalVolume *HcalUnitLogical;
        G4LogicalVolume *HcalSensitiveLogical;
        G4LogicalVolume *HcalVetoLogical;
        G4LogicalVolume *HcalDownstreamLogical;
        CaloUnitVolume *HcalUnitVolume;
        std::vector<G4Material *> MaterialStore;
        G4Cache<HcalUnitSD *> fHcalUnitSD;
        G4Cache<G4GlobalMagFieldMessenger *> fFieldMessenger;
        
    };
}

#endif
