#ifndef AHCAL_TUNNEL_CONCRETE_GEOMETRY_FAST_HH
#define AHCAL_TUNNEL_CONCRETE_GEOMETRY_FAST_HH 1

#include "AHCALTunnelConcretePrimitiveData.hh"

#if !defined(AHCAL_TUNNEL_CONCRETE_PRIMITIVE_DATA_API_VERSION) || \
    AHCAL_TUNNEL_CONCRETE_PRIMITIVE_DATA_API_VERSION != 10
#error "AHCALTunnelConcreteGeometryFast.hh requires AHCALTunnelConcretePrimitiveData.hh API version 10; replace both headers together"
#endif
#if !defined(AHCAL_TUNNEL_CONCRETE_PRIMITIVE_DATA_REVISION) || \
    AHCAL_TUNNEL_CONCRETE_PRIMITIVE_DATA_REVISION != 2026081207
#error "AHCALTunnelConcreteGeometryFast.hh requires the 2026081207 primitive data revision; replace both headers together"
#endif

#define AHCAL_TUNNEL_CONCRETE_FAST_API_VERSION 11
#define AHCAL_TUNNEL_CONCRETE_FAST_DELIVERY_REVISION 2026081207

#include "G4ExtrudedSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4PVPlacement.hh"
#include "G4RotationMatrix.hh"
#include "G4SubtractionSolid.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4Transform3D.hh"
#include "G4TwoVector.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VSolid.hh"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace SimCalModule
{

struct AHCALTunnelConcreteFastConfig
{
    G4bool placeConcrete = true;
    // Apply the exact 11-vertex trench cutout from FaserNu4.gdml to the
    // CAD-based concrete.  The CAD geometry remains the base geometry.
    G4bool applyFaserNuTrenchCutout = true;
    // Add concrete outside the CAD TI12 envelope.  The outer rectangle is
    // defined in FASER world X/Y by the AHCAL edges plus exteriorMargin.
    G4bool placeTI12ExteriorFill = true;
    G4bool placeConnectionExteriorFill = true;
    G4bool placeUJ12ExteriorFill = true;
    // Defaults: current AHCAL transverse footprint used by this study.
    G4double ahcalWorldMinX = 0.0 * mm;
    G4double ahcalWorldMaxX = 1200.0 * mm;
    G4double ahcalWorldMinY = -200.0 * mm;
    G4double ahcalWorldMaxY = 800.0 * mm;
    G4double exteriorMargin = 1400.0 * mm;
    // Enable explicitly for a dedicated geometry-validation run only.
    G4bool checkOverlaps = false;
};

namespace AHCALTunnelConcreteFastDetail
{

// Rigid CAD -> FASER registration obtained only from corresponding trench
// vertices in TI12Outer.step and FaserNu4.gdml.  Maximum residual: 1.5e-5 mm.
inline G4RotationMatrix CadToFaserRotation()
{
    const G4ThreeVector xAxis(
         0.9999999999985338,
         8.082661778352132e-7,
         1.509877269009138e-6);
    const G4ThreeVector yAxis(
         1.519810813922541e-6,
        -0.01243436016843414,
        -0.9999226903540552);
    const G4ThreeVector zAxis(
        -7.894293332875627e-7,
         0.9999226903548835,
        -0.01243436016964409);

    G4RotationMatrix rotation;
    rotation.rotateAxes(xAxis, yAxis, zAxis);
    return rotation;
}

inline G4ThreeVector CadToFaserTranslation()
{
    return G4ThreeVector(
             0.503625279584071 * mm,
           -35.57324975641001 * mm,
       -477756.2425099041 * mm);
}

inline G4ThreeVector CadToFaserPoint(const G4ThreeVector& cadPoint)
{
    return CadToFaserRotation() * cadPoint + CadToFaserTranslation();
}

// Primitive coordinates are (CAD X, CAD Z, -CAD Y).
inline G4RotationMatrix PrimitiveToFaserRotation()
{
    G4RotationMatrix primitiveToCad;
    primitiveToCad.rotateX(90.0 * deg);
    return CadToFaserRotation() * primitiveToCad;
}

inline std::vector<G4ExtrudedSolid::ZSection> TI12Sections()
{
    // The CAD base profile is sampled at s=481700 mm, downstream of the
    // FaserNu opening.  Its main floor plane was fitted directly to 86 CAD
    // vertices (maximum residual 3.3e-4 mm).  These section offsets preserve
    // that same plane over the full TI12 approximation.
    const G4double referenceS = 480000.0 * mm;
    const G4double profileS = 481700.0 * mm;
    const G4double profileZ = profileS - referenceS;
    const G4double floorSlopeX = -0.017165987666102493;
    const G4double floorSlopeZ = -0.10249140697636129;
    const G4double joinStartS = 482362.934274 * mm;
    const G4double finalFraction =
        (joinStartS - profileS) / (1000.0 * mm);
    const auto offset = [profileZ, floorSlopeX, floorSlopeZ](
        const G4double z,
        const G4double x) {
        return G4TwoVector(
            x,
            floorSlopeZ * (z - profileZ) + floorSlopeX * x);
    };
    const G4double z0 = 474553.502398 * mm - referenceS;
    const G4double z1 = 477700.0 * mm - referenceS;
    const G4double z2 = 479200.0 * mm - referenceS;
    const G4double z3 = profileZ;
    const G4double z4 = joinStartS - referenceS;
    const G4double x0 = -1196.92 * mm;
    const G4double x1 = -670.12 * mm;
    const G4double x2 = -418.66 * mm;
    const G4double x3 = 0.0 * mm;
    const G4double x4 = finalFraction * 167.60 * mm;
    return {
        G4ExtrudedSolid::ZSection(z0, offset(z0, x0), 1.0),
        G4ExtrudedSolid::ZSection(z1, offset(z1, x1), 1.0),
        G4ExtrudedSolid::ZSection(z2, offset(z2, x2), 1.0),
        G4ExtrudedSolid::ZSection(z3, offset(z3, x3), 1.0),
        G4ExtrudedSolid::ZSection(z4, offset(z4, x4), 1.0)
    };
}

inline std::vector<G4ExtrudedSolid::ZSection> ConnectionSections()
{
    // UJ12 starts while the TI12 structure is still present.  This short
    // interval contains their precomputed 2D union, so the neighboring Geant4
    // volumes do not overlap.
    const G4double referenceS = 480000.0 * mm;
    const G4double s0 = 482362.934274 * mm;
    const G4double s1 = 482780.229069 * mm;
    const G4double mid = 0.5 * (s0 + s1);
    const G4double slopeX = 0.14397;
    const G4double slopeZ = -0.02147;
    const auto offset = [mid, slopeX, slopeZ](const G4double s) {
        const G4double ds = s - mid;
        return G4TwoVector(slopeX * ds, slopeZ * ds);
    };
    return {
        G4ExtrudedSolid::ZSection(
            s0 - referenceS, offset(s0), 1.0),
        G4ExtrudedSolid::ZSection(
            s1 - referenceS, offset(s1), 1.0)
    };
}

inline std::vector<G4ExtrudedSolid::ZSection> UJ12Sections()
{
    // Extend UJ12 from the existing AHCAL-front reference through the full
    // AHCALsimple.step longitudinal length, then retain only 1 m behind the
    // AHCAL.  No UJ12 geometry is generated farther downstream.
    const G4double referenceS = 480000.0 * mm;
    const G4double profileReferenceS = 483500.0 * mm;
    const G4double s0 = 482780.229069 * mm;
    const G4double ahcalFrontS = 484087.302136 * mm;
    const G4double ahcalLength = 1663.50 * mm;
    const G4double downstreamMargin = 1000.0 * mm;
    const G4double s1 =
        ahcalFrontS + ahcalLength + downstreamMargin;
    const auto offset = [profileReferenceS](const G4double s) {
        const G4double ds = s - profileReferenceS;
        return G4TwoVector(0.12044 * ds, -0.012058 * ds);
    };
    return {
        G4ExtrudedSolid::ZSection(
            s0 - referenceS, offset(s0), 1.0),
        G4ExtrudedSolid::ZSection(
            profileReferenceS - referenceS,
            G4TwoVector(0.0, 0.0), 1.0),
        G4ExtrudedSolid::ZSection(
            s1 - referenceS, offset(s1), 1.0)
    };
}

inline G4TwoVector WorldAlignedExteriorOffset(
    const G4double z,
    const G4double referenceZ)
{
    // Cancel the transverse drift introduced by PrimitiveToFaserRotation().
    // An outer-rectangle vertex therefore keeps constant FASER world X/Y as
    // the extrusion advances in Z; it does not climb with the tunnel floor.
    const G4double dxDz = 1.50999401e-6;
    const G4double dyDz = -0.0124353215;
    const G4double dz = z - referenceZ;
    return G4TwoVector(dxDz * dz, dyDz * dz);
}

inline std::vector<G4ExtrudedSolid::ZSection> TI12ExteriorSections()
{
    const G4double referenceS = 480000.0 * mm;
    const G4double profileZ = 481700.0 * mm - referenceS;
    const std::vector<G4double> zValues = {
        474553.502398 * mm - referenceS,
        477700.0 * mm - referenceS,
        479200.0 * mm - referenceS,
        profileZ,
        482362.934274 * mm - referenceS
    };
    std::vector<G4ExtrudedSolid::ZSection> sections;
    sections.reserve(zValues.size());
    for (const G4double z : zValues) {
        sections.emplace_back(
            z, WorldAlignedExteriorOffset(z, profileZ), 1.0);
    }
    return sections;
}

inline std::vector<G4ExtrudedSolid::ZSection> UJ12ExteriorSections()
{
    const G4double referenceS = 480000.0 * mm;
    const G4double profileZ = 483500.0 * mm - referenceS;
    const G4double s0 = 482780.229069 * mm;
    const G4double s1 =
        (484087.302136 + 1663.50 + 1000.0) * mm;
    const std::vector<G4double> zValues = {
        s0 - referenceS,
        profileZ,
        s1 - referenceS
    };
    std::vector<G4ExtrudedSolid::ZSection> sections;
    sections.reserve(zValues.size());
    for (const G4double z : zValues) {
        sections.emplace_back(
            z, WorldAlignedExteriorOffset(z, profileZ), 1.0);
    }
    return sections;
}

inline std::vector<G4ExtrudedSolid::ZSection> ConnectionExteriorSections()
{
    const G4double referenceS = 480000.0 * mm;
    const G4double s0 = 482362.934274 * mm;
    const G4double s1 = 482780.229069 * mm;
    const G4double profileS = 0.5 * (s0 + s1);
    const G4double profileZ = profileS - referenceS;
    const std::vector<G4double> zValues = {
        s0 - referenceS,
        s1 - referenceS
    };
    std::vector<G4ExtrudedSolid::ZSection> sections;
    sections.reserve(zValues.size());
    for (const G4double z : zValues) {
        sections.emplace_back(
            z, WorldAlignedExteriorOffset(z, profileZ), 1.0);
    }
    return sections;
}

inline G4bool SamePolygonVertex(
    const G4TwoVector& first,
    const G4TwoVector& second)
{
    return first.x() == second.x() && first.y() == second.y();
}

inline G4double AbsolutePolygonArea(
    const std::vector<G4TwoVector>& polygon)
{
    G4double twiceArea = 0.0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const G4TwoVector& first = polygon[i];
        const G4TwoVector& second = polygon[(i + 1) % polygon.size()];
        twiceArea += first.x() * second.y() - second.x() * first.y();
    }
    return 0.5 * (twiceArea >= 0.0 ? twiceArea : -twiceArea);
}

// A few CAD-union contours are weakly simple: two otherwise independent
// loops touch at exactly one vertex, so that vertex occurs twice in the input
// contour.  G4ExtrudedSolid requires a simple polygon and its triangulator can
// spend a very long time on such a contour.  Split at the repeated vertex.
// The resulting simple polygons have exactly the same geometric union.
inline void SplitAtRepeatedVertex(
    const std::vector<G4TwoVector>& polygon,
    std::vector<std::vector<G4TwoVector>>& simplePolygons)
{
    const std::size_t vertexCount = polygon.size();
    for (std::size_t first = 0; first < vertexCount; ++first) {
        for (std::size_t second = first + 1;
             second < vertexCount;
             ++second) {
            if (!SamePolygonVertex(polygon[first], polygon[second])) {
                continue;
            }

            // Accept a conventional explicitly closed contour by removing
            // its duplicated final point.
            if (first == 0 && second + 1 == vertexCount) {
                std::vector<G4TwoVector> openPolygon(
                    polygon.begin(), polygon.end() - 1);
                SplitAtRepeatedVertex(openPolygon, simplePolygons);
                return;
            }

            std::vector<G4TwoVector> firstLoop(
                polygon.begin() + first,
                polygon.begin() + second);

            std::vector<G4TwoVector> secondLoop;
            secondLoop.reserve(vertexCount - firstLoop.size());
            secondLoop.insert(
                secondLoop.end(),
                polygon.begin() + second,
                polygon.end());
            secondLoop.insert(
                secondLoop.end(),
                polygon.begin(),
                polygon.begin() + first);

            if (firstLoop.size() >= 3) {
                SplitAtRepeatedVertex(firstLoop, simplePolygons);
            }
            if (secondLoop.size() >= 3) {
                SplitAtRepeatedVertex(secondLoop, simplePolygons);
            }
            return;
        }
    }

    // The downstream profile contains three CAD Boolean seam loops of only
    // 160--490 mm2.  The next physical concrete component is above 6.9e4 mm2,
    // so this removes only the needle-like seams, not tunnel structure.
    // This filter is unrelated to the explicitly modelled FaserNu trench.
    const G4double minimumPhysicalArea = 1000.0 * mm * mm;
    if (polygon.size() >= 3 &&
        AbsolutePolygonArea(polygon) >= minimumPhysicalArea) {
        simplePolygons.push_back(polygon);
    }
}

inline std::vector<std::vector<G4TwoVector>> MakeSimplePolygons(
    const AHCALTunnelConcretePrimitiveData::PolygonSetView& polygonSet)
{
    std::vector<std::vector<G4TwoVector>> simplePolygons;
    for (std::size_t i = 0; i < polygonSet.polygonCount; ++i) {
        std::vector<G4TwoVector> polygon;
        const std::size_t begin = polygonSet.offsets[i];
        const std::size_t end = polygonSet.offsets[i + 1];
        polygon.reserve(end - begin);
        for (std::size_t vertex = begin; vertex < end; ++vertex) {
            polygon.emplace_back(
                polygonSet.xy[2 * vertex] * mm,
                polygonSet.xy[2 * vertex + 1] * mm);
        }
        SplitAtRepeatedVertex(polygon, simplePolygons);
    }
    return simplePolygons;
}

inline G4ExtrudedSolid* BuildFaserNuTrenchCutout()
{
    // Exact G4ExtrudedSolid0x1271d530 polygon from FaserNu4.gdml.
    // In that GDML it is the second solid of TrenchAndWall0x872cd90.
    const std::vector<G4TwoVector> polygon = {
        {-249.688535823926 * mm, -2092.67262661278 * mm},
        {-659.688533689763 * mm, -2092.64659428002 * mm},
        {-659.491619954808 * mm,  1008.99935688666 * mm},
        {-624.297268814504 * mm,  1219.15023222633 * mm},
        {-251.251278073094 * mm,  3447.75579600066 * mm},
        { 598.577583878622 * mm,  3447.70183734512 * mm},
        { 750.663203602453 * mm,  3447.69217883377 * mm},
        { 750.405939461698 * mm,  -604.546168540679 * mm},
        { 750.362673186257 * mm, -1286.04595907448 * mm},
        { 436.065806982358 * mm, -3162.76081141812 * mm},
        {-249.756472419760 * mm, -3162.76184973231 * mm}
    };

    return new G4ExtrudedSolid(
        "FaserNu4_Trench_Cutout",
        polygon,
        375.0 * mm,
        G4TwoVector(0.0, 0.0),
        1.0,
        G4TwoVector(0.0, 0.0),
        1.0);
}

inline G4Transform3D FaserNuTrenchCutoutToWorld()
{
    // Exact second-solid transform in TrenchAndWall0x872cd90:
    // position=(0,75,0) mm and rotation=(90,0,0) deg.
    G4RotationMatrix rotation;
    rotation.rotateX(90.0 * deg);
    return G4Transform3D(
        rotation,
        G4ThreeVector(0.0, 75.0 * mm, 0.0));
}

inline void PlacePolygonExtrusions(
    std::vector<G4VPhysicalVolume*>& placements,
    const AHCALTunnelConcretePrimitiveData::PolygonSetView& polygonSet,
    const std::vector<G4ExtrudedSolid::ZSection>& sections,
    const std::string& prefix,
    G4LogicalVolume* worldLogical,
    G4Material* concreteMaterial,
    const G4Transform3D& primitiveToFaser,
    G4VSolid* faserNuTrenchCutout,
    const G4Transform3D& trenchCutoutToPrimitive,
    const G4bool applyTrenchCutoutToSet,
    const G4bool checkOverlaps,
    G4int& copyNumber)
{
    const auto polygons = MakeSimplePolygons(polygonSet);
    for (std::size_t i = 0; i < polygons.size(); ++i) {
        const std::string suffix = std::to_string(i);
        auto* baseSolid = new G4ExtrudedSolid(
            prefix + "_Solid_" + suffix, polygons[i], sections);
        G4VSolid* solid = baseSolid;
        if (applyTrenchCutoutToSet &&
            faserNuTrenchCutout != nullptr) {
            solid = new G4SubtractionSolid(
                prefix + "_WithFaserNuTrenchCutout_" + suffix,
                baseSolid,
                faserNuTrenchCutout,
                trenchCutoutToPrimitive);
        }
        auto* logical = new G4LogicalVolume(
            solid,
            concreteMaterial,
            prefix + "_Logical_" + suffix);
        placements.push_back(new G4PVPlacement(
            primitiveToFaser,
            logical,
            prefix + "_Physical_" + suffix,
            worldLogical,
            false,
            copyNumber++,
            checkOverlaps));
    }
}

inline G4VPhysicalVolume* PlaceExteriorConcrete(
    G4LogicalVolume* worldLogical,
    G4Material* concreteMaterial,
    const G4Transform3D& primitiveToFaser,
    const AHCALTunnelConcreteFastConfig& config,
    const G4bool enabled,
    const AHCALTunnelConcretePrimitiveData::PolygonSetView& envelopeSet,
    const std::vector<G4ExtrudedSolid::ZSection>& envelopeSections,
    const std::vector<G4ExtrudedSolid::ZSection>& outerSections,
    const G4double profileS,
    const G4double leftMargin,
    const G4double rightMargin,
    const G4double lowerMargin,
    const G4double upperMargin,
    const G4bool keepOnlyCurvatureOuterSide,
    const std::string& prefix,
    G4int& copyNumber)
{
    if (!enabled || config.exteriorMargin <= 0.0 ||
        leftMargin < 0.0 || rightMargin < 0.0 ||
        lowerMargin < 0.0 || upperMargin < 0.0 ||
        config.ahcalWorldMaxX <= config.ahcalWorldMinX ||
        config.ahcalWorldMaxY <= config.ahcalWorldMinY) {
        return nullptr;
    }

    const auto envelopePolygons = MakeSimplePolygons(
        envelopeSet);
    if (envelopePolygons.empty()) return nullptr;

    // At the corresponding CAD reference section, convert the requested
    // world-X/Y outer rectangle to primitive transverse coordinates using
    // the exact rigid
    // registration.  The four-point rectangle uses world-aligned transverse
    // offsets while retaining the same longitudinal end planes as its CAD
    // envelope.  It therefore stays level without creating an interface
    // overlap wedge.
    const G4double worldMinX =
        config.ahcalWorldMinX - leftMargin;
    // UJ12 curves around the AHCAL on the +X side.  That side is tunnel
    // interior, not external rock/concrete.  For UJ12 and its connection,
    // retain only the true curvature-outer side at X <= AHCAL min X.
    const G4double worldMaxX = keepOnlyCurvatureOuterSide
        ? config.ahcalWorldMinX
        : config.ahcalWorldMaxX + rightMargin;
    const G4double worldMinY =
        config.ahcalWorldMinY - lowerMargin;
    const G4double worldMaxY =
        config.ahcalWorldMaxY + upperMargin;
    const G4double a = 0.9999999999985338;
    const G4double b = -7.894293332875627e-7;
    const G4double d = 8.082661778352132e-7;
    const G4double e = 0.9999226903548835;
    const G4double cadRotationXY = 1.519810813922541e-6;
    const G4double cadRotationYY = -0.01243436016843414;
    const G4double translationX = 0.503625279584071 * mm;
    const G4double translationY = -35.57324975641001 * mm;
    const G4double cX = cadRotationXY * (-profileS) + translationX;
    const G4double cY = cadRotationYY * (-profileS) + translationY;
    const G4double determinant = a * e - b * d;
    const auto toPrimitive = [a, b, d, e, cX, cY, determinant](
        const G4double worldX,
        const G4double worldY) {
        const G4double x = worldX - cX;
        const G4double y = worldY - cY;
        return G4TwoVector(
            (e * x - b * y) / determinant,
            (-d * x + a * y) / determinant);
    };
    const G4TwoVector p00 = toPrimitive(worldMinX, worldMinY);
    const G4TwoVector p01 = toPrimitive(worldMinX, worldMaxY);
    const G4TwoVector p10 = toPrimitive(worldMaxX, worldMinY);
    const G4TwoVector p11 = toPrimitive(worldMaxX, worldMaxY);
    const G4double primitiveMinX = std::min(
        std::min(p00.x(), p01.x()), std::min(p10.x(), p11.x()));
    const G4double primitiveMaxX = std::max(
        std::max(p00.x(), p01.x()), std::max(p10.x(), p11.x()));
    const G4double primitiveMinY = std::min(
        std::min(p00.y(), p01.y()), std::min(p10.y(), p11.y()));
    const G4double primitiveMaxY = std::max(
        std::max(p00.y(), p01.y()), std::max(p10.y(), p11.y()));
    const std::vector<G4TwoVector> outerRectangle = {
        {primitiveMinX, primitiveMinY},
        {primitiveMaxX, primitiveMinY},
        {primitiveMaxX, primitiveMaxY},
        {primitiveMinX, primitiveMaxY}
    };
    auto* outerExtrusion = new G4ExtrudedSolid(
        prefix + "_OuterRectangle",
        outerRectangle,
        outerSections);
    auto* tunnelEnvelope = new G4ExtrudedSolid(
        prefix + "_CADEnvelope",
        envelopePolygons.front(),
        envelopeSections);
    auto* exteriorSolid = new G4SubtractionSolid(
        prefix + "_Solid",
        outerExtrusion,
        tunnelEnvelope,
        G4Transform3D());
    auto* exteriorLogical = new G4LogicalVolume(
        exteriorSolid,
        concreteMaterial,
        prefix + "_Logical");
    return new G4PVPlacement(
        primitiveToFaser,
        exteriorLogical,
        prefix + "_Physical",
        worldLogical,
        false,
        copyNumber++,
        config.checkOverlaps);
}

} // namespace AHCALTunnelConcreteFastDetail

