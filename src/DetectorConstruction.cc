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
#include "G4SolidStore.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4PhysicalVolumeStore.hh"

#include <algorithm>
#include <cmath>
#include <string>

namespace SimCalModule
{
    DetectorConstruction::DetectorConstruction()
        : G4VUserDetectorConstruction(), ifcheckOverlaps(true), ifConstructConcrete(false), DetectorRotation()
    {
        HcalUnitLogical = nullptr;
        HcalSensitiveLogical = nullptr;
        HcalVetoLogical = nullptr;
        HcalDownstreamLogical = nullptr;
        fHcalUnitSD.Put(0);
        fFieldMessenger.Put(0);
        fDetectorMessenger = new DetectorMessenger(this);
        DefineMaterials();
        SetDefaults();
        G4cout << "DetectorConstruction initialized." << G4endl;
    }

    DetectorConstruction::~DetectorConstruction()
    {
        G4cout << "DetectorConstruction destructed." << G4endl;
        delete fDetectorMessenger;
    }

    void DetectorConstruction::SetDefaults()
    {
        HcalUnitParameter.ifDoubleSidedReadout = false;
        HcalUnitParameter.SensitiveLength = 3.0 * mm;
        HcalUnitParameter.SensitiveX = 40.0 * mm;
        HcalUnitParameter.SensitiveY = HcalUnitParameter.SensitiveX;
        HcalUnitParameter.PassiveSideThick = 0.065 * mm;
        HcalUnitParameter.PassiveCoverThick = 0.065 * mm;
        HcalUnitParameter.House_X = 40.3 * mm;
        HcalUnitParameter.House_Y = HcalUnitParameter.House_X;
        HcalUnitParameter.House_Z = 3.5 * mm;
        HcalUnitParameter.AttachThick = 0 * mm;
        HcalUnitParameter.Sensitive_dig_out_X = 5.5 * mm;
        HcalUnitParameter.Sensitive_dig_out_Y = HcalUnitParameter.Sensitive_dig_out_X;
        HcalUnitParameter.Sensitive_dig_out_Z = 1.1 * mm;
        HcalUnitParameter.SensitiveMatIndex = PlasticSciHCAL;
        HcalUnitParameter.Sensitive_dig_out_MatIndex = Air;
        HcalUnitParameter.PassiveMatIndex = ESR;
        HcalUnitParameter.AttachMatIndex = Quartz;
        // Initial_pos = G4ThreeVector(700.0 * mm, 305.0 * mm, 5770 * mm);
        // Angle_x = 0.0 * deg;
        // Angle_y = 0.0 * deg;
        firstCover = G4ThreeVector(645.205 * mm, 315.47 * mm, 6811.422 * mm);
        lastCover = G4ThreeVector(616.035 * mm, 316.431 * mm, 8030.173 * mm);
        HcalXsize = 841.00 * mm;
        HcalYsize = 758.80 * mm;
        HcalAbsorberThick = 15.5 * mm;
        HcalVetoThick = 20.0 * mm;
        HcalVetoIndex = PlasticSciHCAL;
        HcalVetonplane = 2;
        HcalVetoXsize = 800 * mm;
        HcalVetoYsize = 800 * mm;
        HcalVetoCenterX = {10 * mm, -10 * mm};
        HcalVetoCenterY = {400*mm - 10*mm - HcalYsize/2., 400*mm - 10*mm - HcalYsize/2.};
        HcalVetoGap = 225 * mm;
        HcalPCBThick = 2.5 * mm;
        HcalPCB_Cu_Thick = 0.0 * mm;
        HcalAbsorberInSensitiveThick = 2.0 * mm;
        HcalPCB_Abs_gap = 6.5 * mm - HcalPCBThick - HcalPCB_Cu_Thick + 0.5 * mm + 0.4 *mm +0.87 *mm;
        UpstreamSizeX = 0 * mm;
        UpstreamSizeY = 0 * mm;
        UpstreamSizeZ = 0 * mm;
        IntermediateSizeX = 0 * mm;
        IntermediateSizeY = 0 * mm;
        IntermediateSizeZ = 0 * mm;
        WorldMatIndex = Air;
        HcalAbsorberMatIndex = Steel;
        HcalPCBMatIndex = FR4;
        HcalPCB_Cu_MatIndex = Cu;
        UpstreamMatIndex = Al;
        IntermediateMatIndex = Air;
        DownstreamMatIndex = Steel;
        HcalCellNumberX = 18;
        HcalCellNumberY = 18;
        HcalLayerNumber = 40;
        HcalModuleType = 1; // 0:Off; 1:AHCAL; 2:GSHCAL // currently 2 is erased since we only focus on AHCAL
        HcalStepTimeLimit = 150.0 * ns;
        DownstreamSizeZ = 500 * mm;
        DownstreamNum = 0;
        DetectorPackageZ = 1.75 * m;
        ApplyMeasuredAHCALPlacement();
    }

