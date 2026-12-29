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

"""Allowlisted asc-devkit resource reader and 4-level C API header-comment index CLI."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys
from typing import Any

CATALOG = Path(__file__).with_name("skills.json")
COMMENT_SCRIPTS = Path(__file__).resolve().parent / "comments" / "scripts"


def allowed(root: str | Path, relative: str) -> Path:
    root = Path(root).resolve()
    request = Path(relative)
    if request.is_absolute() or ".." in request.parts or "\\" in relative:
        raise ValueError("relative POSIX path required")
    candidate = (root / request).resolve()
    paths = json.loads(CATALOG.read_text(encoding="utf-8"))["roots"][0]["allowed_paths"]
    if not any(request == Path(p) or request.is_relative_to(Path(p)) for p in paths):
        raise ValueError("path is outside language-interface allowlist")
    resolved_allowed = [(root / p).resolve() for p in paths]
    in_allowlist = any(candidate == base or candidate.is_relative_to(base) for base in resolved_allowed)
    if not in_allowlist or not candidate.is_relative_to(root):
        raise ValueError("path is outside language-interface allowlist")
    return candidate


def _enclosing_sdk_root() -> Path | None:
    here = Path(__file__).resolve()
    for parent in here.parents:
        if (parent / "include" / "c_api").is_dir():
            return parent
    return None


def _resolve_sdk_root(explicit_root: str | None) -> str:
    if explicit_root:
        return str(Path(explicit_root).expanduser().resolve())
    env_sdk = os.environ.get("ASC_DEVKIT_ROOT", "").strip()
    if env_sdk:
        return str(Path(env_sdk).expanduser().resolve())
    local_sdk = _enclosing_sdk_root()
    if local_sdk is not None:
        return str(local_sdk)
    raise ValueError("Cannot locate asc-devkit root; pass --root or set ASC_DEVKIT_ROOT.")


def _load_header_index():
    if not (COMMENT_SCRIPTS / "header_index.py").is_file():
        raise ValueError("header_index.py is not available under comments/scripts")
    if str(COMMENT_SCRIPTS) not in sys.path:
        sys.path.insert(0, str(COMMENT_SCRIPTS))
    import header_index as hi

    return hi


def _wrap_json_envelope(command: str, payload: dict[str, Any], *, ok: bool = True) -> dict[str, Any]:
    """Attach unified `ok`/`command`/`count`/`items` top-level keys while preserving legacy aliases."""
    body = dict(payload)
    if command == "search":
        items = list(body.get("hits") or [])
        body["hits"] = items
        body["hit_count"] = len(items)
    elif command == "lookup":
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
    elif command == "catalog":
        items = list(body.get("profiles") or body.get("headers") or [])
    elif command == "rules":
        if isinstance(body.get("group_contracts"), list):
            items = list(body["group_contracts"])
        elif "content" in body:
            items = [{"rule_path": body.get("rule_path"), "profile": body.get("profile"), "content": body["content"]}]
        else:
            items = []
    elif command == "read":
        items = [
            {
                "path": body.get("path"),
                "offset": body.get("offset"),
                "next_offset": body.get("next_offset"),
                "content": body.get("content", ""),
            }
        ]
    elif command == "discover":
        items = list(body.get("roots") or [])
    else:
        items = [dict(body)]
    out: dict[str, Any] = {"ok": ok, "command": command, "count": len(items), "items": items}
    out.update(body)
    out["ok"] = ok
    out["command"] = command
    out["count"] = len(items)
    out["items"] = items
    return out


def _emit_json_error(command: str | None, error: Exception | str, *, code: str = "invalid_argument") -> int:
    to_dict = getattr(error, "to_dict", None)
    if callable(to_dict):
        err_obj = to_dict()
    else:
        err_obj = {"code": code, "message": str(error)}
    payload = {"ok": False, "command": command, "count": 0, "items": [], "hits": [], "overloads": [], "error": err_obj}
    print(json.dumps(payload, ensure_ascii=False, indent=2))
    return 2


def _parse_override_ids(raw_values: list[str] | None) -> list[str]:
    out: list[str] = []
    seen: set[str] = set()
    for chunk in raw_values or []:
        for part in chunk.split(","):
            oid = part.strip()
            if oid and oid not in seen:
                seen.add(oid)
                out.append(oid)
    return out


def _add_shared_overrides(subparser: argparse.ArgumentParser) -> None:
    """Allow placing shared flags either before or after the subcommand."""
    subparser.add_argument("--root", default=argparse.SUPPRESS)
    subparser.add_argument("--arch", default=argparse.SUPPRESS, help="target NPU architecture, NOT --profile")
    subparser.add_argument(
        "--comment-mode",
        choices=("upstream_only", "upstream_plus_local", "local_only", "stripped"),
        default=argparse.SUPPRESS,
    )
    subparser.add_argument("--index-dir", default=argparse.SUPPRESS)


def main(argv: list[str] | None = None) -> int:
    default_arch = (
        os.environ.get("ASC_TARGET_ARCH") or os.environ.get("ASC_HARNESS_TARGET_ARCH") or "dav-3510"
    ).strip() or "dav-3510"
    default_mode = (
        os.environ.get("ASC_COMMENT_MODE") or os.environ.get("ASC_HARNESS_COMMENT_MODE") or "upstream_only"
    ).strip() or "upstream_only"

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", default=os.environ.get("ASC_DEVKIT_ROOT"))
    parser.add_argument(
        "--arch", default=default_arch, help="target NPU architecture, NOT --profile (default: dav-3510)"
    )
    parser.add_argument(
        "--comment-mode",
        choices=("upstream_only", "upstream_plus_local", "local_only", "stripped"),
        default=default_mode,
        help="comment parsing mode (default: upstream_only, directly reads repo headers)",
    )
    parser.add_argument(
        "--index-dir",
        default=os.environ.get("ASC_API_INDEX_DIR") or os.environ.get("ASC_HARNESS_API_INDEX_DIR"),
        help="optional directory for cached 4-level C API header-comment index",
    )

    sub = parser.add_subparsers(dest="action", required=True)

    p_disc = sub.add_parser("discover", help="print allowlisted SDK path catalog")
    _add_shared_overrides(p_disc)
    p_disc.add_argument("--format", choices=("json", "text"), default="json")

    p_read = sub.add_parser("read", help="read a bounded line slice of an allowlisted SDK file")
    _add_shared_overrides(p_read)
    p_read.add_argument("path")
    p_read.add_argument("--offset", type=int, default=0)
    p_read.add_argument("--limit", type=int, default=120)
    p_read.add_argument("--format", choices=("json", "text"), default="json")

    profile_help = "API functional profile ID (NOT --arch; e.g. arith_basic, vf_ub_mem, vector_dma, cube_dma)"
    domain_help = "execution domain (VF, AIV, AIC, Scalar, Core)"

    p_rules = sub.add_parser("rules", help="read rule.md global invariants or a profile-specific group contract")
    _add_shared_overrides(p_rules)
    p_rules.add_argument("--profile", default=None, help=profile_help)
    p_rules.add_argument("--format", choices=("text", "json"), default="text")

    p_cat = sub.add_parser("catalog", help="show lightweight L1->L3 C API header-comment catalog")
    _add_shared_overrides(p_cat)
    p_cat.add_argument("--profile", default=None, help=profile_help)
    p_cat.add_argument("--domain", default=None, help=domain_help)
    p_cat.add_argument("--format", choices=("text", "json"), default="text")

    p_search = sub.add_parser("search", help="query the 4-level header-comment index via structured filters and FTS5")
    _add_shared_overrides(p_search)
    p_search.add_argument("query", nargs="?", default=None)
    p_search.add_argument("--api", default=None)
    p_search.add_argument("--profile", default=None, help=profile_help)
    p_search.add_argument("--domain", default=None, help=domain_help)
    p_search.add_argument("--dtype", default=None)
    p_search.add_argument("--pipeline", default=None)
    p_search.add_argument("--vf-pipeline", dest="vf_pipeline", default=None)
    p_search.add_argument("--num-mode", dest="num_mode", default=None)
    p_search.add_argument("--paired-api", dest="paired_api", default=None)
    p_search.add_argument("--call-scope", dest="call_scope", default=None)
    p_search.add_argument("--header", default=None)
    p_search.add_argument("--arity", type=int, default=None)
    p_search.add_argument("--limit", type=int, default=20)
    p_search.add_argument("--format", choices=("json", "text"), default="json")

    p_lookup = sub.add_parser(
        "lookup", help="lookup exact override_id(s) or an api_name (auto-summarizes >3 overloads)"
    )
    _add_shared_overrides(p_lookup)
    p_lookup.add_argument("target", nargs="?", default=None)
    p_lookup.add_argument("--override-id", action="append", dest="override_ids", default=None)
    p_lookup.add_argument("--dtype", default=None)
    p_lookup.add_argument("--arity", type=int, default=None)
    p_lookup.add_argument("--limit", type=int, default=20)
    p_lookup.add_argument("--read", action="store_true", help="include the header declaration slice(s)")
    p_lookup.add_argument("--format", choices=("json", "text"), default="json")

    p_build = sub.add_parser("index-build", help="build or incrementally refresh the 4-level header-comment index")
    _add_shared_overrides(p_build)
    p_build.add_argument("--force", action="store_true")

    p_status = sub.add_parser("index-status", help="check freshness of the cached 4-level header-comment index")
    _add_shared_overrides(p_status)

    args = parser.parse_args(argv)
    json_mode = getattr(args, "format", "json") == "json"

    if args.action == "discover":
        doc = json.loads(CATALOG.read_text(encoding="utf-8"))
        if args.format == "text":
            for entry in doc.get("roots") or []:
                print(f"root: {entry.get('name', 'sdk')}")
                for ap in entry.get("allowed_paths") or []:
                    print(f"  - {ap}")
        else:
            print(json.dumps(_wrap_json_envelope("discover", doc), ensure_ascii=False, indent=2))
        return 0

    try:
        if args.action in ("search", "lookup"):
            if args.limit < 1:
                raise ValueError("--limit must be >= 1")
            if args.arity is not None and args.arity < 0:
                raise ValueError("--arity must be >= 0")

        if args.action == "rules":
            hi = _load_header_index()
            data = hi.read_rules(profile=args.profile, arch=args.arch)
            if args.format == "text" and args.profile is None:
                print(data["content"])
            else:
                print(json.dumps(_wrap_json_envelope("rules", data), ensure_ascii=False, indent=2))
            return 0

        if args.action == "read":
            if args.offset < 0 or not 1 <= args.limit <= 500:
                raise ValueError("nonnegative --offset and --limit 1..500 required")
            sdk_root = _resolve_sdk_root(args.root)
            path = allowed(sdk_root, args.path)
            lines = path.read_text(encoding="utf-8").splitlines()
            slice_start = args.offset
            slice_end = slice_start + args.limit
            payload = {
                "path": args.path,
                "offset": slice_start,
                "next_offset": min(slice_end, len(lines)),
                "content": "\n".join(lines[slice_start:slice_end]),
            }
            if args.format == "text":
                print(payload["content"])
            else:
                print(json.dumps(_wrap_json_envelope("read", payload), ensure_ascii=False))
            return 0

        hi = _load_header_index()
        args.arch = hi.validate_arch(args.arch)

        if args.action in ("catalog", "search"):
            args.profile = hi.validate_profile(args.profile)
            args.domain = hi.validate_domain(args.domain)

        if args.action == "index-build":
            sdk_root = _resolve_sdk_root(args.root)
            data = hi.build_index(
                sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode, force=args.force
            )
            print(json.dumps(_wrap_json_envelope("index-build", data), ensure_ascii=False, indent=2))
            return 0

        if args.action == "index-status":
            sdk_root = _resolve_sdk_root(args.root)
            data = hi.index_status(sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode)
            ok = data.get("status") == "up_to_date"
            print(json.dumps(_wrap_json_envelope("index-status", data, ok=ok), ensure_ascii=False, indent=2))
            return 0

        if args.index_dir and (Path(args.index_dir).expanduser() / "overloads.sqlite").is_file() and not args.root:
            idx_dir = Path(args.index_dir).expanduser().resolve()
            sdk_root = _enclosing_sdk_root()
        else:
            sdk_root = _resolve_sdk_root(args.root)
            idx_dir = hi.ensure_index(
                sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode
            )

        if args.action == "catalog":
            out = hi.read_catalog(
                idx_dir,
                profile=args.profile,
                domain=args.domain,
                output_format="md" if args.format == "text" else "json",
            )
            if isinstance(out, str):
                print(out)
            else:
                print(json.dumps(_wrap_json_envelope("catalog", out), ensure_ascii=False, indent=2))
            return 0

        if args.action == "search":
            data = hi.search_index(
                idx_dir,
                query=args.query,
                api=args.api,
                profile=args.profile,
                domain=args.domain,
                dtype=args.dtype,
                pipeline=args.pipeline,
                vf_pipeline=args.vf_pipeline,
                num_mode=args.num_mode,
                paired_api=args.paired_api,
                call_scope=args.call_scope,
                header=args.header,
                arity=args.arity,
                limit=args.limit,
            )
            if args.format == "text":
                print(hi._format_hits_text(data))
            else:
                print(json.dumps(_wrap_json_envelope("search", data), ensure_ascii=False, indent=2))
            return 0

        if args.action == "lookup":
            override_ids = _parse_override_ids(args.override_ids)
            if not args.target and not override_ids:
                raise ValueError("provide target or at least one --override-id")
            if args.read and sdk_root is None:
                sdk_root = _resolve_sdk_root(args.root)
            if override_ids:
                data = hi.lookup_override_ids(
                    idx_dir,
                    override_ids,
                    include_slice_from_sdk=sdk_root if args.read else None,
                    arch=args.arch,
                    comment_mode=args.comment_mode,
                )
            else:
                data = hi.lookup_symbol_or_override(
                    idx_dir,
                    args.target,
                    dtype=args.dtype,
                    arity=args.arity,
                    limit=args.limit,
                    include_slice_from_sdk=sdk_root if args.read else None,
                    arch=args.arch,
                    comment_mode=args.comment_mode,
                )
            print(json.dumps(_wrap_json_envelope("lookup", data), ensure_ascii=False, indent=2))
            return 0

        raise ValueError(f"unsupported action: {args.action}")
    except (OSError, ValueError, KeyError, TypeError) as error:
        if json_mode:
            return _emit_json_error(args.action, error)
        parser.error(str(error))


if __name__ == "__main__":
    raise SystemExit(main())
