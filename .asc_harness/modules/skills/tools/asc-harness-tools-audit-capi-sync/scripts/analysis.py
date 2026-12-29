# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""950 C API event, participant, MIX12 protocol, static budget, and buffer evidence analysis."""

from __future__ import annotations

import ast
import re
from collections import defaultdict
from functools import lru_cache

from frontend import CONTROL, DIRECTIVE, calls
from frontend import functions as frontend_functions
from regions import regional_checks

PAIR = {"asc_sync_notify", "asc_sync_wait"}
CROSS = re.compile(r"asc_sync_(inter|subblock|block|intra)_(arrive|wait)$")
PIPES = {"PIPE_MTE1", "PIPE_MTE2", "PIPE_MTE3", "PIPE_M", "PIPE_V", "PIPE_S", "PIPE_FIX"}
SIMPLE = {
    "asc_init",
    "asc_copy_gm2ub_align",
    "asc_copy_ub2gm_align",
    "sizeof",
    "alignas",
    "static_cast",
    "reinterpret_cast",
    "const_cast",
    "decltype",
    "asc_get_block_idx",
    "asc_get_block_num",
    "asc_get_sub_block_id",
    "asc_get_sub_block_num",
    "asc_set_gm2l1_nz_para",
    "asc_set_l0c_copy_nz_para",
    "asc_set_l0c_copy_channel_para",
    "asc_copy_gm2l1",
    "asc_copy_gm2l1_align",
    "asc_copy_gm2l1_nd2nz",
    "asc_copy_gm2l1_dn2nz",
    "asc_copy_l12l0a",
    "asc_copy_l12l0b",
    "asc_copy_l12l0b_trans",
    "asc_copy_l12l0b_transpose",
    "asc_copy_l12ub",
    "asc_copy_ub2l1",
    "asc_copy_l0c2gm",
    "asc_copy_l0c2l1",
    "asc_copy_gm2ub",
    "asc_copy_ub2gm",
    "asc_fill_l1",
    "asc_fill_l0a",
    "asc_fill_l0b",
    "asc_update_mask_b32",
    "asc_update_mask_b16",
    "asc_update_mask_b8",
    "asc_update_mask_b64",
    "asc_loadalign",
    "asc_storealign",
    "asc_loadalign_unpack",
    "asc_storealign_pack",
    "asc_loadunalign",
    "asc_storeunalign",
    "asc_add",
    "asc_sub",
    "asc_mul",
    "asc_div",
    "asc_max",
    "asc_min",
    "asc_exp",
    "asc_log",
    "asc_add_scalar",
    "asc_sub_scalar",
    "asc_mul_scalar",
    "asc_max_scalar",
    "asc_min_scalar",
    "asc_fma",
    "asc_madd",
    "asc_cast",
    "asc_dup",
    "asc_duplicate_scalar",
    "asc_exp_sub",
    "asc_reduce_max",
    "asc_reduce_sum",
    "asc_all_max",
    "asc_all_sum",
    "asc_bcast",
    "asc_select",
    "asc_cmp_lt",
    "asc_cmp_gt",
    "MIX12_MAKE_TOKEN",
    "MIX12_BLOCK_ID",
    "MIX12_SUB_BLOCK_ID",
    "MIX12_TRACE_EVENT",
}
BARRIERS = {"asc_sync", "asc_sync_pipe", "asc_sync_data_barrier"}
AIV_PIPES = {"PIPE_S", "PIPE_V", "PIPE_MTE2", "PIPE_MTE3"}
AIC_DESTINATIONS = {
    "PIPE_S": {"PIPE_MTE2", "PIPE_FIX"},
    "PIPE_M": {"PIPE_MTE1", "PIPE_FIX"},
    "PIPE_MTE1": {"PIPE_M", "PIPE_MTE2", "PIPE_FIX"},
    "PIPE_MTE2": {"PIPE_S", "PIPE_MTE1", "PIPE_FIX"},
    "PIPE_FIX": {"PIPE_S", "PIPE_M", "PIPE_MTE1", "PIPE_MTE2"},
}
SHORTCUTS = {
    "asc_sync_mte2": ("PIPE_MTE2", ("PIPE_MTE3", "PIPE_V")),
    "asc_sync_mte3": ("PIPE_MTE3", ("PIPE_MTE2", "PIPE_V")),
    "asc_sync_vec": ("PIPE_V", ("PIPE_MTE2", "PIPE_MTE3", "PIPE_S")),
}

MIX12_OPS = {
    "MIX12_AIC_PUBLISH_READY": ("AIC", "publish_ready"),
    "MIX12_AIV_WAIT_READY": ("AIV", "wait_ready"),
    "MIX12_AIV_RELEASE": ("AIV", "release"),
    "MIX12_AIV_RELEASE_PIPE": ("AIV", "release"),
    "MIX12_AIC_WAIT_RELEASE": ("AIC", "wait_release"),
    "MIX12_L0C2UB": ("AIC", "l0c2ub"),
}

# Independent dav-3510 SRAM static caps (C7: L0A/L0B/L0C are separate SRAMs, NOT one shared 256K pool).
DAV3510_SRAM_LIMITS = {
    "l0a_bytes": 64 * 1024,  # 65536
    "l0b_bytes": 64 * 1024,  # 65536
    "l0c_bytes": 256 * 1024,  # 262144 (hardware L0C)
    "static_cc_bytes": 128 * 1024,  # 131072 (conservative static __cc__ budget)
    "l1_bytes": 512 * 1024,  # 524288
    "ub_bytes_simd": 256 * 1024,  # 262144
    "ub_bytes_simt": 224 * 1024,  # 229376
}

TYPE_SIZES = {
    "int8_t": 1,
    "uint8_t": 1,
    "char": 1,
    "unsigned char": 1,
    "signed char": 1,
    "bool": 1,
    "fp8_e4m3fn_t": 1,
    "fp8_e5m2_t": 1,
    "hifloat8_t": 1,
    "half": 2,
    "bfloat16_t": 2,
    "__fp16": 2,
    "int16_t": 2,
    "uint16_t": 2,
    "short": 2,
    "float": 4,
    "int32_t": 4,
    "uint32_t": 4,
    "int": 4,
    "unsigned": 4,
    "unsigned int": 4,
    "double": 8,
    "int64_t": 8,
    "uint64_t": 8,
    "size_t": 8,
    "long": 8,
}

BLOCK_ID_RE = re.compile(r"\b(?:asc_get_block_idx\s*\(|MIX12_BLOCK_ID\s*\(|block_idx\b|GetBlockIdx\s*\()")
SUB_BLOCK_ID_RE = re.compile(r"\b(?:asc_get_sub_block_id\s*\(|MIX12_SUB_BLOCK_ID\s*\()")
MIX_QUAL_RE = re.compile(r"__mix__\s*\(\s*(\d+)\s*,\s*(\d+)\s*\)")
SIMT_RE = re.compile(
    r"\b(?:__simt__|__NPU_COMPILER_INTERNAL_PURE_SIMT__|ASC_ENABLE_SIMT|DAV3510_SIMT_MODE)\b|--enable-simt"
)
CONST_DEF_RE = re.compile(
    r"\b(?:static\s+)?(?:constexpr|const)\s+(?:unsigned\s+)?(?:[\w:]+)\s+([A-Za-z_]\w*)\s*=\s*([^;]+);"
)
LOCAL_INT_INIT_RE = re.compile(
    r"\b(?:const\s+)?(?:uint32_t|int32_t|uint64_t|int64_t|size_t|int|unsigned)\s+([A-Za-z_]\w*)\s*=\s*([^;]+);"
)
SRAM_ARRAY_RE = re.compile(
    r"\b(__ubuf__|__cbuf__|__ca__|__cb__|__cc__)\s+(?:const\s+)?([A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s+"
    r"([A-Za-z_]\w*)\s*((?:\[[^\]]+\])+)"
)
UB_CAST_RE = re.compile(r"reinterpret_cast\s*<\s*__ubuf__\s+([A-Za-z_]\w*)\s*\*\s*>\s*\(([^)]+)\)")
TOKEN_DECL_RE = re.compile(
    r"\bMix12Token\s+([A-Za-z_]\w*)\s*(?:=\s*(?:MIX12_MAKE_TOKEN\s*\(|Mix12Token\s*\{|\{)|\{)\s*([^;{}()]+?)\s*[})]\s*;"
)
UNPACK_CALL_RE = re.compile(r"\basc_loadalign_unpack\s*(?:<\s*([^>]+)\s*>)?\s*\(([^;)]*)\)")


