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

"""Presentation, unified JSON envelope, and structured output-budget layer for API query CLIs (stdlib only).

Decouples formatting, JSON schema normalization, and output-size budgeting from SQLite/header retrieval:
  - Consumes pure structured dicts returned by header_index / simt_scanner.
  - Enforces one stable top-level JSON contract across every subcommand:
      {"ok": bool, "command": str, "count": int, "items": [...], ...legacy_aliases...}
    while retaining backward-compatible keys (`hits`, `overloads`, `hit`, `profiles`, `headers`).
  - Applies semantic compaction (removing duplicate content, folding verbose catalog symbols or
    per-parameter prose, trimming slices/content on line boundaries) BEFORE pruning items under
    `--max-chars` (default 8000; 0 = unlimited), never breaking JSON validity or wiping non-empty
    results to empty lists on normal budgets.
"""

from __future__ import annotations

import copy
import json
from typing import Any, Callable

DEFAULT_MAX_CHARS = 8000
MIN_JSON_MAX_CHARS = 128
_DEFAULT_NARROW_HINT = "narrow with --dtype/--arity/--override-id/--limit, or pass --max-chars 0 for full output"
_RULES_HINT = "use --section invariants|profiles|schema|index, --profile <id>, or --max-chars 0 for full output"
_READ_HINT = "paginate with --offset/--limit, or pass --max-chars 0 for full output"
_CATALOG_HINT = "narrow with --profile/--domain/--header, or pass --max-chars 0 for full details"


def _compact_list(values: list[Any], *, max_items: int = 16) -> str:
    items = [str(v) for v in values if v is not None and str(v) != ""]
    if not items:
        return "-"
    if len(items) <= max_items:
        return ", ".join(items)
    return ", ".join(items[:max_items]) + f", ... (+{len(items) - max_items})"


def _format_capi_detail_record(rec: dict[str, Any]) -> list[str]:
    oid = rec.get("override_id") or rec.get("api_name") or "<unknown>"
    loc = rec.get("location") or f"{rec.get('header', '')}:{rec.get('start_line', '')}-{rec.get('end_line', '')}"
    hdr = rec.get("header") or ""
    off = rec.get("read_offset")
    lim = rec.get("read_limit")
    read_hint = f"  [read {hdr} --offset {off} --limit {lim}]" if (hdr and off is not None and lim is not None) else ""
    lines = [f"=== {oid} @ {loc}{read_hint} ==="]
    if rec.get("rule_ref"):
        lines.append(f"rule: {rec['rule_ref']}")
    if "header_slice" in rec and rec["header_slice"]:
        lines.append(rec["header_slice"])
        return lines
    if rec.get("signature"):
        lines.append(f"sig: {rec['signature']}")
    if rec.get("brief"):
        lines.append(f"brief: {rec['brief']}")
    for p in rec.get("params") or []:
        if isinstance(p, dict):
            d = f"[{p['direction']}] " if p.get("direction") else ""
            name = p.get("name") or ""
            desc = p.get("description") or ""
            lines.append(f"param {d}{name}: {desc}".rstrip(": "))
    if rec.get("return"):
        lines.append(f"return: {rec['return']}")
    for k, v in (rec.get("fields") or {}).items():
        lines.append(f"@{k}: {v}")
    return lines


def format_capi_lookup_text(data: dict[str, Any]) -> str:
    """Render C API lookup result (override_id, override_ids, batch_targets, symbol, symbol_summary, not_found)."""
    mode = data.get("mode")
    if mode == "not_found":
        target = data.get("target") or ", ".join(data.get("targets") or data.get("missing_ids") or [])
        lines = [f"C API lookup: '{target}' not found."]
        if data.get("hint"):
            lines.append(f"hint: {data['hint']}")
        return "\n".join(lines)

    if mode == "override_id":
        return "\n".join(_format_capi_detail_record(data["hit"]))

    if mode == "override_ids":
        hits = data.get("hits") or []
        targets = data.get("targets") or []
        missing = data.get("missing_ids") or []
        lines = [f"C API batch lookup: {len(hits)}/{len(targets)} override_id(s) matched."]
        if missing:
            lines.append(f"missing_ids: {', '.join(missing)}")
        for hit in hits:
            lines.append("")
            lines.extend(_format_capi_detail_record(hit))
        return "\n".join(lines)

    if mode == "batch_targets":
        targets = data.get("targets") or []
        matched_t = data.get("matched_targets", 0)
        missing = data.get("missing_targets") or []
        filtered = data.get("filtered_targets") or []
        lines = [f"C API batch lookup: {matched_t}/{len(targets)} target(s) matched."]
        if missing:
            lines.append(f"missing_targets: {', '.join(missing)}")
        if filtered:
            lines.append(f"filtered_targets (0 overloads matched filters): {', '.join(filtered)}")
        for sub in data.get("results") or []:
            lines.append("")
            lines.append(format_capi_lookup_text(sub))
        return "\n".join(lines)

    sym = data.get("symbol") or {}
    total = data.get("total_overloads", data.get("matched_overloads", len(data.get("overloads") or [])))
    overloads = data.get("overloads") or []

    if data.get("filtered_out"):
        unfiltered = data.get("unfiltered_overloads", 0)
        avail_dtypes = data.get("available_dtypes") or []
        avail_arities = data.get("available_arities") or []
        lines = [
            f"[{sym.get('profile', '')} | {sym.get('domain', '')}] {sym.get('api_name', data.get('target', ''))} "
            f"(0/{unfiltered} overload(s) matched filters) @ {sym.get('header', '')} | rule: {sym.get('rule_ref', '')}",
            f"available: dtypes=[{_compact_list(avail_dtypes)}] arities={avail_arities}",
        ]
        if data.get("next_step"):
            lines.append(f"next_step: {data['next_step']}")
        return "\n".join(lines)

    if mode == "symbol_summary":
        lines = [
            f"[{sym.get('profile', '')} | {sym.get('domain', '')}] {sym.get('api_name', data.get('target', ''))} "
            f"({len(overloads)}/{total} overloads shown) @ {sym.get('header', '')} | rule: {sym.get('rule_ref', '')}",
            f"filters: src_dtypes=[{_compact_list(sym.get('src_dtypes') or [])}] "
            f"dst_dtypes=[{_compact_list(sym.get('dst_dtypes') or [])}] "
            f"arities={sym.get('arities') or []}",
        ]
        if sym.get("brief_sample"):
            lines.append(f"brief: {sym['brief_sample']}")
        shared = data.get("shared_fields") or {}
        if shared:
            lines.append("shared_contract:")
            for k, v in shared.items():
                lines.append(f"  @{k}: {v}")
        lines.append("overloads (override_id | signature | location):")
        sym_header = sym.get("header") or ""
        for ov in overloads:
            diff = ov.get("diff_fields") or {}
            diff_suffix = ("  {" + "; ".join(f"@{k}={v}" for k, v in diff.items()) + "}") if diff else ""
            loc = ov["location"]
            if sym_header and loc.startswith(sym_header + ":"):
                prefix_len = len(sym_header) + 1
                loc = "L" + loc[prefix_len:]
            lines.append(f"  - {ov['override_id']} | {ov['signature']} | {loc}{diff_suffix}")
        if total > len(overloads):
            omitted_n = total - len(overloads)
            lines.append(f"  ... ({omitted_n} more overloads omitted; filter with --dtype/--arity or --limit)")
        if data.get("next_step"):
            lines.append(f"next_step: {data['next_step']}")
        return "\n".join(lines)

    # mode == "symbol" (detailed read or <= threshold)
    lines = [
        f"[{sym.get('profile', '')} | {sym.get('domain', '')}] {sym.get('api_name', data.get('target', ''))} "
        f"({len(overloads)}/{total} overload(s)) @ {sym.get('header', '')} | rule: {sym.get('rule_ref', '')}"
    ]
    for ov in overloads:
        lines.append("")
        lines.extend(_format_capi_detail_record(ov))
    if total > len(overloads):
        lines.append(f"\n... ({total - len(overloads)} more matching overload(s); raise --limit or filter further)")
    return "\n".join(lines)


