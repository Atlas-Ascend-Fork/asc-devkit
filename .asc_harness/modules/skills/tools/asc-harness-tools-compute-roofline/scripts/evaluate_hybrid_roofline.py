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

"""Ordered AIV VF and MTE dependency model for SIMD/SIMT flows."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

import evaluate_a5_vector_roofline as simd
import evaluate_simt_roofline as simt

EvalError = simd.EvalError
ROOT = Path(__file__).resolve().parents[1]


def evaluate_case(case, hardware_db, instruction_db=None, simt_db=None):
    allowed = {
        "case_id",
        "mode",
        "hardware_variant",
        "variables",
        "active_vector_cores",
        "grid_blocks",
        "stages",
        "overlap_model",
        "target_efficiency",
        "fixed_overhead_us",
        "fixed_overhead_source",
        "ub",
        "_template",
    }
    if set(case) - allowed:
        raise EvalError(f"SIMT/hybrid case: unsupported fields {sorted(set(case) - allowed)}")
    if case.get("mode") not in ("simt", "hybrid") or not case.get("case_id"):
        raise EvalError("case_id and mode=simt|hybrid required")
    if hardware_db.get("npu_arch") != "DAV_3510":
        raise EvalError("SIMT/hybrid model supports DAV_3510 only")
    variables = {k: simt.number(v, {}, f"variable {k}") for k, v in case.get("variables", {}).items()}

    def num(value, name, **kw):
        return simt.number(value, variables, name, **kw)

    variant_name = case.get("hardware_variant") or hardware_db["default_variant"]
    if variant_name not in hardware_db["variants"]:
        raise EvalError(f"Unsupported hardware_variant {variant_name!r}")
    variant = hardware_db["variants"][variant_name]
    maximum = variant["core_counts"]["vector_core"]
    cores = num(case.get("active_vector_cores", maximum), "active_vector_cores", positive=True, integer=True)
    if cores > maximum:
        raise EvalError("active_vector_cores exceeds hardware")
    blocks = num(case.get("grid_blocks", cores), "grid_blocks", positive=True, integer=True)
    if blocks > 65535:
        raise EvalError("grid_blocks must be <=65535")
    frequency = variant["frequency"]["vector_freq_mhz"] * 1e6
    model = case.get("overlap_model", "serial")
    if model not in ("serial", "dependency"):
        raise EvalError("SIMT/hybrid overlap_model must be serial|dependency; no implicit steady-state tiling")
    ub = case.get("ub")
    if not isinstance(ub, dict) or set(ub) != {"shared_bytes", "dcache_bytes", "reserved_bytes"}:
        raise EvalError("ub requires shared_bytes, dcache_bytes, reserved_bytes")
    sizes = {k: num(v, f"ub.{k}", integer=True) for k, v in ub.items()}
    if not 32768 <= sizes["dcache_bytes"] <= 131072 or sizes["reserved_bytes"] < 8192:
        raise EvalError("SIMT UB: DCache must be 32..128 KiB and reserved space >=8 KiB")
    if sum(sizes.values()) > 262144:
        raise EvalError("SIMT UB shared + DCache + reserved exceeds 256 KiB")
    stages = case.get("stages")
    if not isinstance(stages, list) or not stages:
        raise EvalError("stages must be a non-empty list")
    if instruction_db is None or simt_db is None:
        raise EvalError(
            "instruction_db and simt_db must be supplied "
            "(built via facts_adapter from find-hardware-facts JSON outputs)"
        )
    rows, by_id, queues, ancestors = [], {}, {}, {}
    fence = None
    common_allowed = {"id", "kind", "after", "reads", "writes"}
    extras = {
        "simd_vf": {"instructions"},
        "simt_vf": {"simt"},
        "copy_in": {"bytes"},
        "copy_out": {"bytes"},
        "sync": {"cost_us", "cost_source"},
    }
    for stage in stages:
        if not isinstance(stage, dict):
            raise EvalError("stage must be an object")
        kind, sid = stage.get("kind"), stage.get("id")
        if kind not in extras or set(stage) - common_allowed - extras[kind]:
            raise EvalError(f"Unknown stage kind/fields: {stage}")
        if not isinstance(sid, str) or not sid or sid in by_id:
            raise EvalError(f"Duplicate/invalid stage id: {sid!r}")
        deps = stage.get("after", [])
        if not isinstance(deps, list) or any(not isinstance(d, str) or d not in by_id for d in deps):
            raise EvalError(f"{sid}: after must refer to preceding stage ids (no forward edges/cycles)")
        deps = set(deps)
        resource = {"simd_vf": "vector", "simt_vf": "vector", "copy_in": "mte2", "copy_out": "mte3", "sync": "sync"}[
            kind
        ]
        if resource in queues:
            deps.add(queues[resource])
        if fence:
            deps.add(fence)
        if model == "serial" and rows:
            deps.add(rows[-1]["id"])
        if kind == "sync":
            deps.update(by_id)
        elif model == "dependency" and "after" not in stage:
            raise EvalError(f"{sid}: dependency mode requires after (use [] only for independent work)")
        for access in ("reads", "writes"):
            vals = stage.get(access, [])
            if not isinstance(vals, list) or any(
                not isinstance(v, str)
                or ":" not in v
                or v.split(":", 1)[0] not in ("ub", "gm")
                or not v.split(":", 1)[1]
                for v in vals
            ):
                raise EvalError(f"{sid}: {access} must list namespaced buffers such as ub:x or gm:y")
            if kind != "sync" and access not in stage:
                raise EvalError(f"{sid}: explicit reads and writes required (may be [])")
        lineage = set(deps)
        for dep in deps:
            lineage.update(ancestors[dep])
        for earlier in rows:
            hazard = set(earlier["writes"]) & set(stage.get("reads", []) + stage.get("writes", [])) or set(
                earlier["reads"]
            ) & set(stage.get("writes", []))
            if hazard and earlier["id"] not in lineage:
                raise EvalError(f"{sid}: missing dependency/sync for buffer hazard with {earlier['id']}")
        detail, hbm_time, read, write = {}, 0.0, 0.0, 0.0
        if kind == "simt_vf":
            vf = dict(stage.get("simt", {}))
            if "grid_blocks" in vf:
                raise EvalError("grid_blocks is a kernel-wide mapping; set it at case level")
            vf["grid_blocks"] = blocks
            detail = simt.evaluate_vf(vf, variables, cores, frequency, variant, simt_db)
            duration = detail["time_us"]
            read, write = detail["memory"]["gm_read_bytes"], detail["memory"]["gm_write_bytes"]
            hbm_time = detail["memory"]["hbm_time_us"]
        elif kind == "simd_vf":
            if case["mode"] == "simt":
                raise EvalError("mode=simt cannot contain SIMD VF")
            detail = simd.evaluate_case(
                {
                    "case_id": sid,
                    "hardware_variant": variant_name,
                    "variables": variables,
                    "active_vector_cores": cores,
                    "memory": {},
                    "vector": {"instructions": stage.get("instructions")},
                    "fill_drain": False,
                },
                hardware_db,
                instruction_db,
            )
            balance = simd.core_balance_factor(blocks, cores)
            duration = detail["vector_time_us"] / balance
            detail["time_us"] = duration
            detail["core_balance"] = balance
        elif kind in ("copy_in", "copy_out"):
            size = num(stage.get("bytes"), f"{sid}.bytes")
            read, write = (size, 0) if kind == "copy_in" else (0, size)
            duration = size / variant["peak"]["gm_bandwidth_bytes_per_s"] * 1e6
            hbm_time = duration
        else:
            duration = num(stage.get("cost_us", 0), "sync.cost_us")
            if duration and not stage.get("cost_source"):
                raise EvalError("sync.cost_us requires cost_source")
            detail = {"cost_source": stage.get("cost_source", "unmodeled")}
        start = max((by_id[d]["end_us"] for d in deps), default=0.0)
        row = {
            "id": sid,
            "kind": kind,
            "resource": resource,
            "after": sorted(deps),
            "reads": stage.get("reads", []),
            "writes": stage.get("writes", []),
            "start_us": start,
            "end_us": start + duration,
            "time_us": duration,
            "gm_read_bytes": read,
            "gm_write_bytes": write,
            "hbm_time_us": hbm_time,
            "detail": detail,
        }
        rows.append(row)
        by_id[sid] = row
        ancestors[sid] = lineage
        queues[resource] = sid
        if kind == "sync":
            fence = sid
    kinds = {r["kind"] for r in rows}
    if "simt_vf" not in kinds or case["mode"] == "hybrid" and "simd_vf" not in kinds:
        raise EvalError("simt mode requires SIMT VF; hybrid mode requires both SIMD and SIMT VF")
    totals = {k: sum(r["time_us"] for r in rows if r["kind"] == k) for k in extras}
    simd_time, simt_time = totals["simd_vf"], totals["simt_vf"]
    compute_simt = sum(r["detail"]["compute_time_us"] for r in rows if r["kind"] == "simt_vf")
    direct_time = sum(r["detail"]["memory"]["time_us"] for r in rows if r["kind"] == "simt_vf")
    vf_time = simd_time + simt_time
    schedule = max(r["end_us"] for r in rows)
    shared_gm_floor = sum(r["hbm_time_us"] for r in rows)
    body = max(schedule, shared_gm_floor)
    fixed = num(case.get("fixed_overhead_us", 0), "fixed_overhead_us")
    if fixed and not case.get("fixed_overhead_source"):
        raise EvalError("fixed_overhead_us requires fixed_overhead_source")
    efficiency = num(case.get("target_efficiency", 0.6), "target_efficiency", fraction=True)
    bounds = {
        "simd_bound": simd_time,
        "simt_bound": simt_time,
        "mte2_bound": totals["copy_in"],
        "mte3_bound": totals["copy_out"],
        "sync_bound": totals["sync"],
    }
    bound = "gm_shared_bound" if shared_gm_floor > schedule else max(bounds, key=bounds.get)
    if bound == "simt_bound" and direct_time > compute_simt:
        bound = "gm_direct_bound"
    assumptions = [
        "SIMD/SIMT VF share one ordered Vector queue.",
        "Stage workloads are whole-kernel totals; no implicit tile overlap or fill/drain.",
        "The aggregate shared-HBM floor limits total traffic; it is not a bandwidth-contention simulation.",
        "MTE uses chip HBM peak; SIMD copy calibration is not applied to SIMT direct memory.",
        "Synchronization and mode-switch costs default to zero and are uncalibrated.",
    ]
    unmodeled = [
        "vf_launch_and_mode_switch",
        "register_occupancy",
        "dependent_instruction_latency",
        "ub_load_store_and_bank_conflicts",
    ]
    for row in rows:
        if row["kind"] == "simt_vf":
            assumptions.extend(row["detail"]["assumptions"])
            unmodeled.extend(row["detail"]["unmodeled_costs"])
        if row["kind"] == "sync" and row["detail"]["cost_source"] == "unmodeled":
            unmodeled.append(f"sync_latency:{row['id']}")
    return {
        "case_id": case["case_id"],
        "mode": case["mode"],
        "hardware_variant": variant_name,
        "active_vector_cores": cores,
        "grid_blocks": blocks,
        "ub": sizes,
        "tile_count": None,
        "template": case.get("_template"),
        "simt_performance_source": simt_db["source_documents"],
        "simd_time_us": simd_time,
        "simt_time_us": simt_time,
        "simt_compute_time_us": compute_simt,
        "vf_queue_time_us": vf_time,
        "vector_time_us": vf_time,
        "mte2_time_us": totals["copy_in"],
        "mte3_time_us": totals["copy_out"],
        "mte_time_us": totals["copy_in"] + totals["copy_out"],
        "gm_direct_time_us": direct_time,
        "memory": {
            "gm_read_bytes": sum(r["gm_read_bytes"] for r in rows),
            "gm_write_bytes": sum(r["gm_write_bytes"] for r in rows),
        },
        "stage_schedule_time_us": schedule,
        "shared_gm_floor_us": shared_gm_floor,
        "kernel_body_time_us": body,
        "fixed_overhead_us": fixed,
        "theoretical_time_us": body + fixed,
        "hybrid_theoretical_time_us": body + fixed,
        "target_efficiency": efficiency,
        "cp4_target_time_us": (body + fixed) / efficiency,
        "bound": bound,
        "bottleneck_stage": max(rows, key=lambda r: r["time_us"])["id"],
        "model_status": "conditional_estimate_not_simt_calibrated",
        "overlap_model": model,
        "stages": rows,
        "assumptions": list(dict.fromkeys(assumptions)),
        "unmodeled_costs": list(dict.fromkeys(unmodeled)),
    }


def render_markdown(results):
    lines = [
        "# AIV SIMD / SIMT performance model",
        "",
        "| case | template | mode | SIMD us | SIMT us | VF queue us | model us | target us | bound |",
        "| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | --- |",
    ]
    for r in results:
        lines.append(
            f"| {r['case_id']} | {r.get('template') or '-'} | {r['mode']} | {r['simd_time_us']:.6g} | "
            f"{r['simt_time_us']:.6g} | {r['vf_queue_time_us']:.6g} | "
            f"{r['theoretical_time_us']:.6g} | {r['cp4_target_time_us']:.6g} | {r['bound']} |"
        )
    for r in results:
        lines.extend(
            [
                "",
                f"## {r['case_id']}",
                "",
                f"Model status: {r['model_status']}",
                "",
                "| stage | kind | start us | end us |",
                "| --- | --- | ---: | ---: |",
            ]
        )
        lines.extend(f"| {s['id']} | {s['kind']} | {s['start_us']:.6g} | {s['end_us']:.6g} |" for s in r["stages"])
        for stage in r["stages"]:
            if stage["kind"] != "simt_vf":
                continue
            detail = stage["detail"]
            lines.extend(
                [
                    "",
                    f"SIMT {stage['id']}: threads={detail['threads']}, warps/block={detail['warps_per_block']}, "
                    f"core balance={detail['core_balance']:.6g}, tail efficiency={detail['tail_warp_efficiency']:.6g}",
                    "",
                    "| API | src → dst | lane values | elements/cycle/core | public us | modeled us |",
                    "| --- | --- | ---: | ---: | ---: | ---: |",
                ]
            )
            for inst in detail["instruction_breakdown"]:
                lines.append(
                    f"| {inst['op']} | {inst['src_dtype']} → {inst['dst_dtype']} | "
                    f"{inst['elements'] * inst['count']:.6g} | {inst['elements_per_cycle_per_core']} | "
                    f"{inst['documented_floor_us']:.6g} | {inst['time_us']:.6g} |"
                )
            mem = detail["memory"]
            lines.extend(
                [
                    "",
                    f"Direct GM: read={mem['gm_read_bytes']:.6g} B, write={mem['gm_write_bytes']:.6g} B; "
                    f"transaction factor={mem['transaction_factor']:.6g}, "
                    f"memory efficiency={mem['memory_efficiency']:.6g}, "
                    f"L2 hit ratio={mem['l2_hit_ratio']:.6g}.",
                ]
            )
        lines.extend(["", "Assumptions:", ""] + [f"- {s}" for s in r["assumptions"]])
        lines.extend(["", "Unmodeled costs:", ""] + [f"- {s}" for s in r["unmodeled_costs"]])
    return "\n".join(lines) + "\n"


def main(required_mode=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--hardware-json", type=Path, required=True, help="Hardware profile JSON (built via facts_adapter)")
    ap.add_argument(
        "--instruction-json", type=Path, required=True, help="SIMT rate database JSON (built via facts_adapter)"
    )
    ap.add_argument("--cases", type=Path, required=True, help="standard case JSONL")
    ap.add_argument("--out-json", type=Path)
    ap.add_argument("--out-md", type=Path)
    args = ap.parse_args()
    hardware = simd.load_json(args.hardware_json)
    simt_db = simd.load_json(args.instruction_json)
    cases = simd.load_cases(args.cases)
    if required_mode and any(c.get("mode") != required_mode for c in cases):
        raise EvalError(f"This evaluator requires mode={required_mode}")
    results = [evaluate_case(c, hardware, simt_db=simt_db) for c in cases]
    if args.out_json:
        args.out_json.write_text(json.dumps(results, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    report = render_markdown(results)
    if args.out_md:
        args.out_md.write_text(report, encoding="utf-8")
    print(report)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
