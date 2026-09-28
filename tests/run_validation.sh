#!/usr/bin/env bash
set -eo pipefail
repo_dir=$(cd "$(dirname "$0")/.." && pwd)
source "$repo_dir/setup_LCG.sh"
set -u
cmake -S "$repo_dir" -B "$repo_dir/build" -DWITH_GEANT4_UIVIS=OFF -DBUILD_MDT_RECO=ON
cmake --build "$repo_dir/build" -j4
cd "$repo_dir/build"
for name in run4_default run4_large_ahcal run4_small_cells run4_thick_scint run4_60_layers run4_mu_plus run4_field_off run4_tilted run4_fasercal_v10 legacy_regression; do
    ./SimCalModule "configs/$name.mac" 12345 > "$name.log" 2>&1
done
./MDTReco run4_default.root run4_default_reco.root
./MDTReco run4_mu_plus.root run4_mu_plus_reco.root
./MDTReco run4_tilted.root run4_tilted_reco.root
python3 "$repo_dir/tests/validate_outputs.py"
ctest -R FieldAdapters --output-on-failure
