#include <TCanvas.h>
#include <TColor.h>
#include <TError.h>
#include <TGeoBBox.h>
#include <TGeoManager.h>
#include <TGeoMaterial.h>
#include <TGeoNode.h>
#include <TGeoVolume.h>
#include <TObjArray.h>
#include <TPolyLine3D.h>
#include <TString.h>
#include <TSystem.h>
#include <TVirtualPad.h>

#include <algorithm>
#include <iostream>
#include <set>
#include <string>

namespace {

void PrintGeometryTree(TGeoNode* node, int depth, int maxDepth)
{
    if (!node || depth > maxDepth) {
        return;
    }

    for (int i = 0; i < depth; ++i) {
        std::cout << "  ";
    }

    TGeoVolume* volume = node->GetVolume();
    const char* materialName = "none";
    if (volume && volume->GetMaterial()) {
        materialName = volume->GetMaterial()->GetName();
    }

    std::cout << node->GetName();
    if (volume) {
        std::cout << "  [volume=" << volume->GetName()
                  << ", material=" << materialName
                  << ", daughters=" << volume->GetNdaughters() << "]";
    }
    std::cout << '\n';

    if (!volume) {
        return;
    }

    for (int i = 0; i < volume->GetNdaughters(); ++i) {
        PrintGeometryTree(volume->GetNode(i), depth + 1, maxDepth);
    }
}

void ApplyDisplayStyle(TGeoVolume* volume,
                       int defaultTransparency,
                       std::set<TGeoVolume*>& visited)
{
    if (!volume || visited.count(volume) != 0) {
        return;
    }
    visited.insert(volume);

    TString materialName = "";
    if (volume->GetMaterial()) {
        materialName = volume->GetMaterial()->GetName();
        materialName.ToLower();
    }
    TString volumeName = volume->GetName();
    // Hide air and vacuum containers while keeping their daughters visible.
    if (materialName.Contains("air") || materialName.Contains("vacuum") ||
        materialName.Contains("galactic")) {
        volume->SetVisibility(kFALSE);
        volume->SetVisDaughters(kTRUE);
        if (materialName.Contains("air") && volumeName.Contains("DetectorPackage")) {
            volume->SetVisibility(kTRUE);
            volume->SetVisDaughters(kTRUE);
            volume->SetFillColor(kRed + 1);
        }
    } else {
        volume->SetVisibility(kTRUE);
        volume->SetVisDaughters(kTRUE);
        volume->SetTransparency(defaultTransparency);

        if (materialName.Contains("concrete") || materialName.Contains("rock") ||
            materialName.Contains("stone")) {
            volume->SetLineColor(kGray + 1);
        } else if (materialName.Contains("steel") || materialName.Contains("iron") ||
                   materialName.Contains("fe")) {
            volume->SetLineColor(kGray + 2);
        } else if (materialName.Contains("aluminium") ||
                   materialName.Contains("aluminum")) {
            volume->SetLineColor(kCyan - 7);
        } else if (materialName.Contains("lead") || materialName.Contains("pb")) {
            volume->SetLineColor(kBlue - 7);
        } else if (materialName.Contains("scint")) {
            volume->SetLineColor(kGreen + 2);
        } else {
            volume->SetLineColor(kAzure - 4);
        }
    }

    for (int i = 0; i < volume->GetNdaughters(); ++i) {
        TGeoNode* daughter = volume->GetNode(i);
        if (daughter) {
            ApplyDisplayStyle(daughter->GetVolume(), defaultTransparency, visited);
        }
    }
}

} // namespace

