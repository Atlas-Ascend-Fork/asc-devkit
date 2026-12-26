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

"""Pure-JSON hardware & instruction-throughput adapter for roofline evaluation.

Consumes public JSON outputs exported by ``find-hardware-facts``
(``hardware_bundle/query.py`` with ``--format json``):

- ``--identity-json``: output of ``query.py identity --arch 3510 --format json``
- ``--specs-json``: output of ``query.py specs --arch 3510 --format json --limit 5000``
- ``--throughput-json``: output of ``query.py throughput --arch 3510 --format json --limit 5000``

Or a single combined ``--facts-json`` file containing ``{"identity": ..., "specs": ..., "throughput": ...}``,
or pre-built engine-native ``--hardware-json`` / ``--instruction-json`` / ``--simt-json``.

Zero ``sqlite3`` dependency and zero hardcoded hardware/throughput tables. External memory
bandwidth (GM/HBM/L2) is workload-dependent and must be supplied explicitly via
``--gm-bw-tbps`` or ``--hardware-json``.
"""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

DTYPE_BYTES: dict[str, float] = {
    "bool": 1,
    "int4": 0.5,
    "int4x2_t": 1,
    "int4b_t": 0.5,
    "fp4": 0.5,
    "fp4x2": 1,
    "fp4x2_e2m1_t": 1,
    "fp4x2_e1m2_t": 1,
    "int8": 1,
    "int8_t": 1,
    "uint8": 1,
    "uint8_t": 1,
    "fp8": 1,
    "float8": 1,
    "fp8_e4m3fn_t": 1,
    "fp8_e5m2_t": 1,
    "hifloat8": 1,
    "hifloat8_t": 1,
    "hi8": 1,
    "e8m0": 1,
    "fp16": 2,
    "float16": 2,
    "half": 2,
    "bf16": 2,
    "bfloat16": 2,
    "bfloat16_t": 2,
    "int16": 2,
    "int16_t": 2,
    "uint16": 2,
    "uint16_t": 2,
    "fp32": 4,
    "float32": 4,
    "float": 4,
    "int32": 4,
    "int32_t": 4,
    "uint32": 4,
    "uint32_t": 4,
    "int64": 8,
    "int64_t": 8,
    "uint64": 8,
    "uint64_t": 8,
    "fp64": 8,
    "double": 8,
    "complex32": 4,
    "complex64": 8,
}

SIMT_DTYPE_ALIASES: dict[str, str] = {
    "int": "int32",
    "int32_t": "int32",
    "unsigned int": "uint32",
    "uint32_t": "uint32",
    "int16_t": "int16",
    "uint16_t": "uint16",
    "int8_t": "int8",
    "uint8_t": "uint8",
    "int64_t": "int64",
    "uint64_t": "uint64",
    "float": "fp32",
    "float32": "fp32",
    "half": "fp16",
    "float16": "fp16",
    "bfloat16": "bf16",
    "bfloat16_t": "bf16",
    "double": "fp64",
}

OP_ALIASES: dict[str, list[str]] = {
    "add": ["Add", "Adds"],
    "sub": ["Sub", "Subs"],
    "mul": ["Mul", "Muls"],
    "div": ["Div", "Divs"],
    "fma": ["Fma", "Madd"],
    "madd": ["Madd", "Fma"],
    "max": ["Max", "Maxs"],
    "min": ["Min", "Mins"],
    "abs": ["Abs"],
    "neg": ["Neg"],
    "exp": ["Exp"],
    "ln": ["Ln", "Log"],
    "log": ["Log", "Ln"],
    "sqrt": ["Sqrt"],
    "rsqrt": ["Rsqrt"],
    "reciprocal": ["Reciprocal", "Rcp"],
    "rcp": ["Rcp", "Reciprocal"],
    "relu": ["Relu"],
    "tanh": ["Tanh"],
    "sigmoid": ["Sigmoid"],
    "cast": ["Cast", "Cvt"],
    "reduce_max": ["ReduceMax", "WholeReduceMax", "BlockReduceMax"],
    "reduce_min": ["ReduceMin", "WholeReduceMin", "BlockReduceMin"],
    "reduce_sum": ["ReduceSum", "WholeReduceSum", "BlockReduceSum"],
    "duplicate": ["Duplicate", "Dup", "Broadcast", "Fill"],
    "select": ["Select"],
    "cmp": ["Compare", "Cmp"],
    "load": ["Load", "LoadAlign"],
    "store": ["Store", "StoreAlign"],
}


