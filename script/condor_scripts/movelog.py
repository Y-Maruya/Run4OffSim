import os
import glob
import shutil

generators = ["EPOSLHC", "SIBYLL", "QGSJET", "central", "max", "min"]
generators_index = [i for i, gen in enumerate(generators)]
def extract_generator_name(macropath):
    for gen in generators:
        if gen in macropath:
            return gen
    return "unknown"

txt_path = "/afs/cern.ch/work/y/ymaruya/private/ahcal-simulation/mac/AHCAL_Run3_G0000_sub.txt"
macropath_pool = []
with open(txt_path, "r") as f:
    macropath_pool = [line.split() for line in f.read().splitlines()]
generator_pool = []
j=0
for macropath in macropath_pool:
    print(f"macropath: {macropath[0]}")
    generator_pool.append([extract_generator_name(macropath[0]), str(j)])
    j+=1

runnumber_pool = [[200000+generators_index[generators.index(generator)], macropath] for generator, macropath in generator_pool]

for run_number, macropath in runnumber_pool:
    print(f"Processing run number: {run_number}, macropath: {macropath}")
    generator_name = extract_generator_name(macropath)
    log_dir = f"./out/"
    log_files = glob.glob(f"{log_dir}/AHCAL_Run3_G0000_{macropath}_*.stdout")
    new_log_dir = f"/eos/project/f/faser-upgrade/AHCAL/Sim/genie/{run_number}/s0003/log"
    if not os.path.exists(new_log_dir):
        os.makedirs(new_log_dir, exist_ok=True)
    for log_file in log_files:
        print(f"Found log file: {log_file}")
        log_file_name = os.path.basename(log_file)
        new_log_file_path = os.path.join(new_log_dir, log_file_name)
        shutil.move(log_file, new_log_file_path)
        print(f"Moved {log_file} to {new_log_file_path}")