def literal(value):
    match = re.fullmatch(r"(?:EVENT_ID)?(-?(?:0[xX][0-9a-fA-F]+|0|[1-9]\d*))[uUlL]*", value.strip())
    return int(match[1], 0) if match else None


def _safe_eval_int(expr: str, env: dict[str, int]) -> int | None:
    """Safely evaluate integer C++ constexpr arithmetic expressions."""
    if not expr or len(expr) > 300:
        return None
    cleaned = expr.strip()
    cleaned = re.sub(r"static_cast\s*<[^>]+>\s*\(([^()]+)\)", r"(\1)", cleaned)
    cleaned = re.sub(
        r"\bsizeof\s*\(\s*([A-Za-z_][\w\s:]*?)\s*\)",
        lambda m: (
            str(TYPE_SIZES.get(m.group(1).strip().split("::")[-1], 0))
            if m.group(1).strip().split("::")[-1] in TYPE_SIZES
            else m.group(0)
        ),
        cleaned,
    )
    cleaned = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", cleaned)
    cleaned = cleaned.replace("/", "//")
    try:
        tree = ast.parse(cleaned, mode="eval")
    except SyntaxError:
        return None

    def _eval(node):
        if isinstance(node, ast.Expression):
            return _eval(node.body)
        if isinstance(node, ast.Constant) and isinstance(node.value, (int, bool)):
            return int(node.value)
        if isinstance(node, ast.Name):
            return env.get(node.id)
        if isinstance(node, ast.UnaryOp):
            operand = _eval(node.operand)
            if operand is None:
                return None
            if isinstance(node.op, ast.UAdd):
                return +operand
            if isinstance(node.op, ast.USub):
                return -operand
            if isinstance(node.op, ast.Invert):
                return ~operand
            return None
        if isinstance(node, ast.BinOp):
            left = _eval(node.left)
            right = _eval(node.right)
            if left is None or right is None:
                return None
            if isinstance(node.op, ast.Add):
                return left + right
            if isinstance(node.op, ast.Sub):
                return left - right
            if isinstance(node.op, ast.Mult):
                return left * right
            if isinstance(node.op, ast.FloorDiv):
                return None if right == 0 else left // right
            if isinstance(node.op, ast.Mod):
                return None if right == 0 else left % right
            if isinstance(node.op, ast.LShift):
                return left << right if 0 <= right <= 60 else None
            if isinstance(node.op, ast.RShift):
                return left >> right if 0 <= right <= 60 else None
            if isinstance(node.op, ast.BitAnd):
                return left & right
            if isinstance(node.op, ast.BitOr):
                return left | right
            if isinstance(node.op, ast.BitXor):
                return left ^ right
        return None

    return _eval(tree)


def extract_constants(source_text: str) -> dict[str, int]:
    """Resolve file- and function-scope constexpr/const integer constants iteratively."""
    env: dict[str, int] = {
        "kL0ABytesMax": DAV3510_SRAM_LIMITS["l0a_bytes"],
        "kL0BBytesMax": DAV3510_SRAM_LIMITS["l0b_bytes"],
        "kL0CBytesMax": DAV3510_SRAM_LIMITS["l0c_bytes"],
        "kStaticCcBytesMax": DAV3510_SRAM_LIMITS["static_cc_bytes"],
        "kL1BytesMax": DAV3510_SRAM_LIMITS["l1_bytes"],
        "kUbBytesSimdMax": DAV3510_SRAM_LIMITS["ub_bytes_simd"],
        "kUbBytesSimtMax": DAV3510_SRAM_LIMITS["ub_bytes_simt"],
    }
    raw_defs = CONST_DEF_RE.findall(source_text)
    for _ in range(4):
        progressed = False
        for name, expr in raw_defs:
            if name in env:
                continue
            val = _safe_eval_int(expr, env)
            if val is not None:
                env[name] = val
                progressed = True
        if not progressed:
            break
    return env


def _matching_braces(text: str) -> dict[int, int]:
    stack = []
    pairs = {}
    for match in re.finditer(r"[{}]", text):
        ch = match.group()
        if ch == "{":
            stack.append(match.start())
        elif stack:
            pairs[stack.pop()] = match.start()
    return pairs


def _extract_role_spans(
    body: str,
) -> tuple[list[tuple[int, int]], list[tuple[int, int]], list[tuple[int, int]], list[tuple[int, int, str]]]:
    """Return (aic_spans, aiv_spans, loop_spans, cond_spans) in function body."""
    braces = _matching_braces(body)
    aic_spans, aiv_spans, loop_spans, cond_spans = [], [], [], []
    for m in re.finditer(r"\bif\s*\(?\s*ASC_IS_AIC\s*\)?\s*\{", body):
        end = braces.get(m.end() - 1)
        if end is not None:
            aic_spans.append((m.end() - 1, end))
    for m in re.finditer(r"\bif\s*\(?\s*ASC_IS_AIV\s*\)?\s*\{", body):
        end = braces.get(m.end() - 1)
        if end is not None:
            aiv_spans.append((m.end() - 1, end))
    for m in re.finditer(r"\b(?:for|while)\s*\([^;{}]*(?:;[^;{}]*;[^;{}]*)?\)\s*\{", body):
        end = braces.get(m.end() - 1)
        if end is not None:
            loop_spans.append((m.end() - 1, end))
    for m in re.finditer(r"\bif\s*\(([^(){}]*)\)\s*\{", body):
        cond_expr = m.group(1).strip()
        if cond_expr in ("ASC_IS_AIC", "ASC_IS_AIV"):
            continue
        end = braces.get(m.end() - 1)
        if end is not None:
            cond_spans.append((m.end() - 1, end, cond_expr))
    return aic_spans, aiv_spans, loop_spans, cond_spans


def _in_spans(offset: int, spans: list[tuple[int, int]]) -> bool:
    return any(start <= offset <= end for start, end in spans)


def _split_top_level_commas(raw: str) -> list[str]:
    parts, depth, start = [], 0, 0
    for idx, ch in enumerate(raw):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "," and depth == 0:
            parts.append(raw[start:idx].strip())
            start = idx + 1
    tail = raw[start:].strip()
    if tail or parts:
        parts.append(tail)
    return parts


def _parse_token_fields(raw_token: str, token_vars: dict[str, tuple[str, str, str]], env: dict[str, int]) -> dict:
    """Parse a Mix12Token expression into {epoch_expr, slot_expr, channel_expr, slot_lit, channel_lit}."""
    expr = raw_token.strip()
    fields = None
    if expr in token_vars:
        fields = token_vars[expr]
    else:
        m = re.fullmatch(r"(?:MIX12_MAKE_TOKEN\s*\(|Mix12Token\s*\{|\{)\s*(.+?)\s*[})]", expr)
        if m:
            parts = _split_top_level_commas(m.group(1))
            if len(parts) == 3:
                fields = (parts[0], parts[1], parts[2])
    if fields is None:
        return {
            "raw": expr,
            "epoch_expr": expr,
            "slot_expr": expr,
            "channel_expr": expr,
            "slot_lit": None,
            "channel_lit": None,
            "resolved": False,
        }
    epoch_expr, slot_expr, channel_expr = fields
    slot_lit = _safe_eval_int(slot_expr, env)
    channel_lit = _safe_eval_int(channel_expr, env)
    return {
        "raw": expr,
        "epoch_expr": epoch_expr,
        "slot_expr": slot_expr,
        "channel_expr": channel_expr,
        "slot_lit": slot_lit,
        "channel_lit": channel_lit,
        "resolved": True,
    }


def _mix_ratio_for_function(full_source: str, func_name: str) -> tuple[int, int] | None:
    pattern = re.compile(
        r"__global__[^;{]*?__mix__\s*\(\s*(\d+)\s*,\s*(\d+)\s*\)[^;{]*?\b" + re.escape(func_name) + r"\s*\(", re.DOTALL
    )
    m = pattern.search(full_source)
    if m:
        return int(m.group(1)), int(m.group(2))
    return None