def _extract_rows(payload: Any, *, required_columns: set[str] | None = None) -> list[dict[str, Any]]:
    """Extract row dicts from a hardware_bundle query.py JSON envelope or plain row list."""
    if payload is None:
        return []
    if isinstance(payload, list):
        return [r for r in payload if isinstance(r, dict)]
    if not isinstance(payload, dict):
        return []
    if isinstance(payload.get("rows"), list):
        return [r for r in payload["rows"] if isinstance(r, dict)]
    container = payload.get("data") if isinstance(payload.get("data"), dict) else payload
    tables = container.get("tables")
    if isinstance(tables, list):
        matched: list[dict[str, Any]] = []
        for tbl in tables:
            if not isinstance(tbl, dict):
                continue
            cols = set(tbl.get("columns") or [])
            rows = tbl.get("rows") or []
            if required_columns:
                if (
                    required_columns <= cols
                    or rows
                    and isinstance(rows[0], dict)
                    and required_columns <= set(rows[0].keys())
                ):
                    matched.extend(r for r in rows if isinstance(r, dict))
            else:
                matched.extend(r for r in rows if isinstance(r, dict))
        return matched
    return []


def _min_scalar_spec(spec_rows: list[dict[str, Any]], subject: str, metric: str, default: float) -> float:
    vals = [
        float(r["value_numeric"])
        for r in spec_rows
        if str(r.get("arch_code") or "3510") == "3510"
        and r.get("subject") == subject
        and r.get("metric_code") == metric
        and r.get("value_numeric") is not None
    ]
    return min(vals) if vals else default


def build_hardware_db_from_json(
    identity_payload: Any,
    specs_payload: Any,
    *,
    gm_bw_tbps: float | None = None,
    l2_bw_tbps: float | None = None,
    fixed_overhead_us: float | None = None,
    caller_override: dict[str, Any] | None = None,
    source_label: str = "find-hardware-facts-json",
) -> dict[str, Any]:
    spec_rows = _extract_rows(specs_payload, required_columns={"subject", "metric_code"})
    sku_rows = _extract_rows(identity_payload, required_columns={"sku_code", "vector_core_count"})
    if not sku_rows and not (caller_override and caller_override.get("variants")):
        raise ValueError(
            "No DAV_3510 SKU rows found in --identity-json / --facts-json. Export them via "
            "`query.py identity --arch 3510 --format json` or supply full variants in --hardware-json."
        )

    ub_phys = _min_scalar_spec(spec_rows, "AI_CORE/AIV/UB", "capacity", 262144.0)
    ub_usable = 253952.0 if ub_phys >= 262144.0 else ub_phys
    l1_cap = _min_scalar_spec(spec_rows, "AI_CORE/AIC/L1", "capacity", 524288.0)
    l0a_cap = _min_scalar_spec(spec_rows, "AI_CORE/AIC/L0A", "capacity", 65536.0)
    l0b_cap = _min_scalar_spec(spec_rows, "AI_CORE/AIC/L0B", "capacity", 65536.0)
    l0c_cap = _min_scalar_spec(spec_rows, "AI_CORE/AIC/L0C", "capacity", 262144.0)
    ub_align = _min_scalar_spec(spec_rows, "AI_CORE/AIV/UB", "alignment", 32.0)
    ub_bg = _min_scalar_spec(spec_rows, "AI_CORE/AIV/UB", "bank_group_count", 8.0)

    if gm_bw_tbps is None and not caller_override:
        raise ValueError(
            "Workload GM bandwidth is not hardcoded in hardware_bundle (varies by workload). "
            "Pass `--gm-bw-tbps <TB/s>` (e.g. `--gm-bw-tbps 1.5`) or `--hardware-json <caller_profile.json>`."
        )
    gm_bps = (gm_bw_tbps or 0.0) * 1e12
    l2_bps = (l2_bw_tbps * 1e12) if l2_bw_tbps else (gm_bps * 2.5 if gm_bps else 0.0)

    variants: dict[str, dict[str, Any]] = {}
    for row in sku_rows:
        if str(row.get("arch_code") or "3510") != "3510":
            continue
        sku_code = str(row["sku_code"])
        sku_key = sku_code.lower()
        aic = int(row.get("cube_core_count") or 32)
        aiv = int(row.get("vector_core_count") or (aic * 2))
        freq_hz = row.get("clock_frequency_hz")
        freq_mhz = round(float(freq_hz if freq_hz is not None else 1.65e9) / 1e6, 2)
        variants[sku_key] = {
            "label": sku_code,
            "core_counts": {"ai_core": aic, "cube_core": aic, "vector_core": aiv},
            "frequency": {"cube_freq_mhz": freq_mhz, "vector_freq_mhz": freq_mhz},
            "peak": {
                "gm_bandwidth_bytes_per_s": gm_bps,
                "l2_bandwidth_bytes_per_s": l2_bps,
                "vector_fp16_ops_per_s": aiv * freq_mhz * 1e6 * 256,
            },
        }

    default_variant = (
        "ascend950pr_9589" if "ascend950pr_9589" in variants else (next(iter(variants), "ascend950pr_9589"))
    )
    hw: dict[str, Any] = {
        "schema_version": 1,
        "name": "Ascend950",
        "soc_version": "ASCEND950",
        "npu_arch": "DAV_3510",
        "npu_arch_macro": 3510,
        "default_variant": default_variant,
        "source_facts": source_label,
        "common": {
            "memory_capacity_bytes_per_core": {
                "ub": int(ub_usable),
                "l1": int(l1_cap),
                "l0a": int(l0a_cap),
                "l0b": int(l0b_cap),
                "l0c": int(l0c_cap),
            },
            "alignment": {
                "ub_block_bytes": int(ub_align),
                "ub_bank_group_num": int(ub_bg),
                "ub_bank_num": int(ub_bg * 2),
                "ub_subbank_num": int(ub_bg * 8),
            },
            "overheads": {"min_launch_floor_us": float(fixed_overhead_us or 0.0)},
        },
        "variants": variants,
    }
    if caller_override:
        for k, v in caller_override.items():
            if k == "common" and isinstance(v, dict):
                for ck, cv in v.items():
                    if isinstance(cv, dict) and isinstance(hw["common"].get(ck), dict):
                        hw["common"][ck].update(cv)
                    else:
                        hw["common"][ck] = cv
            elif k == "variants" and isinstance(v, dict):
                for vk, vv in v.items():
                    key_l = vk.lower()
                    if key_l in hw["variants"] and isinstance(vv, dict):
                        for pk, pv in vv.items():
                            if isinstance(pv, dict) and isinstance(hw["variants"][key_l].get(pk), dict):
                                hw["variants"][key_l][pk].update(pv)
                            else:
                                hw["variants"][key_l][pk] = pv
                    else:
                        hw["variants"][key_l] = vv
            else:
                hw[k] = v
    return hw


