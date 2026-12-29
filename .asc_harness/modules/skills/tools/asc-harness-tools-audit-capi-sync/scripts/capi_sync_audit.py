# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Host-side Ascend 950 C API audit and deterministic MIX12 CPU sync-trace simulator."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
import tempfile
import time
from collections import Counter, defaultdict
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from analysis import (
    MIX12_OPS,
    TOKEN_DECL_RE,
    _extract_role_spans,
    _parse_token_fields,
    _split_top_level_commas,
    audit_function,
    check_sram_budgets,
    check_unpack_half,
    cross_candidates,
    extract_constants,
)
from frontend import DIRECTIVE, calls, functions
from rules import validate_rule_ids

SUFFIXES = {".asc", ".c", ".cc", ".cpp", ".cu", ".cxx", ".h", ".hpp", ".ii"}
EXCLUDED_HELPER_HEADERS = frozenset({"mix12_sync.h", "resource_budget.h"})
EXCLUDED_WALK_DIRS = frozenset({"build", "dist", "__pycache__"})
TARGETS = ("950", "950PR", "950DT", "dav-3510")
SKILL = Path(__file__).resolve().parents[1]
CASES_JSON = SKILL / "data/cases.json"
CASES_JSONL = SKILL / "data/cases.jsonl"


def _case_corpus_files() -> list[Path]:
    return [path for path in (CASES_JSON, CASES_JSONL) if path.is_file()]


def _load_case_corpus() -> list[dict]:
    pages = []
    if CASES_JSON.is_file():
        rows = json.loads(CASES_JSON.read_text(encoding="utf-8"))
        if not isinstance(rows, list):
            raise ValueError("data/cases.json must contain a JSON array")
        pages.append(rows)
    if CASES_JSONL.is_file():
        pages.append(
            [json.loads(line) for line in CASES_JSONL.read_text(encoding="utf-8").splitlines() if line.strip()]
        )
    cases, seen = [], set()
    for rows in pages:
        for case in rows:
            if (
                not isinstance(case, dict)
                or not isinstance(case.get("id"), str)
                or not isinstance(case.get("rule"), str)
            ):
                raise ValueError("case entries require string id and rule")
            if case["id"] in seen:
                continue
            seen.add(case["id"])
            cases.append(case)
    return cases


BENIGN_INCLUDE_RE = re.compile(
    r"^[ \t]*#[ \t]*include[ \t]+(?:"
    r"<(?:cstdint|cstddef|cmath|cstring|algorithm|array|vector|iostream|cstdio|cstdlib|stdexcept|tuple|limits)>|"
    r'"(?:\.\./)?(?:c_api/[^"]+|acl/acl\.h|mix12_sync\.h|resource_budget\.h|checked_acl\.h|kernel_operator\.h|'
    r'adv_api/matmul_intf\.h|tiling/[^"]+|platform/[^"]+)"'
    r")[ \t]*$",
    re.MULTILINE,
)
K_ALIGN_GUARD_RE = re.compile(
    r"(?:%\s*(?:k?C0|kHalfC0|kFp32C0|c0|16|8)\s*[!=]=\s*0|"
    r"dav3510::IsKAligned|CheckKAligned|k_aligned|K_ALIGN_GUARD|MIX12_REQUIRE_K_ALIGNED)"
)


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True).encode()).hexdigest()


def _has_non_benign_directive(text: str) -> bool:
    stripped = BENIGN_INCLUDE_RE.sub(lambda m: " " * len(m.group()), text)
    return bool(DIRECTIVE.search(stripped))