def _launcher_grid_info(full_source: str, func_name: str, env: dict[str, int]) -> tuple[bool, bool, list[str]]:
    """Return (has_launcher, multi_block_possible, raw_grid_exprs) for <<<grid, ...>>> launches of func_name."""
    pattern = re.compile(r"\b" + re.escape(func_name) + r"\s*(?:<[^>]*>)?\s*<<<\s*([^,>]+)")
    matches = list(pattern.finditer(full_source))
    if not matches:
        return False, False, []
    local_env = dict(env)
    for name, expr in LOCAL_INT_INIT_RE.findall(full_source):
        if name not in local_env:
            val = _safe_eval_int(expr, local_env)
            if val is not None:
                local_env[name] = val
    raw_grids = []
    multi_possible = False
    for m in matches:
        grid_expr = m.group(1).strip()
        raw_grids.append(grid_expr)
        val = _safe_eval_int(grid_expr, local_env)
        if val is None or val > 1:
            multi_possible = True
    return True, multi_possible, raw_grids


def check_sram_budgets(path: str, function, full_source: str, env: dict[str, int]) -> tuple[dict, list[dict]]:
    """Compute independent dav-3510 SRAM static usage and emit definite findings on overflow."""
    simt_mode = bool(SIMT_RE.search(full_source))
    ub_limit = DAV3510_SRAM_LIMITS["ub_bytes_simt"] if simt_mode else DAV3510_SRAM_LIMITS["ub_bytes_simd"]
    totals = {"__ca__": 0, "__cb__": 0, "__cc__": 0, "__cbuf__": 0, "__ubuf__": 0}
    allocs = []
    findings = []
    base = {"file": path, "function": function.name}

    local_env = dict(env)
    for name, expr in CONST_DEF_RE.findall(function.body):
        val = _safe_eval_int(expr, local_env)
        if val is not None:
            local_env[name] = val

    for m in SRAM_ARRAY_RE.finditer(function.body):
        space, dtype_raw, var_name, dims_raw = m.groups()
        dtype_key = re.sub(r"\s+", " ", dtype_raw.strip())
        elem_size = TYPE_SIZES.get(dtype_key)
        if elem_size is None:
            continue
        elems = 1
        resolved_all = True
        for dim_m in re.finditer(r"\[([^\]]+)\]", dims_raw):
            dim_val = _safe_eval_int(dim_m.group(1), local_env)
            if dim_val is None or dim_val < 0:
                resolved_all = False
                break
            elems *= dim_val
        if resolved_all:
            nbytes = elems * elem_size
            totals[space] += nbytes
            line = function.start_line + function.body.count("\n", 0, m.start())
            allocs.append({"space": space, "var": var_name, "dtype": dtype_key, "bytes": nbytes, "line": line})

    # Track explicit UB pointer offsets (e.g., reinterpret_cast<__ubuf__ float*>(offset))
    ub_offsets = []
    for m in UB_CAST_RE.finditer(function.body):
        dtype_key = m.group(1).strip()
        off_expr = m.group(2).strip()
        off_val = _safe_eval_int(off_expr, local_env)
        if off_val is not None:
            line = function.start_line + function.body.count("\n", 0, m.start())
            ub_offsets.append((off_val, dtype_key, off_expr, line))

    # Estimate UB slot high-water mark when ub_slots uses explicit offsets
    ub_slot_size = None
    for candidate_key in ("kUbSlotBytes", "kUbTileBytes", "kUbWorkBytes", "UB_SLOT_BYTES", "SLOT_BYTES"):
        if candidate_key in local_env:
            ub_slot_size = local_env[candidate_key]
            break
    if ub_offsets:
        max_off = max(item[0] for item in ub_offsets)
        inferred_ub = max_off + (ub_slot_size if ub_slot_size is not None else 0)
        totals["__ubuf__"] = max(totals["__ubuf__"], inferred_ub)

    ub_explicit_offsets = []
    for off, dt, ex, ln in ub_offsets:
        ub_explicit_offsets.append({"offset_bytes": off, "dtype": dt, "expr": ex, "line": ln})
    resources = {
        "l0a_bytes": totals["__ca__"],
        "l0a_limit_bytes": DAV3510_SRAM_LIMITS["l0a_bytes"],
        "l0b_bytes": totals["__cb__"],
        "l0b_limit_bytes": DAV3510_SRAM_LIMITS["l0b_bytes"],
        "l0c_bytes": totals["__cc__"],
        "l0c_limit_bytes": DAV3510_SRAM_LIMITS["l0c_bytes"],
        "static_cc_bytes": totals["__cc__"],
        "static_cc_limit_bytes": DAV3510_SRAM_LIMITS["static_cc_bytes"],
        "l1_bytes": totals["__cbuf__"],
        "l1_limit_bytes": DAV3510_SRAM_LIMITS["l1_bytes"],
        "ub_bytes": totals["__ubuf__"],
        "ub_limit_bytes": ub_limit,
        "simt_mode": simt_mode,
        "allocations": allocs,
        "ub_explicit_offsets": ub_explicit_offsets,
        "violations": [],
        "ok": True,
    }

    checks = [
        (
            "L0A",
            totals["__ca__"],
            DAV3510_SRAM_LIMITS["l0a_bytes"],
            "L0A (__ca__) static allocation exceeds 64 KiB cap",
        ),
        (
            "L0B",
            totals["__cb__"],
            DAV3510_SRAM_LIMITS["l0b_bytes"],
            "L0B (__cb__) static allocation exceeds 64 KiB cap",
        ),
        (
            "L0C",
            totals["__cc__"],
            DAV3510_SRAM_LIMITS["l0c_bytes"],
            "L0C (__cc__) allocation exceeds 256 KiB hardware cap",
        ),
        (
            "STATIC_CC",
            totals["__cc__"],
            DAV3510_SRAM_LIMITS["static_cc_bytes"],
            "Static __cc__ allocation exceeds 128 KiB dav-3510 cap",
        ),
        (
            "L1",
            totals["__cbuf__"],
            DAV3510_SRAM_LIMITS["l1_bytes"],
            "L1 (__cbuf__) static allocation exceeds 512 KiB cap",
        ),
        (
            "UB",
            totals["__ubuf__"],
            ub_limit,
            f"UB (__ubuf__) static allocation exceeds {ub_limit // 1024} KiB {'SIMT' if simt_mode else 'SIMD'} cap",
        ),
    ]
    for region_name, used, limit, msg in checks:
        if used > limit:
            resources["ok"] = False
            resources["violations"].append({"region": region_name, "used_bytes": used, "limit_bytes": limit})
            findings.append(
                {
                    **base,
                    "line": function.start_line,
                    "rule": "CAPI-STATIC-SRAM",
                    "message": msg,
                    "event": [region_name, str(used), str(limit)],
                    "confidence": "definite",
                    "evidence": {
                        "region": region_name,
                        "used_bytes": used,
                        "limit_bytes": limit,
                        "simt_mode": simt_mode,
                    },
                }
            )

    return resources, findings


