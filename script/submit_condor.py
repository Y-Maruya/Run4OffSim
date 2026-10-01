#!/usr/bin/env python3
"""Submit Run4 simulation and reconstruction jobs to HTCondor."""

from __future__ import annotations

import argparse
import shlex
import subprocess
import sys
from pathlib import Path


SCRIPT_DIR = Path(__file__).resolve().parent
RUN4_DIR = SCRIPT_DIR.parent
SUBMIT_SH = SCRIPT_DIR / "submit.sh"
DEFAULT_FLAVORS = ("charm", "light")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Submit submit.sh jobs to HTCondor. Each job receives "
            "flavor, pool, GeometryTag, Luminosity, seed, Sim, and Reco."
        )
    )
    parser.add_argument(
        "--n_pools", "-n", required=True, type=int, help="Number of pool jobs to submit"
    )
    parser.add_argument("--geometryTag", "-g", required=True)
    parser.add_argument("--luminosity", "-l", type=int, default=1000)
    parser.add_argument(
        "--seed-base", type=int, default=42,
        help="Base random seed; each pool and flavor gets a distinct seed. Default: 42",
    )
    parser.add_argument(
        "--sim", action=argparse.BooleanOptionalAction, default=True,
        help="Run simulation. Default: enabled",
    )
    parser.add_argument(
        "--reco", action=argparse.BooleanOptionalAction, default=False,
        help="Run reconstruction. Default: disabled",
    )
    parser.add_argument(
        "--flavors",
        nargs="+",
        default=DEFAULT_FLAVORS,
        help="Run4 flavors to submit. Default: " + " ".join(DEFAULT_FLAVORS),
    )
    parser.add_argument(
        "--pool-start",
        type=int,
        default=0,
        help="First pool number. Default: 0",
    )
    parser.add_argument(
        "--job-flavour",
        default="tomorrow",
        help='CERN HTCondor JobFlavour. Default: "tomorrow"',
    )
    parser.add_argument(
        "--log-dir",
        type=Path,
        default=SCRIPT_DIR / "condor_logs",
        help="Directory for condor submit files and logs",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Do not run condor_submit or local jobs",
    )
    parser.add_argument(
        "--local",
        "--terminal",
        dest="local",
        action="store_true",
        help="Run jobs directly in this terminal instead of submitting to HTCondor",
    )
    return parser.parse_args()


def validate_args(args: argparse.Namespace) -> None:
    if args.n_pools < 1:
        raise ValueError("n_pools must be >= 1")
    if args.pool_start < 0:
        raise ValueError("--pool-start must be >= 0")
    if args.luminosity < 1:
        raise ValueError("--luminosity must be >= 1")
    if args.seed_base < 1:
        raise ValueError("--seed-base must be >= 1")
    if not args.flavors:
        raise ValueError("At least one flavor is required")
    for flavor in args.flavors:
        if not flavor or any(char.isspace() for char in flavor):
            raise ValueError("flavor names must be nonempty and contain no whitespace")
    if not args.geometryTag or any(char.isspace() for char in args.geometryTag):
        raise ValueError("--geometryTag must be nonempty and contain no whitespace")
    geometry_macro = RUN4_DIR / "configs" / "GeometryMac" / f"{args.geometryTag}.mac"
    if not geometry_macro.is_file():
        raise FileNotFoundError(f"Geometry macro not found: {geometry_macro}")
    if not SUBMIT_SH.is_file():
        raise FileNotFoundError(f"submit.sh not found: {SUBMIT_SH}")


def condor_quote(value: str | int | Path) -> str:
    return shlex.quote(str(value))


def iter_jobs(args: argparse.Namespace):
    for pool_index in range(args.n_pools):
        pool = args.pool_start + pool_index
        for flavor_index, flavor in enumerate(args.flavors):
            seed = args.seed_base + pool * len(args.flavors) + flavor_index
            yield flavor, pool, args.geometryTag, args.luminosity, seed, int(args.sim), int(args.reco)


def build_submit_file(args: argparse.Namespace) -> Path:
    flavor_label = "_".join(args.flavors)
    log_dir = args.log_dir.resolve() / args.geometryTag / flavor_label
    log_dir.mkdir(parents=True, exist_ok=True)

    submit_file = log_dir / (
        f"submit_Run4_{flavor_label}_{args.geometryTag}_"
        f"{args.luminosity}ifb_pool{args.pool_start}_n{args.n_pools}"
        f"_seed{args.seed_base}_sim{int(args.sim)}_reco{int(args.reco)}.sub"
    )

    queue_lines = []
    for job in iter_jobs(args):
        queue_lines.append(" ".join(condor_quote(item) for item in job))

    submit_text = f"""universe = vanilla
executable = /bin/bash
arguments = {condor_quote(SUBMIT_SH)} $(flavor) $(pool) $(GeometryTag) $(Luminosity) $(seed) $(Sim) $(Reco)
getenv = True

output = {condor_quote(log_dir)}/$(ClusterId).$(ProcId).out
error  = {condor_quote(log_dir)}/$(ClusterId).$(ProcId).err
log    = {condor_quote(log_dir)}/$(ClusterId).log

+JobFlavour = "{args.job_flavour}"

queue flavor,pool,GeometryTag,Luminosity,seed,Sim,Reco from (
{chr(10).join(queue_lines)}
)
"""
    submit_file.write_text(submit_text)
    return submit_file


def print_job_summary(args: argparse.Namespace) -> None:
    print(
        "Jobs: "
        f"{args.n_pools * len(args.flavors)}, "
        f"Flavors: {', '.join(args.flavors)}, "
        f"GeometryTag: {args.geometryTag}, "
        f"Luminosity: {args.luminosity}, "
        f"pool: {args.pool_start}..{args.pool_start + args.n_pools - 1}, "
        f"seed base: {args.seed_base}, Sim: {int(args.sim)}, Reco: {int(args.reco)}"
    )


def run_local_jobs(args: argparse.Namespace) -> int:
    total_jobs = args.n_pools * len(args.flavors)
    for job_index, job in enumerate(iter_jobs(args), start=1):
        command = ["/bin/bash", str(SUBMIT_SH), *(str(item) for item in job)]
        action = "Would run" if args.dry_run else "Running"
        print(f"[{job_index}/{total_jobs}] {action}: {shlex.join(command)}")
        if args.dry_run:
            continue
        result = subprocess.run(command, check=False)
        if result.returncode != 0:
            return result.returncode
    return 0


def main() -> int:
    args = parse_args()

    try:
        validate_args(args)
    except (OSError, ValueError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1

    print_job_summary(args)

    if args.local:
        print("Local mode: running jobs directly in this terminal")
        if args.dry_run:
            print("Dry run: not running local jobs")
        return run_local_jobs(args)

    try:
        submit_file = build_submit_file(args)
    except OSError as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1

    print(f"Wrote condor submit file: {submit_file}")

    if args.dry_run:
        print("Dry run: not running condor_submit")
        return 0

    result = subprocess.run(["condor_submit", str(submit_file)], check=False)
    return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