def _expand_source_paths(targets: list[Path], *, exclude_helpers: bool = True) -> list[Path]:
    """Expand file/directory targets recursively into deduplicated source files, skipping canonical helper headers."""
    expanded: set[Path] = set()
    for target in targets:
        p = Path(target)
        if p.is_dir():
            for parent, directories, files in os.walk(p):
                kept_dirs = []
                for name in directories:
                    if not name.startswith(".") and name not in EXCLUDED_WALK_DIRS:
                        kept_dirs.append(name)
                directories[:] = kept_dirs
                for name in files:
                    if Path(name).suffix.lower() not in SUFFIXES:
                        continue
                    if exclude_helpers and name.lower() in EXCLUDED_HELPER_HEADERS:
                        continue
                    expanded.add(Path(parent, name).resolve())
        elif p.is_file():
            if exclude_helpers and p.name.lower() in EXCLUDED_HELPER_HEADERS:
                continue
            expanded.add(p.resolve())
        else:
            raise ValueError(f"Missing source: {target}")
    return sorted(expanded)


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
    source_paths = _expand_source_paths(list(args.targets), exclude_helpers=True)
    if not source_paths:
        raise ValueError("No source files in scan scope")
    return {"target": args.target, "candidate_id": args.candidate, "scene_id": args.scene}, [
        (path, args.entry, None) for path in source_paths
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
        "resources": {},
        "static_checks": {"sram_ok": True, "unpack_half_ok": True, "block_partition_ok": True},
    }
    for path, entry, participant in units:
        if path.name.lower() in EXCLUDED_HELPER_HEADERS:
            continue
        if path.stat().st_size > 16 * 1024 * 1024:
            raise ValueError(f"Unit exceeds 16 MiB analysis limit: {path}")
        content = path.read_bytes()
        raw_source = content.decode("utf-8-sig")
        device, text = functions(raw_source)
        env = extract_constants(raw_source)
        has_directive = _has_non_benign_directive(text)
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
        # Static pre-compile unpack-half check also applies to __simd_vf__ helpers in the unit
        for vf_func in definitions.values():
            report["findings"].extend(check_unpack_half(name, vf_func, env, raw_source))
        for func in selected:
            if participant:
                launch_role = "AIV" if participant.startswith("AIV") else "AIC"
                if func.role not in ("unknown", launch_role):
                    raise ValueError(f"Launch role conflicts with device qualifier in {func.name}")
                func.role = launch_role
            parts = audit_function(name, func, definitions, args.check, has_directive, full_source=raw_source, env=env)
            for event in parts[0]:
                event["participant"] = participant
            for key, values in zip(("events", "findings", "gaps", "accesses", "dependencies"), parts):
                report[key].extend(values)
            res, _ = check_sram_budgets(name, func, raw_source, env)
            report["resources"][f"{name}:{func.name}"] = res
        if time.monotonic() - started > args.budget_ms / 1000:
            raise TimeoutError("Audit time budget exhausted")
    report["findings"].extend(cross_candidates(report["events"]))
    validate_rule_ids(report["findings"])
    if not report["events"]:
        report["gaps"].append({"reason": "No explicit C API synchronization observed. Review memory dependencies."})
    cases = _load_case_corpus()
    for finding in report["findings"]:
        finding["fingerprint"] = digest([finding[key] for key in ("file", "function", "rule", "event", "message")])
        finding["cases"] = [case["id"] for case in cases if case["rule"] == finding["rule"]]

    rules_seen = {item["rule"] for item in report["findings"]}
    report["static_checks"] = {
        "sram_ok": "CAPI-STATIC-SRAM" not in rules_seen,
        "unpack_half_ok": "CAPI-STATIC-UNPACK-HALF" not in rules_seen,
        "block_partition_ok": "CAPI-SYNC-015" not in rules_seen,
    }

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
            for path in sorted((SKILL / "scripts").glob("*.py")) + _case_corpus_files()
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


# ---------------------------------------------------------------------------
# Deterministic CPU MIX12 Sync-Trace Simulator (wf check-sync / run_check_sync)
# ---------------------------------------------------------------------------


