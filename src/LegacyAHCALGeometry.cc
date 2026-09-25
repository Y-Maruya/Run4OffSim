#include "DetectorConstruction.hh"
#include "DetectorMessenger.hh"
#include "SupportGeometry.hh"
#include "AHCALTunnelConcreteGeometryFast.hh"


#include "G4NistManager.hh"
#include "G4Material.hh"

#include "G4Box.hh"
#include "G4GenericTrap.hh"
#include "G4ExtrudedSolid.hh"
#include "G4UnionSolid.hh"
#include "G4SubtractionSolid.hh"
#include "G4MultiUnion.hh"
#include "G4DisplacedSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4ThreeVector.hh"
#include "G4TwoVector.hh"
#include "G4RotationMatrix.hh"
#include "G4Transform3D.hh"

#include "G4VisAttributes.hh"
#include "G4Colour.hh"

#include "G4AutoDelete.hh"
#include "G4SDManager.hh"
#include "G4GlobalMagFieldMessenger.hh"
#include "G4RunManager.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"

#include "G4GeometryManager.hh"
#include "G4FieldManager.hh"
#include "G4SolidStore.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4PhysicalVolumeStore.hh"

#include <algorithm>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>

namespace SimCalModule
{
    void DetectorConstruction::ConstructAHCALPackage(G4LogicalVolume *DetectorPackageLogical)
    {
        G4double HcalUnitSizeX = HcalUnitParameter.House_X;
        G4double HcalUnitSizeY = HcalUnitParameter.House_Y;
        G4double HcalUnitSizeZ = HcalUnitParameter.SensitiveLength + 2. * HcalUnitParameter.PassiveCoverThick + ((G4int)(HcalUnitParameter.ifDoubleSidedReadout) + 1) * HcalUnitParameter.AttachThick;
        G4Box *HcalAbsSolid = nullptr;
        G4LogicalVolume *HcalAbsLogical = nullptr;
        G4Box *HcalAbsInSensitiveSolid = nullptr;
        G4LogicalVolume *HcalAbsInSensitiveLogical = nullptr;
        G4Box *HcalPCBSolid = nullptr;
        G4LogicalVolume *HcalPCBLogical = nullptr;
        G4Box *HcalPCB_Cu_Solid = nullptr;
        G4LogicalVolume *HcalPCB_Cu_Logical = nullptr;
        // G4double HcalXYsize = std::max(HcalCellNumberX * HcalUnitSizeX, HcalCellNumberY * HcalUnitSizeY);
        if (HcalModuleType <= 0)
            return;

        if (HcalAbsorberThick > 0)
        {
            HcalAbsSolid = new G4Box("HcalAbsSolid", HcalXsize / 2., HcalYsize / 2., HcalAbsorberThick / 2.);
            HcalAbsLogical = new G4LogicalVolume(HcalAbsSolid, GetCaloMaterial(HcalAbsorberMatIndex), "HcalAbsLogical");
        }
        if (HcalAbsorberInSensitiveThick > 0)
        {
            HcalAbsInSensitiveSolid = new G4Box("HcalAbsInSensitiveSolid", HcalXsize / 2., HcalYsize / 2., HcalAbsorberInSensitiveThick / 2.);
            HcalAbsInSensitiveLogical = new G4LogicalVolume(HcalAbsInSensitiveSolid, GetCaloMaterial(HcalAbsorberMatIndex), "HcalAbsInSensitiveLogical");
        }
        if (HcalPCBThick > 0)
        {
            HcalPCBSolid = new G4Box("HcalPCBSolid", HcalXsize / 2., HcalYsize / 2., HcalPCBThick / 2.);
            HcalPCBLogical = new G4LogicalVolume(HcalPCBSolid, GetCaloMaterial(HcalPCBMatIndex), "HcalPCBLogical");
        }
        if (HcalPCB_Cu_Thick > 0)
        {
            HcalPCB_Cu_Solid = new G4Box("HcalPCB_Cu_Solid", HcalXsize / 2., HcalYsize / 2., HcalPCB_Cu_Thick / 2.);
            HcalPCB_Cu_Logical = new G4LogicalVolume(HcalPCB_Cu_Solid, GetCaloMaterial(HcalPCB_Cu_MatIndex), "HcalPCB_Cu_Logical");
        }

        if (HcalModuleType == 1)
        {
            G4RotationMatrix *HcalUnitInv = new G4RotationMatrix();
            HcalUnitInv->rotateY(180. * deg);
            G4double InitialZpos = -1 * DetectorPackageZ/2.;
            G4double Zpos = HcalUnitSizeZ / 2. + InitialZpos;
            if (IntermediateSizeX * IntermediateSizeY * IntermediateSizeZ > 0)
                Zpos += IntermediateSizeZ;
            auto HcalCellMax = std::to_string(std::max(HcalCellNumberX, HcalCellNumberY));
            G4int HcalCellMaxCount = static_cast<G4int>(std::pow(10, HcalCellMax.length()));
            Zpos -= HcalUnitSizeZ / 2.;
            G4double HcalXYsize = std::max(HcalXsize, HcalYsize);
            G4double VetoPackageXYsize = std::max(HcalVetoXsize, HcalVetoYsize);

            ConstructVetoScintillatorPackage(DetectorPackageLogical, Zpos, HcalXYsize, VetoPackageXYsize);
            Zpos += HcalVetoGap;
            double Zpos_firstCover = Zpos;
            double onelayer_thick = 0;
            for (G4int z = 0; z < HcalLayerNumber; z++)
            {
                // std::cout << "Constructing the layer" << std::endl;
                G4int HcalCopyNum = 0;
                double tmp_z = Zpos;
                ConstructSensitiveLayerPackage(DetectorPackageLogical, HcalUnitInv, Zpos, HcalXYsize, HcalXYsize, HcalCellMaxCount,
                                               z, HcalCopyNum, HcalPCBLogical, HcalPCB_Cu_Logical, HcalAbsInSensitiveLogical);
                ConstructAbsorberLayerPackage(DetectorPackageLogical, Zpos, HcalXYsize, HcalCellMaxCount, z, HcalCopyNum, HcalAbsLogical);
                onelayer_thick = Zpos - tmp_z;
            }
            G4cout << "One layer thickness: " << onelayer_thick << G4endl;
            double Zpos_lastCover = Zpos-HcalAbsorberThick +22*mm;
            ConstructSupportStructurePackage(DetectorPackageLogical, Zpos_firstCover, Zpos_lastCover);
        }

        // ------------------------------------------------------------
        // AHCAL visualisation palette
        // ------------------------------------------------------------

        // Steel absorber: translucent blue-grey so that inner layers remain visible.
        auto* absorberVis = new G4VisAttributes(
            G4Colour(0.28, 0.38, 0.50, 0.28));
        absorberVis->SetVisibility(true);
        absorberVis->SetForceSolid(true);
        if (HcalAbsorberThick > 0)
            HcalAbsLogical->SetVisAttributes(absorberVis);

        // Copper layer: copper/orange.
        auto* pcbCopperVis = new G4VisAttributes(
            G4Colour(0.88, 0.45, 0.16));
        pcbCopperVis->SetVisibility(true);
        pcbCopperVis->SetForceSolid(true);
        if (HcalPCB_Cu_Thick > 0)
            HcalPCB_Cu_Logical->SetVisAttributes(pcbCopperVis);

        // FR4 PCB: dark green.
        auto* pcbVis = new G4VisAttributes(
            G4Colour(0.12, 0.55, 0.24));
        pcbVis->SetVisibility(true);
        pcbVis->SetForceSolid(true);
        if (HcalPCBThick > 0)
            HcalPCBLogical->SetVisAttributes(pcbVis);
    }

