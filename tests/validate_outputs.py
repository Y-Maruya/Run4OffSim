#!/usr/bin/env python3
"""Check reproducible Run-4 scan, MDT, and legacy ROOT outputs in the build directory."""
import json
import math
from pathlib import Path
import ROOT

names = [
    "run4_default", "run4_large_ahcal", "run4_small_cells",
    "run4_thick_scint", "run4_60_layers", "run4_mu_plus", "run4_field_off", "run4_tilted", "run4_fasercal_v10",
]
files = {}
for name in names:
    root = ROOT.TFile.Open(name + ".root")
    assert root and not root.IsZombie(), name
    meta = json.loads(root.Get("Run4GeometryConfig").GetString().Data())
    tree = root.Get("treeEvt")
    assert tree.GetEntries() == 1, name
    tree.GetEntry(0)
    assert meta["mode"] == "run4" and len(meta["layers"]) == meta["nLayers"]
    assert math.isclose(meta["muonFront_mm"] - meta["ahcalDownstreamFace_mm"], 250, abs_tol=1e-6)
    assert len(tree.vecHcalCellID) == len(tree.vecAHCALLayer) == len(tree.vecAHCALCellX) == len(tree.vecAHCALCellY)
    for layer, x, y in zip(tree.vecAHCALLayer, tree.vecAHCALCellX, tree.vecAHCALCellY):
        assert 0 <= layer < meta["nLayers"] and 0 <= x < meta["nCellsX"] and 0 <= y < meta["nCellsY"]
    mdt_names = ["Station", "Plane", "Tube", "TrackID", "ParentID", "PDG", "TubeX", "TubeY", "TubeZ",
                 "ClosestX", "ClosestY", "ClosestZ", "DriftRadius", "TrueDriftRadius", "HitX", "Time", "Edep"]
    count = len(tree.vecMDTStation)
    assert all(len(getattr(tree, "vecMDT" + field)) == count for field in mdt_names), name
    for radius, time in zip(tree.vecMDTDriftRadius, tree.vecMDTTime):
        assert 0 <= radius <= 14.6 + 1e-6 and math.isclose(time, radius / 0.025, abs_tol=1e-5)
    files[name] = (root, meta, tree)

base = files["run4_default"][1]
assert (base["nCellsX"], base["nCellsY"], base["nLayers"]) == (18, 18, 40)
assert (files["run4_large_ahcal"][1]["nCellsX"], files["run4_small_cells"][1]["nCellsX"]) == (20, 30)
assert math.isclose(files["run4_thick_scint"][1]["ahcalDownstreamFace_mm"] - base["ahcalDownstreamFace_mm"], 80, abs_tol=1e-6)
assert files["run4_60_layers"][1]["nLayers"] == 60
assert files["run4_60_layers"][1]["absorberThickness_mm"] == 15
assert math.isclose(files["run4_60_layers"][1]["ahcalDownstreamFace_mm"],
                    60 * (15 + 3 + 2.5 + 2 * 0.065) + 59 * 4.5, abs_tol=1e-6)
assert files["run4_60_layers"][1]["muonFront_mm"] > base["muonFront_mm"]
assert (base["nStations"], base["nTubeLayers"], base["nTubesPerLayer"]) == (4, 3, 34)

# FASER placement uses the inverse of the G4PVPlacement rotation to map local to world.
tilted_meta = files["run4_tilted"][1]
rotation = tilted_meta["assemblyLocalToWorld"]
angle = math.radians(5)
assert tilted_meta["assemblyOrigin_mm"] == [200, 300, 0]
assert math.isclose(tilted_meta["assemblyTiltY_rad"], angle, abs_tol=1e-12)
for actual, expected in zip(rotation, [math.cos(angle), 0, -math.sin(angle),
                                      0, 1, 0, math.sin(angle), 0, math.cos(angle)]):
    assert math.isclose(actual, expected, abs_tol=1e-12)
# The script's (45,24) cm shift is the 3DCal front; AHCAL begins downstream.
reference_meta = files["run4_fasercal_v10"][1]
reference_angle = math.radians(4.5)
reference_z = 2900 + 250 + 435 + 250
reference_front = [450 + reference_z * math.sin(reference_angle),
                   240, reference_z * math.cos(reference_angle)]