def check_unpack_half(path: str, function, env: dict[str, int], full_source: str = "") -> list[dict]:
    """Static pre-compile block for asc_loadalign_unpack(half) with literal/mask lane width > 64."""
    findings = []
    base = {"file": path, "function": function.name}
    body = function.body
    if "asc_loadalign_unpack" not in body:
        return findings

    local_env = dict(env)
    for name, expr in CONST_DEF_RE.findall(body):
        val = _safe_eval_int(expr, local_env)
        if val is not None:
            local_env[name] = val
    for name, expr in LOCAL_INT_INIT_RE.findall(body):
        val = _safe_eval_int(expr, local_env)
        if val is not None:
            local_env[name] = val

    half_vars = set(
        re.findall(
            r"\b(?:(?:__ubuf__|__gm__|const)\s+)*(?:half|__fp16)\b(?:\s+const\b)?(?:\s*\*\s*|\s+)([A-Za-z_]\w*)", body
        )
    )
    half_vars.update(re.findall(r"\bvector_half\s+([A-Za-z_]\w*)", body))
    # Also check function parameters declared as half in the enclosing source signature
    if full_source:
        sig_pat = re.compile(r"\b" + re.escape(function.name) + r"\s*\(([^;{}()]*)\)\s*(?:const\s*)?\{", re.DOTALL)
        for sm in sig_pat.finditer(full_source):
            for param in sm.group(1).split(","):
                param_decl = param.split("=", 1)[0]
                if re.search(r"\b(?:half|__fp16|vector_half)\b", param_decl):
                    words = re.findall(r"\w+", param_decl)
                    if words:
                        half_vars.add(words[-1])
    uses_b16_mask = "asc_update_mask_b16" in body

    for m in UNPACK_CALL_RE.finditer(body):
        tparam = (m.group(1) or "").strip()
        args_raw = m.group(2)
        args = _split_top_level_commas(args_raw) if args_raw.strip() else []
        line = function.start_line + body.count("\n", 0, m.start())

        is_half = (
            "half" in tparam
            or any(re.search(r"\bhalf\b", arg) for arg in args)
            or any(any(re.search(r"\b" + re.escape(v) + r"\b", arg) for v in half_vars) for arg in args)
        )
        if not is_half:
            continue

        # Check 1: explicit literal/const argument > 64 (e.g. lane count / width / remain)
        bad_lanes = None
        bad_reason = None
        for arg in args:
            val = _safe_eval_int(arg, local_env)
            if val is not None and val > 64:
                bad_lanes = val
                bad_reason = f"literal/const lane width {val} > 64"
                break

        # Check 2: nearby explicit lane/mask vars > 64 or b16 128-lane mask.
        # Multi-iteration loops with `remain > 64` + `asc_update_mask_b32(remain)` are legal because
        # `asc_update_mask_b32` clamps each beat to <= 64 lanes; only flag `remain`/`remaining` > 64
        # when `asc_update_mask_b32` is NOT active in the window (or when `asc_update_mask_b16` is used).
        window_start = max(0, m.start() - 400)
        window_end = m.end() + 120
        window = body[window_start:window_end]
        has_b32_mask_in_window = "asc_update_mask_b32" in window
        has_b16_mask_in_window = uses_b16_mask and "asc_update_mask_b16" in window
        if bad_lanes is None and has_b16_mask_in_window:
            bad_lanes = 128
            bad_reason = "asc_update_mask_b16 produces 128-lane mask for asc_loadalign_unpack(half) (max 64)"
        if bad_lanes is None:
            for lane_var in ("valid_half_lanes", "mask_lanes", "lanes", "lane_width"):
                val = local_env.get(lane_var)
                if val is not None and val > 64 and re.search(r"\b" + lane_var + r"\b", window):
                    bad_lanes = val
                    bad_reason = f"{lane_var}={val} exceeds 64 half lanes for unpacked b32 vector"
                    break
        if bad_lanes is None and not has_b32_mask_in_window:
            for lane_var in ("remain", "remaining"):
                val = local_env.get(lane_var)
                if val is not None and val > 64 and re.search(r"\b" + lane_var + r"\b", window):
                    bad_lanes = val
                    bad_reason = f"{lane_var}={val} exceeds 64 half lanes without asc_update_mask_b32 clamping"
                    break

        if bad_lanes is not None:
            findings.append(
                {
                    **base,
                    "line": line,
                    "rule": "CAPI-STATIC-UNPACK-HALF",
                    "message": f"asc_loadalign_unpack(half) exceeds 64-lane limit: {bad_reason}",
                    "event": ["asc_loadalign_unpack", "half", str(bad_lanes)],
                    "confidence": "definite",
                    "evidence": {"observed_lanes": bad_lanes, "max_lanes": 64, "reason": bad_reason},
                }
            )

    return findings


def _strip_cpp_comments(text: str) -> str:
    return re.sub(r"//[^\n]*|/\*[\s\S]*?\*/", " ", text or "")


ASSIGNMENT_RE = re.compile(r"\b([A-Za-z_]\w*)\s*=\s*([^;]+);")


def _block_derived_names(body: str, seeds: set[str] | None = None) -> set[str]:
    """Resolve local variables that depend on a block id through a fixed point."""
    derived = set(seeds or ())
    derived.add("block_idx")
    assignments = list(ASSIGNMENT_RE.finditer(body))
    for match in assignments:
        if BLOCK_ID_RE.search(match.group(2)):
            derived.add(match.group(1))
    for _ in range(len(assignments) + 1):
        added = set()
        for match in assignments:
            lhs, rhs = match.group(1), match.group(2)
            if lhs not in derived and any(re.search(r"\b" + re.escape(name) + r"\b", rhs) for name in derived):
                added.add(lhs)
        if not added:
            break
        derived.update(added)
    return derived


def _gm_params_for_function(function, full_source: str) -> set[str]:
    all_gm_symbols = set(re.findall(r"__gm__\s+(?:const\s+)?[\w:]+\s*\*\s*([A-Za-z_]\w*)", full_source))
    return {
        name
        for name in all_gm_symbols
        if name in function.params or re.search(r"\b" + re.escape(name) + r"\b", function.body)
    }


@lru_cache(maxsize=32)
def _parsed_functions(full_source: str):
    parsed, _ = frontend_functions(full_source)
    return tuple(parsed)


def _gm_pointer_expressions(body: str, gm_param: str):
    """Yield only the offset or subscript expression immediately after a GM pointer."""
    for match in re.finditer(r"\b" + re.escape(gm_param) + r"\b", body):
        index = match.end()
        while index < len(body) and body[index].isspace():
            index += 1
        if index >= len(body) or body[index] not in "+[":
            continue
        if body[index] == "[":
            depth = 1
            end = index + 1
            while end < len(body) and depth:
                if body[end] == "[":
                    depth += 1
                elif body[end] == "]":
                    depth -= 1
                end += 1
            if depth == 0:
                start_index = index + 1
                end_index = end - 1
                yield body[start_index:end_index]
            continue
        start = index + 1
        end = start
        depth = 0
        while end < len(body):
            char = body[end]
            if char in "([":
                depth += 1
            elif char in ")]":
                if depth == 0:
                    break
                depth -= 1
            elif char in ",;" and depth == 0:
                break
            end += 1
        yield body[start:end]


def _gm_use_with_derived(body: str, gm_params: set[str], derived: set[str]) -> bool:
    if not gm_params:
        return False
    for gm_param in gm_params:
        for expression in _gm_pointer_expressions(body, gm_param):
            if BLOCK_ID_RE.search(expression) or any(
                re.search(r"\b" + re.escape(name) + r"\b", expression) for name in derived
            ):
                return True
    return False


def _called_helper_spans(body: str, helper_name: str) -> list[str]:
    pattern = re.compile(r"\b" + re.escape(helper_name) + r"\b\s*(?:<[^;{}()]*>)?\s*\(")
    result = []
    for match in pattern.finditer(body):
        open_pos = match.end() - 1
        depth = 0
        end = None
        for offset in range(open_pos, len(body)):
            char = body[offset]
            if char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
                if depth == 0:
                    end = offset
                    break
        if end is not None:
            start_index = open_pos + 1
            result.append(body[start_index:end])
    return result


def _helper_partitions_gm(
    helper,
    call_args: str,
    caller_derived: set[str],
    caller_gm_params: set[str],
    full_source: str,
    visited: set[tuple[str, int]],
) -> bool:
    helper_gm_params = _gm_params_for_function(helper, full_source)
    if not helper_gm_params:
        return False
    args = _split_top_level_commas(call_args)
    if args and re.search(r"(?:^|::)Dim3\s*\(", args[0].strip()):
        args = args[1:]
    helper_param_gm_params = set(helper.params) & helper_gm_params
    if helper_param_gm_params and not any(
        re.search(r"\b" + re.escape(name) + r"\b", call_args) for name in caller_gm_params
    ):
        return False
    seeds = set()
    for index, arg in enumerate(args):
        if index >= len(helper.params):
            break
        if BLOCK_ID_RE.search(arg) or any(re.search(r"\b" + re.escape(name) + r"\b", arg) for name in caller_derived):
            seeds.add(helper.params[index])
    helper_derived = _block_derived_names(helper.body, seeds)
    if _gm_use_with_derived(helper.body, helper_gm_params, helper_derived):
        return True
    return _called_helper_partitions_gm(helper, full_source, helper_derived, visited)