// Usage examples:
//   root -l 'view_gdml.C("geometry.gdml")'
//   root -l 'view_gdml.C("geometry.gdml", "TunnelAir", 8, 70, true)'
//
// Arguments:
//   gdmlFile            GDML file path
//   volumeName          Volume to draw; empty string draws the top volume
//   visLevel            Maximum daughter depth drawn
//   transparency        0 = opaque, 100 = invisible
//   checkOverlaps       Run ROOT geometry overlap checks
//   treeDepth           Depth printed in the terminal
void view_gdml(const char* gdmlFile = "../test.gdml",
               const char* volumeName = "",
               int visLevel = 6,
               int transparency = 0,
               bool checkOverlaps = true,
               int treeDepth = 4)
{
    if (!gdmlFile || TString(gdmlFile).IsNull()) {
        ::Error("view_gdml", "GDML filename is empty.");
        return;
    }

    if (gSystem->AccessPathName(gdmlFile)) {
        ::Error("view_gdml", "File not found: %s", gdmlFile);
        return;
    }

    transparency = std::max(0, std::min(100, transparency));
    visLevel = std::max(1, visLevel);
    treeDepth = std::max(0, treeDepth);

    std::cout << "Loading GDML: " << gdmlFile << std::endl;

    TGeoManager* geometry = TGeoManager::Import(gdmlFile);
    if (!geometry) {
        ::Error("view_gdml", "TGeoManager::Import failed for %s", gdmlFile);
        return;
    }

    if (!geometry->IsClosed()) {
        geometry->CloseGeometry();
    }

    geometry->SetVisLevel(visLevel);
    geometry->SetVisOption(0);
    geometry->SetMaxVisNodes(1000000);

    TGeoVolume* topVolume = geometry->GetTopVolume();
    TGeoNode* topNode = geometry->GetTopNode();
    if (!topVolume || !topNode) {
        ::Error("view_gdml", "The imported geometry has no top volume/node.");
        return;
    }

    std::cout << "Geometry manager : " << geometry->GetName() << '\n'
              << "Top volume       : " << topVolume->GetName() << '\n'
              << "Number of volumes: " << geometry->GetListOfVolumes()->GetEntriesFast()
              << std::endl;

    std::cout << "\nGeometry tree (depth <= " << treeDepth << "):\n";
    PrintGeometryTree(topNode, 0, treeDepth);

    std::set<TGeoVolume*> visited;
    ApplyDisplayStyle(topVolume, transparency, visited);

    // The world/container itself usually obscures its contents.
    topVolume->SetVisibility(kFALSE);
    topVolume->SetVisDaughters(kTRUE);

    TGeoVolume* drawVolume = topVolume;
    if (volumeName && TString(volumeName).Length() > 0) {
        drawVolume = geometry->GetVolume(volumeName);
        if (!drawVolume) {
            ::Error("view_gdml", "Volume '%s' was not found.", volumeName);
            std::cout << "Available volume names:\n";
            TObjArray* volumes = geometry->GetListOfVolumes();
            for (int i = 0; i < volumes->GetEntriesFast(); ++i) {
                auto* volume = dynamic_cast<TGeoVolume*>(volumes->At(i));
                if (volume) {
                    std::cout << "  " << volume->GetName() << '\n';
                }
            }
            return;
        }
        drawVolume->SetVisibility(kTRUE);
        drawVolume->SetVisDaughters(kTRUE);
    }

    if (checkOverlaps) {
        std::cout << "\nChecking overlaps with 0.01 geometry-unit tolerance...\n";
        geometry->CheckOverlaps(0.01, "s");
        geometry->PrintOverlaps();
    }

    auto* canvas = new TCanvas("c_gdml", "GDML geometry viewer", 1400, 900);
    canvas->cd();

    drawVolume->Draw("ogl");

    // Draw the world z axis as a visual guide. The imported ROOT geometry
    // uses its own length units, so take the extent from the world shape.
    if (drawVolume == topVolume) {
        auto* worldBox = dynamic_cast<TGeoBBox*>(topVolume->GetShape());
        if (worldBox) {
            auto* zAxis = new TPolyLine3D(2);
            zAxis->SetPoint(0, 0, 0, 0);
            zAxis->SetPoint(1, 0, 0, 10000);
            zAxis->SetLineColor(kRed + 1);
            zAxis->SetLineWidth(3);
            zAxis->Draw("same");
        }
    }

    if (gPad) {
        gPad->Modified();
        gPad->Update();
    }

    std::cout << "\nDisplayed volume: " << drawVolume->GetName() << '\n'
              << "Use the mouse in the OpenGL window to rotate, zoom, and pan.\n"
              << "Change visLevel or specify a volume name if the geometry is too dense."
              << std::endl;
}