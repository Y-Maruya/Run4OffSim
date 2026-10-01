#!/bin/bash
# set -euo pipefail

if [ "$#" -ne 7 ]; then
    echo "Usage: $0 <flavor> <pool> <GeometryTag> <Luminosity> <seed> <Sim> <Reco>" >&2
    exit 2
fi

flavor=$1
pool=$2
GeometryTag=$3
Luminosity=$4
seed=$5
Sim=$6
Reco=$7

outdir=/eos/project/f/faser-upgrade/AHCAL/Run4/genie/${GeometryTag}
HomeDir=/afs/cern.ch/work/y/ymaruya/private/Run4OffSim
cd "$HomeDir/script"
source /cvmfs/sft.cern.ch/lcg/views/LCG_109a/x86_64-el9-gcc13-opt/setup.sh
mkdir -p "$HomeDir/configs/OutputMac/$GeometryTag"
./make_mac/make_mac_full_run4.exe "$flavor" "$pool" "$GeometryTag" "$Luminosity"

MacPath="$HomeDir/configs/OutputMac/$GeometryTag/${flavor}_${Luminosity}_pool${pool}.mac"

case "$Sim" in
    1|true|True|yes|YES)
        "$HomeDir/build/SimCalModule" "$MacPath" "$seed"
        ;;
    0|false|False|no|NO|"")
        echo "Simulation Skipped"
        ;;
    *)
        echo "Error: Sim must be 0/1, true/false, or yes/no: $Sim" >&2
        exit 1
        ;;
esac

case "$Reco" in
    1|true|True|yes|YES)
        simfile="$outdir/faser_AHCAL_Run4_${GeometryTag}.${flavor}.${Luminosity}ifb.${pool}.sim.root"
        recofile="$outdir/faser_AHCAL_Run4_${GeometryTag}.${flavor}.${Luminosity}ifb.${pool}.reco.root"
        "$HomeDir/build/MDTReco" "$simfile" "$recofile"
        ;;
    0|false|False|no|NO|"")
        echo "Reconstruction Skipped"
        ;;
    *)
        echo "Error: Reco must be 0/1, true/false, or yes/no: $Reco" >&2
        exit 1
        ;;
esac

echo "Finished"