def _called_helper_partitions_gm(
    function, full_source: str, caller_derived: set[str], visited: set[tuple[str, int]] | None = None
) -> bool:
    visited = set() if visited is None else set(visited)
    key = (function.name, function.start_line)
    if key in visited:
        return False
    visited.add(key)
    helpers = defaultdict(list)
    for item in _parsed_functions(full_source):
        if item.name != function.name:
            helpers[item.name].append(item)
    for helper_name, candidates in helpers.items():
        for call_args in _called_helper_spans(function.body, helper_name):
            args = _split_top_level_commas(call_args)
            if args and re.search(r"(?:^|::)Dim3\s*\(", args[0].strip()):
                args = args[1:]
            matching = [candidate for candidate in candidates if len(candidate.params) == len(args)]
            if matching and all(
                _helper_partitions_gm(
                    candidate,
                    call_args,
                    caller_derived,
                    _gm_params_for_function(function, full_source),
                    full_source,
                    visited,
                )
                for candidate in matching
            ):
                return True
    return False


def _check_block_partition(path: str, function, full_source: str, env: dict[str, int]) -> list[dict]:
    """CAPI-SYNC-015: verify multi-block kernel partitions GM addresses with block index."""
    base = {"file": path, "function": function.name}
    if not function.kernel:
        return []
    mix_ratio = _mix_ratio_for_function(full_source, function.name)
    has_launcher, multi_possible, grids = _launcher_grid_info(full_source, function.name, env)
    gm_params = _gm_params_for_function(function, full_source)
    has_gm_param = bool(gm_params)
    is_smoke_fixture = "SINGLE_BLOCK_SMOKE_FIXTURE" in full_source

    # Only enforce when explicitly multi-block launched, or standalone __mix__ kernel
    # with GM params (not single-block smoke).
    should_check = False
    if (
        has_launcher
        and multi_possible
        and has_gm_param
        or mix_ratio is not None
        and not has_launcher
        and has_gm_param
        and not is_smoke_fixture
    ):
        should_check = True

    if not should_check:
        return []

    body = function.body
    derived = _block_derived_names(body)
    has_block_id = bool(BLOCK_ID_RE.search(body))
    if not has_block_id:
        # Allow standard Ascend C kernels whose __global__ entry delegates to a device class/helper
        # (e.g. `op.Init(...); op.Process();` or `ComputeKernel(...)`) in the same translation unit
        # that performs block_idx / GetBlockIdx() / asc_get_block_idx() partitioning.
        if _called_helper_partitions_gm(function, full_source, derived):
            return []
        return [
            {
                **base,
                "line": function.start_line,
                "rule": "CAPI-SYNC-015",
                "message": "Multi-block kernel lacks block_idx / asc_get_block_idx() / MIX12_BLOCK_ID() partition",
                "event": ["block_partition", function.name],
                "confidence": "definite",
                "evidence": {"grids": grids, "mix_ratio": list(mix_ratio) if mix_ratio else None},
            }
        ]

    # Verify block id propagates into at least one GM address or tile-index expression.
    derived = _block_derived_names(body)

    used_in_gm = _gm_use_with_derived(body, gm_params, derived)
    if not used_in_gm:
        used_in_gm = _called_helper_partitions_gm(function, full_source, derived)

    if not used_in_gm:
        return [
            {
                **base,
                "line": function.start_line,
                "rule": "CAPI-SYNC-015",
                "message": "Block index is read but never enters a GM address expression",
                "event": ["block_partition", function.name],
                "confidence": "definite",
                "evidence": {"derived_vars": sorted(derived), "gm_params": sorted(gm_params)},
            }
        ]
    return []


def _check_ub_slot_overlap(path: str, function, resources: dict, env: dict[str, int]) -> list[dict]:
    """CAPI-SYNC-014: detect UB double-buffer slot aliasing or byte-range overlap."""
    findings = []
    base = {"file": path, "function": function.name}
    offsets = resources.get("ub_explicit_offsets") or []
    if len(offsets) < 2:
        return findings

    # Group explicit offsets inside ub_slots initializers or adjacent reinterpret_cast<__ubuf__>
    local_env = dict(env)
    for name, expr in CONST_DEF_RE.findall(function.body):
        val = _safe_eval_int(expr, local_env)
        if val is not None:
            local_env[name] = val

    slot_bytes = None
    # Prefer the explicit ub_bytes_per_aiv from this function's Mix12L0c2UbPlan, if present.
    m_plan = re.search(r"\bMix12L0c2UbPlan\s+\w+\s*\{([^}]+)\}", function.body, re.DOTALL)
    if m_plan:
        plan_fields = _split_top_level_commas(m_plan.group(1))
        if len(plan_fields) >= 8:
            val = _safe_eval_int(plan_fields[7], local_env)
            if val is not None and val > 0:
                slot_bytes = val
    if slot_bytes is None:
        for key in ("kFp32UbSlotBytes", "kUbSlotBytes", "kUbTileBytes", "UB_SLOT_BYTES", "SLOT_BYTES"):
            if key in local_env and re.search(r"\b" + re.escape(key) + r"\b", function.body):
                slot_bytes = local_env[key]
                break
    if slot_bytes is None:
        for key in ("kUbSlotBytes", "kUbTileBytes", "UB_SLOT_BYTES", "SLOT_BYTES"):
            if key in local_env:
                slot_bytes = local_env[key]
                break

    # Check if two ub_slots entries alias or overlap
    m_arr = re.search(r"__ubuf__\s+[\w:]+\s*\*\s*(\w+)\s*\[\s*(\d+)\s*\]\s*=\s*\{([^}]+)\}", function.body, re.DOTALL)
    if m_arr:
        arr_name = m_arr.group(1)
        init_body = m_arr.group(3)
        slot_offs = []
        for cm in UB_CAST_RE.finditer(init_body):
            val = _safe_eval_int(cm.group(2), local_env)
            if val is not None:
                line = function.start_line + function.body.count("\n", 0, m_arr.start() + cm.start())
                slot_offs.append((val, line, cm.group(2).strip()))
        if len(slot_offs) >= 2:
            seen = {}
            for val, line, expr in slot_offs:
                if val in seen:
                    findings.append(
                        {
                            **base,
                            "line": line,
                            "rule": "CAPI-SYNC-014",
                            "message": f"UB slot table {arr_name} aliases identical byte offset {val}",
                            "event": ["ub_overlap", arr_name, str(val)],
                            "confidence": "definite",
                            "evidence": {"slot_array": arr_name, "offset_bytes": val, "first_line": seen[val]},
                        }
                    )
                seen[val] = line
            if slot_bytes is not None and slot_bytes > 0:
                ordered = sorted(slot_offs, key=lambda x: x[0])
                for (o0, ln0, _), (o1, ln1, _) in zip(ordered, ordered[1:]):
                    if o0 != o1 and (o1 - o0) < slot_bytes:
                        findings.append(
                            {
                                **base,
                                "line": ln1,
                                "rule": "CAPI-SYNC-014",
                                "message": (
                                    f"UB slot buffers in {arr_name} overlap ({o1 - o0}B < slot size {slot_bytes}B)"
                                ),
                                "event": ["ub_overlap", arr_name, str(o1 - o0), str(slot_bytes)],
                                "confidence": "definite",
                                "evidence": {
                                    "offset0": o0,
                                    "offset1": o1,
                                    "gap_bytes": o1 - o0,
                                    "slot_bytes": slot_bytes,
                                },
                            }
                        )
    return findings