    void DetectorConstruction::ApplyMeasuredAHCALPlacement()
    {
        const G4ThreeVector measuredAxis = (lastCover - firstCover).unit();

        DetectorRotation = G4RotationMatrix();
        const G4ThreeVector worldY(0.0, 1.0, 0.0);
        const G4ThreeVector localX = worldY.cross(measuredAxis).unit();
        const G4ThreeVector localY = measuredAxis.cross(localX).unit();
        DetectorRotation.rotateAxes(localX, localY, measuredAxis);

        const G4double vetoAluminumThick = 0.3 * mm;
        const G4double vetoPlaneGap = 5.0 * mm;
        const G4double vetoPackageThick =
            HcalVetonplane * HcalVetoThick +
            2.0 * vetoAluminumThick * HcalVetonplane +
            (HcalVetonplane - 1) * vetoPlaneGap;

        // This assumes the measured point is at the center of the first AHCAL cover.
        // Use vetoPackageThick + HcalVetoGap if the measured point is the upstream face.
        const G4double firstCoverLocalZ =
            vetoPackageThick + HcalVetoGap;
        Initial_pos = firstCover - DetectorRotation * G4ThreeVector(0.0, 0.0, firstCoverLocalZ);
        G4cout << "Initial position: " << Initial_pos << G4endl;
        Angle_x = std::atan2(measuredAxis.y(), measuredAxis.z());
        Angle_y = std::atan2(measuredAxis.x(), measuredAxis.z());
    }

