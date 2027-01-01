# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Builds the farmer's files for Unreal from a ready-made body, her fitted head and our own hair and pictures.

Needs Python 3.13 with Blender as a module, not Blender itself, whose own Python has no OpenCV:

    pip install bpy==5.3.1 numpy opencv-python-headless
    python Art/Blender/make_farmer.py --rocketbox DIR --out-dir DIR [--work-dir DIR] [--compare]

--rocketbox is a copy of https://github.com/microsoft/Microsoft-Rocketbox (MIT), commit 0943055. Its avatars are
not committed here. Only three are read: Sports_Female_01, Sports_Female_02 and Female_Adult_01.

The steps are the files in farmer/, and each one says what it reads and writes. They run one after the other, in
about two minutes together, and two runs give the same result. Painting needs about 9 GB of memory. --steps runs only some of them, by name, when
the work folder holds what they need. --compare then measures the result against Art/Export/Farmer.

Write to a folder of your own first. Art/Export/Farmer is what EditorScripts/ImportFarmer.py brings into the game.
How a person is made, and why this way: Docs/Design/HumanCharacterSteps.md.
"""

import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
KEPT = HERE.parent / "Export" / "Farmer"
STEPS = ["join_bodies", "shape_body", "make_shoes", "lay_hair", "join_head", "paint_pictures", "fit_to_mannequin",
         "finish_pictures", "make_pose_and_hair_file"]


def run(step, environment):
    start = time.monotonic()
    result = subprocess.run([sys.executable, "-m", f"farmer.{step}"], cwd=HERE, env=environment,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    # Blender as a module can end with status 0 after an error, so the text is checked too.
    if result.returncode or "Traceback (most recent call last)" in result.stdout:
        sys.exit(f"{result.stdout}\n{step} failed")
    for line in result.stdout.splitlines():
        if line.startswith("##"):
            print("   ", line[3:])
    print(f"{step}: {time.monotonic() - start:.0f} s", flush=True)


def main():
    parser = argparse.ArgumentParser(description="Builds the farmer's files for Unreal.")
    parser.add_argument("--rocketbox", type=Path, required=True, help="a copy of Microsoft-Rocketbox")
    parser.add_argument("--out-dir", type=Path, required=True, help="where the files for Unreal go")
    parser.add_argument("--work-dir", type=Path, help="where the steps leave files for each other; a temporary "
                        "folder that is removed afterwards if left out")
    parser.add_argument("--steps", default=",".join(STEPS), help="only these, separated by commas")
    parser.add_argument("--compare", action="store_true", help="measure the result against Art/Export/Farmer")
    args = parser.parse_args()
    steps = args.steps.split(",")
    unknown = set(steps) - set(STEPS)
    if unknown:
        parser.error(f"unknown steps: {', '.join(sorted(unknown))}; there are {', '.join(STEPS)}")
    if args.compare and args.out_dir.resolve() == KEPT:
        parser.error("--compare needs another --out-dir: this one would overwrite the files it compares with")
    with tempfile.TemporaryDirectory() as temporary:
        work = args.work_dir or Path(temporary)
        for folder in (work, args.out_dir):
            folder.mkdir(parents=True, exist_ok=True)
        # A fixed hash seed: the order of a set of names decides how some bone weights are rounded.
        environment = dict(os.environ, PYTHONHASHSEED="0", PYTHONDONTWRITEBYTECODE="1",
                           VESTIGE_ROCKETBOX=str(args.rocketbox.resolve()),
                           VESTIGE_FARMER_WORK=str(work.resolve()), VESTIGE_FARMER_OUT=str(args.out_dir.resolve()))
        for step in [step for step in STEPS if step in steps] + ["compare"] * args.compare:
            run(step, environment)


if __name__ == "__main__":
    main()
