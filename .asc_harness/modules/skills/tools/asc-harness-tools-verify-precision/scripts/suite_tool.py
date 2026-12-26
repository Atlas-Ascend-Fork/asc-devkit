#!/usr/bin/env python3
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Plan suite budgets and validate replay manifests; no device/runtime dependencies."""

import argparse
import hashlib
import json
import math
import sys
from pathlib import Path


def integer(value):
    return type(value) is int and value >= 0


def canonical(value):
    return json.dumps(value, sort_keys=True, ensure_ascii=False, allow_nan=False)


def read_json(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def nonempty(value):
    return isinstance(value, str) and bool(value.strip())


def plan(args):
    if args.hidden_count is not None and args.mode != "hidden-suite":
        raise ValueError("--hidden-count only applies to hidden-suite")
    explicit = args.hidden_count if args.hidden_count is not None else args.count
    if explicit is not None and not integer(explicit):
        raise ValueError("case count must be a nonnegative integer")
    if args.mode == "general" and explicit is None:
        raise ValueError("general mode needs --count chosen from coverage and budget")
    if args.hidden_count is not None and not nonempty(args.count_source):
        raise ValueError("--hidden-count needs --count-source for this operator/version")
    if not 0 <= args.holdout_fraction < 1:
        raise ValueError("holdout fraction must be in [0, 1)")
    count = 80 if explicit is None else explicit
    holdout = min(count - 1, math.ceil(count * args.holdout_fraction)) if count else 0
    result = {
        "schema_version": 1,
        "mode": args.mode,
        "operator": args.operator,
        "contract_version": args.contract_version,
        "target_case_count": count,
        "count_basis": (
            "confirmed_hidden_count"
            if args.hidden_count is not None
            else "explicit_budget"
            if args.count is not None
            else "initial_80"
        ),
        "count_source": args.count_source
        or ("user/task budget" if explicit is not None else "hidden-suite initial policy"),
        "split_counts": {"dev": count - holdout, "holdout": holdout},
        "holdout_fraction": args.holdout_fraction,
        "counted_cohort": "generalization",
    }
    if args.previous:
        old_bytes = Path(args.previous).read_bytes()
        old = json.loads(old_bytes)
        check_plan(old)
        for key in ("mode", "operator", "contract_version"):
            if old[key] != result[key]:
                raise ValueError(f"previous plan has different {key}; start a separate suite")
        result["previous"] = {
            "path": str(args.previous),
            "sha256": hashlib.sha256(old_bytes).hexdigest(),
            "target_case_count": old["target_case_count"],
            "delta": count - old["target_case_count"],
        }
    check_plan(result)
    return result


def check_plan(value):
    if not isinstance(value, dict):
        raise ValueError("plan must be an object")
    if value.get("schema_version") != 1 or value.get("mode") not in {"general", "hidden-suite"}:
        raise ValueError("unsupported plan schema or mode")
    for key in ("operator", "contract_version", "count_basis", "count_source"):
        if not nonempty(value.get(key)):
            raise ValueError(f"plan needs {key}")
    count = value.get("target_case_count")
    splits = value.get("split_counts")
    if not integer(count) or not isinstance(splits, dict):
        raise ValueError("invalid target count or split_counts")
    if set(splits) != {"dev", "holdout"} or not all(integer(n) for n in splits.values()):
        raise ValueError("split_counts needs nonnegative dev and holdout integers")
    if sum(splits.values()) != count or value.get("counted_cohort") != "generalization":
        raise ValueError("split counts/cohort disagree with target")


def random_recipe(value):
    if isinstance(value, dict):
        if value.get("random") is True or value.get("kind") in {"random", "uniform", "normal", "randint"}:
            return True
        return any(random_recipe(v) for v in value.values())
    return isinstance(value, list) and any(random_recipe(v) for v in value)


def configuration(value):
    """Count input configurations separately from value recipes and seeds."""
    if isinstance(value, dict):
        return {k: configuration(v) for k, v in value.items() if k != "recipe"}
    if isinstance(value, list):
        return [configuration(v) for v in value]
    return value


def check_input(value, where):
    if not isinstance(value, dict):
        raise ValueError(f"{where}: input description must be an object")
    if "items" in value:
        if not isinstance(value["items"], list):
            raise ValueError(f"{where}: TensorList items must be a list")
        for i, item in enumerate(value["items"]):
            check_input(item, f"{where}.items[{i}]")
        return
    shape = value.get("shape")
    if not isinstance(shape, list) or not all(integer(d) for d in shape):
        raise ValueError(f"{where}: shape must be a concrete nonnegative integer list")
    if not nonempty(value.get("dtype")) or not nonempty(value.get("layout")):
        raise ValueError(f"{where}: dtype and layout are required")
    if not isinstance(value.get("recipe"), dict) or not nonempty(value["recipe"].get("kind")):
        raise ValueError(f"{where}: recipe.kind is required")


def validate(args):
    budget = read_json(args.plan)
    check_plan(budget)
    ids, identities, configs = set(), {}, set()
    split_configs = {"dev": set(), "holdout": set()}
    splits = {"dev": 0, "holdout": 0}
    cohorts = {"generalization": 0, "public": 0, "regression": 0}
    mechanisms = set()
    for line_number, line in enumerate(Path(args.cases).read_text(encoding="utf-8").splitlines(), 1):
        if not line.strip():
            continue
        try:
            case = json.loads(line)
            if not isinstance(case, dict):
                raise ValueError("case must be an object")
            canonical(case)  # Reject nonfinite JSON numbers in metadata/recipes too.
            for field in ("id", "operator", "contract_version", "oracle_ref"):
                if not nonempty(case.get(field)):
                    raise ValueError(f"missing {field}")
            if case["id"] in ids:
                raise ValueError(f"duplicate id: {case['id']}")
            ids.add(case["id"])
            for field in ("operator", "contract_version"):
                if case[field] != budget[field]:
                    raise ValueError(f"{field} differs from plan")
            cohort, split = case.get("cohort"), case.get("split")
            if cohort not in cohorts or split not in splits:
                raise ValueError("invalid cohort or split")
            if not integer(case.get("seed")):
                raise ValueError("seed must be a nonnegative integer")
            if not isinstance(case.get("attrs"), dict) or not isinstance(case.get("inputs"), dict):
                raise ValueError("attrs and inputs must be objects")
            for name, value in case["inputs"].items():
                check_input(value, name)
            for field in ("mechanisms", "contract_refs", "uses"):
                value = case.get(field)
                if not isinstance(value, list) or not value or not all(nonempty(v) for v in value):
                    raise ValueError(f"{field} must be a nonempty string list")
            uses = set(case["uses"])
            if "accuracy" not in uses or not uses <= {"accuracy", "performance"}:
                raise ValueError("uses needs accuracy and optional performance")
            if case.get("expectation") not in {"success", "reject"}:
                raise ValueError("expectation must be success or reject")
            if case["expectation"] == "reject":
                if not nonempty(case.get("rejection_ref")) or "performance" in uses:
                    raise ValueError("reject needs rejection_ref and cannot be a performance case")
            cohorts[cohort] += 1
            if cohort == "generalization":
                identity = {"inputs": case["inputs"], "attrs": case["attrs"]}
                if random_recipe(case["inputs"]):
                    identity["seed"] = case["seed"]
                key = canonical(identity)
                if key in identities:
                    raise ValueError(f"duplicate replay of {identities[key]}")
                identities[key] = case["id"]
                config_key = canonical({"inputs": configuration(case["inputs"]), "attrs": case["attrs"]})
                configs.add(config_key)
                split_configs[split].add(config_key)
                mechanisms.update(case["mechanisms"])
                splits[split] += 1
        except (ValueError, TypeError) as exc:
            raise ValueError(f"line {line_number}: {exc}") from exc
    if splits != budget["split_counts"]:
        raise ValueError(f"generated splits {splits} != planned {budget['split_counts']}")
    return {
        "status": "manifest_valid",
        "scope": "structure_and_budget_only",
        "cohort_counts": cohorts,
        "split_counts": splits,
        "unique_generalization_replays": len(identities),
        "unique_parameter_configurations": len(configs),
        "parameter_configurations_shared_by_dev_holdout": len(split_configs["dev"] & split_configs["holdout"]),
        "declared_mechanisms": sorted(mechanisms),
        "not_verified": ["contract_legality", "materialized_inputs", "mechanism_triggers", "cpu_npu_results"],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("plan", help="print a budget plan; never generate operator inputs")
    p.add_argument("--mode", choices=["general", "hidden-suite"], required=True)
    p.add_argument("--operator", required=True)
    p.add_argument("--contract-version", required=True)
    count = p.add_mutually_exclusive_group()
    count.add_argument("--count", type=int)
    count.add_argument("--hidden-count", type=int)
    p.add_argument("--count-source")
    p.add_argument("--holdout-fraction", type=float, default=0.2)
    p.add_argument("--previous", type=Path)
    v = sub.add_parser("validate", help="check manifest structure, duplicates and budget")
    v.add_argument("--plan", required=True, type=Path)
    v.add_argument("--cases", required=True, type=Path)
    args = parser.parse_args()
    try:
        result = plan(args) if args.command == "plan" else validate(args)
        print(json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False))
    except (OSError, ValueError, TypeError, KeyError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