    void DetectorConstruction::DefineMaterials()
    {
        G4NistManager *nistManager = G4NistManager::Instance();
        G4double density;
        G4int nElements;
        G4int nComponents;
        G4int nAtoms;
        G4double fracMass;

        G4Element *EleH = nistManager->FindOrBuildElement("H");
        G4Element *EleC = nistManager->FindOrBuildElement("C");
        G4Element *EleO = nistManager->FindOrBuildElement("O");
        G4Element *EleCe = nistManager->FindOrBuildElement("Ce");
        G4Element *EleB = nistManager->FindOrBuildElement("B");
        G4Element *EleF = nistManager->FindOrBuildElement("F");
        G4Element *EleGd = nistManager->FindOrBuildElement("Gd");
        G4Element *EleMn = nistManager->FindOrBuildElement("Mn");
        G4Element *EleP = nistManager->FindOrBuildElement("P");
        G4Element *EleS = nistManager->FindOrBuildElement("S");
        G4Element *EleSi = nistManager->FindOrBuildElement("Si");
        G4Element *EleGe = nistManager->FindOrBuildElement("Ge");
        G4Element *EleCa = nistManager->FindOrBuildElement("Ca");
        G4Element *EleNa = nistManager->FindOrBuildElement("Na");
        G4Element *EleFe = nistManager->FindOrBuildElement("Fe");
        G4Element *EleAl = nistManager->FindOrBuildElement("Al");
        G4Element *EleK = nistManager->FindOrBuildElement("K");

        G4Material *VacuumMat = nistManager->FindOrBuildMaterial("G4_Galactic");
        MaterialStore.push_back(VacuumMat); // 0

        G4Material *AirMat = nistManager->FindOrBuildMaterial("G4_AIR");
        MaterialStore.push_back(AirMat); // 1

        G4Material *AlMat = nistManager->FindOrBuildMaterial("G4_Al");
        MaterialStore.push_back(AlMat); // 2

        G4Material *SiMat = nistManager->FindOrBuildMaterial("G4_Si");
        MaterialStore.push_back(SiMat); // 3

        G4Material *FeMat = nistManager->FindOrBuildMaterial("G4_Fe");
        MaterialStore.push_back(FeMat); // 4

        G4Material *WMat = nistManager->FindOrBuildMaterial("G4_W");
        MaterialStore.push_back(WMat); // 5

        G4Material *CuMat = nistManager->FindOrBuildMaterial("G4_Cu");
        MaterialStore.push_back(CuMat); // 6

        G4Material *CuWMat = new G4Material("CuW", density = 16.45 * g / cm3, nComponents = 2);
        CuWMat->AddMaterial(WMat, fracMass = 85. * perCent);
        CuWMat->AddMaterial(CuMat, fracMass = 15. * perCent);
        MaterialStore.push_back(CuWMat); // 7

        G4Material *SteelMat = new G4Material("Steel", density = 7.85 * g / cm3, nComponents = /*6*/ 5);
        SteelMat->AddElement(EleC, fracMass = 0.22 * perCent);
        SteelMat->AddElement(EleMn, fracMass = 1.4 * perCent);
        SteelMat->AddMaterial(SiMat, fracMass = 0.35 * perCent);
        // SteelMat->AddElement(EleP, fracMass = 0.045 * perCent); // Genie cannot handle this element, so we remove it from the material definition.
        SteelMat->AddElement(EleS, fracMass = 0.05 * perCent);
        SteelMat->AddMaterial(FeMat, fracMass = 97.98 * perCent); // add 0.045% P to Fe to make the total fraction 100%
        MaterialStore.push_back(SteelMat); // 8

        G4Material *QuartzMat = nistManager->FindOrBuildMaterial("G4_SILICON_DIOXIDE");
        MaterialStore.push_back(QuartzMat); // 9

        G4Material *EpoxyMat = new G4Material("Epoxy", density = 1.25 * g / cm3, nElements = 3);
        EpoxyMat->AddElement(EleC, nAtoms = 11);
        EpoxyMat->AddElement(EleH, nAtoms = 12);
        EpoxyMat->AddElement(EleO, nAtoms = 3);
        MaterialStore.push_back(EpoxyMat); // 10

		G4Material *FR4Mat = new G4Material("FR4", density = 1.86 * g / cm3, nComponents = 2);
		FR4Mat->AddMaterial(QuartzMat, fracMass = 52.8 * perCent);
		FR4Mat->AddMaterial(EpoxyMat, fracMass = 47.2 * perCent);
        
        MaterialStore.push_back(FR4Mat); // 11

        G4Material *ESRMat = new G4Material("ESR", density = 1.38 * g / cm3, nElements = 3);
        ESRMat->AddElement(EleC, nAtoms = 10);
        ESRMat->AddElement(EleH, nAtoms = 8);
        ESRMat->AddElement(EleO, nAtoms = 4);
        MaterialStore.push_back(ESRMat); // 12

        G4Material *PWOMat = nistManager->FindOrBuildMaterial("G4_PbWO4");
        PWOMat->GetIonisation()->SetBirksConstant(0.0333333 * mm / MeV);
        MaterialStore.push_back(PWOMat); // 13

        G4Material *BGOMat = nistManager->FindOrBuildMaterial("G4_BGO");
        BGOMat->GetIonisation()->SetBirksConstant(0.008415 * mm / MeV);
        MaterialStore.push_back(BGOMat); // 14

        G4Material *PlasticSciHCALMat = nistManager->BuildMaterialWithNewDensity("polystyrene", "G4_POLYSTYRENE", 1.032 * g / cm3);
        PlasticSciHCALMat->GetIonisation()->SetBirksConstant(0.126 * mm / MeV);
        MaterialStore.push_back(PlasticSciHCALMat); // 15

        G4Material *SciGlassMat = new G4Material("SciGlass", density = 6.0 * g / cm3, nElements = 7);
        SciGlassMat->AddElement(EleSi, nAtoms = 10);
        SciGlassMat->AddElement(EleO, nAtoms = 192);
        SciGlassMat->AddElement(EleB, nAtoms = 50);
        SciGlassMat->AddElement(EleF, nAtoms = 93);
        SciGlassMat->AddElement(EleGd, nAtoms = 88);
        SciGlassMat->AddElement(EleCe, nAtoms = 1);
        SciGlassMat->AddElement(EleGe, nAtoms = 5);
        SciGlassMat->GetIonisation()->SetBirksConstant(0.1 * mm / MeV);
        MaterialStore.push_back(SciGlassMat); // 17

        G4Material *GraphiteMat = nistManager->FindOrBuildMaterial("G4_GRAPHITE");
        MaterialStore.push_back(GraphiteMat);

        // Define Concrete material
        G4Material* ConcreteMat = new G4Material("Concrete", density = 2.4 * g/cm3, 9);
        ConcreteMat->AddElement(EleO, 0.5);
        ConcreteMat->AddElement(EleSi, 0.2);
        ConcreteMat->AddElement(EleCa, 0.2);
        ConcreteMat->AddElement(EleNa, 0.01);
        ConcreteMat->AddElement(EleFe, 0.014);
        ConcreteMat->AddElement(EleAl, 0.03);
        ConcreteMat->AddElement(EleC, 0.03);
        ConcreteMat->AddElement(EleK, 0.01);
        ConcreteMat->AddElement(EleH, 0.006);
        MaterialStore.push_back(ConcreteMat);


        // Print material table
        G4cout << *(G4Material::GetMaterialTable()) << G4endl;
    }