def verify_mix12_trace(
    trace_events: list[dict],
    *,
    steps: int,
    blocks: int,
    plan_kind: str = "aligned",
    has_block_partition: bool = True,
    uses_nd2nz: bool = False,
    has_k_tail_guard: bool = True,
) -> dict:
    """Deterministically verify a MIX12_TRACE_EVENT sequence across AIC, AIV0, AIV1."""
    errors: list[dict] = []
    warnings: list[dict] = []
    # State keyed by (block_id, channel, slot)
    l0c_ready: dict[tuple[int, int, int], bool] = defaultdict(bool)
    in_flight: dict[tuple[int, int, int], int] = {}  # -> epoch
    aiv_waited: dict[tuple[int, int, int], set[str]] = defaultdict(set)
    aiv_released: dict[tuple[int, int, int], set[str]] = defaultdict(set)
    seen_blocks: set[int] = set()
    last_epoch_by_part_ch: dict[tuple[str, int, int], int] = {}

    if blocks > 1 and not has_block_partition:
        errors.append(
            {
                "rule": "CAPI-SYNC-015",
                "message": f"Multi-block simulation (blocks={blocks}) lacks block_idx GM partitioning",
            }
        )

    if plan_kind == "ragged" and uses_nd2nz and not has_k_tail_guard:
        warnings.append(
            {
                "rule": "CAPI-SYNC-016",
                "message": "Ragged plan reaches asc_copy_gm2l1_nd2nz without explicit K % dtype.c0 == 0 guard",
            }
        )

    for idx, ev in enumerate(trace_events):
        participant = ev.get("participant")
        op = ev.get("op")
        slot = ev.get("slot")
        epoch = ev.get("epoch")
        channel = ev.get("channel", 0)
        block_id = int(ev.get("block", 0))
        seen_blocks.add(block_id)

        if participant not in ("AIC", "AIV0", "AIV1"):
            errors.append({"rule": "CAPI-SYNC-013", "index": idx, "message": f"Unknown participant: {participant}"})
            continue
        if op not in ("l0c2ub", "publish_ready", "wait_ready", "release", "wait_release"):
            errors.append({"rule": "CAPI-SYNC-016", "index": idx, "message": f"Unknown MIX12 op: {op}"})
            continue
        if not isinstance(slot, int) or slot not in (0, 1):
            errors.append({"rule": "CAPI-SYNC-012", "index": idx, "message": f"Slot {slot} outside {{0, 1}}"})
            continue
        if not isinstance(epoch, int) or epoch < 0:
            errors.append({"rule": "CAPI-SYNC-012", "index": idx, "message": f"Invalid epoch {epoch}"})
            continue
        if not isinstance(channel, int) or not (0 <= channel < 4):
            errors.append({"rule": "CAPI-SYNC-016", "index": idx, "message": f"Channel {channel} outside [0, 3]"})
            continue

        key = (block_id, channel, slot)

        if op == "l0c2ub":
            if participant != "AIC":
                errors.append({"rule": "CAPI-SYNC-011", "index": idx, "message": f"l0c2ub executed by {participant}"})
                continue
            if key in in_flight:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-014",
                        "index": idx,
                        "message": f"l0c2ub overwrites UB slot {slot} still in flight for epoch {in_flight[key]}",
                    }
                )
                continue
            l0c_ready[key] = True

        elif op == "publish_ready":
            if participant != "AIC":
                errors.append(
                    {"rule": "CAPI-SYNC-013", "index": idx, "message": f"publish_ready executed by {participant}"}
                )
                continue
            if not l0c_ready[key]:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-011",
                        "index": idx,
                        "message": f"publish_ready on slot {slot} epoch {epoch} without preceding l0c2ub producer",
                    }
                )
                continue
            if key in in_flight:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-012",
                        "index": idx,
                        "message": f"slot {slot} reused at epoch {epoch} before wait_release of epoch {in_flight[key]}",
                    }
                )
                continue
            prev_ep = last_epoch_by_part_ch.get(("AIC_PUB", block_id, channel), -1)
            if epoch < prev_ep:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-012",
                        "index": idx,
                        "message": f"Non-monotonic epoch {epoch} < {prev_ep} on AIC publish_ready",
                    }
                )
                continue
            last_epoch_by_part_ch[("AIC_PUB", block_id, channel)] = epoch
            in_flight[key] = epoch
            l0c_ready[key] = False
            aiv_waited[key].clear()
            aiv_released[key].clear()

        elif op == "wait_ready":
            if participant not in ("AIV0", "AIV1"):
                errors.append(
                    {"rule": "CAPI-SYNC-013", "index": idx, "message": f"wait_ready executed by {participant}"}
                )
                continue
            if key not in in_flight or in_flight[key] != epoch:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-013",
                        "index": idx,
                        "message": (
                            f"{participant} wait_ready deadlock on slot {slot} epoch {epoch} "
                            f"(in_flight={in_flight.get(key)})"
                        ),
                    }
                )
                continue
            if participant in aiv_waited[key]:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-012",
                        "index": idx,
                        "message": f"Duplicate {participant} wait_ready on slot {slot} epoch {epoch}",
                    }
                )
                continue
            aiv_waited[key].add(participant)

        elif op == "release":
            if participant not in ("AIV0", "AIV1"):
                errors.append({"rule": "CAPI-SYNC-013", "index": idx, "message": f"release executed by {participant}"})
                continue
            if participant not in aiv_waited[key] or in_flight.get(key) != epoch:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-012",
                        "index": idx,
                        "message": f"{participant} release before wait_ready on slot {slot} epoch {epoch}",
                    }
                )
                continue
            aiv_released[key].add(participant)

        elif op == "wait_release":
            if participant != "AIC":
                errors.append(
                    {"rule": "CAPI-SYNC-013", "index": idx, "message": f"wait_release executed by {participant}"}
                )
                continue
            if key not in in_flight:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-013",
                        "index": idx,
                        "message": f"AIC wait_release deadlock on idle slot {slot} epoch {epoch}",
                    }
                )
                continue
            if aiv_released[key] != {"AIV0", "AIV1"}:
                errors.append(
                    {
                        "rule": "CAPI-SYNC-013",
                        "index": idx,
                        "message": (
                            f"AIC wait_release on slot {slot} epoch {epoch} missing AIV peer releases "
                            f"(got {sorted(aiv_released[key])})"
                        ),
                    }
                )
                continue
            in_flight.pop(key, None)
            aiv_waited.pop(key, None)
            aiv_released.pop(key, None)

    if in_flight:
        for (blk, ch, sl), ep in sorted(in_flight.items()):
            errors.append(
                {
                    "rule": "CAPI-SYNC-012",
                    "message": f"Undrained MIX12 slot {sl} (block={blk}, ch={ch}, epoch={ep}) at kernel exit",
                }
            )

    guarded_ragged_skip = plan_kind == "ragged" and uses_nd2nz and has_k_tail_guard and len(trace_events) == 0
    if steps > 0 and blocks > 1 and not guarded_ragged_skip and len(seen_blocks) < min(blocks, 2):
        errors.append(
            {
                "rule": "CAPI-SYNC-015",
                "message": f"Multi-block trace only exercised {len(seen_blocks)} block(s) out of {blocks}",
            }
        )

    status = "block" if errors else ("warning" if warnings else "pass")
    validate_rule_ids(errors + warnings)
    return {
        "steps": steps,
        "blocks": blocks,
        "plan": plan_kind,
        "status": status,
        "event_count": len(trace_events),
        "errors": errors,
        "warnings": warnings,
    }