def format_simt_lookup_text(data: dict[str, Any]) -> str:
    """Render SIMT lookup result (symbol, symbol_summary, batch_targets, not_found)."""
    mode = data.get("mode")
    if mode == "batch_targets":
        targets = data.get("targets") or []
        matched_t = data.get("matched_targets", 0)
        missing = data.get("missing_targets") or []
        filtered = data.get("filtered_targets") or []
        lines = [f"SIMT batch lookup: {matched_t}/{len(targets)} target(s) matched."]
        if missing:
            lines.append(f"missing_targets: {', '.join(missing)}")
        if filtered:
            lines.append(f"filtered_targets (0 matches for filters): {', '.join(filtered)}")
        for sub in data.get("results") or []:
            lines.append("")
            lines.append(format_simt_lookup_text(sub))
        return "\n".join(lines)
    if mode not in ("symbol", "symbol_summary"):
        if data.get("filtered_out"):
            unfiltered = data.get("unfiltered_count", 0)
            lines = [f"SIMT lookup '{data.get('target', '')}': 0/{unfiltered} match(es) matched filters."]
        else:
            lines = [f"SIMT lookup: '{data.get('target', '')}' not found."]
        if data.get("hint"):
            lines.append(f"hint: {data['hint']}")
        return "\n".join(lines)
    overloads = data.get("overloads") or []
    count = data.get("count", len(overloads))
    returned = data.get("returned", len(overloads))

    if mode == "symbol_summary":
        lines = [
            f"SIMT lookup '{data.get('target', '')}': {returned}/{count} match(es) (summary mode)",
            f"filters: headers=[{_compact_list(data.get('available_headers') or [], max_items=8)}] "
            f"arities={data.get('available_arities') or []}",
            "overloads (qualified_name | signature | location):",
        ]
        for ov in overloads:
            loc = f"{ov['header']}:{ov['slice_start_line']}-{ov['slice_end_line']}"
            lines.append(
                f"  - {ov['qualified_name']} ({ov['kind']}) | {ov['signature']} | {loc} "
                f"[read --offset {ov['read_offset']} --limit {ov['read_limit']}]"
            )
        if count > returned:
            lines.append(f"  ... ({count - returned} more matches omitted)")
        if data.get("next_step"):
            lines.append(f"next_step: {data['next_step']}")
        return "\n".join(lines)

    lines = [f"SIMT lookup '{data.get('target', '')}': {returned}/{count} match(es):"]
    for ov in overloads:
        loc = f"{ov['header']}:{ov['slice_start_line']}-{ov['slice_end_line']}"
        lines.append(f"=== {ov['qualified_name']} ({ov['kind']}) @ {loc} ===")
        if ov.get("header_slice"):
            lines.append(ov["header_slice"])
        else:
            lines.append(ov["signature"])
    return "\n".join(lines)


def _extract_sub_items(data: Any, *, scope_tag: str | None = None) -> list[Any]:
    """Extract normalized item list from a single-scope retrieval payload."""
    if not isinstance(data, dict):
        return []
    raw: list[Any]
    if isinstance(data.get("overloads"), list):
        raw = list(data["overloads"])
    elif isinstance(data.get("hits"), list):
        raw = list(data["hits"])
    elif isinstance(data.get("hit"), dict):
        raw = [data["hit"]]
    elif isinstance(data.get("profiles"), list):
        raw = list(data["profiles"])
    elif isinstance(data.get("headers"), list):
        raw = list(data["headers"])
    elif isinstance(data.get("group_contracts"), list):
        raw = list(data["group_contracts"])
    elif isinstance(data.get("roots"), list):
        raw = list(data["roots"])
    else:
        raw = []
    if not scope_tag:
        return raw
    tagged: list[Any] = []
    for entry in raw:
        if isinstance(entry, dict) and "scope" not in entry:
            copied = dict(entry)
            copied["scope"] = scope_tag
            tagged.append(copied)
        else:
            tagged.append(entry)
    return tagged


