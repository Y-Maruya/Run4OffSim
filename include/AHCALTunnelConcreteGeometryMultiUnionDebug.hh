#ifndef AHCAL_TUNNEL_CONCRETE_GEOMETRY_MULTIUNION_DEBUG_HH
#define AHCAL_TUNNEL_CONCRETE_GEOMETRY_MULTIUNION_DEBUG_HH 1

#include "AHCALTunnelConcreteGeometryFast.hh"

#if !defined(AHCAL_TUNNEL_CONCRETE_FAST_API_VERSION) || \
    AHCAL_TUNNEL_CONCRETE_FAST_API_VERSION != 11
#error "AHCALTunnelConcreteGeometryMultiUnionDebug.hh requires AHCALTunnelConcreteGeometryFast.hh API version 11; replace all three tunnel-concrete headers together"
#endif

#include "G4Colour.hh"
#include "G4ExtrudedSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4MultiUnion.hh"
#include "G4PVPlacement.hh"
#include "G4Transform3D.hh"
#include "G4TwoVector.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VisAttributes.hh"

#include <cstddef>
#include <string>
#include <vector>

namespace SimCalModule
{

enum class AHCALTunnelConcreteMultiUnionMode
{
    // One voxelized G4MultiUnion physical volume.  Use for production.
    Simulation,