    G4VPhysicalVolume *DetectorConstruction::Construct()
    {
        G4GeometryManager::GetInstance()->OpenGeometry();
        G4PhysicalVolumeStore::GetInstance()->Clean();
        G4LogicalVolumeStore::GetInstance()->Clean();
        G4SolidStore::GetInstance()->Clean();

        G4double HalfCubicWorld = 5 * m;
        G4Box *World_Solid = new G4Box("World_Solid", HalfCubicWorld, HalfCubicWorld, HalfCubicWorld + 8 * m);
        G4LogicalVolume *World_Logical = new G4LogicalVolume(World_Solid, GetCaloMaterial(WorldMatIndex), "World_Logical");
        G4VPhysicalVolume *World_Physical = new G4PVPlacement(0, G4ThreeVector(), World_Logical, "World_Physical", 0, false, 0, ifcheckOverlaps);

        if (ifConstructConcrete)
            ConstructConcrete(World_Logical);
        ConstructDetectorPackage(World_Logical);
        World_Logical->SetVisAttributes(G4VisAttributes::GetInvisible());

        return World_Physical;
    }

    void DetectorConstruction::ConstructConcrete(G4LogicalVolume *World_Logical)
    {
        // std::vector<G4TwoVector> vertices = {
        //     G4TwoVector(-3500 * mm, 718.64926 * mm),
        //     G4TwoVector(3500 * mm, 718.64926 * mm),
        //     G4TwoVector(3500 * mm, -2000 * mm),
        //     G4TwoVector(-3500 * mm, -2000 * mm),
        //     G4TwoVector(-3500 * mm, 0 * mm),
        //     G4TwoVector(3500 * mm, 0 * mm),
        //     G4TwoVector(3500 * mm, -2000 * mm),
        //     G4TwoVector(-3500 * mm, -2000 * mm)};
        // G4GenericTrap *trap = new G4GenericTrap("G4GenericTrap", 4211 * mm, vertices);

        // G4Box *box = new G4Box("G4Box", 3500 * mm, 1359.32463 * mm, 2500 * mm);
        // G4ThreeVector unionPos(0, -640.67537 * mm, -6711 * mm);
        // G4UnionSolid *unionSolid = new G4UnionSolid("Union", trap, box, nullptr, unionPos);

        // std::vector<G4TwoVector> xtruVertices = {
        //     G4TwoVector(-249.688535823926 * mm, -2092.67262661278 * mm),
        //     G4TwoVector(-659.688533689763 * mm, -2092.64659428002 * mm),
        //     G4TwoVector(-659.491619954808 * mm, 1008.99935688666 * mm),
        //     G4TwoVector(-624.297268814504 * mm, 1219.15023222633 * mm),
        //     G4TwoVector(-251.251278073094 * mm, 3447.75579600066 * mm),
        //     G4TwoVector(598.577583878622 * mm, 3447.70183734512 * mm),
        //     G4TwoVector(750.663203602453 * mm, 3447.69217883377 * mm),
        //     G4TwoVector(750.405939461698 * mm, -604.546168540679 * mm),
        //     G4TwoVector(750.362673186257 * mm, -1286.04595907448 * mm),
        //     G4TwoVector(436.065806982358 * mm, -3162.76081141812 * mm),
        //     G4TwoVector(-249.75647241976 * mm, -3162.76184973231 * mm)};
        // std::vector<G4ExtrudedSolid::ZSection> zSections = {
        //     G4ExtrudedSolid::ZSection(-375 * mm, G4TwoVector(0, 0), 1),
        //     G4ExtrudedSolid::ZSection(375 * mm, G4TwoVector(0, 0), 1)};
        // G4ExtrudedSolid *xtru = new G4ExtrudedSolid("G4ExtrudedSolid", xtruVertices, zSections);

        // G4ThreeVector firstPos(576.9 * mm, -177.6 * mm, -598.8 * mm);
        // G4RotationMatrix firstRot;
        // firstRot.rotateX(0.721829429078283 * deg);
        // firstRot.rotateY(-9.50550937438183 * deg);
        // firstRot.rotateZ(-0.119210810400234 * deg);
        // G4Transform3D transformFirst(firstRot, firstPos);
        // G4VSolid *displacedUnion = new G4DisplacedSolid("DisplacedUnion", unionSolid, transformFirst);

        // G4RotationMatrix rotSubtraction;
        // rotSubtraction.rotateX(90 * deg);
        // G4ThreeVector posSubtraction(0, 75 * mm, 0);
        // G4Transform3D transformSubtraction(rotSubtraction, posSubtraction);
        // G4VSolid *displacedXtru = new G4DisplacedSolid("DisplacedXtru", xtru, transformSubtraction);

        // G4SubtractionSolid *subtractionSolid = new G4SubtractionSolid("TrenchAndWall", displacedUnion, displacedXtru);
        // G4LogicalVolume *subtractionLog = new G4LogicalVolume(subtractionSolid, GetCaloMaterial(Concrete), "TrenchAndWallLog");
        // new G4PVPlacement(nullptr, G4ThreeVector(), subtractionLog, "TrenchAndWallPhys", World_Logical, false, 0, ifcheckOverlaps);
        AHCALTunnelConcreteFastConfig config;
        config.placeConcrete = true;
        config.checkOverlaps = true;

        G4cout << "[Concrete] placement start" << G4endl;

        auto concreteVolumes = PlaceAHCALUpstreamConcreteFast(
            World_Logical,
            GetCaloMaterial(Concrete),
            config
        );

        G4cout << "[Concrete] placement finished: "
            << concreteVolumes.size() << " volumes" << G4endl;
    }

