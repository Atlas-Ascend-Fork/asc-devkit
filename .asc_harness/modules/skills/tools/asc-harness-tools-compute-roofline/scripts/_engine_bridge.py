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

"""Bridge between operator flow builders and shared SIMD/SIMT/hybrid roofline engines.

Consumes public JSON outputs exported by ``find-hardware-facts`` via ``facts_adapter``
(zero direct SQLite coupling) plus explicit caller GM/L2 bandwidth assumptions.
"""

from __future__ import annotations

import importlib
import json
import sys
from pathlib import Path

SCRIPTS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPTS_DIR))
engine = importlib.import_module("evaluate_a5_vector_roofline")
tc = importlib.import_module("perf_testcase")
hybrid = importlib.import_module("evaluate_hybrid_roofline")
adapter = importlib.import_module("facts_adapter")


class Ctx:
    """Context passed to flow builders: dtype byte widths + UB usable capacity."""

    def __init__(self, dtype_bytes, ub_bytes):
        self.dtype_bytes = dtype_bytes
        self.ub_bytes = ub_bytes
        self.elems = tc.elems
        self.tensor_bytes = lambda t: tc.tensor_bytes(t, dtype_bytes)
        self.find_input = tc.find_input
        self.expand_inputs = tc.expand_inputs


def evaluate_spec(
    build_case,
    cases_path,
    *,
    facts_json: Path | None = None,
    identity_json: Path | None = None,
    specs_json: Path | None = None,
    throughput_json: Path | None = None,
    hardware_json: Path | None = None,
    instruction_json: Path | None = None,
    simt_json: Path | None = None,
    gm_bw_tbps: float | None = None,
    l2_bw_tbps: float | None = None,
    fixed_overhead_us: float | None = None,
):
    hardware_db, instruction_db, simt_db = adapter.load_all_dbs(
        facts_json=facts_json,
        identity_json=identity_json,
        specs_json=specs_json,
        throughput_json=throughput_json,
        hardware_json=hardware_json,
        instruction_json=instruction_json,
        simt_json=simt_json,
        gm_bw_tbps=gm_bw_tbps,
        l2_bw_tbps=l2_bw_tbps,
        fixed_overhead_us=fixed_overhead_us,
    )
    dtype_bytes = {**instruction_db["dtype_bytes"], **simt_db["dtype_bytes"]}
    ub_bytes = float(hardware_db["common"]["memory_capacity_bytes_per_core"]["ub"])
    ctx = Ctx(dtype_bytes, ub_bytes)
    spec = tc.load_spec(cases_path, dtype_bytes)
    variant = spec.get("hardware_variant")

    out = []
    for case in spec["cases"]:
        attrs = tc.merged_attrs(spec, case)
        cd = build_case(case, attrs, ctx)
        cd["case_id"] = case["case_id"]
        if variant and "hardware_variant" not in cd:
            cd["hardware_variant"] = variant
        if gm_bw_tbps is not None and not hardware_json and cd.get("gm_bandwidth_model") in ("l2_aware", "l2_capacity"):
            cd["gm_bandwidth_model"] = "chip_peak"
        tc.apply_tuning(cd, case)
        mode = cd.get("mode", "simd")
        if "mode" in spec and spec["mode"] != mode:
            raise tc.TestcaseError("spec mode disagrees with flow mode")
        if mode in ("simt", "hybrid"):
            result = hybrid.evaluate_case(cd, hardware_db, instruction_db, simt_db)
        else:
            result = engine.evaluate_case(cd, hardware_db, instruction_db)
        out.append({"case": case, "case_dict": cd, "result": result})
    return spec, out


def _fmt(x):
    return f"{x:.3f}" if isinstance(x, (int, float)) else str(x)


def run_build(
    build_case,
    cases_path,
    *,
    show_case=False,
    emit_jsonl=None,
    facts_json: Path | None = None,
    identity_json: Path | None = None,
    specs_json: Path | None = None,
    throughput_json: Path | None = None,
    hardware_json: Path | None = None,
    instruction_json: Path | None = None,
    simt_json: Path | None = None,
    gm_bw_tbps: float | None = None,
    l2_bw_tbps: float | None = None,
    fixed_overhead_us: float | None = None,
):
    spec, rows = evaluate_spec(
        build_case,
        cases_path,
        facts_json=facts_json,
        identity_json=identity_json,
        specs_json=specs_json,
        throughput_json=throughput_json,
        hardware_json=hardware_json,
        instruction_json=instruction_json,
        simt_json=simt_json,
        gm_bw_tbps=gm_bw_tbps,
        l2_bw_tbps=l2_bw_tbps,
        fixed_overhead_us=fixed_overhead_us,
    )
    variant = spec.get("hardware_variant")
    derived = [r["case_dict"] for r in rows]
    results = [r["result"] for r in rows]

    if emit_jsonl:
        Path(emit_jsonl).write_text(
            "\n".join(json.dumps(c, ensure_ascii=False) for c in derived) + "\n", encoding="utf-8"
        )

    if show_case:
        print("=" * 78)
        print("Derived case dicts:")
        print("=" * 78)
        for c in derived:
            print(json.dumps(c, ensure_ascii=False))
        print()

    if any(r.get("mode") in ("simt", "hybrid") for r in results):
        print(hybrid.render_markdown(results))
        return results

    print("=" * 96)
    print(f"Operator: {spec['operator']}    variant: {variant}    engine: evaluate_a5_vector_roofline")
    print("=" * 96)
    hdr = (
        f"{'case_id':26} {'template':20} {'bound':12} {'mte2_us':>9} {'vec_us':>9} {'mte3_us':>9} "
        f"{'tiles':>9} {'theory_us':>9} {'target_us':>10}"
    )
    print(hdr)
    print("-" * len(hdr))
    for row in rows:
        r = row["result"]
        tmpl = str(row["case_dict"].get("_template", "-"))
        print(
            f"{r['case_id']:26} {tmpl:20} {r['bound']:12} "
            f"{_fmt(r['mte2_time_us']):>9} {_fmt(r['vector_time_us']):>9} {_fmt(r['mte3_time_us']):>9} "
            f"{_fmt(r['tile_count']):>9} {_fmt(r['theoretical_time_us']):>9} {_fmt(r['cp4_target_time_us']):>10}"
        )
    return results
