# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Report executable lines emitted by GCOV per architecture in a CMake Makefiles build."""

import argparse
import json
import re
import subprocess
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]


def active_flags(build):
    # A reconfigure can leave entire target directories from a previous product list.
    manifest = build / "CMakeFiles/TargetDirectories.txt"
    if not manifest.is_file():
        yield from build.rglob("*.dir/flags.make")
        return
    for entry in manifest.read_text(encoding="utf-8").splitlines():
        flags = build / entry / "flags.make"
        if flags.is_file() and build in flags.parents:
            yield flags


def collect(build, gcov):
    coverage = defaultdict(lambda: defaultdict(dict))
    missing = []
    for flags in sorted(active_flags(build)):
        arches = set(re.findall(r"-D__NPU_ARCH__=(\d+)\b", flags.read_text(encoding="utf-8")))
        if len(arches) > 1:
            raise ValueError(f"Conflicting architecture definitions in {flags}: {sorted(arches)}")
        if not arches:
            continue
        files = coverage[arches.pop()]
        notes = list(flags.parent.rglob("*.gcno"))
        if not notes:
            missing.append(str(flags.parent.relative_to(build)))
        for note in notes:
            data = subprocess.check_output([gcov, "-jt", str(note)], text=True)
            report = json.loads(data)
            # Comment-only translation units have a note but no counters to flush.
            if report["files"] and not note.with_suffix(".gcda").is_file():
                missing.append(str(note.relative_to(build)))
            for record in report["files"]:
                path = (Path(report["current_working_directory"]) / record["file"]).resolve()
                if not any(ROOT / folder in path.parents for folder in ("include", "impl")):
                    continue
                lines = files[str(path.relative_to(ROOT))]
                for line in record["lines"]:
                    number = line["line_number"]
                    lines[number] = lines.get(number, False) or line["count"] > 0
    return coverage, missing


def summary(files):
    total = sum(len(lines) for lines in files.values())
    hit = sum(sum(lines.values()) for lines in files.values())
    return {
        "hit": hit,
        "total": total,
        "percent": round(100 * hit / total, 2) if total else None,
        "uncovered": {
            path: sorted(number for number, covered in lines.items() if not covered)
            for path, lines in sorted(files.items())
        },
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--gcov", default="gcov")
    parser.add_argument("--require-arch", action="append", default=[], help="Architecture required in this run")
    parser.add_argument("--min-lines", type=float, help="Minimum line coverage percentage for each architecture")
    args = parser.parse_args()
    if args.min_lines is not None and not 0 <= args.min_lines <= 100:
        parser.error("--min-lines must be in [0, 100]")
    coverage, missing = collect(args.build.resolve(), args.gcov)
    reports = {arch: summary(files) for arch, files in coverage.items()}
    absent = sorted(set(args.require_arch) - reports.keys())
    below = sorted(
        arch
        for arch, data in reports.items()
        if args.min_lines is not None and 100 * data["hit"] < args.min_lines * data["total"]
    )
    print(
        json.dumps(
            {"missing": missing, "architectures": reports, "missing_architectures": absent, "below_threshold": below},
            indent=2,
        )
    )
    if not reports or missing or any(not data["total"] for data in reports.values()):
        raise SystemExit("Missing GCOV records or architecture data")
    if absent or below:
        raise SystemExit(f"Missing architectures {absent}, below threshold {below}")


if __name__ == "__main__":
    main()
