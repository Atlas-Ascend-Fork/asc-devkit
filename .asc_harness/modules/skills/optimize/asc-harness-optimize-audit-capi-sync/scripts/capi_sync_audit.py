# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Host-side Ascend 950 C API audit."""

import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile
import time

from analysis import audit_function, cross_candidates
from frontend import DIRECTIVE, functions


SUFFIXES = {".asc", ".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".ii"}
TARGETS = ("950", "950PR", "950DT", "dav-3510")
SKILL = Path(__file__).resolve().parents[1]


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True).encode()).hexdigest()


def input_units(args):
    if args.request:
        if args.targets or args.entry:
            raise ValueError("Pass --request or source paths and --entry")
        request = json.loads(args.request.read_text(encoding="utf-8"))
        if (
            not isinstance(request, dict)
            or request.get("schema_version") != "1"
            or request.get("target") not in TARGETS
        ):
            raise ValueError('Request requires schema_version "1" and a supported target')
        for key in ("candidate_id", "scene_id"):
            if not isinstance(request.get(key), str) or not request[key]:
                raise ValueError(f"Missing request {key}")
        raw = request.get("units")
        if not isinstance(raw, list) or not raw:
            raise ValueError("Request requires nonempty units")
        units = []
        for unit in raw:
            if not isinstance(unit, dict) or not isinstance(unit.get("file"), str):
                raise ValueError("Expected unit with file path")
            entry = unit.get("entry")
            if entry is not None and not isinstance(entry, str):
                raise ValueError("Expected string entry")
            participant = unit.get("participant")
            if participant not in (None, "AIC", "AIV0", "AIV1"):
                raise ValueError("Expected launch participant AIC, AIV0 or AIV1")
            units.append(((args.request.parent / unit["file"]).resolve(), entry, participant))
        return request, units
    if not args.targets:
        raise ValueError("Pass source files, directories or --request")
    units = set()
    for target in args.targets:
        if target.is_dir():
            for parent, directories, files in os.walk(target):
                directories[:] = [name for name in directories if not name.startswith(".")]
                units.update(
                    (Path(parent, name).resolve(), args.entry)
                    for name in files
                    if Path(name).suffix.lower() in SUFFIXES
                )
        elif target.is_file():
            units.add((target.resolve(), args.entry))
        else:
            raise ValueError(f"Missing source: {target}")
    if not units:
        raise ValueError("No source files in scan scope")
    return {"target": args.target, "candidate_id": args.candidate, "scene_id": args.scene}, [
        (path, entry, None) for path, entry in sorted(units)
    ]


