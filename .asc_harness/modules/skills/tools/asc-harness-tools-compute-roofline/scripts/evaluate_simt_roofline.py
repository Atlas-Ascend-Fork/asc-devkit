#!/usr/bin/env python3
# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

"""SIMT API throughput and direct-memory estimates; public rates, no fitted constants."""

from __future__ import annotations

import math
from pathlib import Path

import evaluate_a5_vector_roofline as simd

EvalError = simd.EvalError
ROOT = Path(__file__).resolve().parents[1]


def number(value, variables, name, *, positive=False, integer=False, fraction=False):
    if value is None or isinstance(value, bool):
        raise EvalError(f"{name}: expected a number/expression")
    result = simd.safe_eval(value, variables)
    if positive and result <= 0 or integer and not result.is_integer():
        raise EvalError(f"{name}: invalid value {value!r}")
    if fraction and not 0 < result <= 1:
        raise EvalError(f"{name}: must be in (0,1]")
    return result


def canonical(dtype, db):
    return db["dtype_aliases"].get(dtype, dtype)


def instruction(inst, variables, cores, frequency, db, lane_efficiency=1.0):
    allowed = {
        "op",
        "dtype",
        "src_dtype",
        "dst_dtype",
        "elements",
        "count",
        "efficiency",
        "mode",
        "active_fraction",
        "counting_unit",
    }
    if not isinstance(inst, dict) or set(inst) - allowed:
        raise EvalError(f"SIMT instruction: unknown fields or invalid object: {inst}")
    if "dtype" in inst and "src_dtype" in inst:
        raise EvalError("SIMT: use dtype or src_dtype, not both")
    if "dtype" not in inst and "src_dtype" not in inst:
        raise EvalError("SIMT instruction requires dtype (null for no input)")
    src = canonical(inst.get("src_dtype", inst.get("dtype")), db)
    dst = canonical(inst.get("dst_dtype", src), db)
    matches = []
    for entry_item in db["entries"]:
        if entry_item["op"] == inst.get("op") and entry_item["src_dtype"] == src and entry_item["dst_dtype"] == dst:
            matches.append(entry_item)
    if len(matches) != 1:
        raise EvalError(f"Undocumented SIMT API/type pair: {inst.get('op')} {src}->{dst}")
    entry = matches[0]
    if entry.get("mode") and inst.get("mode") != entry["mode"]:
        raise EvalError(f"{inst['op']}: requires explicit mode={entry['mode']}")
    if inst.get("mode") not in (None, "default", entry.get("mode")):
        raise EvalError(f"Undocumented SIMT mode: {inst.get('mode')}")
    if inst.get("counting_unit", "api_value") != "api_value":
        raise EvalError("SIMT elements must count API-typed lane values, not Warps/scalar components")
    elements = number(inst.get("elements"), variables, "elements", integer=True)
    count = number(inst.get("count", 1), variables, "count", integer=True)
    efficiency = number(inst.get("efficiency", 1), variables, "efficiency", fraction=True)
    active = number(inst.get("active_fraction", 1), variables, "active_fraction", fraction=True)
    work = elements * count
    floor = work / (entry["elements_per_cycle"] * cores * frequency) * 1e6
    return {
        "op": inst["op"],
        "src_dtype": src,
        "dst_dtype": dst,
        "elements": elements,
        "count": count,
        "counting_unit": "api_value",
        "elements_per_cycle_per_core": entry["elements_per_cycle"],
        "documented_floor_us": floor,
        "time_us": floor / (efficiency * active * lane_efficiency),
        "mode": inst.get("mode", "default"),
        "efficiency": efficiency,
        "active_fraction": active,
        "lane_efficiency": lane_efficiency,
    }


def memory_times(memory, variables, variant):
    allowed = {
        "gm_read_bytes",
        "gm_write_bytes",
        "memory_efficiency",
        "transaction_factor",
        "l2_hit_ratio",
        "l2_bandwidth_bytes_per_s",
        "bandwidth_source",
    }
    if not isinstance(memory, dict) or set(memory) - allowed:
        raise EvalError("SIMT memory: unknown fields")
    read = number(memory.get("gm_read_bytes", 0), variables, "gm_read_bytes")
    write = number(memory.get("gm_write_bytes", 0), variables, "gm_write_bytes")
    eff = number(memory.get("memory_efficiency", 1), variables, "memory_efficiency", fraction=True)
    factor = number(memory.get("transaction_factor", 1), variables, "transaction_factor", positive=True)
    if factor < 1:
        raise EvalError("transaction_factor must be >=1")
    hit = number(memory.get("l2_hit_ratio", 0), variables, "l2_hit_ratio")
    if hit > 1:
        raise EvalError("l2_hit_ratio must be in [0,1]")
    bw = float(variant["peak"]["gm_bandwidth_bytes_per_s"])
    l2bw = 0
    if hit:
        if not memory.get("bandwidth_source"):
            raise EvalError("L2 hits require explicit l2_bandwidth_bytes_per_s and bandwidth_source")
        l2bw = number(memory.get("l2_bandwidth_bytes_per_s"), variables, "l2_bandwidth", positive=True)
    hbm_bytes = (read + write) * factor * (1 - hit)
    l2_bytes = (read + write) * factor * hit
    hbm_time = hbm_bytes / bw * 1e6 / eff
    l2_time = l2_bytes / l2bw * 1e6 / eff if hit else 0
    return {
        "gm_read_bytes": read,
        "gm_write_bytes": write,
        "hbm_bytes": hbm_bytes,
        "hbm_time_us": hbm_time,
        "time_us": max(hbm_time, l2_time),
        "memory_efficiency": eff,
        "transaction_factor": factor,
        "l2_hit_ratio": hit,
    }