    void DetectorConstruction::ConstructVetoScintillatorPackage(G4LogicalVolume *DetectorPackageLogical, G4double &Zpos,
                                                                G4double, G4double)
    {
        if (HcalVetoThick <= 0)
            return;
        G4double Alminum_thick = 0.3 * mm;
        G4double Gap = 5 * mm;
        G4double PackageStartZ = Zpos;
        G4double PackageThick = HcalVetonplane * HcalVetoThick + Alminum_thick * 2 * HcalVetonplane + (HcalVetonplane - 1) * Gap;
        G4double PackageCenterZ = PackageStartZ + PackageThick / 2.;
        auto VetoPackageSolid = new G4Box("VetoScintillatorPackageSolid", 1000*mm / 2., 1000*mm / 2., PackageThick / 2.);
        auto VetoPackageLogical = new G4LogicalVolume(VetoPackageSolid, GetCaloMaterial(WorldMatIndex), "VetoScintillatorPackageLogical");
        new G4PVPlacement(0, G4ThreeVector(0, HcalVetoCenterY[0], PackageCenterZ), VetoPackageLogical, "VetoScintillatorPackagePhysical",
                          DetectorPackageLogical, false, 0, ifcheckOverlaps);
        VetoPackageLogical->SetVisAttributes(G4VisAttributes::GetInvisible());

        auto HCALVetoSolid = new G4Box("HCALVetoSolid", HcalVetoXsize / 2., HcalVetoYsize / 2., HcalVetoThick / 2.);
        HcalVetoLogical = new G4LogicalVolume(HCALVetoSolid, GetCaloMaterial(HcalVetoIndex), "HCALVetoLogical");

        auto HCALVetoAlminumSolid = new G4Box("HCALVetoAlminumSolid", 860*mm / 2., HcalVetoYsize / 2., Alminum_thick / 2.);
        auto HcalVetoAlminumLogical = new G4LogicalVolume(HCALVetoAlminumSolid, GetCaloMaterial(Al), "HCALVetoAlminumLogical");

        auto HCALVetoWLSSolid = new G4Box("HCALVetoWLSSolid", 20*mm / 2., HcalVetoYsize / 2., HcalVetoThick / 2.);
        auto* wlsMaterial =
            G4NistManager::Instance()->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
        auto HcalVetoWLSLogical = new G4LogicalVolume(HCALVetoWLSSolid, wlsMaterial, "HCALVetoWLSLogical");

        auto HCALVetoSupportAlminumSolid = new G4Box("HCALVetoSupportAlminumSolid", 20*mm / 2., HcalVetoYsize / 2., HcalVetoThick / 2.);
        auto HcalVetoSupportAlminumLogical = new G4LogicalVolume(HCALVetoSupportAlminumSolid, GetCaloMaterial(Al), "HCALVetoSupportAlminumLogical");

        auto HCALSupportAlminumSolid_Under = new G4Box("HCALSupportAlminumSolid_Under", 30*mm / 2., 30*mm / 2., 125*mm / 2.);
        auto HcalSupportAlminumLogical_Under = new G4LogicalVolume(HCALSupportAlminumSolid_Under, GetCaloMaterial(Al), "HCALSupportAlminumLogical_Under");

        auto HCALSupportAlminumSolid_Side = new G4Box("HCALSupportAlminumSolid_Side", 30*mm / 2., 956.64*mm / 2., 30*mm / 2.);
        auto HcalSupportAlminumLogical_Side = new G4LogicalVolume(HCALSupportAlminumSolid_Side, GetCaloMaterial(Al), "HCALSupportAlminumLogical_Side");

        auto HCALSupportAlminumSolid_Vertical = new G4Box("HCALSupportAlminumSolid_Vertical", 860*mm / 2., 30*mm / 2., 30*mm / 2.);
        auto HcalSupportAlminumLogical_Vertical = new G4LogicalVolume(HCALSupportAlminumSolid_Vertical, GetCaloMaterial(Al), "HCALSupportAlminumLogical_Vertical");


        for (int Vetoplane = 0; Vetoplane < HcalVetonplane; Vetoplane++)
        {
            G4double VetoCenterX = Vetoplane < static_cast<int>(HcalVetoCenterX.size()) ? HcalVetoCenterX[Vetoplane] : 0.;
            G4double VetoCenterY = Vetoplane < static_cast<int>(HcalVetoCenterY.size()) ? HcalVetoCenterY[Vetoplane] : 0.;
            Zpos += (Alminum_thick) / 2.;
            new G4PVPlacement(0, G4ThreeVector(0, VetoCenterY, Zpos - PackageCenterZ), HcalVetoAlminumLogical, "HCALVetoAlminumPhysicalFront",
                              VetoPackageLogical, false, 0, ifcheckOverlaps);

            Zpos += (HcalVetoThick + Alminum_thick) / 2.;
            new G4PVPlacement(0, G4ThreeVector(VetoCenterX, VetoCenterY, Zpos - PackageCenterZ), HcalVetoLogical, "HCALVetoPhysical",
                              VetoPackageLogical, false, 1000 + Vetoplane, ifcheckOverlaps);

            new G4PVPlacement(0, G4ThreeVector(VetoCenterX + pow(-1, Vetoplane+1)*(HcalVetoXsize/2. + 20*mm/2.), VetoCenterY, Zpos - PackageCenterZ), HcalVetoWLSLogical, "HCALVetoWLSPhysical",
                              VetoPackageLogical, false, 2000 + Vetoplane, ifcheckOverlaps);

            new G4PVPlacement(0, G4ThreeVector(VetoCenterX + pow(-1, Vetoplane+1)*(HcalVetoXsize/2. + 20*mm + 20*mm/2.), VetoCenterY, Zpos - PackageCenterZ), HcalVetoSupportAlminumLogical, "HCALVetoSupportAlminumPhysical1",
                              VetoPackageLogical, false, 0, ifcheckOverlaps);

            new G4PVPlacement(0, G4ThreeVector(VetoCenterX + pow(-1, Vetoplane)*(HcalVetoXsize/2. + 20*mm/2.), VetoCenterY, Zpos - PackageCenterZ), HcalVetoSupportAlminumLogical, "HCALVetoSupportAlminumPhysical2",
                              VetoPackageLogical, false, 0, ifcheckOverlaps);

            Zpos += (HcalVetoThick + Alminum_thick) / 2.;

            new G4PVPlacement(0, G4ThreeVector(0, VetoCenterY, Zpos - PackageCenterZ), HcalVetoAlminumLogical, "HCALVetoAlminumPhysicalBack",
                              VetoPackageLogical, false, 0, ifcheckOverlaps);
            Zpos += (Alminum_thick) / 2.;
            if (Vetoplane != HcalVetonplane - 1)
                Zpos += Gap;
        }
        //vertical support
        // new G4PVPlacement(0, G4ThreeVector(0, -HcalYsize/2.0+30*mm/2., Zpos - PackageCenterZ + 30*mm/2.), HcalSupportAlminumLogical_Vertical, "HCALSupportAlminumPhysical_Vertical_Under",
                        //   VetoPackageLogical, false, 0, ifcheckOverlaps);

        new G4PVPlacement(0, G4ThreeVector(0, HcalVetoCenterY[0]+400*mm-30*mm/2., Zpos + 30*mm/2.), HcalSupportAlminumLogical_Vertical, "HCALSupportAlminumPhysical_Vertical_Upper",
                          DetectorPackageLogical, false, 0, ifcheckOverlaps);

        //horizontal support

        new G4PVPlacement(0, G4ThreeVector(860*mm/2.0+30*mm/2., -HcalYsize/2.0 + 956.64*mm/2., Zpos  + 30*mm/2.), HcalSupportAlminumLogical_Side, "HCALSupportAlminumPhysical_Horizontal_Right",
                          DetectorPackageLogical, false, 0, ifcheckOverlaps);

        new G4PVPlacement(0, G4ThreeVector(-860*mm/2.0-30*mm/2., -HcalYsize/2.0 + 956.64*mm/2., Zpos  + 30*mm/2.), HcalSupportAlminumLogical_Side, "HCALSupportAlminumPhysical_Horizontal_Left",
                          DetectorPackageLogical, false, 0, ifcheckOverlaps);

        // Under support

        new G4PVPlacement(0, G4ThreeVector(860*mm/2.0+30*mm/2., -HcalYsize/2.0+30*mm/2., Zpos  + 30*mm + 125*mm/2.), HcalSupportAlminumLogical_Under, "HCALSupportAlminumPhysical_Under_Right",
                          DetectorPackageLogical, false, 0, ifcheckOverlaps);

        new G4PVPlacement(0, G4ThreeVector(-860*mm/2.0-30*mm/2., -HcalYsize/2.0+30*mm/2., Zpos  + 30*mm + 125*mm/2.), HcalSupportAlminumLogical_Under, "HCALSupportAlminumPhysical_Under_Left",
                          DetectorPackageLogical, false, 0, ifcheckOverlaps);

        auto* vetoVis = new G4VisAttributes(
            G4Colour(0.95, 0.55, 0.10));
        vetoVis->SetVisibility(true);
        vetoVis->SetForceSolid(true);
        HcalVetoLogical->SetVisAttributes(vetoVis);

        auto* vetoAlminumVis = new G4VisAttributes(
            G4Colour(0.45, 0.88, 0.16));
        vetoAlminumVis->SetVisibility(true);
        vetoAlminumVis->SetForceSolid(true);
        // HcalVetoAlminumLogical->SetVisAttributes(vetoAlminumVis);
        HcalVetoWLSLogical->SetVisAttributes(vetoAlminumVis);
        HcalVetoSupportAlminumLogical->SetVisAttributes(vetoAlminumVis);
        HcalSupportAlminumLogical_Under->SetVisAttributes(vetoAlminumVis);
        HcalSupportAlminumLogical_Side->SetVisAttributes(vetoAlminumVis);
        HcalSupportAlminumLogical_Vertical->SetVisAttributes(vetoAlminumVis);

    }