    // The G4MultiUnion itself is not placed.  Its constituent solids are
    // retrieved with GetSolid()/GetTransformation() and placed separately.
    // Use only for OpenGL/GDML/TGeo geometry inspection.
    DisplayComponents
};

struct AHCALTunnelConcreteMultiUnionConfig
{
    AHCALTunnelConcreteMultiUnionMode mode =
        AHCALTunnelConcreteMultiUnionMode::Simulation;
    // Enable explicitly for a dedicated geometry-validation run only.
    G4bool checkSimulationOverlap = false;
    G4bool colourDisplayComponents = true;
};

namespace AHCALTunnelConcreteMultiUnionDetail
{

inline void AddPolygonSet(
    G4MultiUnion* multiUnion,
    const AHCALTunnelConcretePrimitiveData::PolygonSetView& polygonSet,
    const std::vector<G4ExtrudedSolid::ZSection>& sections,
    const std::string& prefix)
{
    const auto polygons =
        AHCALTunnelConcreteFastDetail::MakeSimplePolygons(polygonSet);
    for (std::size_t i = 0; i < polygons.size(); ++i) {
        auto* solid = new G4ExtrudedSolid(
            prefix + "_Solid_" + std::to_string(i),
            polygons[i],
            sections);

        // All component coordinates use the same local primitive frame:
        // (CAD X, CAD Z, -CAD Y), centred at CAD Y=-480000 mm.
        G4Transform3D identity =
            G4Transform3D(G4RotationMatrix(), G4ThreeVector());
        multiUnion->AddNode(*solid, identity);
    }
}

inline G4MultiUnion* BuildConcreteMultiUnion(const G4bool voxelize)
{
    auto* multiUnion = new G4MultiUnion(
        "Fast_TI12_UJ12_Concrete_MultiUnion");

    AddPolygonSet(
        multiUnion,
        AHCALTunnelConcretePrimitiveData::TI12WallPolygons(),
        AHCALTunnelConcreteFastDetail::TI12Sections(),
        "MU_TI12_Wall");
    AddPolygonSet(
        multiUnion,
        AHCALTunnelConcretePrimitiveData::TI12LowerLeftWallPolygons(),
        AHCALTunnelConcreteFastDetail::TI12Sections(),
        "MU_TI12_LowerLeftWall");
    AddPolygonSet(
        multiUnion,
        AHCALTunnelConcretePrimitiveData::TI12FloorPolygons(),
        AHCALTunnelConcreteFastDetail::TI12Sections(),
        "MU_TI12_Floor");
    AddPolygonSet(
        multiUnion,
        AHCALTunnelConcretePrimitiveData::TI12UJ12OverlapPolygons(),
        AHCALTunnelConcreteFastDetail::ConnectionSections(),
        "MU_TI12_UJ12_Connection");
    AddPolygonSet(
        multiUnion,
        AHCALTunnelConcretePrimitiveData::UJ12Polygons(),
        AHCALTunnelConcreteFastDetail::UJ12Sections(),
        "MU_UJ12");

    // Voxelization is required when the MultiUnion is placed for tracking.
    // It is deliberately skipped in DisplayComponents mode: the MultiUnion
    // itself is not placed there, and voxelizing the complex component set can
    // dominate /run/initialize without improving the displayed geometry.
    if (voxelize) {
        multiUnion->Voxelize();
    }
    return multiUnion;
}

inline G4Transform3D MultiUnionToFaserTransform()
{
    using namespace AHCALTunnelConcreteFastDetail;
    const G4ThreeVector primitiveOriginCad(
        0.0, -480000.0 * mm, 0.0);
    return G4Transform3D(
        PrimitiveToFaserRotation(),
        CadToFaserPoint(primitiveOriginCad));
}

inline G4VisAttributes* ComponentVisAttributes(
    const G4int index,
    const G4int ti12Count,
    const G4int connectionCount)
{
    G4Colour colour;
    if (index < ti12Count) {
        colour = G4Colour(0.55, 0.55, 0.55, 0.75);
    } else if (index < ti12Count + connectionCount) {
        colour = G4Colour(0.95, 0.55, 0.10, 0.80);
    } else {
        colour = G4Colour(0.20, 0.50, 0.90, 0.75);
    }
    auto* attributes = new G4VisAttributes(colour);
    attributes->SetForceSolid(true);
    return attributes;
}

// G4MultiUnion::GetTransformation() returns a reference in current Geant4,
// while some older interfaces/wrappers return a pointer.  These overloads
// keep the display code source-compatible with both forms.
inline const G4Transform3D& TransformValue(
    const G4Transform3D& transform)
{
    return transform;
}

inline const G4Transform3D& TransformValue(
    const G4Transform3D* transform)
{
    return *transform;
}

inline std::vector<G4VPhysicalVolume*> PlaceMultiUnionForSimulation(
    G4MultiUnion* multiUnion,
    G4LogicalVolume* worldLogical,
    G4Material* concreteMaterial,
    const G4bool checkOverlap)
{
    std::vector<G4VPhysicalVolume*> placements;
    auto* logical = new G4LogicalVolume(
        multiUnion,
        concreteMaterial,
        "Fast_TI12_UJ12_MultiUnion_Logical");
    placements.push_back(new G4PVPlacement(
        MultiUnionToFaserTransform(),
        logical,
        "Fast_TI12_UJ12_MultiUnion_Physical",
        worldLogical,
        false,
        0,
        checkOverlap));
    return placements;
}

inline std::vector<G4VPhysicalVolume*> PlaceComponentsForDisplay(
    G4MultiUnion* multiUnion,
    G4LogicalVolume* worldLogical,
    G4Material* concreteMaterial,
    const G4bool colourComponents)
{
    std::vector<G4VPhysicalVolume*> placements;
    const G4Transform3D multiUnionToWorld = MultiUnionToFaserTransform();
    const G4int ti12WallCount = static_cast<G4int>(
        AHCALTunnelConcreteFastDetail::MakeSimplePolygons(
            AHCALTunnelConcretePrimitiveData::TI12WallPolygons()).size());
    const G4int ti12FloorCount = static_cast<G4int>(
        AHCALTunnelConcreteFastDetail::MakeSimplePolygons(
            AHCALTunnelConcretePrimitiveData::TI12FloorPolygons()).size());
    const G4int ti12LowerLeftWallCount = static_cast<G4int>(
        AHCALTunnelConcreteFastDetail::MakeSimplePolygons(
            AHCALTunnelConcretePrimitiveData::
                TI12LowerLeftWallPolygons()).size());
    const G4int ti12Count =
        ti12WallCount + ti12LowerLeftWallCount + ti12FloorCount;
    const G4int connectionCount = static_cast<G4int>(
        AHCALTunnelConcreteFastDetail::MakeSimplePolygons(
            AHCALTunnelConcretePrimitiveData::
                TI12UJ12OverlapPolygons()).size());

    // The MultiUnion is deliberately NOT placed in this mode.  Only the same
    // constituent solids are placed, which produces standard xtru/physvol
    // GDML that ROOT TGeo can import.
    for (G4int i = 0; i < multiUnion->GetNumberOfSolids(); ++i) {
        G4VSolid* solid = multiUnion->GetSolid(i);
        const G4Transform3D& nodeTransform =
            TransformValue(multiUnion->GetTransformation(i));

        const std::string suffix = std::to_string(i);
        auto* logical = new G4LogicalVolume(
            solid,
            concreteMaterial,
            "DebugConcrete_Logical_" + suffix);
        if (colourComponents) {
            logical->SetVisAttributes(ComponentVisAttributes(
                i, ti12Count, connectionCount));
        }

        placements.push_back(new G4PVPlacement(
            multiUnionToWorld * nodeTransform,
            logical,
            "DebugConcrete_Physical_" + suffix,
            worldLogical,
            false,
            i,
            false));
    }
    return placements;
}

} // namespace AHCALTunnelConcreteMultiUnionDetail

inline std::vector<G4VPhysicalVolume*>
PlaceAHCALUpstreamConcreteMultiUnion(
    G4LogicalVolume* worldLogical,
    G4Material* concreteMaterial,
    const AHCALTunnelConcreteMultiUnionConfig& config = {})
{
    using namespace AHCALTunnelConcreteMultiUnionDetail;

    const G4bool simulationMode =
        config.mode == AHCALTunnelConcreteMultiUnionMode::Simulation;
    G4MultiUnion* multiUnion = BuildConcreteMultiUnion(simulationMode);
    if (simulationMode) {
        return PlaceMultiUnionForSimulation(
            multiUnion,
            worldLogical,
            concreteMaterial,
            config.checkSimulationOverlap);
    }
    return PlaceComponentsForDisplay(
        multiUnion,
        worldLogical,
        concreteMaterial,
        config.colourDisplayComponents);
}

} // namespace SimCalModule

#endif
