#include "DetectorConstruction.hh"
#include "DetectorMessenger.hh"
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
    DetectorConstruction::DetectorConstruction()
        : G4VUserDetectorConstruction(), ifcheckOverlaps(true), ifConstructConcrete(false), DetectorRotation()
    {
        HcalUnitLogical = nullptr;
        HcalSensitiveLogical = nullptr;
        HcalVetoLogical = nullptr;
        HcalDownstreamLogical = nullptr;
        fHcalUnitSD.Put(0);
        fMDTSD.Put(0);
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

        G4double HalfCubicWorld = run4Enabled_ ? std::max(5*m, ahcalConfig_.totalLength()+muonConfig_.gapFromAHCAL+muonConfig_.totalLength()+1*m) : 5*m;
        G4Box *World_Solid = new G4Box("World_Solid", HalfCubicWorld, HalfCubicWorld, HalfCubicWorld + 8 * m);
        G4LogicalVolume *World_Logical = new G4LogicalVolume(World_Solid, GetCaloMaterial(WorldMatIndex), "World_Logical");
        G4VPhysicalVolume *World_Physical = new G4PVPlacement(0, G4ThreeVector(), World_Logical, "World_Physical", 0, false, 0, ifcheckOverlaps);

        if (ifConstructConcrete)
            ConstructConcrete(World_Logical);
        if (run4Enabled_) ConstructRun4(World_Logical);
        else ConstructDetectorPackage(World_Logical);
        World_Logical->SetVisAttributes(G4VisAttributes::GetInvisible());

        return World_Physical;
    }

    void DetectorConstruction::ConstructRun4(G4LogicalVolume* world)
    {
        const double ahcalLength = ahcalConfig_.totalLength();
        const double muonFront = ahcalLength + muonConfig_.gapFromAHCAL;
        const double length = muonEnabled_ ? muonFront + muonConfig_.totalLength() : ahcalLength;
        const double halfX = std::max(ahcalConfig_.sizeX/2,muonEnabled_ ? muonConfig_.magnetHalfExtent+20*mm : 0.0)+100*mm;
        const double halfY = std::max(ahcalConfig_.sizeY/2,muonEnabled_ ? muonConfig_.magnetHalfExtent+100*mm : 0.0)+100*mm;
        auto assembly = new G4LogicalVolume(new G4Box("Run4AssemblySolid",halfX,halfY,length+100*mm),
                                             GetCaloMaterial(WorldMatIndex),"Run4AssemblyLV");
        const auto localToWorld = Run4LocalToWorld();
        // G4PVPlacement's rotation pointer describes the placed frame, as in FASER.
        // Its inverse maps detector-local coordinates into world coordinates.
        auto placementRotation = new G4RotationMatrix(localToWorld.inverse());
        new G4PVPlacement(placementRotation,run4Origin_,assembly,"Run4AssemblyPV",world,false,0,ifcheckOverlaps);
        run4AHCAL_ = std::make_unique<AHCAL>(ahcalConfig_);
        run4AHCAL_->Construct(assembly,0,GetCaloMaterial(PlasticSciHCAL),GetCaloMaterial(Steel),
                              GetCaloMaterial(FR4),GetCaloMaterial(ESR),ifcheckOverlaps);
        if (muonEnabled_) {
            run4Muon_ = std::make_unique<MuonSpectrometer>(muonConfig_);
            run4Muon_->Construct(assembly,muonFront,ifcheckOverlaps);
            MuonFieldGeometry geometry;
            geometry.magnitudeTesla=muonConfig_.fieldMagnitude/tesla;
            geometry.magnetLengthMm=muonConfig_.magnetLength/mm;
            geometry.magnetHalfExtentMm=muonConfig_.magnetHalfExtent/mm;
            geometry.slitHalfWidthMm=muonConfig_.slitHalfWidth/mm;
            geometry.slitHalfHeightMm=muonConfig_.slitHalfHeight/mm;
            geometry.slitPositionYMm=muonConfig_.slitPositionY/mm;
            for (double center : run4Muon_->MagnetCenters()) geometry.magnetCentersMm.push_back(center/mm);
            run4FieldModel_ = MuonFieldModel(geometry);
        } else run4Muon_.reset();
        const auto firstLayer = ahcalConfig_.layer(0);
        G4cout << "[Run4] AHCAL layers=" << ahcalConfig_.nLayers
               << " size=" << ahcalConfig_.sizeX/mm << "x" << ahcalConfig_.sizeY/mm
               << " mm cellSize=" << ahcalConfig_.cellSizeX/mm << "x" << ahcalConfig_.cellSizeY/mm
               << " mm cells=" << ahcalConfig_.nCellsX() << "x" << ahcalConfig_.nCellsY()
               << " layer0 absorber/scint=" << firstLayer.absorberThickness/mm << "/"
               << firstLayer.scintillatorThickness/mm << " mm pitch=" << ahcalConfig_.layerPitch(0)/mm
               << " mm layer0Absorber=" << (ahcalConfig_.layer0Absorber ? "true" : "false")
               << " length=" << ahcalLength/mm << " mm localFaces=[0," << ahcalLength/mm << "] mm" << G4endl;
        G4cout << "[Run4] assembly world origin=" << run4Origin_/mm
               << " tiltY=" << run4TiltY_/deg << " deg" << G4endl;
        if (run4Muon_) {
            G4cout << "[Run4] MDT local front=" << muonFront/mm
                   << " mm length=" << run4Muon_->GetTotalLength()/mm << " mm" << G4endl;
            for (size_t i=0; i<run4Muon_->StationCenters().size(); ++i) {
                const double z = run4Muon_->StationCenters()[i];
                G4cout << "[Run4] station " << i << " localZ=" << z/mm
                       << " mm world=" << (run4Origin_+localToWorld*G4ThreeVector(0,0,z))/mm << G4endl;
            }
            for (size_t i=0; i<run4Muon_->MagnetCenters().size(); ++i) {
                const double z = run4Muon_->MagnetCenters()[i];
                G4cout << "[Run4] magnet " << i << " localZ=" << z/mm
                       << " mm world=" << (run4Origin_+localToWorld*G4ThreeVector(0,0,z))/mm << G4endl;
            }
        }
    }

    G4RotationMatrix DetectorConstruction::Run4LocalToWorld() const {
        G4RotationMatrix placementRotation;
        placementRotation.rotateY(run4TiltY_);
        return placementRotation.inverse();
    }

    void DetectorConstruction::NotifyGeometryChanged() {
        if (auto run = G4RunManager::GetRunManager()) run->ReinitializeGeometry();
    }

    std::string DetectorConstruction::GeometryJSON() const {
        std::ostringstream out;
        out << std::setprecision(17);
        if (!run4Enabled_) {
            out << "{\"mode\":\"legacy\",\"nLayers\":" << HcalLayerNumber
                << ",\"nCellsX\":" << HcalCellNumberX << ",\"nCellsY\":" << HcalCellNumberY
                << ",\"cellSizeX_mm\":" << HcalUnitParameter.SensitiveX/mm
                << ",\"cellSizeY_mm\":" << HcalUnitParameter.SensitiveY/mm
                << ",\"absorberSizeX_mm\":" << HcalXsize/mm
                << ",\"absorberSizeY_mm\":" << HcalYsize/mm
                << ",\"scintillatorThickness_mm\":" << HcalUnitParameter.SensitiveLength/mm
                << ",\"absorberThickness_mm\":" << HcalAbsorberThick/mm
                << ",\"pcbThickness_mm\":" << HcalPCBThick/mm
                << ",\"coverThickness_mm\":" << HcalUnitParameter.PassiveCoverThick/mm
                << ",\"innerAbsorberThickness_mm\":" << HcalAbsorberInSensitiveThick/mm
                << ",\"layerGap_mm\":" << HcalPCB_Abs_gap/mm
                << ",\"vetoThickness_mm\":" << HcalVetoThick/mm
                << ",\"vetoGap_mm\":" << HcalVetoGap/mm
                << ",\"firstCoverWorld_mm\":[" << firstCover.x()/mm << "," << firstCover.y()/mm << "," << firstCover.z()/mm << "]"
                << ",\"lastCoverWorld_mm\":[" << lastCover.x()/mm << "," << lastCover.y()/mm << "," << lastCover.z()/mm << "]}";
            return out.str();
        }
        out << "{\"mode\":\"run4\",\"units\":\"mm,tesla,ns,MeV\",\"nLayers\":" << ahcalConfig_.nLayers
            << ",\"sizeX_mm\":" << ahcalConfig_.sizeX/mm << ",\"sizeY_mm\":" << ahcalConfig_.sizeY/mm
            << ",\"cellSizeX_mm\":" << ahcalConfig_.cellSizeX/mm << ",\"cellSizeY_mm\":" << ahcalConfig_.cellSizeY/mm
            << ",\"nCellsX\":" << ahcalConfig_.nCellsX() << ",\"nCellsY\":" << ahcalConfig_.nCellsY()
            << ",\"scintillatorThickness_mm\":" << ahcalConfig_.uniformLayer.scintillatorThickness/mm
            << ",\"absorberThickness_mm\":" << ahcalConfig_.uniformLayer.absorberThickness/mm
            << ",\"layer0Absorber\":" << (ahcalConfig_.layer0Absorber ? "true" : "false")
            << ",\"pcbThickness_mm\":" << ahcalConfig_.uniformLayer.pcbThickness/mm
            << ",\"coverThickness_mm\":" << ahcalConfig_.uniformLayer.coverThickness/mm
            << ",\"layerGap_mm\":" << ahcalConfig_.uniformLayer.gap/mm
            << ",\"ahcalUpstreamFace_mm\":0,\"ahcalDownstreamFace_mm\":" << ahcalConfig_.totalLength()/mm
            << ",\"assemblyOrigin_mm\":[" << run4Origin_.x()/mm << "," << run4Origin_.y()/mm << "," << run4Origin_.z()/mm << "]"
            << ",\"assemblyTiltY_rad\":" << run4TiltY_;
        const auto localToWorld = Run4LocalToWorld();
        out << ",\"assemblyLocalToWorld\":[" << localToWorld.xx() << "," << localToWorld.xy() << "," << localToWorld.xz()
            << "," << localToWorld.yx() << "," << localToWorld.yy() << "," << localToWorld.yz()
            << "," << localToWorld.zx() << "," << localToWorld.zy() << "," << localToWorld.zz() << "]"
            << ",\"muonEnabled\":" << (muonEnabled_ ? "true" : "false");
        out << ",\"layers\":[";
        for (int i=0;i<ahcalConfig_.nLayers;++i) {
            const auto l=ahcalConfig_.layer(i);
            out << (i ? "," : "") << "{\"absorber_mm\":" << l.absorberThickness/mm
                << ",\"scintillator_mm\":" << l.scintillatorThickness/mm
                << ",\"pcb_mm\":" << l.pcbThickness/mm
                << ",\"cover_mm\":" << l.coverThickness/mm
                << ",\"gap_mm\":" << l.gap/mm
                << ",\"active\":" << (l.active ? "true" : "false") << "}";
        }
        out << "]";
        if (muonEnabled_) {
            out << ",\"muonFront_mm\":" << (ahcalConfig_.totalLength()+muonConfig_.gapFromAHCAL)/mm
                << ",\"fieldTesla\":" << muonConfig_.fieldMagnitude/tesla
                << ",\"magnetLength_mm\":" << muonConfig_.magnetLength/mm
                << ",\"magnetHalfExtent_mm\":" << muonConfig_.magnetHalfExtent/mm
                << ",\"slitHalfWidth_mm\":" << muonConfig_.slitHalfWidth/mm
                << ",\"slitHalfHeight_mm\":" << muonConfig_.slitHalfHeight/mm
                << ",\"slitPositionY_mm\":" << muonConfig_.slitPositionY/mm
                << ",\"nStations\":" << muonConfig_.nStations
                << ",\"nTubeLayers\":" << muonConfig_.nLayers
                << ",\"nTubesPerLayer\":" << muonConfig_.nTubesPerLayer
                << ",\"tubeOuterDiameter_mm\":" << muonConfig_.tubeOuterDiameter/mm
                << ",\"tubeWallThickness_mm\":" << muonConfig_.tubeWallThickness/mm
                << ",\"tubeLength_mm\":" << muonConfig_.tubeLength/mm
                << ",\"endplateThickness_mm\":" << muonConfig_.endplateThickness/mm
                << ",\"gapBeforeMagnet_mm\":" << muonConfig_.gapBeforeMagnet/mm
                << ",\"gapAfterMagnet_mm\":" << muonConfig_.gapAfterMagnet/mm
                << ",\"gapFromAHCAL_mm\":" << muonConfig_.gapFromAHCAL/mm
                << ",\"driftVelocity_mm_per_ns\":" << muonConfig_.driftVelocity/(mm/ns)
                << ",\"driftResolution_mm\":" << muonConfig_.driftResolution/mm
                << ",\"stationCenters_mm\":[";
            if (run4Muon_) for (size_t i=0;i<run4Muon_->StationCenters().size();++i) out << (i?",":"") << run4Muon_->StationCenters()[i]/mm;
            out << "],\"magnetCenters_mm\":[";
            if (run4Muon_) for (size_t i=0;i<run4Muon_->MagnetCenters().size();++i) out << (i?",":"") << run4Muon_->MagnetCenters()[i]/mm;
            out << "]";
        }
        out << "}";
        return out.str();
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

    void DetectorConstruction::ConstructSDandField()
    {
        if (run4Enabled_) {
            if (!fHcalUnitSD.Get()) fHcalUnitSD.Put(new HcalUnitSD("/CaloDet/HcalSD"));
            G4SDManager::GetSDMpointer()->AddNewDetector(fHcalUnitSD.Get());
            for (auto* lv : run4AHCAL_->SensitiveVolumes()) SetSensitiveDetector(lv,fHcalUnitSD.Get());
            if (run4Muon_) {
                if (!fMDTSD.Get()) fMDTSD.Put(new MDTSD("/Run4/MDTSD",muonConfig_));
                G4SDManager::GetSDMpointer()->AddNewDetector(fMDTSD.Get());
                SetSensitiveDetector(run4Muon_->GasVolume(),fMDTSD.Get());
                auto* field = new Run4Geant4Field(run4FieldModel_,Run4LocalToWorld(),run4Origin_);
                auto* manager = new G4FieldManager(field);
                manager->CreateChordFinder(field);
                run4Muon_->MagnetVolume()->SetFieldManager(manager,true);
            }
            return;
        }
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