def analyze(args):
    started = time.monotonic()
    request, units = input_units(args)
    report = {
        "schema_version": "1",
        "status": "ok",
        "mode": args.mode,
        "check": args.check,
        **{key: request[key] for key in ("target", "candidate_id", "scene_id")},
        "files": [],
        "events": [],
        "findings": [],
        "gaps": [],
        "accesses": [],
        "dependencies": [],
    }
    for path, entry, participant in units:
        if path.stat().st_size > 16 * 1024 * 1024:
            raise ValueError(f"Unit exceeds 16 MiB analysis limit: {path}")
        content = path.read_bytes()
        device, text = functions(content.decode("utf-8-sig"))
        name = os.path.relpath(path) if path.drive == Path.cwd().drive else str(path)
        selected = [func for func in device if (not entry or func.name == entry) and not func.vector_function]
        report["files"].append(
            {
                "path": name,
                "entry": entry,
                "sha256": hashlib.sha256(content).hexdigest(),
                "functions": [func.name for func in selected],
            }
        )
        if not selected:
            report["gaps"].append({"file": name, "reason": "No matching device entry in unit"})
        definitions = {func.name: func for func in device if func.vector_function}
        for func in selected:
            if participant:
                launch_role = "AIV" if participant.startswith("AIV") else "AIC"
                if func.role not in ("unknown", launch_role):
                    raise ValueError(f"Launch role conflicts with device qualifier in {func.name}")
                func.role = launch_role
            parts = audit_function(name, func, definitions, args.check, DIRECTIVE.search(text))
            for event in parts[0]:
                event["participant"] = participant
            for key, values in zip(("events", "findings", "gaps", "accesses", "dependencies"), parts):
                report[key].extend(values)
        if time.monotonic() - started > args.budget_ms / 1000:
            raise TimeoutError("Audit time budget exhausted")
    report["findings"].extend(cross_candidates(report["events"]))
    if not report["events"]:
        report["gaps"].append({"reason": "No explicit C API synchronization observed. Review memory dependencies."})
    cases = json.loads((SKILL / "data/cases.json").read_text(encoding="utf-8"))
    for finding in report["findings"]:
        finding["fingerprint"] = digest([finding[key] for key in ("file", "function", "rule", "event", "message")])
        finding["cases"] = [case["id"] for case in cases if case["rule"] == finding["rule"]]
    definite = any(item["confidence"] == "definite" for item in report["findings"])
    review = bool(report["gaps"] or any(item["rule"] != "CAPI-SYNC-006" for item in report["findings"]))
    report["would_decide"] = "block" if definite else "review" if review else "continue"
    report["decision"] = "review" if definite and args.mode == "shadow" else report["would_decide"]
    report["coverage"] = {
        "units": len(units),
        "functions": sum(len(item["functions"]) for item in report["files"]),
        "observed_sync_sites": len(report["events"]),
        "gaps": len(report["gaps"]),
    }
    report["source_digest"] = digest([request, report["files"]])
    report["analyzer_digest"] = digest(
        [
            (path.name, hashlib.sha256(path.read_bytes()).hexdigest())
            for path in sorted((SKILL / "scripts").glob("*.py")) + [SKILL / "data/cases.json"]
        ]
    )
    report["elapsed_ms"] = round((time.monotonic() - started) * 1000, 2)
    if args.baseline:
        parent = json.loads(args.baseline.read_text(encoding="utf-8"))
        if (
            not isinstance(parent, dict)
            or parent.get("schema_version") != "1"
            or any(parent.get(key) != report[key] for key in ("target", "scene_id", "check", "analyzer_digest"))
            or not isinstance(parent.get("findings"), list)
        ):
            raise ValueError("Baseline must use matching schema, target, scene, check and analyzer")
        if any(
            not isinstance(item, dict) or not isinstance(item.get("fingerprint"), str) for item in parent["findings"]
        ):
            raise ValueError("Invalid baseline finding fingerprint")
        before = Counter(item["fingerprint"] for item in parent["findings"])
        after = Counter(item["fingerprint"] for item in report["findings"])
        report["delta"] = {
            "parent_digest": parent.get("source_digest"),
            "added": dict(after - before),
            "resolved": dict(before - after),
        }
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    scan = parser.add_subparsers(dest="command", required=True).add_parser("scan")
    scan.add_argument("targets", nargs="*", type=Path)
    scan.add_argument("--request", type=Path)
    scan.add_argument("--baseline", type=Path, help="Compare findings with a parent report")
    scan.add_argument("--entry")
    scan.add_argument("--target", choices=TARGETS, default="950")
    scan.add_argument("--candidate", default="standalone")
    scan.add_argument("--scene", default="unspecified")
    scan.add_argument("--mode", choices=("gate", "shadow"), default="shadow")
    scan.add_argument("--check", choices=("all", "pair", "deadlock", "stale"), default="all")
    scan.add_argument("--out", type=Path, help="Evidence directory. Without it stdout holds the full report.")
    scan.add_argument("--budget-ms", type=int, default=30000)
    args = parser.parse_args()
    try:
        report = analyze(args)
        if args.out:
            args.out.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(dir=args.out, delete=False, mode="w", encoding="utf-8") as handle:
                temp = Path(handle.name)
            try:
                temp.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
                temp.replace(args.out / "report.json")
            finally:
                temp.unlink(missing_ok=True)
            summary = {
                key: report[key]
                for key in (
                    "schema_version",
                    "status",
                    "candidate_id",
                    "scene_id",
                    "source_digest",
                    "decision",
                    "would_decide",
                    "coverage",
                    "elapsed_ms",
                )
            }
            ranked = sorted(report["findings"], key=lambda item: item["confidence"] != "definite")
            if "delta" in report:
                delta = report["delta"]
                summary["delta"] = {key: sum(delta[key].values()) for key in ("added", "resolved")}
                ranked = [item for item in ranked if item["fingerprint"] in delta["added"]]
            summary.update(count=len(report["findings"]), top=ranked[:1], report=str(args.out / "report.json"))
            print(json.dumps(summary))
        else:
            print(json.dumps(report))
    except (OSError, ValueError) as error:
        print(json.dumps({"status": "error", "decision": "review", "reason": str(error)}), file=sys.stderr)
        return 3 if isinstance(error, (TimeoutError, PermissionError)) else 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