    void DetectorConstruction::ConstructDetectorPackage(G4LogicalVolume *World_Logical)
    {
        // G4double DetectorSizeX = std::max(HcalXsize, std::max(UpstreamSizeX, IntermediateSizeX)) + 500. * mm;
        G4double DetectorSizeX = 1024.20 * mm;
        // G4double DetectorSizeY = std::max(HcalYsize, std::max(UpstreamSizeY, IntermediateSizeY)) + 500. * mm;
        G4double DetectorSizeY = (956.64*mm - HcalYsize/2.)*2.;
        G4double DetectorSizeZ = DetectorPackageZ; 

        auto DetectorPackageSolid = new G4Box("DetectorPackageSolid", DetectorSizeX / 2., DetectorSizeY / 2., DetectorSizeZ / 2.);
        auto DetectorPackageLogical = new G4LogicalVolume(DetectorPackageSolid, GetCaloMaterial(WorldMatIndex), "DetectorPackageLogical");
        auto DetectorPackageRotation = new G4RotationMatrix(DetectorRotation);
        G4cout << "Detector package position: " << Initial_pos << G4endl;
        G4ThreeVector DetectorPackageCenter = Initial_pos + DetectorPackageRotation->inverse() * G4ThreeVector(0.0, 0.0, DetectorSizeZ / 2.);
        G4cout << "Detector package center: " << DetectorPackageCenter << G4endl;
        G4cout << "Detector package rotation: " << DetectorPackageRotation << G4endl;
        new G4PVPlacement(DetectorPackageRotation, DetectorPackageCenter, DetectorPackageLogical, "DetectorPackagePhysical",
                          World_Logical, false, 0, ifcheckOverlaps);
        // DetectorPackageLogical->SetVisAttributes(G4VisAttributes::GetInvisible());

        ConstructUpstreamPackage(DetectorPackageLogical);
        ConstructIntermediatePackage(DetectorPackageLogical);
        ConstructAHCALPackage(DetectorPackageLogical);
    }