def evaluate_vf(vf, variables, cores, frequency, variant, db):
    allowed = {
        "instructions",
        "threads",
        "grid_blocks",
        "branch_efficiency",
        "branch_paths",
        "mixed_model",
        "memory",
        "unmodeled_costs",
    }
    if not isinstance(vf, dict) or set(vf) - allowed:
        raise EvalError(f"SIMT VF: unknown fields {set(vf) - allowed if isinstance(vf, dict) else vf}")
    raw_threads = vf.get("threads")
    if isinstance(raw_threads, list):
        if not 1 <= len(raw_threads) <= 3:
            raise EvalError("threads: one to three dimensions required")
        threads = math.prod(number(v, variables, "threads", positive=True, integer=True) for v in raw_threads)
    else:
        threads = number(raw_threads, variables, "threads", positive=True, integer=True)
    if threads > 1024:
        raise EvalError("SIMT threads per VF block must be <=1024")
    blocks = number(vf.get("grid_blocks", cores), variables, "grid_blocks", positive=True, integer=True)
    warp = int(db["warp_size"])
    tail_eff = threads / (math.ceil(threads / warp) * warp)
    balance = blocks / (cores * math.ceil(blocks / cores))
    branch_eff = number(vf.get("branch_efficiency", 1), variables, "branch_efficiency", fraction=True)
    mixed = vf.get("mixed_model", "serial_estimate")
    if mixed not in ("serial_estimate", "instruction_floor"):
        raise EvalError("mixed_model must be serial_estimate|instruction_floor")
    paths = vf.get("branch_paths", [])
    if not isinstance(paths, list):
        raise EvalError("branch_paths must be an array")
    if paths and branch_eff != 1:
        raise EvalError("branch_paths and branch_efficiency must not double-count divergence")
    rows = []
    groups = [("common", 1, vf.get("instructions", []))]
    fractions = 0
    for path in paths:
        if not isinstance(path, dict) or set(path) - {"name", "active_fraction", "instructions"}:
            raise EvalError("branch path: unknown fields")
        fraction = number(path.get("active_fraction"), variables, "path.active_fraction", fraction=True)
        fractions += fraction
        groups.append((path.get("name", "path"), fraction, path.get("instructions")))
    if fractions > 1 + 1e-9:
        raise EvalError("mutually exclusive branch active fractions must sum to <=1")
    estimate, floor, serial = 0.0, 0.0, 0.0
    for name, fraction, instructions in groups:
        if not isinstance(instructions, list):
            raise EvalError("instructions must be a list")
        local = []
        for inst in instructions:
            if not isinstance(inst, dict):
                raise EvalError("SIMT instruction must be an object")
            if paths and number(inst.get("active_fraction", 1), variables, "active_fraction", fraction=True) != 1:
                raise EvalError("use path.active_fraction rather than per-instruction fraction with branch_paths")
            row = instruction(inst, variables, cores, frequency, db, tail_eff * balance * branch_eff * fraction)
            row["path"] = name
            local.append(row)
        by_api = {}
        for row in local:
            key = (row["op"], row["src_dtype"], row["dst_dtype"])
            by_api[key] = by_api.get(key, 0) + row["time_us"]
        path_floor = max(by_api.values(), default=0)
        path_serial = sum(row["time_us"] for row in local)
        estimate += path_serial if mixed == "serial_estimate" else path_floor
        floor += path_floor
        serial += path_serial
        rows.extend(local)
    if not rows:
        raise EvalError("SIMT VF requires at least one documented instruction")
    memory = memory_times(vf.get("memory", {}), variables, variant)
    unmodeled = vf.get("unmodeled_costs", [])
    if not isinstance(unmodeled, list) or any(not isinstance(s, str) for s in unmodeled):
        raise EvalError("unmodeled_costs must be an array of strings")
    return {
        "time_us": max(estimate, memory["time_us"]),
        "compute_time_us": estimate,
        "instruction_floor_us": floor,
        "serial_instruction_estimate_us": serial,
        "threads": int(threads),
        "warps_per_block": math.ceil(threads / warp),
        "tail_warp_efficiency": tail_eff,
        "core_balance": balance,
        "grid_blocks": int(blocks),
        "mixed_model": mixed,
        "instruction_breakdown": rows,
        "memory": memory,
        "unmodeled_costs": unmodeled,
        "assumptions": [
            "SIMT rates are published throughput, not dependent latency.",
            "API-typed lane values are counted; packed scalar components are not doubled.",
            "Cross-API overlap follows mixed_model, not a calibrated SIMT resource map.",
            "Compute/direct-memory overlap is an optimistic roofline bound.",
            "Unspecified memory efficiency=1, transaction factor=1, L2 hit ratio=0.",
            "Register occupancy, dependency latency and VF launch costs are not calibrated.",
        ],
    }


def evaluate_case(case, hardware_db, instruction_db=None):
    from evaluate_hybrid_roofline import evaluate_case as evaluate

    if case.get("mode") != "simt":
        raise EvalError("SIMT evaluator requires mode=simt")
    if instruction_db is None:
        raise EvalError(
            "SIMT evaluator requires instruction_db (built via facts_adapter from find-hardware-facts JSON)"
        )
    return evaluate(case, hardware_db, simt_db=instruction_db)


if __name__ == "__main__":
    from evaluate_hybrid_roofline import main

    raise SystemExit(main(required_mode="simt"))