def build_instruction_dbs_from_json(
    throughput_payload: Any, *, source_label: str = "find-hardware-facts-json"
) -> tuple[dict[str, Any], dict[str, Any]]:
    rows_all = _extract_rows(throughput_payload, required_columns={"op_name", "throughput"})
    rows_3510 = [r for r in rows_all if str(r.get("arch_code") or "3510") == "3510"]
    reg_rows = [r for r in rows_3510 if r.get("api_layer") in ("reg_api", "c_api")]
    simt_rows = [r for r in rows_3510 if r.get("api_layer") == "simt_api"]

    if not reg_rows and not simt_rows:
        raise ValueError(
            "No DAV_3510 instruction throughput rows found in --throughput-json / --facts-json. Export them via "
            "`query.py throughput --arch 3510 --format json --limit 5000`."
        )

    exec_models: dict[str, dict[str, Any]] = {
        "alu_2slot_t1": {
            "unit": "vector_alu",
            "issue_slots": 2,
            "throughput_cycles": 1,
            "dtype_byte_rule": "dtype_bytes",
        },
        "alu_2slot_t2": {
            "unit": "vector_alu",
            "issue_slots": 2,
            "throughput_cycles": 2,
            "dtype_byte_rule": "dtype_bytes",
        },
        "alu_1slot_t1": {
            "unit": "vector_alu",
            "issue_slots": 1,
            "throughput_cycles": 1,
            "dtype_byte_rule": "dtype_bytes",
        },
        "alu_1slot_t2": {
            "unit": "vector_alu",
            "issue_slots": 1,
            "throughput_cycles": 2,
            "dtype_byte_rule": "dtype_bytes",
        },
        "alu_1slot_t4": {
            "unit": "vector_alu",
            "issue_slots": 1,
            "throughput_cycles": 4,
            "dtype_byte_rule": "dtype_bytes",
        },
    }
    instructions: dict[str, dict[str, Any]] = {}

    def register_model(unit: str, slots: int, cycles: float, byte_rule: str) -> str:
        s = max(1, int(slots or 1))
        c = max(0.25, float(cycles or 1.0))
        key = f"{unit}_{s}slot_t{c:g}_{byte_rule}"
        if key not in exec_models:
            exec_models[key] = {"unit": unit, "issue_slots": s, "throughput_cycles": c, "dtype_byte_rule": byte_rule}
        return key

    grouped: dict[str, list[dict[str, Any]]] = {}
    for r in reg_rows:
        grouped.setdefault(str(r["op_name"]).lower(), []).append(r)

    for op_low, rows in grouped.items():
        dtypes: set[str] = set()
        pairs: list[dict[str, str]] = []
        dtype_models: dict[str, dict[str, str]] = {}
        first_model = "alu_2slot_t1"
        is_conv = False
        for r in rows:
            sd = str(r.get("src_dtype") or "").strip()
            dd = str(r.get("dst_dtype") or sd).strip()
            unit = str(r.get("sub_pipeline") or "vector_alu")
            slots = int(r.get("issue_slots") or 2)
            cyc = float(r.get("issue_cycles") or 1.0)
            b_rule = "max_src_dst_bytes" if (sd and dd and sd != dd) else "dtype_bytes"
            mkey = register_model(unit, slots, cyc, b_rule)
            if not dtypes:
                first_model = mkey
            if sd:
                dtypes.add(sd)
            if dd and dd != sd:
                is_conv = True
                pairs.append({"src_dtype": sd, "dst_dtype": dd})
                model_obj = {"execution_model": mkey}
                dtype_models[f"{sd}->{dd}"] = model_obj
                dtype_models[f"{sd}_to_{dd}"] = model_obj
            elif sd:
                dtype_models[sd] = {"execution_model": mkey}

        entry: dict[str, Any] = {
            "default_execution_model": first_model,
            "supported_dtypes": sorted(dtypes),
            "dtype_execution_models": dtype_models,
        }
        if is_conv and pairs:
            entry["supported_dtype_pairs"] = pairs

        names = set(OP_ALIASES.get(op_low, []))
        names.add(op_low)
        names.add("".join(w.capitalize() for w in op_low.split("_")))
        for r in rows:
            if r.get("api_name"):
                names.add(str(r["api_name"]))
        for name in names:
            instructions.setdefault(name, entry)

    instruction_db = {
        "schema_version": 1,
        "name": "ascend950_vector_instruction_types_from_facts_json",
        "source_documents": {"facts_json": source_label},
        "bytes_per_instruction": 256,
        "dtype_bytes": dict(DTYPE_BYTES),
        "instruction_defaults": {"default_execution_model": "alu_2slot_t1"},
        "execution_model_defaults": exec_models,
        "instructions": instructions,
    }

    non_hp_ops = {
        ("hexp", "fp16"),
        ("hlog", "fp16"),
        ("h2exp", "half2"),
        ("h2log", "half2"),
        ("expf", "fp32"),
        ("sqrtf", "fp32"),
    }
    simt_entries = []
    for r in simt_rows:
        op_name = str(r.get("api_name") or r.get("op_name"))
        sd = str(r.get("src_dtype") or "").strip()
        dd = str(r.get("dst_dtype") or sd).strip()
        sd_c = SIMT_DTYPE_ALIASES.get(sd, sd) if sd else None
        dd_c = SIMT_DTYPE_ALIASES.get(dd, dd) if dd else None
        item: dict[str, Any] = {
            "op": op_name,
            "src_dtype": sd_c,
            "dst_dtype": dd_c,
            "elements_per_cycle": float(r["throughput"]),
            "notes": str(r.get("notes") or ""),
        }
        if (op_name, sd_c) in non_hp_ops:
            item["mode"] = "non_high_precision"
        simt_entries.append(item)

    simt_db = {
        "schema_version": 1,
        "name": "ascend950_simt_instruction_types_from_facts_json",
        "source_documents": {"facts_json": source_label},
        "warp_size": 32,
        "dtype_aliases": dict(SIMT_DTYPE_ALIASES),
        "dtype_bytes": dict(DTYPE_BYTES),
        "entries": simt_entries,
    }
    return instruction_db, simt_db