def _extract_mix12_protocol_model(func, raw_source: str, env: dict[str, int]) -> dict:
    """Extract the structured MIX12 loop/drain pattern from a device function."""
    aic_spans, aiv_spans, loop_spans, cond_spans = _extract_role_spans(func.body)
    token_vars: dict[str, tuple[str, str, str]] = {}
    for tm in TOKEN_DECL_RE.finditer(func.body):
        parts = _split_top_level_commas(tm.group(2))
        if len(parts) == 3:
            token_vars[tm.group(1)] = (parts[0], parts[1], parts[2])

    aic_ops, aiv_ops = [], []
    channels = set()
    has_deferred_wrel = False
    has_loop_wrel = False
    has_drain_wrel = False
    has_l0c2ub = False
    has_publish = False
    has_wait_ready = False
    has_release = False
    publish_loop_span = None
    l0c_buf_name = "c_l0"
    ub_bytes = env.get("kUbSlotBytes", 65536)

    for name, _, args, line, offset in calls(func):
        if name not in MIX12_OPS:
            continue
        _, op = MIX12_OPS[name]
        tok = _parse_token_fields(args[0], token_vars, env) if args else _parse_token_fields("", token_vars, env)
        if tok["channel_lit"] is not None:
            channels.add(tok["channel_lit"])
        in_aic = any(s <= offset <= e for s, e in aic_spans)
        in_aiv = any(s <= offset <= e for s, e in aiv_spans)
        in_loop_span = next(((s, e) for s, e in loop_spans if s <= offset <= e), None)
        if op == "l0c2ub":
            has_l0c2ub = True
            if len(args) >= 2:
                l0c_buf_name = args[1].strip()
        elif op == "publish_ready":
            has_publish = True
            if in_loop_span is not None:
                publish_loop_span = in_loop_span
        elif op == "wait_ready":
            has_wait_ready = True
        elif op == "release":
            has_release = True
        elif op == "wait_release":
            if publish_loop_span and publish_loop_span[0] <= offset <= publish_loop_span[1]:
                has_loop_wrel = True
                if any(
                    cs <= offset <= ce and re.search(r">=\s*2[uUlL]*\b|>\s*1[uUlL]*\b", ce_expr)
                    for cs, ce, ce_expr in cond_spans
                ):
                    has_deferred_wrel = True
            elif in_loop_span is not None and (publish_loop_span is None or in_loop_span != publish_loop_span):
                if has_publish:
                    has_drain_wrel = True
                else:
                    has_loop_wrel = True
                    if any(
                        cs <= offset <= ce and re.search(r">=\s*2[uUlL]*\b|>\s*1[uUlL]*\b", ce_expr)
                        for cs, ce, ce_expr in cond_spans
                    ):
                        has_deferred_wrel = True
            else:
                has_drain_wrel = True

        entry_rec = {"op": op, "line": line, "in_loop": in_loop_span is not None, "token": tok}
        if in_aiv and not in_aic:
            aiv_ops.append(entry_rec)
        else:
            aic_ops.append(entry_rec)

    channel = min(channels) if channels else 0
    return {
        "channel": channel,
        "has_l0c2ub": has_l0c2ub,
        "has_publish": has_publish,
        "has_wait_ready": has_wait_ready,
        "has_release": has_release,
        "has_loop_wrel": has_loop_wrel,
        "has_deferred_wrel": has_deferred_wrel,
        "has_drain_wrel": has_drain_wrel,
        "l0c_buf": l0c_buf_name,
        "ub_bytes": ub_bytes,
        "aic_ops": aic_ops,
        "aiv_ops": aiv_ops,
        "uses_nd2nz": "asc_copy_gm2l1_nd2nz" in func.body,
        "has_k_tail_guard": bool(K_ALIGN_GUARD_RE.search(raw_source)),
    }


