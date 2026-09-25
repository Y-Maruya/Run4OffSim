#ifndef SUPPORT_GEOMETRY_HH
#define SUPPORT_GEOMETRY_HH 1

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
#include "G4SystemOfUnits.hh"

namespace SimCalModule
{
    G4LogicalVolume* BuildBottomPlate(G4Material* plateMaterial)
    {
        // ============================================================
        // Plate dimensions
        //
        // X: long side, shortside
        // Y: short side, thickness
        // Z: thickness, long side
        // ============================================================
        const G4double plateSizeX = 1663.50 * mm;
        const G4double plateSizeY = 1024.20 * mm;
        const G4double plateSizeZ =   40.00 * mm;

        auto* basePlate = new G4Box(
            "SlottedPlate_Base",
            plateSizeX / 2.0,
            plateSizeY / 2.0,
            plateSizeZ / 2.0
        );

        // Make the cutting solids slightly thicker than the plate.
        // This avoids coincident Boolean boundaries at z = +/-20 mm.
        const G4double booleanMargin = 0.10 * mm;
        const G4double holeHalfZ =
            plateSizeZ / 2.0 + booleanMargin;

        // ============================================================
        // Hole 1: lower rectangular hole
        //
        // Corners:
        // (-613.15, -355.10)
        // (+613.15, -355.10)
        // (-613.15, -255.10)
        // (+613.15, -255.10)
        //
        // Size   : 1226.30 x 100.00 mm^2
        // Centre : (0, -305.10, 0) mm
        // ============================================================
        const G4double hole1SizeX = 1226.30 * mm;
        const G4double hole1SizeY =  100.00 * mm;

        auto* hole1 = new G4Box(
            "SlottedPlate_Hole1",
            hole1SizeX / 2.0,
            hole1SizeY / 2.0,
            holeHalfZ
        );

        auto* plateAfterHole1 = new G4SubtractionSolid(
            "SlottedPlate_AfterHole1",
            basePlate,
            hole1,
            nullptr,
            G4ThreeVector(0.0, -305.10 * mm, 0.0)
        );

        // ============================================================
        // Hole 2: central rectangular hole
        //
        // Corners:
        // (-613.15, -55.10)
        // (+613.15, -55.10)
        // (-613.15, +55.10)
        // (+613.15, +55.10)
        //
        // Size   : 1226.30 x 110.20 mm^2
        // Centre : (0, 0, 0) mm
        // ============================================================
        const G4double hole2SizeX = 1226.30 * mm;
        const G4double hole2SizeY =  110.20 * mm;

        auto* hole2 = new G4Box(
            "SlottedPlate_Hole2",
            hole2SizeX / 2.0,
            hole2SizeY / 2.0,
            holeHalfZ
        );

        auto* plateAfterHole2 = new G4SubtractionSolid(
            "SlottedPlate_AfterHole2",
            plateAfterHole1,
            hole2,
            nullptr,
            G4ThreeVector(0.0, 0.0, 0.0)
        );

        // ============================================================
        // Hole 3: upper rectangular hole
        //
        // Corners:
        // (-613.15, +255.10)
        // (+613.15, +255.10)
        // (-613.15, +355.10)
        // (+613.15, +355.10)
        //
        // Size   : 1226.30 x 100.00 mm^2
        // Centre : (0, +305.10, 0) mm
        // ============================================================
        const G4double hole3SizeX = 1226.30 * mm;
        const G4double hole3SizeY =  100.00 * mm;

        auto* hole3 = new G4Box(
            "SlottedPlate_Hole3",
            hole3SizeX / 2.0,
            hole3SizeY / 2.0,
            holeHalfZ
        );

        auto* finalPlateSolid = new G4SubtractionSolid(
            "SlottedPlate_Solid",
            plateAfterHole2,
            hole3,
            nullptr,
            G4ThreeVector(0.0, +305.10 * mm, 0.0)
        );

        auto* plateLogical = new G4LogicalVolume(
            finalPlateSolid,
            plateMaterial,
            "SlottedPlate_Logical"
        );

        return plateLogical;
    }
    G4LogicalVolume* BuildRectangularFrame(G4Material* frameMaterial)
    {
        // ============================================================
        // Outer plate
        //
        // X: short side
        // Y: long side
        // Z: thickness
        // ============================================================
        const G4double plateSizeX = 951.00 * mm;
        const G4double plateSizeY = 956.64 * mm;
        const G4double plateSizeZ =  66.00 * mm;

        auto* outerPlate = new G4Box(
            "RectangularFrame_Outer",
            plateSizeX / 2.0,
            plateSizeY / 2.0,
            plateSizeZ / 2.0
        );

        // ============================================================
        // Rectangular through-hole
        //
        // Corners:
        // (+355.50, +359.52)
        // (-355.50, +359.52)
        // (-355.50, -359.52)
        // (+355.50, -359.52)
        //
        // Size:
        // X = 711.00 mm
        // Y = 719.04 mm
        //
        // Centre:
        // (0, 0, 0)
        // ============================================================
        const G4double holeSizeX = 711.00 * mm;
        const G4double holeSizeY = 719.04 * mm;

        // Slightly larger than the plate in Z to avoid coincident
        // Boolean surfaces.
        const G4double booleanMargin = 0.10 * mm;

        auto* rectangularHole = new G4Box(
            "RectangularFrame_Hole",
            holeSizeX / 2.0,
            holeSizeY / 2.0,
            plateSizeZ / 2.0 + booleanMargin
        );

        auto* frameSolid = new G4SubtractionSolid(
            "RectangularFrame_Solid",
            outerPlate,
            rectangularHole,
            nullptr,
            G4ThreeVector(0.0, 0.0, 0.0)
        );

        auto* frameLogical = new G4LogicalVolume(
            frameSolid,
            frameMaterial,
            "RectangularFrame_Logical"
        );

        return frameLogical;
    }

    G4LogicalVolume* BuildIrregularPlate(G4Material* plateMaterial)
    {
        // G4ExtrudedSolid local coordinates:
        //
        // local X -> original/global Y
        // local Y -> original/global Z
        // local Z -> thickness direction
        //
        // The polygon coordinates below are therefore (y, z).

        std::vector<G4TwoVector> polygon;

        polygon.emplace_back(  0.0 * mm,    0.0   * mm);
        polygon.emplace_back(  0.0 * mm, -150.0   * mm);
        polygon.emplace_back( 70.0 * mm, -150.0   * mm);
        polygon.emplace_back(480.0 * mm,  -71.818 * mm);
        polygon.emplace_back(600.0 * mm,  -71.818 * mm);
        polygon.emplace_back(600.0 * mm,    0.0   * mm);

        const G4double thickness = 32.0 * mm;

        auto* plateSolid = new G4ExtrudedSolid(
            "IrregularPlate_Solid",
            polygon,
            thickness / 2.0,         // extrusion half-length
            G4TwoVector(0.0, 0.0),   // offset at -thickness/2
            1.0,                     // scale at -thickness/2
            G4TwoVector(0.0, 0.0),   // offset at +thickness/2
            1.0                      // scale at +thickness/2
        );

        auto* plateLogical = new G4LogicalVolume(
            plateSolid,
            plateMaterial,
            "IrregularPlate_Logical"
        );

        return plateLogical;
    }
}
#endif