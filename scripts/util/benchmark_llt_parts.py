# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Replay the seven x64 jobs with a complete, prebuilt tests/stub CTest tree."""

import argparse
import json
import os
import re
import subprocess
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
JOBS = (
    "adv_test",
    "adv_test_two",
    "basic_test_one",
    "basic_test_two",
    "basic_test_three",
    "basic_test_four",
    "basic_test_five",
)


def groups(build):
    manifest = ROOT / "tests/llt_chip_tasks.tsv"
    layouts = {key: {job: [] for job in JOBS} for key in ("legacy", "balanced")}
    targets = set()
    for row in manifest.read_text(encoding="utf-8").splitlines():
        if not row or row.startswith("#"):
            continue
        _, target, manual, ci, _ = row.split()
        if target in targets or not re.fullmatch(r"ascendc_ut_\w+", target):
            raise ValueError(f"Duplicate or invalid target: {target}")
        targets.add(target)
        layouts["legacy"][manual].append(target)
        layouts["balanced"][ci].append(target)
    listing = subprocess.check_output(["ctest", "--test-dir", str(build), "--show-only=json-v1"], text=True)
    actual = {test["name"] for test in json.loads(listing)["tests"]}
    if not targets or actual != targets:
        raise ValueError(f"Use a full standalone tests/stub build. Mismatched targets: {sorted(actual ^ targets)}")
    return layouts


def run_job(build, folder, names):
    if not names:
        return {"targets": 0, "seconds": 0}
    folder.mkdir()
    # Each CTest process writes its own Testing/Temporary and GCOV counters.
    (folder / "CTestTestfile.cmake").write_text(
        (build / "CTestTestfile.cmake").read_text(encoding="utf-8"), encoding="utf-8"
    )
    env = dict(os.environ, GCOV_PREFIX=str(folder / "gcov"), GCOV_PREFIX_STRIP="0")
    command = ["ctest", "-j1", "--timeout", "450", "--no-tests=error", "-R", "^(" + "|".join(names) + ")$"]
    start = time.monotonic()
    with (folder / "ctest.log").open("w") as log:
        result = subprocess.run(command, cwd=folder, env=env, stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError(f"Failed job, see {folder / 'ctest.log'}")
    return {"targets": len(names), "seconds": round(time.monotonic() - start, 2)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--reverse", action="store_true", help="Run the balanced layout first")
    args = parser.parse_args()
    layouts = groups(args.build.resolve())
    directory = Path(tempfile.mkdtemp(prefix="llt-parts-"))
    print(f"Logs and isolated counters in {directory}", flush=True)
    for layout in reversed(layouts) if args.reverse else layouts:
        start = time.monotonic()
        with ThreadPoolExecutor(max_workers=len(JOBS)) as pool:
            futures = {
                job: pool.submit(run_job, args.build.resolve(), directory / f"{layout}-{job}", names)
                for job, names in layouts[layout].items()
            }
            results = {job: task.result() for job, task in futures.items()}
        report = {"layout": layout, "wall_seconds": round(time.monotonic() - start, 2), "jobs": results}
        print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
