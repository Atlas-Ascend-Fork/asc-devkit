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

"""Presentation, unified JSON envelope, and structured output-budget layer for api_query.py (stdlib only).

Decouples formatting, JSON schema normalization, and output-size budgeting from SQLite/header retrieval:
  - Consumes pure structured dicts returned by header_index / simt_scanner.
  - Enforces one stable top-level JSON contract across every subcommand:
      {"ok": bool, "command": str, "count": int, "items": [...], ...legacy_aliases...}
    while retaining backward-compatible keys (`hits`, `overloads`, `hit`, `profiles`, `headers`).
  - Enforces a configurable character budget (--max-chars, default 8000; 0 = unlimited) without
    ever breaking JSON validity, desynchronizing aliases, or dropping actionable narrowing hints.
"""

from __future__ import annotations

import copy
import json
from typing import Any, Callable

DEFAULT_MAX_CHARS = 8000
MIN_JSON_MAX_CHARS = 128
_DEFAULT_NARROW_HINT = "narrow with --dtype/--arity/--override-id/--limit, or pass --max-chars 0 for full output"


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
    """Render C API lookup result (override_id, override_ids, symbol, symbol_summary, not_found)."""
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

    sym = data.get("symbol") or {}
    total = data.get("total_overloads", data.get("matched_overloads", len(data.get("overloads") or [])))
    overloads = data.get("overloads") or []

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
    """Render SIMT lookup result (symbol, symbol_summary, not_found)."""
    mode = data.get("mode")
    if mode not in ("symbol", "symbol_summary"):
        return f"SIMT lookup: '{data.get('target', '')}' not found."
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
            items = [{"rule_path": body.get("rule_path"), "profile": body.get("profile"), "content": body["content"]}]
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

    if command == "status":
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
    if not kept_lines and orig_lines and target_slice_chars > 20:
        kept_lines = [orig_lines[0][: target_slice_chars - 3] + "..."]
    item["header_slice"] = "\n".join(kept_lines)
    item["slice_truncated"] = True
    item["slice_lines_shown"] = len(kept_lines)
    item["slice_lines_total"] = len(orig_lines)
    if item.get("header") and item.get("read_offset") is not None:
        next_off = int(item["read_offset"]) + len(kept_lines)
        rem = max(1, len(orig_lines) - len(kept_lines))
        item["continue_read"] = f"read {item['header']} --offset {next_off} --limit {rem}"
    return True


def _item_id(item: Any) -> str:
    if isinstance(item, dict):
        return str(item.get("override_id") or item.get("qualified_name") or item.get("api_name") or "")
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


def _single_hit_items(doc: dict[str, Any]) -> list[dict[str, Any]]:
    """Collect unique dict items that may contain header_slice for line-boundary trimming."""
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

    # Phase 0.75: Drop verbatim-in-slice prose duplicates (or oversized per-param prose on search hits)
    # BEFORE pruning any requested hit/overload under --max-chars.
    deduped_any = False
    is_search_doc = doc.get("command") == "search"
    for it in _single_hit_items(doc):
        if isinstance(it.get("header_slice"), str) and it["header_slice"]:
            for dup_key in ("brief", "fields", "ingroup", "archs", "return_type"):
                if dup_key in it:
                    it.pop(dup_key, None)
                    deduped_any = True
        elif is_search_doc:
            for verbose_key in ("params", "return"):
                if verbose_key in it:
                    it.pop(verbose_key, None)
                    deduped_any = True
    if deduped_any:
        _sync_envelope_aliases(doc)
        compact_dedup = _dump_json(doc, compact=True)
        if len(compact_dedup) <= max_chars:
            pretty_dedup = _dump_json(doc, compact=False)
            return pretty_dedup if len(pretty_dedup) <= max_chars else compact_dedup

    eff_hint = hint or doc.get("next_step") or _DEFAULT_NARROW_HINT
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
                # Account for alias duplication (items + overloads/hits) when shrinking slice size.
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
    hint = "narrow with --profile/--domain/--header, or pass --max-chars 0"
    if output_format == "json" and not isinstance(data, str):
        wrapped = build_json_envelope("catalog", data, scope=scope)
        return apply_json_budget(wrapped, max_chars=max_chars, hint=hint)
    text = data if isinstance(data, str) else _dump_json(data, compact=False)
    return apply_text_budget(text, max_chars=max_chars, hint=hint)


def render_rules(data: dict[str, Any], *, output_format: str = "text", profile: str | None = None) -> str:
    """Render rules output (full rule.md text or unified JSON envelope)."""
    if output_format == "text" and profile is None:
        return str(data.get("content") or "")
    return _dump_json(build_json_envelope("rules", data), compact=False)


def render_read(payload: dict[str, Any], *, output_format: str = "json") -> str:
    """Render allowlisted file slice in unified JSON envelope or plain text."""
    if output_format == "text":
        return str(payload.get("content") or "")
    return _dump_json(build_json_envelope("read", payload), compact=True)


def render_discover(catalog_doc: dict[str, Any], *, output_format: str = "json") -> str:
    """Render allowlisted SDK path catalog in unified JSON envelope or compact text."""
    if output_format == "text":
        lines: list[str] = []
        for root_entry in catalog_doc.get("roots") or []:
            lines.append(f"root: {root_entry.get('name', 'sdk')}")
            for ap in root_entry.get("allowed_paths") or []:
                lines.append(f"  - {ap}")
        return "\n".join(lines)
    return _dump_json(build_json_envelope("discover", catalog_doc), compact=False)


def render_status(info: dict[str, Any], *, ok: bool, scope: str = "c_api", output_format: str = "json") -> str:
    """Render index/SIMT status in unified JSON envelope."""
    wrapped = build_json_envelope("status", info, ok=ok, scope=scope)
    return _dump_json(wrapped, compact=False)