    void DetectorConstruction::ConstructSupportStructurePackage(G4LogicalVolume *DetectorPackageLogical,
                                                                G4double Zpos_firstCover,
                                                                G4double Zpos_lastCover)
    {
        // G4double HCALCoverThick = 2. * mm;
        // Zpos += HCALCoverThick / 2.;
        // auto SupportPackageSolid = new G4Box("SupportStructurePackageSolid", PackageXYsize / 2., PackageXYsize / 2., HCALCoverThick / 2.);
        // auto SupportPackageLogical = new G4LogicalVolume(SupportPackageSolid, GetCaloMaterial(WorldMatIndex), "SupportStructurePackageLogical");
        // new G4PVPlacement(0, G4ThreeVector(0, 0, Zpos), SupportPackageLogical, "SupportStructurePackagePhysical",
        //                   DetectorPackageLogical, false, 0, ifcheckOverlaps);
        // SupportPackageLogical->SetVisAttributes(G4VisAttributes::GetInvisible());

        // auto HCALCoverSolid = new G4Box("HCALCoverSolid", HcalXYsize / 2., HcalXYsize / 2., HCALCoverThick / 2.);
        // auto HCALCoverLogical = new G4LogicalVolume(HCALCoverSolid, GetCaloMaterial(HcalAbsorberMatIndex), "HCALCoverLogical");
        // new G4PVPlacement(0, G4ThreeVector(), HCALCoverLogical, "HCALCoverPhysicalFront",
        //                   SupportPackageLogical, false, 0, ifcheckOverlaps);
        // Zpos += HCALCoverThick / 2.;
        // Zpos += 2. * mm;

        // Bottom Plate
        auto* bottomplateLogical = BuildBottomPlate(GetCaloMaterial(HcalAbsorberMatIndex));
        auto* plateRotation2 = new G4RotationMatrix();

        plateRotation2->rotateAxes(
            G4ThreeVector(0.0, 0.0, 1.0),  // local X -> global Z
            G4ThreeVector(1.0, 0.0, 0.0),  // local Y -> global X
            G4ThreeVector(0.0, 1.0, 0.0)   // local Z -> global Y
        );
        auto* plateRotation =
            new G4RotationMatrix(plateRotation2->inverse());
        new G4PVPlacement(
            plateRotation,
            G4ThreeVector(0, -HcalYsize/2.0-20*mm, (Zpos_firstCover+Zpos_lastCover)/2.0),
            bottomplateLogical,
            "BottomPlate_Physical",
            DetectorPackageLogical,          // mother volume
            false,
            0,
            ifcheckOverlaps
        );
        // Bottom plate: blue.
        auto* bottomPlateVis = new G4VisAttributes(
            G4Colour(0.15, 0.38, 0.85));
        bottomPlateVis->SetVisibility(true);
        bottomPlateVis->SetForceSolid(true);
        bottomplateLogical->SetVisAttributes(bottomPlateVis);

        // Front and back Rectangle Frame
        auto* frameLogical = BuildRectangularFrame(GetCaloMaterial(HcalAbsorberMatIndex));

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, 956.64*mm/2.0-HcalYsize/2.0, Zpos_firstCover-66*mm/2.0),
            frameLogical,
            "FrontFrame_Physical",
            DetectorPackageLogical,          // mother volume
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, 956.64*mm/2.0-HcalYsize/2.0, Zpos_lastCover+66*mm/2.0),
            frameLogical,
            "BackFrame_Physical",
            DetectorPackageLogical,          // mother volume
            false,
            0,
            ifcheckOverlaps
        );

        // Front/back rectangular frames: orange.
        auto* frameVis = new G4VisAttributes(
            G4Colour(0.95, 0.55, 0.10));
        frameVis->SetVisibility(true);
        frameVis->SetForceSolid(true);
        frameLogical->SetVisAttributes(frameVis);
        // Support Frame
        auto* supportRotation = new G4RotationMatrix();

        supportRotation->rotateAxes(
            G4ThreeVector(0.0, 1.0, 0.0),  // local X -> global Y
            G4ThreeVector(0.0, 0.0, 1.0),  // local Y -> global Z
            G4ThreeVector(1.0, 0.0, 0.0)   // local Z -> global X
        );

        supportRotation = new G4RotationMatrix(supportRotation->inverse());

        auto* supportRotation_Back = new G4RotationMatrix();

        supportRotation_Back->rotateAxes(
            G4ThreeVector(0.0, 1.0, 0.0),  // local X -> global Y
            G4ThreeVector(0.0, 0.0, -1.0),  // local Y -> -global Z
            G4ThreeVector(-1.0, 0.0, 0.0)   // local Z -> global X
        );

        supportRotation_Back = new G4RotationMatrix(supportRotation_Back->inverse());

        auto* supportLogical = BuildIrregularPlate(GetCaloMaterial(HcalAbsorberMatIndex));

        new G4PVPlacement(
            supportRotation,
            G4ThreeVector(727.0*mm/2.0 + 32*mm/2.0, -HcalYsize/2.0, Zpos_firstCover-66*mm),
            supportLogical,
            "SupportFrame_Front_Left_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            supportRotation,
            G4ThreeVector(-(727.0*mm/2.0 + 32*mm/2.0), -HcalYsize/2.0, Zpos_firstCover-66*mm),
            supportLogical,
            "SupportFrame_Front_Right_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            supportRotation_Back,
            G4ThreeVector(727.0*mm/2.0 + 32*mm/2.0, -HcalYsize/2.0, Zpos_lastCover+66*mm),
            supportLogical,
            "SupportFrame_Back_Left_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            supportRotation_Back,
            G4ThreeVector(-(727.0*mm/2.0 + 32*mm/2.0), -HcalYsize/2.0, Zpos_lastCover+66*mm),
            supportLogical,
            "SupportFrame_Back_Right_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        // Irregular side-support plates: purple.
        auto* supportVis = new G4VisAttributes(
            G4Colour(0.63, 0.30, 0.82));
        supportVis->SetVisibility(true);
        supportVis->SetForceSolid(true);
        supportLogical->SetVisAttributes(supportVis);

        // Shier
        G4double ShierLength = Zpos_lastCover-Zpos_firstCover;
        G4Box* shierbox = new G4Box(
            "Shierbox",
            55*mm/2.,
            85*mm/2.,
            ShierLength/2.
        );

        auto ShierLogical = new G4LogicalVolume(
            shierbox,
            GetCaloMaterial(HcalAbsorberMatIndex),
            "Shier_Logical"
        );

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(HcalXsize/2.0+55*mm/2., 673.80*mm - HcalYsize/2.0 +85*mm/2., (Zpos_firstCover+Zpos_lastCover)/2.0),
            ShierLogical,
            "Shier_Right_Top_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(-(HcalXsize/2.0+55*mm/2.), 673.80*mm - HcalYsize/2.0 +85*mm/2., (Zpos_firstCover+Zpos_lastCover)/2.0),
            ShierLogical,
            "Shier_Left_Top_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(HcalXsize/2.0+55*mm/2., -HcalYsize/2.0 +85*mm/2., (Zpos_firstCover+Zpos_lastCover)/2.0),
            ShierLogical,
            "Shier_Right_Bottom_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(-(HcalXsize/2.0+55*mm/2.), -HcalYsize/2.0 +85*mm/2., (Zpos_firstCover+Zpos_lastCover)/2.0),
            ShierLogical,
            "Shier_Left_Bottom_Physical",
            DetectorPackageLogical,
            false,
            0,
            ifcheckOverlaps
        );
        // Longitudinal shear/support bars: red.
        auto* shierVis = new G4VisAttributes(
            G4Colour(0.88, 0.18, 0.18));
        shierVis->SetVisibility(true);
        shierVis->SetForceSolid(true);
        ShierLogical->SetVisAttributes(shierVis);

    }

    void DetectorConstruction::ConstructSensitiveLayerPackage(G4LogicalVolume *DetectorPackageLogical, G4RotationMatrix *HcalUnitInv,
                                                              G4double &Zpos, G4double, G4double PackageXYsize,
                                                              G4int HcalCellMaxCount, G4int z, G4int &HcalCopyNum,
                                                              G4LogicalVolume *HcalPCBLogical, G4LogicalVolume *HcalPCB_Cu_Logical, G4LogicalVolume *HcalAbsInSensitiveLogical)
    {
        G4double HcalUnitSizeX = HcalUnitParameter.House_X;
        G4double HcalUnitSizeY = HcalUnitParameter.House_Y;
        G4double HcalUnitSizeZ = HcalUnitParameter.SensitiveLength + 2. * HcalUnitParameter.PassiveCoverThick +
                                 ((G4int)(HcalUnitParameter.ifDoubleSidedReadout) + 1) * HcalUnitParameter.AttachThick;
        G4double PackageGap = HcalPCB_Abs_gap;
        G4double PackageHalfZ = (HcalUnitSizeZ + HcalPCBThick + HcalPCB_Cu_Thick + PackageGap + HcalAbsorberInSensitiveThick * 2) / 2.;
        G4double PackageCenterZ = Zpos + PackageHalfZ;
        auto SensitiveLayerPackageSolid = new G4Box("SensitiveLayerPackageSolid", HcalXsize/ 2., HcalYsize/ 2., PackageHalfZ);
        auto SensitiveLayerPackageLogical = new G4LogicalVolume(SensitiveLayerPackageSolid, GetCaloMaterial(WorldMatIndex), "SensitiveLayerPackageLogical");
        G4int layerCopyNum = (z + 1) * HcalCellMaxCount * HcalCellMaxCount;
        new G4PVPlacement(0, G4ThreeVector(0, 0, PackageCenterZ), SensitiveLayerPackageLogical, "SensitiveLayerPackagePhysical",
                          DetectorPackageLogical, false, layerCopyNum, ifcheckOverlaps);
        SensitiveLayerPackageLogical->SetVisAttributes(G4VisAttributes::GetInvisible());


        auto DIFSolid = new G4Box("DIFSolid", 212*mm / 2., 122.3*mm / 2., HcalAbsorberInSensitiveThick/ 2.);
        auto DIFLogical = new G4LogicalVolume(DIFSolid, GetCaloMaterial(HcalAbsorberMatIndex), "DIFLogical");
        auto visDIF = new G4VisAttributes(G4Colour(0.88, 0.45, 0.16));
        visDIF->SetVisibility(true);
        visDIF->SetForceSolid(true);
        DIFLogical->SetVisAttributes(visDIF);
        Zpos += (HcalAbsorberInSensitiveThick) / 2.;
        if (HcalAbsorberInSensitiveThick > 0)
            new G4PVPlacement(0, G4ThreeVector(0, 0, Zpos - PackageCenterZ), HcalAbsInSensitiveLogical, "HcalAbsInSensitivePhysical",
                              SensitiveLayerPackageLogical, false, layerCopyNum, ifcheckOverlaps);

            new G4PVPlacement(0, G4ThreeVector(-(174.0*mm+106.0*mm) + HcalXsize/2., HcalYsize/2. + 122.30*mm/2., Zpos), DIFLogical, "DIFPhysical",
                              DetectorPackageLogical, false, 0, ifcheckOverlaps);
        Zpos += (HcalAbsorberInSensitiveThick + HcalUnitSizeZ) / 2.;

        for (G4int y = 0; y < HcalCellNumberY; y++)
        {
            HcalCopyNum = (z + 1) * HcalCellMaxCount * HcalCellMaxCount + (y + 1) * HcalCellMaxCount;
            for (G4int x = 0; x < HcalCellNumberX; x++)
            {
                HcalCopyNum++;
                new CaloUnitVolume("HcalUnit", HcalUnitInv,
                                   G4ThreeVector(HcalUnitSizeX * (HcalCellNumberX / 2. - 0.5 - x),
                                                 HcalUnitSizeY * (HcalCellNumberY / 2. - 0.5 - y), Zpos - PackageCenterZ),
                                   ifcheckOverlaps, SensitiveLayerPackageLogical, HcalUnitLogical, HcalSensitiveLogical,
                                   &HcalUnitParameter, false, HcalCopyNum, this);
            }
        }

        layerCopyNum = HcalCopyNum / HcalCellMaxCount / HcalCellMaxCount * HcalCellMaxCount * HcalCellMaxCount;
        Zpos += (HcalUnitSizeZ + HcalPCBThick) / 2.;
        if (HcalPCBThick > 0)
            new G4PVPlacement(0, G4ThreeVector(0, 0, Zpos - PackageCenterZ), HcalPCBLogical, "HcalPCBPhysical",
                              SensitiveLayerPackageLogical, false, layerCopyNum, ifcheckOverlaps);

        Zpos += (HcalPCBThick + HcalPCB_Cu_Thick) / 2.;
        if (HcalPCB_Cu_Thick > 0)
            new G4PVPlacement(0, G4ThreeVector(0, 0, Zpos - PackageCenterZ), HcalPCB_Cu_Logical, "HcalPCB_Cu_Physical",
                              SensitiveLayerPackageLogical, false, layerCopyNum, ifcheckOverlaps);
        Zpos += (HcalPCB_Cu_Thick + HcalAbsorberInSensitiveThick) / 2.;
        if (HcalAbsorberInSensitiveThick > 0)
            new G4PVPlacement(0, G4ThreeVector(0, 0, Zpos - PackageCenterZ), HcalAbsInSensitiveLogical, "HcalAbsInSensitivePhysicalBack",
                              SensitiveLayerPackageLogical, false, layerCopyNum, ifcheckOverlaps);
        Zpos += (HcalAbsorberInSensitiveThick) / 2. + PackageGap;
    }

    void DetectorConstruction::ConstructAbsorberLayerPackage(G4LogicalVolume *DetectorPackageLogical, G4double &Zpos,
                                                             G4double PackageXYsize, G4int HcalCellMaxCount,
                                                             G4int z, G4int HcalCopyNum, G4LogicalVolume *HcalAbsLogical)
    {
        // G4double HcalUnitSizeZ = HcalUnitParameter.SensitiveLength + 2. * HcalUnitParameter.PassiveCoverThick +
                                //  ((G4int)(HcalUnitParameter.ifDoubleSidedReadout) + 1) * HcalUnitParameter.AttachThick;
        G4int layerCopyNum = HcalCopyNum / HcalCellMaxCount / HcalCellMaxCount * HcalCellMaxCount * HcalCellMaxCount;
        Zpos += (HcalAbsorberThick) / 2.;
        if (HcalAbsorberThick > 0 && z < HcalLayerNumber - 1)
        {
            auto AbsorberLayerPackageSolid = new G4Box("AbsorberLayerPackageSolid", HcalXsize / 2., HcalYsize / 2., HcalAbsorberThick / 2.);
            auto AbsorberLayerPackageLogical = new G4LogicalVolume(AbsorberLayerPackageSolid, GetCaloMaterial(WorldMatIndex), "AbsorberLayerPackageLogical");

            new G4PVPlacement(0, G4ThreeVector(0, 0, Zpos), AbsorberLayerPackageLogical, "AbsorberLayerPackagePhysical",
                              DetectorPackageLogical, false, layerCopyNum, ifcheckOverlaps);
            AbsorberLayerPackageLogical->SetVisAttributes(G4VisAttributes::GetInvisible());
            new G4PVPlacement(0, G4ThreeVector(), HcalAbsLogical, "HcalAbsPhysical",
                              AbsorberLayerPackageLogical, false, layerCopyNum, ifcheckOverlaps);
        }
        Zpos += (HcalAbsorberThick) / 2.;
    }

}