for actual, expected in zip(reference_meta["assemblyOrigin_mm"], reference_front):
    assert math.isclose(actual, expected, abs_tol=0.01)
assert math.isclose(reference_meta["assemblyTiltY_rad"], -reference_angle, abs_tol=1e-12)
assert math.isclose(reference_meta["ahcalDownstreamFace_mm"],
                    40 * (19.5 + 3 + 2.5 + 2 * 0.065) + 39 * 4.5, abs_tol=1e-6)
reference_muon_front_z = reference_z + reference_meta["ahcalDownstreamFace_mm"] + 250
reference_muon_world = [450 + reference_muon_front_z * math.sin(reference_angle),
                        240, reference_muon_front_z * math.cos(reference_angle)]
origin, matrix = reference_meta["assemblyOrigin_mm"], reference_meta["assemblyLocalToWorld"]
muon_local_z = reference_meta["muonFront_mm"]
for axis, expected in enumerate(reference_muon_world):
    actual = origin[axis] + matrix[axis * 3 + 2] * muon_local_z
    assert math.isclose(actual, expected, abs_tol=0.01)
assert len(files["run4_fasercal_v10"][2].vecMDTStation) > 0

tilted_tree = files["run4_tilted"][2]
assert len(tilted_tree.vecMDTStation) > 0
for x, y, z in zip(tilted_tree.vecMDTTubeX, tilted_tree.vecMDTTubeY, tilted_tree.vecMDTTubeZ):
    dx, dy, dz = x - 200, y - 300, z
    local_x = rotation[0] * dx + rotation[3] * dy + rotation[6] * dz
    local_y = rotation[1] * dx + rotation[4] * dy + rotation[7] * dz
    local_z = rotation[2] * dx + rotation[5] * dy + rotation[8] * dz
    assert abs(local_x) < 1e-5 and abs(local_y) <= 525 and local_z > tilted_meta["muonFront_mm"]

def station_means(tree):
    result = {}
    for station in range(4):
        values = [y for tid, st, y in zip(tree.vecMDTTrackID, tree.vecMDTStation, tree.vecMDTClosestY)
                  if tid == 1 and st == station]
        assert values, station
        result[station] = sum(values) / len(values)
    return result

minus = station_means(files["run4_default"][2])
plus = station_means(files["run4_mu_plus"][2])
off = station_means(files["run4_field_off"][2])
curvature = lambda y: (y[3] - y[2]) - (y[1] - y[0])
assert curvature(minus) * curvature(plus) < 0, (minus, plus)
assert abs(curvature(off)) < abs(curvature(minus)) / 2, (off, minus)
for name, expected_charge in [("run4_default", -1), ("run4_mu_plus", 1), ("run4_tilted", -1)]:
    reco = ROOT.TFile.Open(name + "_reco.root")
    tree = reco.Get("treeMDTReco")
    tree.GetEntry(0)
    assert list(tree.vecMDTRecoCharge) == [expected_charge], name
    assert list(tree.vecMDTRecoConverged) == [1], name
    assert 30 < tree.vecMDTRecoMomentumGeV[0] < 200, name
    assert tree.vecMDTRecoChi2[0] / tree.vecMDTRecoNDF[0] < 100, name

legacy = ROOT.TFile.Open("legacy_regression.root")
legacy_meta = json.loads(legacy.Get("Run4GeometryConfig").GetString().Data())
assert legacy_meta["mode"] == "legacy"
legacy_tree = legacy.Get("treeEvt")
assert legacy_tree.GetBranch("vecHcalCellID") and legacy_tree.GetBranch("vecHcalEdepCell")

for name in names + ["legacy_regression"]:
    log = Path(name + ".log").read_text()
    assert "GeomVol1002" not in log and "Overlap with" not in log, name
for name in ["run4_default", "run4_large_ahcal", "run4_small_cells"]:
    log = Path(name + ".log").read_text()
    files[name] += (log.count("Checking overlaps for volume"),)
assert files["run4_default"][3] == files["run4_large_ahcal"][3] == files["run4_small_cells"][3]
print("Run-4 geometry, MDT, field bending, reconstruction, ROOT, and legacy checks passed")