def audit_function(path, function, definitions, checked, frontend_gaps, full_source="", env=None):
    events, findings, gaps, accesses, dependencies = [], [], [], [], []
    base = {"file": path, "function": function.name}
    active = {}
    mutex_releases = defaultdict(dict)
    edges = []
    last_writes = {}
    last_full = -1
    statements = list(calls(function))
    env = env if env is not None else extract_constants(full_source or function.body)
    # Only flag preprocessor uncertainty when non-include directives appear, or keep exact existing behavior
    uncertain = bool(frontend_gaps or CONTROL.search(function.body) or DIRECTIVE.search(function.body))

    aic_spans, aiv_spans, loop_spans, cond_spans = _extract_role_spans(function.body)
    mix_ratio = _mix_ratio_for_function(full_source, function.name) if full_source else None

    # Parse local Mix12Token declarations in function body
    token_vars: dict[str, tuple[str, str, str]] = {}
    for tm in TOKEN_DECL_RE.finditer(function.body):
        tname = tm.group(1)
        parts = _split_top_level_commas(tm.group(2))
        if len(parts) == 3:
            token_vars[tname] = (parts[0], parts[1], parts[2])

    def scope_role(offset: int) -> str:
        if _in_spans(offset, aic_spans):
            return "AIC"
        if _in_spans(offset, aiv_spans):
            return "AIV"
        return function.role

    def gap(line, reason):
        gaps.append({**base, "line": line, "reason": reason})

    def finding(code, line, message, event, definite=False, **evidence):
        findings.append(
            {
                **base,
                "line": line,
                "rule": "CAPI-SYNC-" + code,
                "message": message,
                "event": list(event),
                "confidence": "definite" if definite else "candidate",
                "evidence": evidence,
            }
        )

    if uncertain:
        gap(function.start_line, "Control flow or preprocessing needs the active build context")
    if not function.kernel:
        gap(function.start_line, "Device helper entry state depends on caller")

    def access(expr, mode, pipe, line, order):
        region = re.sub(r"\s+", "", expr)
        item = {**base, "line": line, "region": region, "mode": mode, "pipe": pipe}
        accesses.append(item)
        last = last_writes.get(region)
        if last:
            producer, issued = last
            if producer["pipe"] != pipe:
                covered = last_full > issued or any(
                    source == producer["pipe"] and dest == pipe and issued < notify <= wait < order
                    for source, dest, notify, wait in edges
                )
                dependencies.append({"producer": producer, "consumer": item, "covered_in_source": covered})
                if not covered and checked != "pair":
                    finding(
                        "005",
                        line,
                        "No observed cross-pipe edge covers this buffer access",
                        [producer["pipe"], pipe],
                        producer=producer,
                        consumer=item,
                    )
        if mode == "write":
            last_writes[region] = (item, order)

    # MIX12 / L0C2UB protocol tracking state
    mmad_writes: dict[str, tuple[int, int, bool]] = {}  # l0c_buf -> (order, line, unit_flag_enabled)
    l0c2ub_reads: list[tuple[str, int, int, bool]] = []  # (l0c_buf, order, line, in_loop)
    mix12_calls: list[dict] = []
    raw_cross_calls: list[tuple[str, list[str], int, int]] = []
    uses_dual_dst = False
    l0c2ub_seen_in_aic = False
    code_full = _strip_cpp_comments(full_source or function.body)
    helper_has_mmad = bool(full_source and "asc_mmad(" in code_full and "asc_mmad(" not in function.body)
    helper_unit_flag = bool(re.search(r"\basc_unit_flag_mode::(?!DISABLE\b)[A-Za-z_]\w*", code_full))

    for order, (name, template, args, line, offset) in enumerate(statements):
        role_here = scope_role(offset)
        in_loop = _in_spans(offset, loop_spans)

        if name in PAIR or name.startswith("asc_sync") or name in {"asc_lock", "asc_unlock"} or name in MIX12_OPS:
            events.append({**base, "line": line, "api": name, "args": args, "role": role_here})

        if name in MIX12_OPS:
            expected_role, op_name = MIX12_OPS[name]
            tok = _parse_token_fields(args[0], token_vars, env) if args else _parse_token_fields("", token_vars, env)
            rec = {
                "api": name,
                "op": op_name,
                "expected_role": expected_role,
                "role": role_here,
                "line": line,
                "offset": offset,
                "order": order,
                "in_loop": in_loop,
                "token": tok,
                "args": args,
            }
            mix12_calls.append(rec)

            # Role topology check (CAPI-SYNC-013)
            if role_here in ("AIC", "AIV") and role_here != expected_role:
                rule_code = "011" if name == "MIX12_L0C2UB" else "013"
                finding(
                    rule_code,
                    line,
                    f"{name} called in {role_here} scope (expected {expected_role})",
                    [name, role_here],
                    True,
                    expected_role=expected_role,
                )

            # Slot domain check (CAPI-SYNC-012)
            if tok["slot_lit"] is not None and tok["slot_lit"] not in (0, 1):
                finding(
                    "012",
                    line,
                    f"{name} slot {tok['slot_lit']} outside allowed MIX12 domain {{0, 1}}",
                    [name, str(tok["slot_lit"])],
                    True,
                    slot=tok["slot_lit"],
                )

            # Channel constant check (CAPI-SYNC-016)
            if tok["resolved"] and tok["channel_lit"] is None:
                finding(
                    "016",
                    line,
                    f"{name} uses non-constant dynamic channel {tok['channel_expr']}",
                    [name, tok["channel_expr"]],
                    False,
                    channel=tok["channel_expr"],
                )

            # Conditional single-sided branch check (CAPI-SYNC-016)
            for c_start, c_end, c_expr in cond_spans:
                if c_start <= offset <= c_end:
                    # Standard double-buffer wait_release guard (`step >= 2`, `step > 0`,
                    # `tile > start`, `pending`, etc.) or count > 0 is allowed.
                    is_db_guard = name == "MIX12_AIC_WAIT_RELEASE" and bool(
                        re.search(
                            r">=\s*[12][uUlL]*\b|>\s*[01][uUlL]*\b|>\s*[A-Za-z_]\w*\b"
                            r"|!=\s*0[uUlL]*\b|\b(?:pending|inflight|has_pending|ready)\b",
                            c_expr,
                        )
                    )
                    is_nonzero_guard = bool(re.search(r">\s*0[uUlL]*\b|!=\s*0[uUlL]*\b", c_expr))
                    if not is_db_guard and not is_nonzero_guard:
                        finding(
                            "016",
                            line,
                            f"{name} inside conditional branch ({c_expr}) cannot be proven balanced",
                            [name, c_expr],
                            True,
                            condition=c_expr,
                        )
                    break

            if name == "MIX12_L0C2UB":
                l0c2ub_seen_in_aic = l0c2ub_seen_in_aic or (role_here != "AIV")
                l0c_arg = re.sub(r"\s+", "", args[1]) if len(args) >= 2 else ""
                ub_arg = re.sub(r"\s+", "", args[2]) if len(args) >= 3 else ""
                if any("DUAL_DST_SPLIT_" in a for a in args):
                    uses_dual_dst = True
                if l0c_arg:
                    l0c2ub_reads.append((l0c_arg, order, line, in_loop))
                    if l0c_arg not in mmad_writes:
                        if not helper_has_mmad:
                            finding(
                                "011",
                                line,
                                f"MIX12_L0C2UB reads {l0c_arg} with no preceding asc_mmad producer",
                                ["MIX12_L0C2UB", l0c_arg],
                                True,
                                l0c=l0c_arg,
                            )
                    else:
                        prod_order, prod_line, prod_uflag = mmad_writes[l0c_arg]
                        covered = (
                            prod_uflag
                            or helper_unit_flag
                            or last_full > prod_order
                            or any(
                                s == "PIPE_M" and d == "PIPE_FIX" and prod_order < n <= w < order
                                for s, d, n, w in edges
                            )
                        )
                        if not covered and checked != "pair":
                            finding(
                                "011",
                                line,
                                "MIX12_L0C2UB missing PIPE_M->PIPE_FIX sync after asc_mmad",
                                ["PIPE_M", "PIPE_FIX", l0c_arg],
                                True,
                                producer_line=prod_line,
                            )
                    access(l0c_arg, "read", "PIPE_FIX", line, order)
                if ub_arg:
                    access(ub_arg, "write", "PIPE_FIX", line, order)
            continue

        if name == "asc_mmad" and args:
            l0c_buf = re.sub(r"\s+", "", args[0])
            uflag_on = any("asc_unit_flag_mode::" in a and "DISABLE" not in a for a in args)
            mmad_writes[l0c_buf] = (order, line, uflag_on)
            access(l0c_buf, "write", "PIPE_M", line, order)
            continue

        if name == "asc_copy_l0c2ub" and len(args) >= 2:
            if role_here == "AIV":
                finding(
                    "011",
                    line,
                    "asc_copy_l0c2ub called in AIV scope (must be AIC Fixpipe producer)",
                    ["asc_copy_l0c2ub", "AIV"],
                    True,
                )
            else:
                l0c2ub_seen_in_aic = True
            if any("DUAL_DST_SPLIT_" in a for a in args):
                uses_dual_dst = True
            ub_dst = re.sub(r"\s+", "", args[0])
            l0c_src = re.sub(r"\s+", "", args[1])
            copy_uflag = any("asc_unit_flag_mode::" in a and "DISABLE" not in a for a in args)
            l0c2ub_reads.append((l0c_src, order, line, in_loop))
            if l0c_src not in mmad_writes:
                if not helper_has_mmad:
                    finding(
                        "011",
                        line,
                        f"asc_copy_l0c2ub reads {l0c_src} with no preceding asc_mmad producer",
                        ["asc_copy_l0c2ub", l0c_src],
                        True,
                        l0c=l0c_src,
                    )
            else:
                prod_order, prod_line, prod_uflag = mmad_writes[l0c_src]
                covered = (
                    prod_uflag
                    or copy_uflag
                    or last_full > prod_order
                    or any(s == "PIPE_M" and d == "PIPE_FIX" and prod_order < n <= w < order for s, d, n, w in edges)
                )
                if not covered and checked != "pair":
                    finding(
                        "011",
                        line,
                        "asc_copy_l0c2ub missing PIPE_M->PIPE_FIX sync after asc_mmad",
                        ["PIPE_M", "PIPE_FIX", l0c_src],
                        True,
                        producer_line=prod_line,
                    )
            access(l0c_src, "read", "PIPE_FIX", line, order)
            access(ub_dst, "write", "PIPE_FIX", line, order)
            continue

        if name in PAIR:
            if len(args) != 3:
                gap(line, "Unresolved event signature")
                uncertain = True
                active.clear()
                continue
            src, dst, event = [arg.removeprefix("pipe_t::").removeprefix("event_t::") for arg in args]
            value = literal(event)
            key = (src, dst, f"EVENT_ID{value}" if value is not None else event)
            if "PIPE_ALL" in (src, dst) or (value is not None and not 0 <= value < 8):
                finding("001", line, "Event argument outside documented domain", key, not uncertain)
            elif value is None or src not in PIPES or dst not in PIPES:
                gap(line, "Symbolic event key: " + ", ".join(key))
                uncertain = True
                active.clear()
            elif (role_here == "AIV" and (src == dst or not {src, dst} <= AIV_PIPES)) or (
                role_here == "AIC" and dst not in AIC_DESTINATIONS.get(src, set())
            ):
                finding("001", line, "Unsupported 3510 pipe direction for " + role_here, key, not uncertain)
            elif name == "asc_sync_notify":
                if key in active:
                    finding(
                        "002",
                        line,
                        "Repeated notify before consumption",
                        key,
                        not uncertain,
                        notify_line=active[key][1],
                    )
                active[key] = (order, line)
            elif key in active:
                issued, _ = active.pop(key)
                edges.append((src, dst, issued, order))
            else:
                finding(
                    "003",
                    line,
                    "Wait has no preceding matching notify in this function",
                    key,
                    function.kernel and not uncertain,
                )
        elif CROSS.fullmatch(name):
            match = CROSS.fullmatch(name)
            assert match is not None
            raw_cross_calls.append((name, args, line, offset))
            gap(line, "Cross-core participant topology and counter state require review")
            if len(args) == 2:
                raw_id = args[1]
                number = literal(raw_id)
                if number is None:
                    number = _safe_eval_int(raw_id, env)
                maximum = 31 if match[1] == "intra" and role_here != "AIV" else 15
                if number is not None and not 0 <= number <= maximum:
                    finding("001", line, "Cross-core ID outside documented domain", args, not uncertain)
                elif number is None and match[1] in ("block", "intra"):
                    # Check if raw_id is a bounded 2-slot helper like ReadyFlag(slot)/ReleaseFlag(slot)
                    if not re.fullmatch(r"(?:Ready|Release)Flag\s*\([^)]+\)", raw_id.strip()):
                        finding(
                            "016",
                            line,
                            f"Dynamic unprovable cross-core sync ID: {raw_id}",
                            [name, raw_id],
                            False,
                            sync_id=raw_id,
                        )
        elif name in ("asc_lock", "asc_unlock") and len(args) in (2, 3):
            pipe, mutex = args[:2]
            mode = args[2] if len(args) == 3 else "ASC_LOCK_BLOCK"
            if name == "asc_unlock":
                mutex_releases[mutex][pipe] = order
            elif mode == "ASC_LOCK_BLOCK":
                for released_pipe, release_order in mutex_releases[mutex].items():
                    edges.append((released_pipe, pipe, release_order, order))
        elif name in SHORTCUTS:
            if name == "asc_sync_vec" and not args:
                last_full = order
                continue
            if len(args) != 1 or literal(args[0]) not in range(8):
                gap(line, "Unknown convenience API event slot")
                active.clear()
                uncertain = True
                continue
            source, destinations = SHORTCUTS[name]
            for dest in destinations:
                key = (source, dest, f"EVENT_ID{literal(args[0])}")
                if key in active:
                    finding(
                        "002",
                        line,
                        "Convenience API reuses outstanding notify",
                        key,
                        not uncertain,
                        notify_line=active.pop(key)[1],
                    )
                edges.append((source, dest, order, order))
        elif name in BARRIERS:
            if name == "asc_sync" or (name == "asc_sync_pipe" and args == ["PIPE_ALL"]):
                last_full = order
                if checked != "pair" and re.search(r"\b(?:for|while)\b", function.body[:offset]):
                    finding("006", line, "Check full-pipeline barrier cost against a measured variant", args)
                if in_loop and mix12_calls:
                    finding(
                        "016",
                        line,
                        "PIPE_ALL barrier inside MIX12 tile loop is unprovable/costly",
                        [name, *args],
                        False,
                    )
        elif name in {"asc_copy_gm2ub_align", "asc_copy_ub2gm_align"} and len(args) >= 2:
            pipe = "PIPE_MTE2" if name == "asc_copy_gm2ub_align" else "PIPE_MTE3"
            access(args[1], "read", pipe, line, order)
            access(args[0], "write", pipe, line, order)
        elif name == "asc_atomic_add" and args:
            access(args[0], "read", "PIPE_S", line, order)
            access(args[0], "write", "PIPE_S", line, order)
            gap(line, "Review GM and DCache visibility for scalar atomic access")
        elif name == "asc_vf_call" and template in definitions:
            vf = definitions[template]
            for operation, _, operands, _, _ in calls(vf):
                index = {"asc_loadalign": 1, "asc_storealign": 0}.get(operation)
                if index is not None and len(operands) > index:
                    root = re.match(r"\w+", operands[index])
                    if root and root[0] in vf.params and vf.params.index(root[0]) < len(args):
                        actual = args[vf.params.index(root[0])]
                        access(actual, "read" if index else "write", "PIPE_V", line, order)
            gap(line, "VF access summary covers recognized aligned load/store bases only")
            uncertain = True
        elif name not in SIMPLE and name not in {"if", "for", "while", "switch"}:
            gap(line, "Unmodeled call: " + name)
            active.clear()
            uncertain = True

    for key, (_, line) in active.items():
        finding("007", line, "Notify has no observed consumer before function end", key)

    # --- Post-pass MIX12 protocol rules (CAPI-SYNC-011..014) ---
    if mix12_calls:
        # 1. Raw asc_sync_block_* bypass inside a MIX12 protocol kernel (CAPI-SYNC-012)
        for raw_name, raw_args, raw_line, _ in raw_cross_calls:
            if raw_name in ("asc_sync_block_arrive", "asc_sync_block_wait"):
                finding(
                    "012",
                    raw_line,
                    f"Raw {raw_name} bypasses mix12_sync.h structured protocol",
                    [raw_name, *raw_args],
                    True,
                )

        aic_pubs = [c for c in mix12_calls if c["op"] == "publish_ready"]
        aiv_waits = [c for c in mix12_calls if c["op"] == "wait_ready"]
        aiv_rels = [c for c in mix12_calls if c["op"] == "release"]
        aic_wrels = [c for c in mix12_calls if c["op"] == "wait_release"]

        # CAPI-SYNC-011: publish_ready without L0C2UB producer
        if aic_pubs and not l0c2ub_seen_in_aic:
            finding(
                "011",
                aic_pubs[0]["line"],
                "MIX12_AIC_PUBLISH_READY has no preceding L0C->UB producer",
                ["MIX12_AIC_PUBLISH_READY"],
                True,
            )

        # CAPI-SYNC-013: AIC / AIV peer pairing & channel match
        if bool(aic_pubs) != bool(aiv_waits):
            ref = (aic_pubs or aiv_waits)[0]
            finding(
                "013",
                ref["line"],
                "Unpaired MIX12 ready handshake between AIC and AIV peers",
                [ref["api"]],
                True,
                aic_publish_count=len(aic_pubs),
                aiv_wait_count=len(aiv_waits),
            )
        if bool(aiv_rels) != bool(aic_wrels):
            ref = (aiv_rels or aic_wrels)[0]
            finding(
                "013",
                ref["line"],
                "Unpaired MIX12 release handshake between AIV and AIC peers",
                [ref["api"]],
                True,
                aiv_release_count=len(aiv_rels),
                aic_wait_release_count=len(aic_wrels),
            )

        aic_channels = set()
        for item in aic_pubs + aic_wrels:
            if item["token"]["channel_lit"] is not None:
                aic_channels.add(item["token"]["channel_lit"])
        aiv_channels = set()
        for item in aiv_waits + aiv_rels:
            if item["token"]["channel_lit"] is not None:
                aiv_channels.add(item["token"]["channel_lit"])
        if aic_channels and aiv_channels and aic_channels != aiv_channels:
            finding(
                "013",
                (aic_pubs or aiv_waits)[0]["line"],
                f"MIX12 channel mismatch between AIC {sorted(aic_channels)} and AIV {sorted(aiv_channels)}",
                ["channel_mismatch", str(sorted(aic_channels)), str(sorted(aiv_channels))],
                True,
            )

        # CAPI-SYNC-012: Slot reuse before release (straight-line literal slots AND loop-carried slots)
        published_lit_slots: dict[tuple[int | None, int], int] = {}
        for c in mix12_calls:
            if c["role"] == "AIV":
                continue
            ch = c["token"]["channel_lit"]
            sl = c["token"]["slot_lit"]
            if c["op"] == "publish_ready" and sl is not None:
                key = (ch, sl)
                if key in published_lit_slots:
                    finding(
                        "012",
                        c["line"],
                        f"MIX12 slot {sl} reused before MIX12_AIC_WAIT_RELEASE",
                        ["slot_reuse", str(sl)],
                        True,
                        first_publish_line=published_lit_slots[key],
                    )
                published_lit_slots[key] = c["line"]
            elif c["op"] == "wait_release" and sl is not None:
                published_lit_slots.pop((ch, sl), None)

        loop_pubs = [c for c in aic_pubs if c["in_loop"]]
        if loop_pubs:
            loop_wrels = [c for c in aic_wrels if c["in_loop"]]
            if not loop_wrels:
                finding(
                    "012",
                    loop_pubs[0]["line"],
                    "Loop publishes MIX12 slots without MIX12_AIC_WAIT_RELEASE before slot reuse",
                    ["loop_slot_reuse"],
                    True,
                )
            else:
                # If in-loop wait_release is guarded by >= 2 (double-buffered), require a post-loop drain wait_release
                # Check against the INNERMOST loop enclosing each publish so per-group drains inside an outer loop pass.
                deferred = any(
                    c_start <= w["offset"] <= c_end and re.search(r">=\s*2[uUlL]*\b|>\s*1[uUlL]*\b", c_expr)
                    for w in loop_wrels
                    for c_start, c_end, c_expr in cond_spans
                )
                inner_pub_loops = set()
                for p in loop_pubs:
                    enclosing = [(ls, le) for ls, le in loop_spans if ls <= p["offset"] <= le]
                    if enclosing:
                        inner_pub_loops.add(min(enclosing, key=lambda span: span[1] - span[0]))
                post_loop_wrels = []
                for w in aic_wrels:
                    if not any(ls <= w["offset"] <= le for ls, le in inner_pub_loops):
                        post_loop_wrels.append(w)
                if deferred and not post_loop_wrels:
                    finding(
                        "012",
                        loop_pubs[0]["line"],
                        "Double-buffered MIX12 loop missing post-loop MIX12_AIC_WAIT_RELEASE drain",
                        ["missing_drain"],
                        True,
                    )

        # AIV release without preceding wait_ready
        aiv_waited = False
        for c in mix12_calls:
            if c["op"] == "wait_ready":
                aiv_waited = True
            elif c["op"] == "release" and not aiv_waited:
                finding(
                    "012",
                    c["line"],
                    "MIX12_AIV_RELEASE issued before MIX12_AIV_WAIT_READY",
                    ["release_before_wait"],
                    True,
                )

    # CAPI-SYNC-013: DUAL_DST_SPLIT_* topology check
    if uses_dual_dst:
        if mix_ratio is not None and mix_ratio[1] < 2:
            finding(
                "013",
                function.start_line,
                f"DUAL_DST_SPLIT_* requires __mix__(1, 2), found __mix__({mix_ratio[0]}, {mix_ratio[1]})",
                ["DUAL_DST_SPLIT", f"mix({mix_ratio[0]},{mix_ratio[1]})"],
                True,
            )
        if aiv_spans and not SUB_BLOCK_ID_RE.search(function.body):
            finding(
                "013",
                function.start_line,
                "DUAL_DST_SPLIT_* in __mix__(1, 2) without asc_get_sub_block_id() / MIX12_SUB_BLOCK_ID() in AIV",
                ["DUAL_DST_SPLIT", "missing_sub_block_id"],
                True,
            )

    # CAPI-SYNC-014: single-buffered L0C reuse inside loop without PIPE_FIX -> PIPE_M sync
    for l0c_buf, r_order, r_line, in_loop in l0c2ub_reads:
        if in_loop and "[" not in l0c_buf:
            has_fix_to_m = last_full > r_order or any(
                s == "PIPE_FIX" and d == "PIPE_M" and r_order < n <= w for s, d, n, w in edges
            )
            if not has_fix_to_m and checked != "pair":
                finding(
                    "014",
                    r_line,
                    f"Single-buffered L0C ({l0c_buf}) lacks PIPE_FIX->PIPE_M sync after L0C->UB in loop",
                    ["PIPE_FIX", "PIPE_M", l0c_buf],
                    True,
                )

    # Static pre-compile checks: SRAM budgets, unpack-half > 64, UB overlap, multi-block partition
    resources, sram_findings = check_sram_budgets(path, function, full_source or function.body, env)
    findings.extend(sram_findings)
    findings.extend(check_unpack_half(path, function, env, full_source or function.body))
    findings.extend(_check_ub_slot_overlap(path, function, resources, env))
    findings.extend(_check_block_partition(path, function, full_source or function.body, env))

    findings.extend(regional_checks(path, function, checked == "pair"))
    return events, findings, gaps, accesses, dependencies


def cross_candidates(events):
    participants = defaultdict(lambda: defaultdict(list))
    for event in events:
        match = CROSS.fullmatch(event["api"])
        if match and len(event["args"]) == 2:
            mode, side = match.groups()
            raw_id = event["args"][1]
            number = literal(raw_id)
            channel = str(number) if number is not None else raw_id
            role = event.get("participant") or event["role"]
            if mode == "intra":
                if number is not None and role in ("AIV0", "AIV1", "AIC"):
                    channel = str(number + 16 if role == "AIV1" else number)
                    to_aic = (side == "arrive") == role.startswith("AIV")
                    channel += " to AIC" if to_aic else " from AIC"
                else:
                    channel = "unresolved topology"
            participants[mode, channel][side].append(event)
    findings = []
    for (mode, channel), sides in participants.items():
        if len(sides) == 1:
            for event in next(iter(sides.values())):
                findings.append(
                    {
                        **event,
                        "rule": "CAPI-SYNC-004",
                        "confidence": "candidate",
                        "event": [mode, channel],
                        "message": "Cross-core peer absent from scan",
                        "evidence": {"observed": event["api"]},
                    }
                )
    return findings