    void DetectorConstruction::ConstructUpstreamPackage(G4LogicalVolume *DetectorPackageLogical)
    {
        if (UpstreamSizeX * UpstreamSizeY * UpstreamSizeZ <= 0)
            return;

        G4Box *UpstreamSolid = new G4Box("UpstreamSolid", UpstreamSizeX / 2., UpstreamSizeY / 2., UpstreamSizeZ / 2.);
        G4LogicalVolume *UpstreamLogical = new G4LogicalVolume(UpstreamSolid, GetCaloMaterial(UpstreamMatIndex), "UpstreamLogical");
        new G4PVPlacement(0, G4ThreeVector(0, 0, -UpstreamSizeZ / 2. - 50. * mm),
                          UpstreamLogical, "UpstreamPhysical", DetectorPackageLogical, false, 0, ifcheckOverlaps);
    }

    void DetectorConstruction::ConstructIntermediatePackage(G4LogicalVolume *DetectorPackageLogical)
    {
        if (IntermediateSizeX * IntermediateSizeY * IntermediateSizeZ <= 0)
            return;

        G4Box *IntermediateSolid = new G4Box("IntermediateSolid", IntermediateSizeX / 2., IntermediateSizeY / 2., IntermediateSizeZ / 2.);
        G4LogicalVolume *IntermediateLogical = new G4LogicalVolume(IntermediateSolid, GetCaloMaterial(IntermediateMatIndex), "IntermediateLogical");
        new G4PVPlacement(0, G4ThreeVector(0, 0, IntermediateSizeZ / 2.),
                          IntermediateLogical, "IntermediatePhysical", DetectorPackageLogical, false, 0, ifcheckOverlaps);
    }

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