def build_json_envelope(
    command: str, payload: dict[str, Any], *, ok: bool = True, scope: str | None = None
) -> dict[str, Any]:
    """Normalize any query payload into the unified top-level JSON contract.

    Guaranteed top-level fields on every command:
      - ok (bool)
      - command (str)
      - count (int == len(items))
      - items (list)
    All legacy fields (`hits`, `overloads`, `hit`, `profiles`, `headers`, etc.) remain present
    and synchronized for full backward compatibility.
    """
    body = dict(payload)
    eff_scope = scope or body.get("scope")

    if eff_scope == "all" and ("c_api" in body or "simt" in body):
        c_sub = body.get("c_api")
        s_sub = body.get("simt")
        if command == "status":
            items = [
                x
                for x in (
                    {"scope": "c_api", **c_sub} if isinstance(c_sub, dict) else None,
                    {"scope": "simt", **s_sub} if isinstance(s_sub, dict) else None,
                )
                if x is not None
            ]
        else:
            items = _extract_sub_items(c_sub, scope_tag="c_api") + _extract_sub_items(s_sub, scope_tag="simt")
        out: dict[str, Any] = {"ok": ok, "command": command, "count": len(items), "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = len(items)
        out["items"] = items
        if command == "search":
            out["relaxed_match"] = bool(
                (isinstance(c_sub, dict) and c_sub.get("relaxed_match"))
                or (isinstance(s_sub, dict) and s_sub.get("relaxed_match"))
            )
        return out

    if command == "search":
        hits = list(body.get("hits") or [])
        out = {"ok": ok, "command": command, "count": len(hits), "items": hits}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = len(hits)
        out["items"] = hits
        out["hits"] = hits
        out["hit_count"] = len(hits)
        return out

    if command == "lookup":
        mode = body.get("mode")
        if mode == "override_id" and isinstance(body.get("hit"), dict):
            items = [body["hit"]]
            body.setdefault("overloads", list(items))
        elif mode == "override_ids":
            items = list(body.get("hits") or [])
            body["hits"] = items
        elif mode == "not_found":
            items = []
            body.setdefault("overloads", [])
            body.setdefault("hits", [])
        else:
            items = list(body.get("overloads") or [])
            body["overloads"] = items
        out = {"ok": ok, "command": command, "count": len(items), "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = len(items)
        out["items"] = items
        return out

    if command == "catalog":
        if isinstance(body.get("profiles"), list):
            items = list(body["profiles"])
        elif isinstance(body.get("headers"), list):
            items = list(body["headers"])
        else:
            items = []
        out = {"ok": ok, "command": command, "count": len(items), "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = len(items)
        out["items"] = items
        return out

    if command == "rules":
        if isinstance(body.get("group_contracts"), list):
            items = list(body["group_contracts"])
        elif "content" in body:
            items = [
                {
                    "rule_path": body.get("rule_path"),
                    "profile": body.get("profile"),
                    "section": body.get("section", "all"),
                    "content": body["content"],
                }
            ]
        else:
            items = []
        out = {"ok": ok, "command": command, "count": len(items), "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = len(items)
        out["items"] = items
        return out

    if command == "read":
        record = {
            "path": body.get("path"),
            "offset": body.get("offset"),
            "next_offset": body.get("next_offset"),
            "content": body.get("content", ""),
        }
        items = [record]
        out = {"ok": ok, "command": command, "count": 1, "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = 1
        out["items"] = items
        return out

    if command == "discover":
        items = list(body.get("roots") or [])
        out = {"ok": ok, "command": command, "count": len(items), "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = len(items)
        out["items"] = items
        return out

    if command in ("status", "index-status", "index-build"):
        items = [dict(body)]
        out = {"ok": ok, "command": command, "count": 1, "items": items}
        out.update(body)
        out["ok"] = ok
        out["command"] = command
        out["count"] = 1
        out["items"] = items
        return out

    items = _extract_sub_items(body)
    out = {"ok": ok, "command": command, "count": len(items), "items": items}
    out.update(body)
    out["ok"] = ok
    out["command"] = command
    out["count"] = len(items)
    out["items"] = items
    return out


def build_json_error(
    command: str | None, *, code: str, message: str, hint: str | None = None, details: dict[str, Any] | None = None
) -> dict[str, Any]:
    """Build a unified structured JSON error envelope for stdout in --format json mode."""
    err_obj: dict[str, Any] = dict(details) if isinstance(details, dict) else {"code": code, "message": message}
    err_obj.setdefault("code", code)
    err_obj.setdefault("message", message)
    if hint and not err_obj.get("hint"):
        err_obj["hint"] = hint
    return {"ok": False, "command": command, "count": 0, "items": [], "hits": [], "overloads": [], "error": err_obj}


def apply_text_budget(text: str, *, max_chars: int = DEFAULT_MAX_CHARS, hint: str | None = None) -> str:
    """Enforce a hard character ceiling on text output, breaking cleanly on line boundaries."""
    if max_chars <= 0 or len(text) <= max_chars:
        return text
    total = len(text)
    suffix_hint = hint or _DEFAULT_NARROW_HINT
    footer = f"\n... [truncated to <= {max_chars} chars (original {total} chars); {suffix_hint}]"
    if len(footer) >= max_chars:
        return f"[truncated {total}>{max_chars}]"[:max_chars]
    budget = max_chars - len(footer)
    cut = text[:budget]
    last_nl = cut.rfind("\n")
    if last_nl > budget // 2:
        cut = cut[:last_nl]
    return cut.rstrip() + footer


def _dump_json(obj: Any, *, compact: bool = False) -> str:
    if compact:
        return json.dumps(obj, ensure_ascii=False, separators=(",", ":"))
    return json.dumps(obj, ensure_ascii=False, indent=2)


def _trim_slice_in_item(item: dict[str, Any], target_slice_chars: int) -> bool:
    """Trim a single item's header_slice on line boundaries and attach a continuation command."""
    raw = item.get("header_slice")
    if not isinstance(raw, str) or len(raw) <= max(0, target_slice_chars):
        return False
    orig_lines = raw.splitlines()
    kept_lines: list[str] = []
    used = 0
    for ln in orig_lines:
        add = len(ln) + (1 if kept_lines else 0)
        if used + add > max(0, target_slice_chars):
            break
        kept_lines.append(ln)
        used += add
    complete_lines = len(kept_lines)
    if not kept_lines and orig_lines and target_slice_chars > 20:
        end_idx = target_slice_chars - 3
        kept_lines = [orig_lines[0][:end_idx] + "..."]
    item["header_slice"] = "\n".join(kept_lines)
    item["slice_truncated"] = True
    item["slice_lines_shown"] = complete_lines
    item["slice_lines_total"] = len(orig_lines)
    if item.get("header") and item.get("read_offset") is not None:
        next_off = int(item["read_offset"]) + complete_lines
        rem = max(1, len(orig_lines) - complete_lines)
        extra = " --max-chars 0" if complete_lines == 0 else ""
        item["continue_read"] = f"read {item['header']} --offset {next_off} --limit {rem}{extra}"
    return True


def _trim_text_by_lines(raw: str, target_chars: int) -> tuple[str, int, int]:
    """Trim multi-line text cleanly on line boundaries; return (trimmed, complete_lines, total_lines)."""
    lines = raw.splitlines()
    if target_chars <= 0:
        return "", 0, len(lines)
    kept: list[str] = []
    used = 0
    for ln in lines:
        add = len(ln) + (1 if kept else 0)
        if used + add > target_chars:
            break
        kept.append(ln)
        used += add
    complete_lines = len(kept)
    if not kept and lines and target_chars > 12:
        end_idx = target_chars - 3
        kept = [lines[0][:end_idx] + "..."]
    return "\n".join(kept), complete_lines, len(lines)


def _item_id(item: Any) -> str:
    if isinstance(item, dict):
        return str(
            item.get("override_id") or item.get("qualified_name") or item.get("api_name") or item.get("profile") or ""
        )
    return ""


def _primary_list_containers(doc: dict[str, Any]) -> list[tuple[dict[str, Any], str]]:
    """Return authoritative list containers to prune (avoiding double-popping synced aliases)."""
    if doc.get("scope") == "all" and (isinstance(doc.get("c_api"), dict) or isinstance(doc.get("simt"), dict)):
        containers: list[tuple[dict[str, Any], str]] = []
        for sub in ("c_api", "simt"):
            nested = doc.get(sub)
            if isinstance(nested, dict):
                for key in ("overloads", "hits", "profiles", "headers"):
                    if isinstance(nested.get(key), list):
                        containers.append((nested, key))
                        break
        if containers:
            return containers
    if isinstance(doc.get("items"), list):
        return [(doc, "items")]
    for key in ("overloads", "hits", "profiles", "headers"):
        if isinstance(doc.get(key), list):
            return [(doc, key)]
    return []


def _sync_envelope_aliases(doc: dict[str, Any]) -> None:
    """Keep unified `items`/`count` and legacy alias fields strictly synchronized after pruning/trimming."""
    if doc.get("scope") == "all" and ("c_api" in doc or "simt" in doc):
        c_sub = doc.get("c_api")
        s_sub = doc.get("simt")
        if doc.get("command") != "status":
            combined = _extract_sub_items(c_sub, scope_tag="c_api") + _extract_sub_items(s_sub, scope_tag="simt")
            doc["items"] = combined
            doc["count"] = len(combined)
        return

    if not isinstance(doc.get("items"), list):
        return
    items = doc["items"]
    if "count" in doc:
        doc["count"] = len(items)
    cmd = doc.get("command")
    if cmd == "search":
        if "hits" in doc:
            doc["hits"] = items
        if "hit_count" in doc:
            doc["hit_count"] = len(items)
    elif cmd == "lookup":
        if "overloads" in doc:
            doc["overloads"] = items
        if "hits" in doc:
            doc["hits"] = items
        if "hit" in doc:
            doc["hit"] = items[0] if items else None
        if "matched_overloads" in doc:
            doc["matched_overloads"] = len(items)
        if "matched_count" in doc:
            doc["matched_count"] = len(items)
        if "returned" in doc:
            doc["returned"] = len(items)
    elif cmd == "catalog":
        if "profiles" in doc:
            doc["profiles"] = items
        elif "headers" in doc:
            doc["headers"] = items
    elif cmd == "rules":
        if "group_contracts" in doc:
            doc["group_contracts"] = items


def _single_hit_items(doc: dict[str, Any]) -> list[dict[str, Any]]:
    """Collect unique dict items that may contain header_slice or verbose metadata."""
    items: list[dict[str, Any]] = []
    seen: set[int] = set()

    def _add(obj: Any) -> None:
        if isinstance(obj, dict) and id(obj) not in seen:
            seen.add(id(obj))
            items.append(obj)

    for container, key in _primary_list_containers(doc):
        for el in container[key]:
            _add(el)
    if isinstance(doc.get("hit"), dict):
        _add(doc["hit"])
    for sub in ("c_api", "simt"):
        nested = doc.get(sub)
        if isinstance(nested, dict) and isinstance(nested.get("hit"), dict):
            _add(nested["hit"])
    return items


def _compact_content_doc(doc: dict[str, Any], *, max_chars: int, orig_chars: int, hint: str) -> str | None:
    """Deduplicate and line-boundary trim `rules` / `read` JSON documents cleanly."""
    if doc.get("command") not in ("rules", "read") or not isinstance(doc.get("content"), str):
        return None
    raw_content = doc["content"]
    # Step 1: Remove duplicate content inside items[0] while retaining metadata.
    if isinstance(doc.get("items"), list) and doc["items"] and isinstance(doc["items"][0], dict):
        meta_item = dict(doc["items"][0])
        meta_item.pop("content", None)
        meta_item["content_chars"] = len(raw_content)
        doc["items"] = [meta_item]
        doc["count"] = 1
    out = _dump_json(doc, compact=True)
    if len(out) <= max_chars:
        pretty = _dump_json(doc, compact=False)
        return pretty if len(pretty) <= max_chars else out

    # Step 2: Trim content cleanly on line boundaries and recompute read pagination offsets.
    doc["truncated"] = True
    doc["max_chars"] = max_chars
    doc["original_chars"] = orig_chars
    doc["truncation_hint"] = hint
    is_read = doc.get("command") == "read"
    orig_offset = int(doc.get("offset") or 0) if is_read else 0
    orig_lines = raw_content.splitlines()

    def _apply_cut(target_chars: int) -> str:
        trimmed, kept_n, total_n = _trim_text_by_lines(raw_content, target_chars)
        doc["content"] = trimmed
        doc["lines_shown"] = kept_n
        doc["lines_total"] = total_n
        if is_read:
            new_next = orig_offset + kept_n
            doc["next_offset"] = new_next
            rem = max(1, total_n - kept_n)
            if doc.get("path"):
                extra = " --max-chars 0" if (kept_n == 0 and total_n > 0) else ""
                doc["continue_read"] = f"read {doc['path']} --offset {new_next} --limit {rem}{extra}"
            if kept_n == 0 and total_n > 0:
                doc["truncation_hint"] = (
                    f"line {orig_offset} exceeds --max-chars {max_chars}; raise --max-chars or pass --max-chars 0"
                )
            else:
                doc["truncation_hint"] = hint
            if isinstance(doc.get("items"), list) and doc["items"] and isinstance(doc["items"][0], dict):
                doc["items"][0]["next_offset"] = new_next
                doc["items"][0]["content_chars"] = len(trimmed)
        elif isinstance(doc.get("items"), list) and doc["items"] and isinstance(doc["items"][0], dict):
            doc["items"][0]["content_chars"] = len(trimmed)
        return _dump_json(doc, compact=True)

    probe = _apply_cut(max(0, max_chars - 300))
    if len(probe) <= max_chars:
        # Grow slightly if headroom allows, else return directly.
        return probe

    lo, hi_bound = 0, len(raw_content)
    best: str | None = None
    for _ in range(12):
        if lo > hi_bound:
            break
        mid = (lo + hi_bound) // 2
        cand = _apply_cut(mid)
        if len(cand) <= max_chars:
            best = cand
            lo = mid + 1
        else:
            hi_bound = mid - 1
    if best is not None:
        return best
    if orig_lines:
        return _apply_cut(0) if len(_apply_cut(0)) <= max_chars else None
    return None


def _compact_profile_entry(prof: dict[str, Any], *, symbol_cap: int | None) -> dict[str, Any]:
    """Produce a compact representation of a C API catalog profile entry."""
    compact: dict[str, Any] = {
        "profile": prof.get("profile"),
        "domain": prof.get("domain"),
        "symbol_count": prof.get("symbol_count", len(prof.get("symbols") or [])),
        "overload_count": prof.get("overload_count", 0),
        "rule_ref": prof.get("rule_ref"),
    }
    if prof.get("required_fields"):
        compact["required_fields"] = list(prof["required_fields"])
    if prof.get("headers") and symbol_cap is None:
        compact["headers"] = list(prof["headers"])
    raw_syms = prof.get("symbols") or []
    compact_syms = [f"{s['api']}({s.get('overloads', 0)})" if isinstance(s, dict) else str(s) for s in raw_syms]
    if symbol_cap is None:
        compact["symbols"] = compact_syms
    elif symbol_cap > 0:
        compact["symbols"] = compact_syms[:symbol_cap]
        if len(compact_syms) > symbol_cap:
            compact["symbols_omitted"] = len(compact_syms) - symbol_cap
    else:
        if compact_syms:
            compact["symbols_omitted"] = len(compact_syms)
    return compact


def _compact_catalog_doc(doc: dict[str, Any], *, max_chars: int, orig_chars: int, hint: str) -> str | None:
    """Semantically compact catalog JSON so all matching profiles stay intact inside max_chars."""
    if doc.get("command") != "catalog":
        return None
    targets: list[dict[str, Any]] = []
    if doc.get("scope") == "all":
        if isinstance(doc.get("c_api"), dict):
            targets.append(doc["c_api"])
        if isinstance(doc.get("simt"), dict):
            targets.append(doc["simt"])
    else:
        targets.append(doc)

    has_profiles = any(isinstance(t.get("profiles"), list) and t["profiles"] for t in targets)
    has_simt_headers = any(
        isinstance(t.get("headers"), list) and not isinstance(t.get("profiles"), list) for t in targets
    )
    if not has_profiles and not has_simt_headers:
        return None

    for sym_cap in (None, 24, 12, 6, 3, 0):
        trial = copy.deepcopy(doc)
        trial_targets = (
            [t for t in (trial.get("c_api"), trial.get("simt")) if isinstance(t, dict)]
            if trial.get("scope") == "all"
            else [trial]
        )
        for t in trial_targets:
            if isinstance(t.get("profiles"), list):
                if isinstance(t.get("headers"), list):
                    t["header_count"] = len(t["headers"])
                    t.pop("headers", None)
                t["profiles"] = [_compact_profile_entry(p, symbol_cap=sym_cap) for p in t["profiles"]]
                if t is trial:
                    trial["items"] = t["profiles"]
            elif isinstance(t.get("headers"), list) and sym_cap is not None:
                cap_n = min(sym_cap, 4)
                compacted_hdrs: list[dict[str, Any]] = []
                for h in t["headers"]:
                    if not isinstance(h, dict):
                        continue
                    ch = {
                        "header": h.get("header"),
                        "category": h.get("category"),
                        "function_count": h.get("function_count", 0),
                        "macro_count": h.get("macro_count", 0),
                        "unique_symbols": h.get("unique_symbols", 0),
                    }
                    if cap_n > 0 and h.get("sample_symbols"):
                        ch["sample_symbols"] = list(h["sample_symbols"])[:cap_n]
                    compacted_hdrs.append(ch)
                t["headers"] = compacted_hdrs
                if t is trial:
                    trial["items"] = compacted_hdrs
        _sync_envelope_aliases(trial)
        trial["compacted"] = True
        trial["max_chars"] = max_chars
        trial["original_chars"] = orig_chars
        trial["truncation_hint"] = hint
        rendered = _dump_json(trial, compact=True)
        if len(rendered) <= max_chars:
            return rendered
    return None


def _compact_rules_contracts(doc: dict[str, Any], *, max_chars: int) -> str | None:
    """Deduplicate redundant `leaf_fields` on profile group contracts without clipping contract rules."""
    if doc.get("command") != "rules" or not isinstance(doc.get("group_contracts"), list):
        return None
    changed = False
    for grp in doc.get("items") or []:
        if isinstance(grp, dict) and grp.get("fields") and "leaf_fields" in grp:
            grp.pop("leaf_fields", None)
            changed = True
    if not changed:
        return None
    _sync_envelope_aliases(doc)
    compact = _dump_json(doc, compact=True)
    if len(compact) <= max_chars:
        pretty = _dump_json(doc, compact=False)
        return pretty if len(pretty) <= max_chars else compact
    return None


def _compact_item_fields(item: dict[str, Any], *, level: int = 1) -> bool:
    """Compact redundant/verbose fields on a lookup or search record without dropping the record.

    level=1: drop verbatim-in-slice duplicates or verbose per-param prose.
    level=2: shorten long brief/fields values while preserving all contract keys.
    level=3: keep core signature/location/read-pointer skeleton before ever pruning items.
    """
    changed = False
    has_slice = isinstance(item.get("header_slice"), str) and bool(item["header_slice"])
    if has_slice:
        drop_keys = ("brief", "fields", "ingroup", "archs", "return_type", "params", "return", "local_annotated")
    else:
        drop_keys = ("params", "return", "ingroup", "archs", "return_type", "local_annotated")
    for k in drop_keys:
        if k in item:
            item.pop(k, None)
            changed = True
    if level >= 2 and not has_slice and "group_id" not in item:
        brief = item.get("brief")
        if isinstance(brief, str) and len(brief) > 100:
            item["brief"] = brief[:97] + "..."
            changed = True
        fields = item.get("fields")
        if isinstance(fields, dict):
            new_fields: dict[str, Any] = {}
            for fk, fv in fields.items():
                if isinstance(fv, str) and len(fv) > 80:
                    new_fields[fk] = fv[:77] + "..."
                    changed = True
                else:
                    new_fields[fk] = fv
            item["fields"] = new_fields
    if level >= 3 and not has_slice and "group_id" not in item:
        for drop_k in ("brief", "fields", "rule_ref", "profile", "domain", "kind", "start_line", "end_line"):
            if drop_k in item:
                item.pop(drop_k, None)
                changed = True
    return changed


def _compact_batch_results_meta(doc: dict[str, Any]) -> bool:
    """Collapse bulky nested per-target payloads in batch_targets lookup to concise summaries."""
    changed = False
    targets = (
        [t for t in (doc.get("c_api"), doc.get("simt")) if isinstance(t, dict)] if doc.get("scope") == "all" else [doc]
    )
    for t in targets:
        if t.get("mode") != "batch_targets" or not isinstance(t.get("results"), list):
            continue
        slim: list[dict[str, Any]] = []
        for sub in t["results"]:
            if not isinstance(sub, dict):
                continue
            entry: dict[str, Any] = {
                "target": sub.get("target"),
                "mode": sub.get("mode"),
                "matched_overloads": sub.get("matched_overloads", len(sub.get("overloads") or [])),
            }
            if sub.get("filtered_out"):
                entry["filtered_out"] = True
                entry["unfiltered_overloads"] = sub.get("unfiltered_overloads", sub.get("unfiltered_count", 0))
            if sub.get("next_step"):
                entry["next_step"] = sub["next_step"]
            elif sub.get("hint"):
                entry["hint"] = sub["hint"]
            slim.append(entry)
        t["results"] = slim
        changed = True
    return changed


def apply_json_budget(payload: Any, *, max_chars: int = DEFAULT_MAX_CHARS, hint: str | None = None) -> str:
    """Enforce a hard character ceiling on JSON output while always emitting valid JSON."""
    if 0 < max_chars < MIN_JSON_MAX_CHARS:
        raise ValueError(
            f"--max-chars must be 0 (unlimited) or >= {MIN_JSON_MAX_CHARS} in --format json mode (got {max_chars})"
        )
    rendered = _dump_json(payload, compact=False)
    if max_chars <= 0 or len(rendered) <= max_chars:
        return rendered

    if not isinstance(payload, dict):
        compact_rendered = _dump_json(payload, compact=True)
        if len(compact_rendered) <= max_chars:
            return compact_rendered
        return _dump_json(
            {"ok": True, "count": 0, "items": [], "truncated": True, "max_chars": max_chars}, compact=True
        )[:max_chars]

    # Phase 0.5: If compact JSON fits completely without dropping any items, prefer full unpruned data.
    compact_full = _dump_json(payload, compact=True)
    if len(compact_full) <= max_chars:
        return compact_full

    doc = copy.deepcopy(payload)
    _sync_envelope_aliases(doc)
    orig_chars = len(rendered)
    eff_hint = hint or doc.get("next_step") or _DEFAULT_NARROW_HINT

    # Phase 0.6: Deduplicate and line-boundary trim `rules` / `read` content payloads.
    content_result = _compact_content_doc(doc, max_chars=max_chars, orig_chars=orig_chars, hint=eff_hint)
    if content_result is not None:
        return content_result

    # Phase 0.65: Deduplicate redundant `leaf_fields` on profile-scoped `rules` contracts.
    rules_contracts_result = _compact_rules_contracts(doc, max_chars=max_chars)
    if rules_contracts_result is not None:
        return rules_contracts_result

    # Phase 0.7: Semantic compaction for `catalog` payloads so valid profiles are never wiped to 0.
    catalog_result = _compact_catalog_doc(doc, max_chars=max_chars, orig_chars=orig_chars, hint=eff_hint)
    if catalog_result is not None:
        return catalog_result

    # Phase 0.75: Semantic compaction on lookup/search records BEFORE pruning any requested item.
    compacted_any = _compact_batch_results_meta(doc)
    for it in _single_hit_items(doc):
        if _compact_item_fields(it, level=1):
            compacted_any = True
    if compacted_any:
        _sync_envelope_aliases(doc)
        compact_dedup = _dump_json(doc, compact=True)
        if len(compact_dedup) <= max_chars:
            pretty_dedup = _dump_json(doc, compact=False)
            return pretty_dedup if len(pretty_dedup) <= max_chars else compact_dedup

    # Phase 0.8: Progressive semantic compaction (symbol metadata -> shortened prose -> skeleton)
    # before ever pruning items.
    for comp_level in (2, 3):
        lvl_any = False
        if isinstance(doc.get("symbol"), dict):
            drop_sym = (
                ("brief_sample", "pipelines", "vf_pipelines", "archs", "num_mode_summary", "paired_api_summary")
                if comp_level == 2
                else ("src_dtypes", "dst_dtypes", "arities", "ingroup", "kind", "has_num_mode", "has_paired_api")
            )
            for drop_key in drop_sym:
                if drop_key in doc["symbol"]:
                    doc["symbol"].pop(drop_key, None)
                    lvl_any = True
        for it in _single_hit_items(doc):
            if _compact_item_fields(it, level=comp_level):
                lvl_any = True
        if lvl_any:
            _sync_envelope_aliases(doc)
            doc["compacted"] = True
            doc["max_chars"] = max_chars
            doc["original_chars"] = orig_chars
            doc["truncation_hint"] = eff_hint
            compact_lvl = _dump_json(doc, compact=True)
            if len(compact_lvl) <= max_chars:
                return compact_lvl

    omitted_ids: list[str] = []
    omitted_count = 0

    def _mark_truncated(compact: bool = False) -> str:
        _sync_envelope_aliases(doc)
        doc["truncated"] = True
        doc["max_chars"] = max_chars
        doc["original_chars"] = orig_chars
        if omitted_count:
            doc["omitted_count"] = omitted_count
        if omitted_ids:
            doc["omitted_override_ids"] = omitted_ids[:12]
        doc["truncation_hint"] = eff_hint
        return _dump_json(doc, compact=compact)

    # Phase 1: Prune trailing list entries from largest authoritative list containers while keeping >= 1 entry.
    containers = _primary_list_containers(doc)
    while True:
        out = _mark_truncated(compact=True)
        if len(out) <= max_chars:
            out_pretty = _mark_truncated(compact=False)
            return out_pretty if len(out_pretty) <= max_chars else out
        prunable = [(c, k) for c, k in containers if len(c[k]) > 1]
        if not prunable:
            break
        prunable.sort(key=lambda pair: len(pair[0][pair[1]]), reverse=True)
        target_c, target_k = prunable[0]
        popped = target_c[target_k].pop()
        omitted_count += 1
        pid = _item_id(popped)
        if pid:
            omitted_ids.insert(0, pid)
        if "matched_overloads" in target_c:
            target_c["matched_overloads"] = len(target_c[target_k])
        if "returned" in target_c:
            target_c["returned"] = len(target_c[target_k])
        if "hit_count" in target_c:
            target_c["hit_count"] = len(target_c[target_k])

    # Phase 2: Trim oversized header_slice fields on remaining item(s) cleanly on line boundaries.
    for compact in (False, True):
        out = _mark_truncated(compact=compact)
        if len(out) <= max_chars:
            return out
        if compact and isinstance(doc.get("symbol"), dict):
            for drop_key in ("brief_sample", "src_dtypes", "dst_dtypes", "pipelines", "vf_pipelines", "archs"):
                doc["symbol"].pop(drop_key, None)
        items = _single_hit_items(doc)
        sliced_items = [it for it in items if isinstance(it.get("header_slice"), str) and it["header_slice"]]
        if sliced_items:
            for _ in range(8):
                out = _mark_truncated(compact=compact)
                if len(out) <= max_chars:
                    return out
                excess = len(out) - max_chars
                largest = max(sliced_items, key=lambda it: len(it.get("header_slice") or ""))
                cur_len = len(largest.get("header_slice") or "")
                if cur_len <= 0:
                    break
                alias_factor = 2 if ("items" in doc and ("overloads" in doc or "hits" in doc or "hit" in doc)) else 1
                step = max(64, (excess // alias_factor) + 120)
                new_target = max(0, cur_len - step)
                if not _trim_slice_in_item(largest, new_target):
                    break

    # Phase 3: Pop final item(s) if still over tiny budgets.
    for container, key in containers:
        while container[key] and len(_mark_truncated(compact=True)) > max_chars:
            popped = container[key].pop()
            omitted_count += 1
            pid = _item_id(popped)
            if pid:
                omitted_ids.insert(0, pid)
    out = _mark_truncated(compact=True)
    if len(out) <= max_chars:
        return out

    # Phase 4: Minimal always-valid unified JSON envelope for extreme tiny max_chars.
    minimal: dict[str, Any] = {
        "ok": bool(doc.get("ok", True)),
        "command": doc.get("command"),
        "count": 0,
        "items": [],
        "mode": doc.get("mode", "truncated"),
        "target": doc.get("target") or doc.get("targets"),
        "truncated": True,
        "max_chars": max_chars,
        "original_chars": orig_chars,
        "truncation_hint": eff_hint,
    }
    out = _dump_json(minimal, compact=True)
    if len(out) <= max_chars:
        return out
    minimal.pop("truncation_hint", None)
    minimal["hint"] = "raise --max-chars or filter with --dtype/--override-id"
    out = _dump_json(minimal, compact=True)
    if len(out) <= max_chars:
        return out
    return _dump_json(
        {
            "ok": bool(doc.get("ok", True)),
            "command": doc.get("command"),
            "count": 0,
            "items": [],
            "truncated": True,
            "max_chars": max_chars,
        },
        compact=True,
    )


def render_lookup(
    data: dict[str, Any] | None = None,
    *,
    scope: str = "c_api",
    output_format: str = "text",
    max_chars: int = DEFAULT_MAX_CHARS,
    c_data: dict[str, Any] | None = None,
    s_data: dict[str, Any] | None = None,
    target: str | None = None,
) -> str:
    """Unified lookup renderer for c_api, simt, and combined all scopes."""
    if scope == "all":
        if output_format == "json":
            combined = build_json_envelope(
                "lookup", {"scope": "all", "target": target, "c_api": c_data, "simt": s_data}, scope="all"
            )
            return apply_json_budget(combined, max_chars=max_chars)
        parts = [
            "=== C API ===",
            format_capi_lookup_text(c_data) if isinstance(c_data, dict) else "C API 4-level index: missing",
            "",
            "=== SIMT ===",
            format_simt_lookup_text(s_data) if isinstance(s_data, dict) else "SIMT native headers: missing",
        ]
        hint = (c_data or {}).get("next_step") or (s_data or {}).get("next_step") or _DEFAULT_NARROW_HINT
        return apply_text_budget("\n".join(parts), max_chars=max_chars, hint=hint)

    assert data is not None
    hint = data.get("next_step") or _DEFAULT_NARROW_HINT
    if output_format == "json":
        wrapped = build_json_envelope("lookup", data, scope=scope)
        return apply_json_budget(wrapped, max_chars=max_chars, hint=hint)
    text = format_simt_lookup_text(data) if scope == "simt" else format_capi_lookup_text(data)
    return apply_text_budget(text, max_chars=max_chars, hint=hint)


def render_search(
    data: dict[str, Any],
    *,
    scope: str = "c_api",
    output_format: str = "text",
    max_chars: int = DEFAULT_MAX_CHARS,
    format_text_fn: Callable[[dict[str, Any]], str] | None = None,
) -> str:
    """Unified search renderer with unified JSON envelope and budget guardrails."""
    hint = "narrow with --dtype/--profile/--limit, or pass --max-chars 0"
    if output_format == "json":
        wrapped = build_json_envelope("search", data, scope=scope)
        return apply_json_budget(wrapped, max_chars=max_chars, hint=hint)
    text = format_text_fn(data) if format_text_fn is not None else _dump_json(data, compact=False)
    return apply_text_budget(text, max_chars=max_chars, hint=hint)


def render_catalog(
    data: str | dict[str, Any], *, scope: str = "c_api", output_format: str = "text", max_chars: int = DEFAULT_MAX_CHARS
) -> str:
    """Unified catalog renderer with unified JSON envelope and budget guardrails."""
    if output_format == "json" and not isinstance(data, str):
        wrapped = build_json_envelope("catalog", data, scope=scope)
        return apply_json_budget(wrapped, max_chars=max_chars, hint=_CATALOG_HINT)
    text = data if isinstance(data, str) else _dump_json(data, compact=False)
    return apply_text_budget(text, max_chars=max_chars, hint=_CATALOG_HINT)


def render_rules(
    data: dict[str, Any], *, output_format: str = "text", profile: str | None = None, max_chars: int = DEFAULT_MAX_CHARS
) -> str:
    """Render rules output (bounded rule.md text or unified JSON envelope)."""
    if output_format == "text" and profile is None:
        return apply_text_budget(str(data.get("content") or ""), max_chars=max_chars, hint=_RULES_HINT)
    wrapped = build_json_envelope("rules", data)
    return apply_json_budget(wrapped, max_chars=max_chars, hint=_RULES_HINT)


def render_read(payload: dict[str, Any], *, output_format: str = "json", max_chars: int = DEFAULT_MAX_CHARS) -> str:
    """Render allowlisted file slice in unified JSON envelope or bounded plain text."""
    if output_format == "text":
        raw = str(payload.get("content") or "")
        if max_chars <= 0 or len(raw) <= max_chars:
            return raw
        path = payload.get("path") or ""
        orig_offset = int(payload.get("offset") or 0)
        total_chars = len(raw)
        total_lines = len(raw.splitlines())

        def _make_footer(kept_n: int, total_n: int) -> str:
            next_off = orig_offset + kept_n
            rem = max(1, total_n - kept_n)
            if kept_n == 0 and total_n > 0:
                cont_hint = (
                    f"line {orig_offset} exceeds budget; retry `read {path} --offset {orig_offset} "
                    f"--limit {rem} --max-chars 0` or raise --max-chars"
                )
            else:
                cont_hint = f"continue with `read {path} --offset {next_off} --limit {rem}` or pass --max-chars 0"
            return f"\n... [truncated to <= {max_chars} chars (original {total_chars} chars); {cont_hint}]"

        footer = _make_footer(total_lines, total_lines)
        if len(footer) >= max_chars:
            return f"[truncated {total_chars}>{max_chars}]"[:max_chars]
        body = ""
        for _ in range(3):
            budget = max(0, max_chars - len(footer))
            body, kept_n, total_n = _trim_text_by_lines(raw, budget)
            new_footer = _make_footer(kept_n, total_n)
            if new_footer == footer and len(body) + len(new_footer) <= max_chars:
                footer = new_footer
                break
            footer = new_footer
        if len(body) + len(footer) > max_chars:
            budget = max(0, max_chars - len(footer))
            body, kept_n, total_n = _trim_text_by_lines(raw, budget)
            footer = _make_footer(kept_n, total_n)
        if len(footer) >= max_chars:
            return f"[truncated {total_chars}>{max_chars}]"[:max_chars]
        rendered = (body + footer) if body else footer.lstrip("\n")
        return rendered if len(rendered) <= max_chars else rendered[:max_chars]
    wrapped = build_json_envelope("read", payload)
    return apply_json_budget(wrapped, max_chars=max_chars, hint=_READ_HINT)


def render_discover(
    catalog_doc: dict[str, Any], *, output_format: str = "json", max_chars: int = DEFAULT_MAX_CHARS
) -> str:
    """Render allowlisted SDK path catalog in unified JSON envelope or compact text."""
    if output_format == "text":
        lines: list[str] = []
        for root_entry in catalog_doc.get("roots") or []:
            lines.append(f"root: {root_entry.get('name', 'sdk')}")
            for ap in root_entry.get("allowed_paths") or []:
                lines.append(f"  - {ap}")
        return apply_text_budget("\n".join(lines), max_chars=max_chars)
    return apply_json_budget(build_json_envelope("discover", catalog_doc), max_chars=max_chars)


def render_status(
    info: dict[str, Any],
    *,
    ok: bool,
    scope: str = "c_api",
    output_format: str = "json",
    max_chars: int = DEFAULT_MAX_CHARS,
    command: str = "status",
) -> str:
    """Render index/SIMT status in unified JSON envelope or concise plain text."""
    if output_format == "text":
        if scope == "all":
            c_info = info.get("c_api") if isinstance(info.get("c_api"), dict) else {}
            s_info = info.get("simt") if isinstance(info.get("simt"), dict) else {}
            s_counts = s_info.get("counts") if isinstance(s_info.get("counts"), dict) else {}
            arch = c_info.get("arch") or ""
            arch_tag = f" ({arch})" if arch else ""
            lines = [
                f"C API index status{arch_tag}: {c_info.get('status', 'unknown')} (dir={c_info.get('index_dir')})",
                f"SIMT native headers status: {s_info.get('status', 'unknown')} "
                f"(headers={s_counts.get('headers', 0)}, root={s_info.get('simt_root')})",
                f"combined status (scope=all): {'ok' if ok else 'incomplete'}",
            ]
            return apply_text_budget("\n".join(lines), max_chars=max_chars)
        if scope == "simt":
            s_counts = info.get("counts") if isinstance(info.get("counts"), dict) else {}
            text = (
                f"SIMT native headers status: {info.get('status', 'unknown')} "
                f"(headers={s_counts.get('headers', 0)}, root={info.get('simt_root')})"
            )
            return apply_text_budget(text, max_chars=max_chars)
        counts = info.get("counts") if isinstance(info.get("counts"), dict) else {}
        if command == "index-build":
            text = (
                f"C API index-build: {info.get('status', 'ok')} "
                f"(arch={info.get('arch')}, dir={info.get('index_dir')}, "
                f"headers={counts.get('headers')}, declarations={counts.get('total_declarations')})"
            )
            return apply_text_budget(text, max_chars=max_chars)
        arch = info.get("arch") or ""
        arch_tag = f" ({arch})" if arch else ""
        text = (
            f"C API index status{arch_tag}: {info.get('status', 'unknown')} "
            f"(dir={info.get('index_dir')}, declarations={counts.get('total_declarations')})"
        )
        return apply_text_budget(text, max_chars=max_chars)
    wrapped = build_json_envelope(command, info, ok=ok, scope=scope)
    return apply_json_budget(wrapped, max_chars=max_chars)