inline std::vector<G4VPhysicalVolume*> PlaceAHCALUpstreamConcreteFast(
    G4LogicalVolume* worldLogical,
    G4Material* concreteMaterial,
    const AHCALTunnelConcreteFastConfig& config = {})
{
    using namespace AHCALTunnelConcreteFastDetail;
    using namespace AHCALTunnelConcretePrimitiveData;

    std::vector<G4VPhysicalVolume*> placements;
    if (!config.placeConcrete) return placements;

    const G4ThreeVector primitiveOriginCad(
        0.0, -480000.0 * mm, 0.0);
    const G4Transform3D primitiveToFaser(
        PrimitiveToFaserRotation(),
        CadToFaserPoint(primitiveOriginCad));
    G4VSolid* faserNuTrenchCutout = nullptr;
    if (config.applyFaserNuTrenchCutout) {
        faserNuTrenchCutout = BuildFaserNuTrenchCutout();
    }
    const G4Transform3D trenchCutoutToPrimitive =
        primitiveToFaser.inverse() * FaserNuTrenchCutoutToWorld();
    G4int copyNumber = 0;

    PlacePolygonExtrusions(
        placements,
        TI12WallPolygons(),
        TI12Sections(),
        "Fast_TI12_Wall",
        worldLogical,
        concreteMaterial,
        primitiveToFaser,
        faserNuTrenchCutout,
        trenchCutoutToPrimitive,
        false,
        config.checkOverlaps,
        copyNumber);

    // Restore only the genuine negative-X lower-left wall component.  This is
    // wall material, not floor: the trench subtraction is deliberately not
    // applied here, because the trench opening belongs to the floor only.
    PlacePolygonExtrusions(
        placements,
        TI12LowerLeftWallPolygons(),
        TI12Sections(),
        "Fast_TI12_LowerLeftWall",
        worldLogical,
        concreteMaterial,
        primitiveToFaser,
        faserNuTrenchCutout,
        trenchCutoutToPrimitive,
        false,
        config.checkOverlaps,
        copyNumber);

    // The TI12 floor is a single fitted CAD plane.  The FaserNu trench is the
    // only subtraction applied to it; no stepped floor/haunch is generated.
    PlacePolygonExtrusions(
        placements,
        TI12FloorPolygons(),
        TI12Sections(),
        "Fast_TI12_Floor",
        worldLogical,
        concreteMaterial,
        primitiveToFaser,
        faserNuTrenchCutout,
        trenchCutoutToPrimitive,
        config.applyFaserNuTrenchCutout,
        config.checkOverlaps,
        copyNumber);

    if (auto* exterior = PlaceExteriorConcrete(
            worldLogical,
            concreteMaterial,
            primitiveToFaser,
            config,
            config.placeTI12ExteriorFill,
            TI12OuterEnvelopePolygons(),
            TI12Sections(),
            TI12ExteriorSections(),
            481700.0 * mm,
            config.exteriorMargin,
            config.exteriorMargin,
            config.exteriorMargin,
            config.exteriorMargin,
            false,
            "Fast_TI12_Exterior",
            copyNumber)) {
        placements.push_back(exterior);
    }

    PlacePolygonExtrusions(
        placements,
        TI12UJ12OverlapPolygons(),
        ConnectionSections(),
        "Fast_TI12_UJ12_Connection",
        worldLogical,
        concreteMaterial,
        primitiveToFaser,
        faserNuTrenchCutout,
        trenchCutoutToPrimitive,
        false,
        config.checkOverlaps,
        copyNumber);

    if (auto* exterior = PlaceExteriorConcrete(
            worldLogical,
            concreteMaterial,
            primitiveToFaser,
            config,
            config.placeConnectionExteriorFill,
            TI12UJ12OuterEnvelopePolygons(),
            ConnectionSections(),
            ConnectionExteriorSections(),
            0.5 * (482362.934274 + 482780.229069) * mm,
            config.exteriorMargin,
            0.0 * mm,
            // The connection has the same lower crop as UJ12.
            1000.0 * mm,
            config.exteriorMargin,
            true,
            "Fast_TI12_UJ12_Exterior",
            copyNumber)) {
        placements.push_back(exterior);
    }

    PlacePolygonExtrusions(
        placements,
        UJ12Polygons(),
        UJ12Sections(),
        "Fast_UJ12",
        worldLogical,
        concreteMaterial,
        primitiveToFaser,
        faserNuTrenchCutout,
        trenchCutoutToPrimitive,
        false,
        config.checkOverlaps,
        copyNumber);

    if (auto* exterior = PlaceExteriorConcrete(
            worldLogical,
            concreteMaterial,
            primitiveToFaser,
            config,
            config.placeUJ12ExteriorFill,
            UJ12OuterEnvelopePolygons(),
            UJ12Sections(),
            UJ12ExteriorSections(),
            483500.0 * mm,
            config.exteriorMargin,
            0.0 * mm,
            // Match the fixed UJ12 CAD crop: 1 m below AHCAL y=-200 mm.
            1000.0 * mm,
            config.exteriorMargin,
            true,
            "Fast_UJ12_Exterior",
            copyNumber)) {
        placements.push_back(exterior);
    }

    return placements;
}

} // namespace SimCalModule

#endif