def _synthesize_mix12_trace(model: dict, *, steps: int, blocks: int, plan_kind: str) -> list[dict]:
    """Synthesize deterministic MIX12_TRACE_EVENT records for (steps, blocks, plan_kind)."""
    events: list[dict] = []
    ch = model["channel"]
    buf = model["l0c_buf"]
    nbytes = model["ub_bytes"]
    # Keep simulation bounded while still verifying multi-block distinctness (sample edges for blocks=32)
    sim_blocks = list(range(blocks)) if blocks <= 4 else [0, 1, blocks // 2, blocks - 1]
    effective_steps = steps
    # If ragged plan is rejected by K % c0 == 0 guard before entering MIX12 loop, 0 MIX12 steps run on NPU
    if plan_kind == "ragged" and model["uses_nd2nz"] and model["has_k_tail_guard"]:
        effective_steps = 0

    for blk in sim_blocks:
        # Interleave AIC and AIV0/AIV1 in valid double-buffered execution order
        for step in range(effective_steps):
            slot = step & 1
            if model["has_loop_wrel"] and model["has_deferred_wrel"] and step >= 2:
                # Prior occupant of `slot` was `step - 2`
                events.append(
                    {
                        "block": blk,
                        "participant": "AIC",
                        "op": "wait_release",
                        "slot": slot,
                        "epoch": step - 2,
                        "channel": ch,
                        "buffer": buf,
                        "bytes": nbytes,
                    }
                )
            if model["has_l0c2ub"]:
                events.append(
                    {
                        "block": blk,
                        "participant": "AIC",
                        "op": "l0c2ub",
                        "slot": slot,
                        "epoch": step,
                        "channel": ch,
                        "buffer": buf,
                        "bytes": nbytes,
                    }
                )
            if model["has_publish"]:
                events.append(
                    {
                        "block": blk,
                        "participant": "AIC",
                        "op": "publish_ready",
                        "slot": slot,
                        "epoch": step,
                        "channel": ch,
                        "buffer": buf,
                        "bytes": nbytes,
                    }
                )
            for aiv in ("AIV0", "AIV1"):
                if model["has_wait_ready"]:
                    events.append(
                        {
                            "block": blk,
                            "participant": aiv,
                            "op": "wait_ready",
                            "slot": slot,
                            "epoch": step,
                            "channel": ch,
                            "buffer": buf,
                            "bytes": nbytes,
                        }
                    )
                if model["has_release"]:
                    events.append(
                        {
                            "block": blk,
                            "participant": aiv,
                            "op": "release",
                            "slot": slot,
                            "epoch": step,
                            "channel": ch,
                            "buffer": buf,
                            "bytes": nbytes,
                        }
                    )
            if model["has_loop_wrel"] and not model["has_deferred_wrel"]:
                events.append(
                    {
                        "block": blk,
                        "participant": "AIC",
                        "op": "wait_release",
                        "slot": slot,
                        "epoch": step,
                        "channel": ch,
                        "buffer": buf,
                        "bytes": nbytes,
                    }
                )

        # Post-loop drain for deferred double-buffered slots
        if model["has_deferred_wrel"] and model["has_drain_wrel"] and effective_steps > 0:
            tail = min(effective_steps, 2)
            for ep in range(effective_steps - tail, effective_steps):
                events.append(
                    {
                        "block": blk,
                        "participant": "AIC",
                        "op": "wait_release",
                        "slot": ep & 1,
                        "epoch": ep,
                        "channel": ch,
                        "buffer": buf,
                        "bytes": nbytes,
                    }
                )
    return events


def run_check_sync(
    targets,
    *,
    entry: str | None = None,
    plan: dict | None = None,
    host_trace: list[dict] | None = None,
    steps_grid: tuple[int, ...] = (0, 1, 2, 3),
    blocks_grid: tuple[int, ...] = (1, 2, 32),
    plans_grid: tuple[str, ...] = ("aligned", "ragged"),
) -> dict:
    """Deterministic CPU sync-trace simulator over steps={0,1,2,3} x blocks={1,2,32} x {aligned, ragged}.

    Returns structured JSON dict with status in {'pass', 'warning', 'inconclusive', 'block'}.
    """
    if isinstance(targets, (str, os.PathLike)):
        target_paths = [Path(targets)]
    else:
        target_paths = [Path(p) for p in targets]

    ns = argparse.Namespace(
        targets=target_paths,
        request=None,
        baseline=None,
        entry=entry,
        target="dav-3510",
        candidate="check-sync",
        scene="mix12-sim",
        mode="gate",
        check="all",
        out=None,
        budget_ms=30000,
    )
    report = analyze(ns)

    # Read primary source recursively (excluding canonical helper headers) to detect MIX12 vs raw cross-core protocol
    expanded_paths = _expand_source_paths(target_paths, exclude_helpers=True)
    combined_source = "\n".join(p.read_text(encoding="utf-8-sig") for p in expanded_paths if p.is_file())
    env = extract_constants(combined_source)
    device, _ = functions(combined_source)
    selected = [f for f in device if (not entry or f.name == entry) and not f.vector_function]
    mix12_kernels = [f for f in selected if f.kernel and any(op in f.body for op in MIX12_OPS)]
    global_kernels = [f for f in selected if f.kernel]
    primary_func = (mix12_kernels or global_kernels or selected or [None])[0]

    has_mix12 = any(op in combined_source for op in MIX12_OPS) or "MIX12_TRACE_EVENT" in combined_source
    has_raw_cross = bool(re.search(r"\basc_sync_(?:block|intra)_(?:arrive|wait)\s*\(", combined_source))
    protocol = "mix12" if has_mix12 else ("raw_capi" if has_raw_cross else "none")

    static_findings = report["findings"]
    definite_findings = [f for f in static_findings if f["confidence"] == "definite"]
    inconclusive_findings = []
    for item in static_findings:
        if item["rule"] == "CAPI-SYNC-016" and item["confidence"] != "definite":
            inconclusive_findings.append(item)
    has_block_partition = report["static_checks"]["block_partition_ok"]

    scenarios: list[dict] = []
    trace_sample: list[dict] = []
    matrix_steps: list[int] = list(steps_grid)
    matrix_blocks: list[int] = list(blocks_grid)
    matrix_plans: list[str] = list(plans_grid)

    host_trace_tagged = host_trace is not None and any(
        "scenario_steps" in e or "scenario_blocks" in e or "scenario_plan" in e for e in host_trace
    )

    if protocol == "mix12" and primary_func is not None:
        model = _extract_mix12_protocol_model(primary_func, combined_source, env)
        if host_trace is not None and not host_trace_tagged:
            # Untagged MIX12_HOST_TRACE JSONL: validate once against explicit `plan` or inferred (steps, blocks)
            seen_blocks = {int(e.get("block", 0)) for e in host_trace}
            seen_epochs = [int(e["epoch"]) for e in host_trace if isinstance(e.get("epoch"), int)]
            inferred_steps = int((plan or {}).get("steps", (max(seen_epochs) + 1) if seen_epochs else 0))
            inferred_blocks = int((plan or {}).get("blocks", len(seen_blocks) if seen_blocks else 1))
            inferred_plan = str((plan or {}).get("plan_kind", (plan or {}).get("plan", "aligned")))
            res = verify_mix12_trace(
                host_trace,
                steps=inferred_steps,
                blocks=inferred_blocks,
                plan_kind=inferred_plan,
                has_block_partition=has_block_partition,
                uses_nd2nz=model["uses_nd2nz"],
                has_k_tail_guard=model["has_k_tail_guard"],
            )
            res["source"] = "host_trace"
            scenarios.append(res)
            trace_sample = host_trace[:24]
            matrix_steps = [inferred_steps]
            matrix_blocks = [inferred_blocks]
            matrix_plans = [inferred_plan]
        else:
            for plan_kind in plans_grid:
                for blocks in blocks_grid:
                    for steps in steps_grid:
                        if host_trace is not None and host_trace_tagged:
                            filtered = [
                                e
                                for e in host_trace
                                if e.get("scenario_steps") == steps
                                and e.get("scenario_blocks") == blocks
                                and e.get("scenario_plan") == plan_kind
                            ]
                            trace = (
                                filtered
                                if filtered
                                else _synthesize_mix12_trace(model, steps=steps, blocks=blocks, plan_kind=plan_kind)
                            )
                        else:
                            trace = _synthesize_mix12_trace(model, steps=steps, blocks=blocks, plan_kind=plan_kind)
                        if not trace_sample and steps == 3 and blocks == 2 and plan_kind == "aligned":
                            trace_sample = trace[:24]
                        res = verify_mix12_trace(
                            trace,
                            steps=steps,
                            blocks=blocks,
                            plan_kind=plan_kind,
                            has_block_partition=has_block_partition,
                            uses_nd2nz=model["uses_nd2nz"],
                            has_k_tail_guard=model["has_k_tail_guard"],
                        )
                        scenarios.append(res)
    elif host_trace is not None:
        seen_blocks = {int(e.get("block", 0)) for e in host_trace}
        seen_epochs = [int(e["epoch"]) for e in host_trace if isinstance(e.get("epoch"), int)]
        inferred_steps = int((plan or {}).get("steps", (max(seen_epochs) + 1) if seen_epochs else 0))
        inferred_blocks = int((plan or {}).get("blocks", len(seen_blocks) if seen_blocks else 1))
        inferred_plan = str((plan or {}).get("plan_kind", (plan or {}).get("plan", "aligned")))
        res = verify_mix12_trace(
            host_trace,
            steps=inferred_steps,
            blocks=inferred_blocks,
            plan_kind=inferred_plan,
            has_block_partition=has_block_partition,
        )
        res["source"] = "host_trace"
        scenarios.append(res)
        trace_sample = host_trace[:24]
        matrix_steps = [inferred_steps]
        matrix_blocks = [inferred_blocks]
        matrix_plans = [inferred_plan]

    scenario_blocked = any(s["status"] == "block" for s in scenarios)
    scenario_warn = any(s["status"] == "warning" for s in scenarios)

    if definite_findings or scenario_blocked:
        status = "block"
    elif protocol == "raw_capi" or inconclusive_findings:
        status = "inconclusive"
    elif scenario_warn or any(f["rule"] != "CAPI-SYNC-006" and f["confidence"] == "candidate" for f in static_findings):
        status = "warning"
    else:
        status = "pass"

    passed_count = sum(1 for s in scenarios if s["status"] == "pass")
    failed_count = sum(1 for s in scenarios if s["status"] == "block")
    warn_count = sum(1 for s in scenarios if s["status"] == "warning")

    return {
        "schema_version": "wf.check_sync.v1",
        "status": status,
        "entry": entry or (primary_func.name if primary_func else None),
        "source_sha256": report["files"][0]["sha256"] if report["files"] else None,
        "protocol": protocol,
        "matrix": {
            "steps": matrix_steps,
            "blocks": matrix_blocks,
            "plans": matrix_plans,
            "total_scenarios": len(scenarios),
            "passed_scenarios": passed_count,
            "warning_scenarios": warn_count,
            "failed_scenarios": failed_count,
        },
        "scenarios": scenarios,
        "trace_events_sample": trace_sample,
        "findings": static_findings,
        "resources": report["resources"],
        "static_checks": report["static_checks"],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subparsers = parser.add_subparsers(dest="command", required=True)

    scan = subparsers.add_parser("scan")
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

    chk = subparsers.add_parser("check-sync", help="Run deterministic CPU MIX12 sync-trace simulator")
    chk.add_argument("targets", nargs="+", type=Path)
    chk.add_argument("--entry")
    chk.add_argument("--plan", type=Path, help="Optional tiling plan JSON")
    chk.add_argument("--trace", type=Path, help="Optional host-captured MIX12_TRACE_EVENT JSONL file")
    chk.add_argument("--out", type=Path, help="Optional output JSON file")
    chk.add_argument("--compact", action="store_true", help="Omit per-scenario detail list in stdout")

    args = parser.parse_args()
    try:
        if args.command == "check-sync":
            plan_obj = json.loads(args.plan.read_text(encoding="utf-8")) if args.plan else None
            host_trace = None
            if args.trace:
                trace_lines = args.trace.read_text(encoding="utf-8").splitlines()
                host_trace = [json.loads(line) for line in trace_lines if line.strip()]
            result = run_check_sync(args.targets, entry=args.entry, plan=plan_obj, host_trace=host_trace)
            if args.out:
                args.out.parent.mkdir(parents=True, exist_ok=True)
                args.out.write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding="utf-8")
            output = dict(result)
            if args.compact:
                output.pop("scenarios", None)
                output.pop("trace_events_sample", None)
            print(json.dumps(output, ensure_ascii=False))
            return 0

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
