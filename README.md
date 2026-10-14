# Run4OffSim

Geant4/ROOT simulation of a configurable Run-4 AHCAL and a downstream MDT muon spectrometer. This repository has independent Git history; its initial source was the tracked `ahcal-simulation` revision `d66a48dac34bcb99286d69e35a567a7b7bd8937a`. The original calorimeter geometry remains available as the default legacy mode.

## Build and run

The CERN LCG environment supplies Geant4, ROOT, and Pythia8. From the repository root:

```sh
source setup_LCG.sh
cmake -S . -B build -DWITH_GEANT4_UIVIS=OFF
cmake --build build -j4
cd build
./SimCalModule configs/run4_default.mac 12345
```

For standalone MDT reconstruction, configure with `-DBUILD_MDT_RECO=ON`. CMake builds a pinned GenFit locally in `build/_deps` (network access is needed on the first build), or accepts an existing installation via `-DGENFIT_ROOT=/path/to/prefix`. GenFit is not needed for the default simulation build.

```sh
cmake -S . -B build -DWITH_GEANT4_UIVIS=OFF -DBUILD_MDT_RECO=ON
cmake --build build -j4
cd build
./SimCalModule configs/run4_default.mac 12345
./MDTReco run4_default.root run4_default_reco.root
```

`tests/run_validation.sh` builds with reconstruction enabled and runs the provided geometry, field, single-muon, and legacy checks. It writes outputs in `build/`.

## Geometry configuration

Run-4 mode is enabled in a macro with `/run4/enable true`; without this command, the original physical-tile AHCAL configuration is used. Run-4 commands must be set before `/run/initialize`. The ready-to-run examples are in `configs/`, including changes to detector size, cell size, scintillator thickness, and layer count, plus opposite-charge and field-off muons.

| Command | Default |
| --- | ---: |
| `/run4/ahcal/nLayers` | 40 |
| `/run4/ahcal/sizeX`, `/run4/ahcal/sizeY` | 720 mm each |
| `/run4/ahcal/cellSizeX`, `/run4/ahcal/cellSizeY` | 40 mm each |
| `/run4/ahcal/scintillatorThickness` | 3 mm |
| `/run4/ahcal/absorberThickness` | 20 mm |
| `/run4/ahcal/layer0Absorber` | true |
| `/run4/ahcal/pcbThickness` | 2.5 mm |
| `/run4/ahcal/coverThickness` | 0.065 mm |
| `/run4/ahcal/interLayerGap` | 4.5 mm |
| `/run4/muon/enable` | true |
| `/run4/muon/gapFromAHCAL` | 250 mm |
| `/run4/muon/field` | 1.5 tesla |
| `/run4/assembly/position` | 0 0 0 mm |
| `/run4/assembly/tiltY` | 0 deg |

Set `/run4/ahcal/layer0Absorber false` before `/run/initialize` to omit the absorber in front of layer 0. The AHCAL length and downstream MDT position decrease by the layer 0 absorber thickness.

The coordinate convention inside the single Run-4 assembly is +Z downstream, +X along the MDT wires, and +Y in the measured bending direction. AHCAL starts at local Z=0. The MDT front is calculated from the AHCAL downstream face plus `gapFromAHCAL`; no second placement adjustment is needed when the calorimeter changes. The assembly position and Y rotation are applied once relative to the world, following the FASER `G4PVPlacement` convention. With `/run4/assembly/tiltY 5 deg`, local +Z points toward negative world X. The world transform is stored as the nine-element row-major `assemblyLocalToWorld` matrix in ROOT metadata and used consistently by the magnetic field and MDT reconstruction. `configs/run4_tilted.mac` demonstrates a 5° tilt and a world translation with an aligned gun beam.

`AHCALGeometryConfig` holds the fundamental dimensions and optional per-layer configurations. Each active scintillator layer is a continuous slab. The sensitive detector assigns deposits to virtual X/Y cells using the local step midpoint; a step limit of half a cell reduces boundary errors. Tile wrapping and inter-tile gaps are omitted in Run-4 mode. The legacy mode retains its physical tile geometry. AHCAL sizes must be integer multiples of the cell sizes.

The MDT baseline contains four stations, each with three staggered planes of 34 tubes, and three 400 mm magnets. The tubes run along +X. Its field is defined by `MuonFieldModel` and used by both Geant4 and GenFit adapters. Their interfaces convert Geant4 mm/tesla to GenFit cm/kGauss explicitly. MDT hits are merged per track/station/plane/tube and use the minimum distance to the wire. A Gaussian radius resolution of 0.080 mm and drift velocity of 0.025 mm/ns are applied after merging.

## FASERCal V10 placement