def _load_json(path: Path | None) -> Any:
    if path is None:
        return None
    p = path.expanduser().resolve()
    if not p.is_file():
        raise FileNotFoundError(f"JSON input file not found: {p}")
    return json.loads(p.read_text(encoding="utf-8"))


def load_all_dbs(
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
) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any]]:
    bundle = _load_json(facts_json) or {}
    id_payload = _load_json(identity_json) if identity_json else bundle.get("identity")
    sp_payload = _load_json(specs_json) if specs_json else bundle.get("specs")
    th_payload = _load_json(throughput_json) if throughput_json else bundle.get("throughput")
    override = _load_json(hardware_json)

    src_label = str(facts_json or throughput_json or identity_json or hardware_json or "caller-json")
    hw = build_hardware_db_from_json(
        id_payload,
        sp_payload,
        gm_bw_tbps=gm_bw_tbps,
        l2_bw_tbps=l2_bw_tbps,
        fixed_overhead_us=fixed_overhead_us,
        caller_override=override,
        source_label=src_label,
    )

    if instruction_json and simt_json:
        vec_db = _load_json(instruction_json)
        simt_db = _load_json(simt_json)
    else:
        vec_auto, simt_auto = build_instruction_dbs_from_json(th_payload, source_label=src_label)
        vec_db = _load_json(instruction_json) if instruction_json else vec_auto
        simt_db = _load_json(simt_json) if simt_json else simt_auto
    return hw, vec_db, simt_db