    void DetectorConstruction::ConstructSDandField()
    {
        // HCAL SD
        if (HcalSensitiveLogical != nullptr)
        {
            if (!fHcalUnitSD.Get())
            {
                G4cout << "Construction /CaloDet/HcalSD" << G4endl;
                HcalUnitSD *hcalunitSD = new HcalUnitSD("/CaloDet/HcalSD");
                fHcalUnitSD.Put(hcalunitSD);
            }
            G4SDManager::GetSDMpointer()->AddNewDetector(fHcalUnitSD.Get());
            SetSensitiveDetector(HcalSensitiveLogical, fHcalUnitSD.Get());
            // std::cout << "HcalSensitiveLogical is set" << std::endl;
        }else{
            throw std::runtime_error("AHCAL not set");
        }
        // HCAL Trigger
        if (HcalVetoThick > 0 && HcalVetoLogical != nullptr)
        {
            if (!fHcalUnitSD.Get())
            {
                G4cout << "Construction /CaloDet/HcalSD" << G4endl;
                HcalUnitSD *hcalunitSD = new HcalUnitSD("/CaloDet/HcalSD");
                fHcalUnitSD.Put(hcalunitSD);
            }
            G4SDManager::GetSDMpointer()->AddNewDetector(fHcalUnitSD.Get());
            SetSensitiveDetector(HcalVetoLogical, fHcalUnitSD.Get());
        } 
        if (DownstreamSizeZ > 0 && DownstreamNum != 0 && HcalDownstreamLogical != nullptr)
        {
            if (!fHcalUnitSD.Get())
            {
                G4cout << "Construction /CaloDet/HcalSD" << G4endl;
                HcalUnitSD *hcalunitSD = new HcalUnitSD("/CaloDet/HcalSD");
                fHcalUnitSD.Put(hcalunitSD);
            }
            G4SDManager::GetSDMpointer()->AddNewDetector(fHcalUnitSD.Get());
            SetSensitiveDetector(HcalDownstreamLogical, fHcalUnitSD.Get());
        }
        // Field
        if (!fFieldMessenger.Get())
        {
            G4ThreeVector fieldValue = G4ThreeVector();
            G4GlobalMagFieldMessenger *msg = new G4GlobalMagFieldMessenger(fieldValue);
            msg->SetVerboseLevel(1);
            G4AutoDelete::Register(msg);
            fFieldMessenger.Put(msg);
        }
    }

    void DetectorConstruction::ResetCaloLogical()
    {
        HcalUnitLogical = nullptr;
        HcalSensitiveLogical = nullptr;
        HcalVetoLogical = nullptr;
        HcalDownstreamLogical = nullptr;
    }

    void DetectorConstruction::SetHcalCellNumberX(G4int fHcalCellX)
    {
        HcalCellNumberX = fHcalCellX;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetHcalCellNumberY(G4int fHcalCellY)
    {
        HcalCellNumberY = fHcalCellY;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetHcalLayerNumber(G4int fHcalLayer)
    {
        HcalLayerNumber = fHcalLayer;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetHcalSensitiveThick(G4double hcalSensitiveThick)
    {
        HcalUnitParameter.SensitiveLength = hcalSensitiveThick;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetHcalPassiveThick(G4double hcalPassiveThick)
    {
        HcalUnitParameter.PassiveSideThick = hcalPassiveThick;
        HcalUnitParameter.PassiveCoverThick = hcalPassiveThick;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetHcalAbsThick(G4double hcalabsThick)
    {
        HcalAbsorberThick = hcalabsThick;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetUpstreamObjThick(G4double fUpThick)
    {
        UpstreamSizeZ = fUpThick;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetIntermediateObjThick(G4double fInterThick)
    {
        IntermediateSizeZ = fInterThick;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetHcalStepTimeLimit(G4double fTime)
    {
        HcalStepTimeLimit = fTime;
    }

    void DetectorConstruction::SetConcrete(G4bool fConcrete)
    {
        ifConstructConcrete = fConcrete;
        ResetCaloLogical();
        G4RunManager::GetRunManager()->ReinitializeGeometry();
    }

    void DetectorConstruction::SetCaloLogicalVolume(G4LogicalVolume *&myCaloLogical, G4LogicalVolume *fCaloLogical)
    {
        if (&myCaloLogical == &HcalUnitLogical)
            HcalUnitLogical = fCaloLogical;
        else if (&myCaloLogical == &HcalSensitiveLogical)
            HcalSensitiveLogical = fCaloLogical;
    }
}