`configs/run4_fasercal_v10.mac` follows the defaults in [`run_faserps.py` at commit `3f8c614`](https://github.com/rubbiaa/FASER/blob/3f8c614cba8797a7a0a35f363d4e5d4203caf9d1/run_faserps.py#L61). Its 45 cm X shift, 24 cm Y shift, and Z=0 locate the **3DCal front**. In that commit, the downstream RearHCal front is at detector-local Z=3835 mm: 2900 mm of 3DCal, 250 mm gap, 435 mm RearCal, and another 250 mm gap. The optional upstream magnet system is disabled by `#if magnet` in the reference default build. The macro places this project's AHCAL front there after the −4.5° FASER tilt, at world `(750.890632, 240, 3823.177975) mm`.

The macro uses the reference RearHCal dimensions (40 layers, 720 mm square, 40 mm cells, 19.5 mm absorber, 3 mm scintillator, 2.5 mm PCB, 0.065 mm covers, 4.5 mm gap), giving a 1180.7 mm AHCAL length. The 250 mm AHCAL-to-MDT gap then puts the MDT front at the reference downstream position. Its 100 GeV muon starts 100 mm before the rotated AHCAL. Upstream 3DCal and RearCal transport are outside this simulation.

## Output and reconstruction

Simulation ROOT files contain the existing `treeEvt` branches plus explicit `vecAHCALLayer`, `vecAHCALCellX`, and `vecAHCALCellY`. The Run-4 integer cell ID in `vecHcalCellID` is row-major, one-based: `1 + (layer * nCellsY + iy) * nCellsX + ix`; legacy IDs retain their original encoding. The `vecMDT...` branches contain station/plane/tube, measured drift radius/time, wire center, closest position and along-wire coordinate, deposited energy, and Geant4 truth identifiers/kinematics. `TObjString` named `Run4GeometryConfig` stores the full geometry, placement, and field settings as JSON in each simulation and reconstruction file.

## AHCAL digitization

`DigitizeSim` reads `treeEvt` and converts `vecHcalVisibleEdepCell` (visible MeV) to an AHCAL charge and equivalent energy. The code and YAML examples are in `digitization/` (the CMake target requires `yaml-cpp`). For each cell it samples fired pixels from a Poisson distribution, applies the SiPM saturation function from `ahcal-simulation/script/EnergySumDigi.cxx`, multiplies by `gain_electrons_per_pixel` and the elementary charge to obtain fC, then clips at `dynamic_range.max_charge_fc`. It converts the clipped charge back to an equivalent MeV value using the configured MIP calibration. There is no ADC, charge noise or MIP threshold in this simplified model.

```sh
./build/DigitizeSim --input sample.sim.root digitization/configs/range_5pc.yaml digitization/configs/range_50pc.yaml
```

The config basename is the output tag. The example writes `sample.range_5pc.digi.root` and `sample.range_50pc.digi.root` beside the input. The input ROOT filename must contain exactly one `sim`; that substring is replaced by `<tag>.digi`. Configs producing the same output path are rejected. The 5 pC and 50 pC limits and gain of 10⁶ electrons per pixel in the examples are illustrative, not hardware specifications.

Each output contains `treeDigi` with the original cell IDs and visible energies; saturated pixel counts (`vecHcalSiPMPixels`); charge before and after the range limit in fC (`vecHcalChargeBeforeRangeFC`, `vecHcalChargeAfterRangeFC`); equivalent energy before the limit (`vecHcalEnergyBeforeRangeCell`); and final energy (`vecHcalDigiEnergyCell`). `HcalEnergyBeforeRangeSum`, `HcalDigiEnergySum`, and `HcalClippedCellCount` summarize each event. The output copies `Run4GeometryConfig` and stores the exact YAML as `DigitizationConfig`.

`MDTReco` reads the measured MDT radius and tube geometry from `treeEvt`, writes `treeMDTReco` in a separate file, and tests both muon charges with GenFit. It resolves left/right drift ambiguity, forms a magnetic-bend seed, and applies a Kalman fit with convergence and χ²/NDF checks. `TruthMDTTrackBuilder` groups hits by Geant4 `trackID`; this is **truth-assisted pattern recognition**. The fitter itself does not receive truth position or momentum. The result must not be interpreted as realistic tracking efficiency. `MDTRecoMethod` in its ROOT output records this limitation.

`/generator/mode gun` enables Geant4 gun examples without an input file. The default `/generator/mode root` keeps the original ROOT-input generator. `/generator/outputFileName` sets a predictable output filename for either mode. Primary positions and momenta are specified in world coordinates; they are not automatically transformed with the assembly. For a tilted detector, aim the input along the rotated local +Z axis as in `configs/run4_tilted.mac`, or transform the input ROOT vertices and momenta consistently.

## Legacy source

The original simulation workflow and `run.mac` remain available. `configs/legacy_regression.mac` runs a sample from the included ROOT input and checks that legacy branches and geometry still work.
