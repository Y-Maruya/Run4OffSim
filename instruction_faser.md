# AHCAL FASER Simulation Workflow

This note summarizes the practical workflow for running the FASER AHCAL Geant4 simulation.
It intentionally keeps only the large-scale execution flow. Detailed detector geometry
modifications and Off-Fitter based analysis are outside the scope of this instruction.

## 1. Overview

The simulation chain is:

1. Prepare the lxplus / CERN software environment.
2. Build `AHCAL-simulation`.
3. Prepare neutrino interaction input files with GENIE.
4. Convert GENIE `.ghep.root` files to `.gfaser.root`.  
(3,4. Prepare the muon flux input files)
5. Create Geant4 macro files (`.mac`) that point to the `.gfaser.root` inputs.
6. Run `SimCalModule` locally for a small test.
7. Submit large-scale simulation jobs to HTCondor.
8. Check the produced `.gfaser_calo.root` files.
9. Optionally convert / digitize the output for machine-learning datasets.

## 2. Environment Setup

Work on `lxplus`.

For the Geant4 simulation, load an LCG view that provides Geant4, ROOT, CMake, and related
dependencies. This repository includes `setup_LCG.sh`, so the simplest setup is:

```bash
source setup_LCG.sh
```

Alternatively, define an alias in `~/.bashrc`:

```bash
alias setupLCG_105="source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-el9-gcc11-opt/setup.sh"
```

Then reload the shell configuration and activate the environment:

```bash
source ~/.bashrc
setupLCG_105
```

Use the LCG version and platform that match the current lxplus environment and the branch
you are using.

## 3. Clone and Select Branch

Clone your fork of the repository:

```bash
git clone https://github.com/<user-name>/AHCAL-simulation.git
cd AHCAL-simulation
```

## 4. Build the Simulation

From the top-level `AHCAL-simulation` directory:

```bash
mkdir build
cmake ../
make -j16
make install
```

After a successful build, the executable is installed under `bin/`.
The executable name depends on the branch or local build configuration. Examples:

```bash
./bin/SimCalModule
```

Also, You need to make the GDML file for genie simulaion,
```bash
./bin/SimCalModule run_geo_test.mac 42 AHCAL.gdml
```

Whenever source files are modified, rebuild the executable before running new jobs.

## 5. Prepare GENIE Input 
[GENIE R-3_04_00](https://gitlab.cern.ch/faser/offline/geniegenerator/-/tree/d2fa89abfc0100e21ddbe5a736071a895234aa56/)

The Geant4 simulation reads neutrino interaction events from `.gfaser.root` files.
These files are usually produced from GENIE output.

The GENIE-side flow is:

1. Prepare the geometry of AHCAL and flux.
1. Run GENIE to produce `.ghep.root`.
2. Convert `.ghep.root` to `.gfaser.root`.
3. Use the `.gfaser.root` file as input to the Geant4 simulation.

GENIE setup is typically done: 
```bash
source GenieGenerator/faser/setupGenerator.sh
source GenieGenerator/faser/buildGenerator.sh
```

For later runs, rebuilding may not be necessary, but the setup commands should be run again
in each new shell/session.

Use gevgen_faser to run the GENIE simulation after the setup and build. eg.
```bash
cd $GENIE_HOME/run
gevgen_faser -l 1000 -r 1 -g $GENIE/faser/Geometry/<Geometry>.gdml -f $GENIE/faser/Fluxes/Kling_2023/<flux>.root --seed <Seed> --cross-sections $GENIE_HOME/faser_xsec/faserSplines.7TeV.xml -o faser_ahcal.1000fbInv.<flux>
```
> NOTE: Geometry from AHCAL contains P, but Genie don't calculate the cross-section of P, you have to replace the material in the gdml manually.

## 6. Convert `.ghep.root` to `.gfaser.root`

Convert GENIE output to the FASER ntuple format:

```bash
source GenieGenerator/faser/setupGenerator.sh
genie -q -b '$GENIE/faser/Ntuple/convertGHEP.C("input.ghep.root","output.gfaser.root")'
```

For many files, prepare a shell script that loops over the input files and calls
`convertGHEP.C` for each one.

Example output file name:

```text
faser_off_AHCAL0mmW_charm.central.1000ifb.0.gfaser.root
```

This `.gfaser.root` file is the input to `SimCalModule`.

## 7. Create Geant4 Macro Files

The Geant4 run conditions are controlled by `.mac` files.
A minimal FASER input macro looks like:

```text
/control/verbose 2
/run/verbose 1
/event/verbose 0
/tracking/verbose 0

/generator/inputFileName /path/to/input.gfaser.root
/generator/FixedPrimaryVertexPosition false

/run/initialize
/run/beamOn 10000
```

The important fields are:

- `/generator/inputFileName`: path to the `.gfaser.root` file.
- `/generator/FixedPrimaryVertexPosition`: usually `false` for GENIE/FASER input.
- `/run/beamOn`: number of events to process. (Need to adjust the entries)

This repository contains macro-generation scripts under:

```text
script/make_mac/
```

For example:

```text
script/make_mac/make_mac.C
script/make_mac/make_mac_off.C
script/make_mac/make_mac_off_model.C
```

Before running them, edit the input and output paths inside the macro-generation script.
Then create the macro directory and run ROOT:

```bash
mkdir -p mac
root script/make_mac/make_mac_off_model.C
```

This should generate many `.mac` files under `mac/`.

## 8. Run a Local Test

Before submitting many Condor jobs, run one small local test.

Basic command format:

```bash
./bin/<executable> <macro-file> <seed>
```

Example:

```bash
./bin/SimCalModule mac/run_0.mac 42
```

The seed should be set explicitly when running many jobs so that different Condor jobs do not
accidentally reuse the same random seed.

## 9. Submit Simulation Jobs to HTCondor

For large production, submit jobs to HTCondor.
Example submit description file:

```text
Avalie = $(Process)
Jobid = $INT(Avalie)

Universe   = Vanilla
Getenv     = True
Executable = /afs/cern.ch/user/<initial>/<user-name>/private/AHCAL-simulation/bin/SimCalModule
Arguments  = /afs/cern.ch/user/<initial>/<user-name>/private/AHCAL-simulation/mac/run_$(Jobid).mac $(Jobid)

+JobFlavour = "testmatch"

Output = out/job_$(Jobid).stdout
Error  = err/job_$(Jobid).stderr
Log    = log/job_$(Jobid).log

Queue 10
```

This repository also contains example submit files under:

```text
script/condor_scripts/
```

For example:

```text
script/condor_scripts/submit_off.sdf
script/condor_scripts/submit_off_model_central_muon.sdf
script/condor_scripts/submit_off_model_EPOSLHC_muon.sdf
```

Edit the executable path, macro path, output path, and queue size before submission.

Submit the jobs:

```bash
condor_submit submit_off.sdf
```

Check the job status:

```bash
condor_q
```

If several model-specific submit files are needed, prepare one `.sdf` file per model and submit
them one by one, or use a small shell script to submit them together.

## 10. Output Files

The expected Geant4 simulation output is a `.gfaser_calo.root` file.

Example:

```text
faser_off_AHCAL0mmW_charm.central.1000ifb.0.gfaser_calo.root
```

The output ROOT file contains calorimeter hit information such as:

After Condor jobs finish, check:

1. Whether all expected `.gfaser_calo.root` files were produced.
2. Whether the `out/`, `err/`, and `log/` files contain errors.
3. Whether a small number of output files can be opened with ROOT.

## 12. Minimal Command Summary

For a short test run:

```bash
source setup_LCG.sh
mkdir build & cd build
cmake ../
make -j4
make install
cd ../
mkdir -p mac
root script/make_mac/make_mac_off_model.C

./bin/SimCalModule mac/<>.mac 
```

For production:

```bash
condor_submit submit_off.sdf
condor_q
```

The main files to check are:

```text
mac/*.mac
out/*.stdout
err/*.stderr
log/*.log
*.gfaser_calo.root
```

