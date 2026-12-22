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

"""Read-only Skill entrypoint for the 4-level C API header-comment index and native SIMT headers.

    python3 scripts/api_query.py rules [--profile vf_ub_mem]
    python3 scripts/api_query.py catalog [--scope c_api|simt|all] \
        [--profile arith_basic] [--domain VF] [--format text|json]
    python3 scripts/api_query.py search "subnormal exp" --dtype float --limit 5
    python3 scripts/api_query.py search "warp shfl" --scope simt --limit 5
    python3 scripts/api_query.py lookup asc_fma --read
    python3 scripts/api_query.py lookup asc_shfl_xor --scope simt --read
    python3 scripts/api_query.py read include/c_api/reg_compute/compute/reg_fused.h --offset 844 --limit 40
    python3 scripts/api_query.py discover
    python3 scripts/api_query.py status [--scope c_api|simt|all]

The 4-level SQLite/FTS5 index (for `include/c_api/`) is cached under the user cache
directory (`~/.cache/asc-devkit/api-index/` by default, overridable via
`ASC_API_INDEX_DIR` / `ASC_DEVKIT_CACHE_DIR`) and built or incrementally refreshed on
demand when querying against a resolved `asc-devkit` checkout (the enclosing repository
is auto-detected). With `--scope simt`, this script scans native upstream
`include/simt_api/**/*.h` headers directly in read-only mode (no index build and
no comment patching required). Upstream SDK files are never modified, and explicit
maintenance commands (`build`, `index-build`, `prepare`, `audit`) are rejected here.
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
QUERY_COMMANDS = frozenset({"rules", "catalog", "search", "lookup", "read", "discover", "status"})
MAINTENANCE_COMMANDS = frozenset({"build", "index-build", "prepare", "audit", "generate", "refresh"})
DEFAULT_ARCH = "dav-3510"
DEFAULT_COMMENT_MODE = "upstream_plus_local"


def _apis_candidates():
    explicit = (os.environ.get("ASC_APIS_HOME") or os.environ.get("ASC_HARNESS_APIS_HOME") or "").strip()
    if explicit:
        yield Path(explicit).expanduser()
    yield HERE.parents[3] / "apis"
    folder = Path.cwd()
    for _ in range(12):
        yield folder / ".asc_harness" / "modules" / "apis"
        if folder == folder.parent:
            break
        folder = folder.parent


def _locate_apis_root() -> Path | None:
    for folder in _apis_candidates():
        if (folder / "skills.json").is_file() and (folder / "comments" / "scripts" / "header_index.py").is_file():
            return folder.resolve()
    return None


def _resolve_sdk_root(explicit_root: str | None, apis_root: Path | None) -> Path | None:
    if explicit_root:
        return Path(explicit_root).expanduser().resolve()
    env_sdk = os.environ.get("ASC_DEVKIT_ROOT", "").strip()
    if env_sdk:
        return Path(env_sdk).expanduser().resolve()
    origins = [p for p in (apis_root, HERE, Path.cwd().resolve()) if p is not None]
    seen: set[Path] = set()
    for origin in origins:
        for candidate in (origin, *origin.parents):
            if candidate in seen:
                continue
            seen.add(candidate)
            if (candidate / "include" / "c_api").is_dir() or (candidate / "include" / "simt_api").is_dir():
                return candidate
    return None


def _resolve_index_dir(hi, *, explicit_index_dir: str | None, sdk_root: Path | None, arch: str) -> Path | None:
    if explicit_index_dir:
        return Path(explicit_index_dir).expanduser().resolve()
    env_idx = (os.environ.get("ASC_API_INDEX_DIR") or os.environ.get("ASC_HARNESS_API_INDEX_DIR") or "").strip()
    if env_idx:
        return Path(env_idx).expanduser().resolve()
    if sdk_root is not None:
        return hi.default_index_dir(arch, sdk_root)
    return None


def _load_modules(apis_root: Path):
    scripts_dir = str(apis_root / "comments" / "scripts")
    apis_dir = str(apis_root)
    for entry in (scripts_dir, apis_dir):
        if entry not in sys.path:
            sys.path.insert(0, entry)
    import header_index as hi
    import access as api_access

    return hi, api_access


def _load_simt_scanner():
    here_str = str(HERE)
    if here_str not in sys.path:
        sys.path.insert(0, here_str)
    import simt_scanner

    return simt_scanner


def _add_shared_args(subparser: argparse.ArgumentParser) -> None:
    subparser.add_argument("--root", default=argparse.SUPPRESS, help="optional asc-devkit checkout root")
    subparser.add_argument("--index-dir", default=argparse.SUPPRESS, help="optional pre-built 4-level index directory")
    subparser.add_argument("--arch", default=argparse.SUPPRESS, help=f"target architecture (default: {DEFAULT_ARCH})")
    subparser.add_argument(
        "--scope",
        choices=("c_api", "simt", "all"),
        default=argparse.SUPPRESS,
        help="API scope: c_api (default 4-level index), simt (live native include/simt_api scan), or all",
    )
    subparser.add_argument(
        "--comment-mode",
        choices=("upstream_plus_local", "local_only", "upstream_only", "stripped"),
        default=argparse.SUPPRESS,
    )


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="api_query.py",
        description="Read-only query tool for the pre-built 4-level C API comment index and native SIMT headers.",
    )
    parser.add_argument("--root", default=None, help="optional asc-devkit checkout root")
    parser.add_argument("--index-dir", default=None, help="optional pre-built 4-level index directory")
    parser.add_argument(
        "--arch",
        default=(os.environ.get("ASC_TARGET_ARCH") or os.environ.get("ASC_HARNESS_TARGET_ARCH") or DEFAULT_ARCH),
        help=f"target architecture (default: {DEFAULT_ARCH})",
    )
    parser.add_argument(
        "--scope",
        choices=("c_api", "simt", "all"),
        default="c_api",
        help="API scope: c_api (default 4-level index), simt (live native include/simt_api scan), or all",
    )
    parser.add_argument(
        "--comment-mode",
        choices=("upstream_plus_local", "local_only", "upstream_only", "stripped"),
        default=(
            os.environ.get("ASC_COMMENT_MODE") or os.environ.get("ASC_HARNESS_COMMENT_MODE") or DEFAULT_COMMENT_MODE
        ),
    )
    sub = parser.add_subparsers(dest="command", required=True)

    p_rules = sub.add_parser("rules", help="read persistent C API global invariants and 16-profile group contracts")
    _add_shared_args(p_rules)
    p_rules.add_argument("--profile", default=None, help="optional profile ID (e.g. arith_basic, vf_ub_mem)")
    p_rules.add_argument("--format", choices=("text", "json"), default="text")

    p_cat = sub.add_parser("catalog", help="list C API 16-profile catalog or native SIMT header catalog (--scope simt)")
    _add_shared_args(p_cat)
    p_cat.add_argument("--profile", default=None, help="filter by profile ID (c_api)")
    p_cat.add_argument("--domain", default=None, help="filter by execution domain (VF/AIV/AIC/Scalar/Core, c_api)")
    p_cat.add_argument("--header", default=None, help="filter by header path substring (simt)")
    p_cat.add_argument("--format", choices=("text", "json"), default="text")

    p_search = sub.add_parser("search", help="query C API 4-level index or scan native SIMT headers (--scope simt|all)")
    _add_shared_args(p_search)
    p_search.add_argument("query", nargs="?", default=None, help="free-text or subword query")
    p_search.add_argument("--api", default=None, help="exact api_name or wildcard (e.g. asc_load*, asc_shfl*)")
    p_search.add_argument("--profile", default=None)
    p_search.add_argument("--domain", default=None)
    p_search.add_argument("--dtype", default=None)
    p_search.add_argument("--pipeline", default=None)
    p_search.add_argument("--vf-pipeline", default=None)
    p_search.add_argument("--num-mode", default=None)
    p_search.add_argument("--paired-api", default=None)
    p_search.add_argument("--call-scope", default=None)
    p_search.add_argument("--header", default=None)
    p_search.add_argument("--arity", type=int, default=None)
    p_search.add_argument("--limit", type=int, default=20)
    p_search.add_argument("--format", choices=("text", "json"), default="text")

    p_lookup = sub.add_parser("lookup", help="look up an api_name or override_id (add --read for header slice)")
    _add_shared_args(p_lookup)
    p_lookup.add_argument("target", help="symbol name (e.g. asc_fma, asc_shfl_xor, WarpShflSync) or exact override_id")
    p_lookup.add_argument("--dtype", default=None)
    p_lookup.add_argument("--arity", type=int, default=None)
    p_lookup.add_argument("--header", default=None, help="optional header path substring filter (simt)")
    p_lookup.add_argument("--limit", type=int, default=20)
    p_lookup.add_argument("--read", action="store_true", help="include the exact .h declaration slice")
    p_lookup.add_argument("--format", choices=("text", "json"), default="json")

    p_read = sub.add_parser("read", help="read a bounded line slice from an allowlisted asc-devkit file")
    _add_shared_args(p_read)
    p_read.add_argument("path", help="checkout-relative POSIX path allowed by modules/apis/skills.json")
    p_read.add_argument("--offset", type=int, default=0)
    p_read.add_argument("--limit", type=int, default=120)
    p_read.add_argument(
        "--annotations",
        choices=("auto", "on", "off"),
        default=(os.environ.get("ASC_API_COMMENTS") or os.environ.get("ASC_HARNESS_API_COMMENTS") or "auto"),
    )

    p_disc = sub.add_parser("discover", help="print the allowlisted asc-devkit paths from skills.json")
    _add_shared_args(p_disc)

    p_status = sub.add_parser(
        "status", help="check whether the pre-built C API index / native SIMT headers are available"
    )
    _add_shared_args(p_status)
    p_status.add_argument("--format", choices=("text", "json"), default="json")

    return parser


def _first_positional(argv: list[str]) -> str | None:
    skip = False
    value_opts = {"--root", "--index-dir", "--arch", "--comment-mode", "--scope"}
    for tok in argv:
        if skip:
            skip = False
            continue
        if tok in value_opts:
            skip = True
            continue
        if tok.startswith("-"):
            continue
        return tok
    return None


def _require_sdk_root_error(action: str) -> int:
    print(
        f"api_query.py: `{action}` requires a resolved asc-devkit checkout. "
        "Run inside an asc-devkit checkout, set `ASC_DEVKIT_ROOT`, or pass `--root <asc-devkit>`.",
        file=sys.stderr,
    )
    return 1


def _missing_capi_index_error(idx_dir: Path | None) -> int:
    print(
        f"api_query.py: C API 4-level index not found (checked {idx_dir or 'default cache'}) "
        "and no asc-devkit checkout was resolved. "
        "Run inside asc-devkit, set `ASC_DEVKIT_ROOT`, or pass `--root <asc-devkit>` / `--index-dir DIR`.",
        file=sys.stderr,
    )
    return 1


def _capi_only_search_filters(args) -> list[str]:
    active: list[str] = []
    for attr, flag in (
        ("profile", "--profile"),
        ("domain", "--domain"),
        ("pipeline", "--pipeline"),
        ("vf_pipeline", "--vf-pipeline"),
        ("num_mode", "--num-mode"),
        ("paired_api", "--paired-api"),
        ("call_scope", "--call-scope"),
    ):
        if getattr(args, attr, None):
            active.append(flag)
    return active


def _handle_simt_command(args, sdk_root: Path | None) -> int:
    """Handle read-only native SIMT header commands without requiring modules/apis."""
    if sdk_root is None:
        return _require_sdk_root_error(f"{args.command} --scope simt")
    ss = _load_simt_scanner()
    if args.command == "status":
        simt_info = ss.simt_status(sdk_root)
        if args.format == "json":
            print(json.dumps(simt_info, ensure_ascii=False, indent=2))
        else:
            c = simt_info["counts"]
            print(
                f"SIMT native headers status: {simt_info['status']} "
                f"(headers={c['headers']}, funcs={c['functions']}, "
                f"macros={c['macros']}, documented={c['documented']})"
            )
        return 0 if simt_info["status"] == "available" else 1
    if args.command == "catalog":
        out = ss.catalog_simt(sdk_root, header=args.header, output_format=args.format)
        print(out if isinstance(out, str) else json.dumps(out, ensure_ascii=False, indent=2))
        return 0
    if args.command == "search":
        bad_filters = _capi_only_search_filters(args)
        if bad_filters:
            print(
                f"api_query.py: {', '.join(bad_filters)} apply to `--scope c_api` only "
                "and cannot be used with `--scope simt`.",
                file=sys.stderr,
            )
            return 2
        data = ss.search_simt(
            sdk_root,
            query=args.query,
            api=args.api,
            dtype=args.dtype,
            header=args.header,
            arity=args.arity,
            limit=args.limit,
        )
        if args.format == "text":
            print(ss.format_simt_hits_text(data))
        else:
            print(json.dumps(data, ensure_ascii=False, indent=2))
        return 0
    if args.command == "lookup":
        data = ss.lookup_simt(
            sdk_root,
            args.target,
            dtype=args.dtype,
            arity=args.arity,
            header=args.header,
            limit=args.limit,
            include_slice=args.read,
        )
        if args.format == "text":
            print(ss.format_simt_lookup_text(data))
        else:
            print(json.dumps(data, ensure_ascii=False, indent=2))
        return 0
    print(f"api_query.py: `{args.command}` is not supported with `--scope simt`.", file=sys.stderr)
    return 2


def main(argv: list[str] | None = None) -> int:
    raw_argv = list(sys.argv[1:] if argv is None else argv)
    cmd_hint = _first_positional(raw_argv)
    if cmd_hint in MAINTENANCE_COMMANDS:
        print(
            f"api_query.py: '{cmd_hint}' is a maintenance command "
            "and is not allowed in the read-only Skill entrypoint. "
            "Use `.asc_harness/modules/apis/comments/scripts/header_index.py build` instead.",
            file=sys.stderr,
        )
        return 2

    parser = _build_parser()
    args = parser.parse_args(raw_argv)

    apis_root = _locate_apis_root()
    sdk_root = _resolve_sdk_root(args.root, apis_root)

    # Pure SIMT native header queries only depend on include/simt_api and do not require modules/apis.
    if args.scope == "simt" and args.command in ("status", "catalog", "search", "lookup"):
        return _handle_simt_command(args, sdk_root)

    if apis_root is None:
        if args.command == "status" and args.scope == "all":
            c_info = {
                "status": "missing",
                "reason": "modules/apis not installed (missing skills.json or header_index.py)",
            }
            simt_info = (
                _load_simt_scanner().simt_status(sdk_root)
                if sdk_root is not None
                else {"scope": "simt", "status": "missing", "simt_root": None}
            )
            combined = {"scope": "all", "c_api": c_info, "simt": simt_info}
            if args.format == "json":
                print(json.dumps(combined, ensure_ascii=False, indent=2))
            else:
                print(f"C API index status ({args.arch}): missing (modules/apis not installed)")
                print(f"SIMT native headers status: {simt_info['status']} (root={simt_info.get('simt_root')})")
            return 0 if simt_info["status"] == "available" else 1
        print(
            "api_query.py: cannot locate modules/apis (missing skills.json or header_index.py). "
            "Set ASC_APIS_HOME for C API index queries, or use `--scope simt` for native SIMT headers.",
            file=sys.stderr,
        )
        return 1

    if args.command == "discover":
        print((apis_root / "skills.json").read_text(encoding="utf-8"))
        return 0

    hi, api_access = _load_modules(apis_root)

    if args.command == "rules":
        data = hi.read_rules(profile=args.profile, arch=args.arch)
        if args.format == "text" and not args.profile:
            print(data["content"])
        else:
            print(json.dumps(data, ensure_ascii=False, indent=2))
        return 0

    if args.command == "read":
        if args.offset < 0 or not 1 <= args.limit <= 500:
            parser.error("nonnegative --offset and --limit 1..500 required")
        if sdk_root is None:
            return _require_sdk_root_error("read")
        effective_root = api_access._select_effective_sdk_root(
            str(sdk_root), annotations_mode=args.annotations, arch=args.arch, comment_mode=args.comment_mode
        )
        target_path = api_access.allowed(effective_root, args.path)
        raw_text = target_path.read_text(encoding="utf-8")
        rendered, annotation_meta = api_access._maybe_inject_comments(
            args.path, raw_text, annotations_mode=args.annotations, arch=args.arch, comment_mode=args.comment_mode
        )
        lines = rendered.splitlines()
        slice_start = args.offset
        slice_end = args.offset + args.limit
        payload = {
            "path": args.path,
            "offset": args.offset,
            "next_offset": min(slice_end, len(lines)),
            "content": "\n".join(lines[slice_start:slice_end]),
        }
        if annotation_meta is not None:
            payload["annotations"] = annotation_meta
        print(json.dumps(payload, ensure_ascii=False))
        return 0

    idx_dir = _resolve_index_dir(hi, explicit_index_dir=args.index_dir, sdk_root=sdk_root, arch=args.arch)
    has_capi_index = idx_dir is not None and (idx_dir / "overloads.sqlite").is_file()

    if args.command == "status":
        if sdk_root is not None:
            info = hi.index_status(sdk_root, arch=args.arch, index_dir=idx_dir, comment_mode=args.comment_mode)
        elif has_capi_index and (idx_dir / "manifest.json").is_file():
            manifest = json.loads((idx_dir / "manifest.json").read_text(encoding="utf-8"))
            info = {"status": "prebuilt_offline", "index_dir": str(idx_dir), "counts": manifest.get("counts") or {}}
        else:
            info = {
                "status": "missing",
                "index_dir": str(idx_dir) if idx_dir else None,
                "repair": "python3 .asc_harness/modules/apis/comments/scripts/header_index.py build",
            }
        if args.scope == "all":
            simt_info = (
                _load_simt_scanner().simt_status(sdk_root)
                if sdk_root is not None
                else {"scope": "simt", "status": "missing", "simt_root": None}
            )
            combined = {"scope": "all", "c_api": info, "simt": simt_info}
            if args.format == "json":
                print(json.dumps(combined, ensure_ascii=False, indent=2))
            else:
                print(f"C API index status ({args.arch}): {info['status']} (dir={info.get('index_dir')})")
                print(f"SIMT native headers status: {simt_info['status']} (root={simt_info.get('simt_root')})")
            capi_ok = info["status"] in ("up_to_date", "prebuilt_offline")
            simt_ok = simt_info["status"] == "available"
            return 0 if (capi_ok or simt_ok) else 1

        if sdk_root is not None and (sdk_root / "include" / "simt_api").is_dir():
            simt_headers = list((sdk_root / "include" / "simt_api").rglob("*.h"))
            info["simt_native_headers"] = {"status": "available", "headers": len(simt_headers)}
        if args.format == "json":
            print(json.dumps(info, ensure_ascii=False, indent=2))
        else:
            print(f"C API index status ({args.arch}): {info['status']} (dir={info.get('index_dir')})")
        return 0 if info["status"] in ("up_to_date", "prebuilt_offline") else 1

    # Combined scope=all (auto-builds C API index on demand if sdk_root present + live native SIMT headers)
    if args.scope == "all":
        if not has_capi_index and sdk_root is not None and not args.index_dir:
            idx_dir = hi.ensure_index(sdk_root, arch=args.arch, index_dir=idx_dir, comment_mode=args.comment_mode)
            has_capi_index = (idx_dir / "overloads.sqlite").is_file()
        elif not has_capi_index and sdk_root is not None and args.index_dir:
            idx_dir = hi.ensure_index(
                sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode
            )
            has_capi_index = (idx_dir / "overloads.sqlite").is_file()
        if not has_capi_index and sdk_root is None:
            return _missing_capi_index_error(idx_dir)
        ss = _load_simt_scanner()
        if args.command == "catalog":
            c_out = (
                hi.read_catalog(
                    idx_dir,
                    profile=args.profile,
                    domain=args.domain,
                    output_format="md" if args.format == "text" else "json",
                )
                if has_capi_index
                else ({"status": "missing"} if args.format == "json" else "C API 4-level index: missing")
            )
            s_out = (
                ss.catalog_simt(sdk_root, header=args.header, output_format=args.format)
                if sdk_root is not None
                else ({"status": "missing"} if args.format == "json" else "SIMT native headers: missing")
            )
            if args.format == "json":
                print(json.dumps({"scope": "all", "c_api": c_out, "simt": s_out}, ensure_ascii=False, indent=2))
            else:
                print(c_out)
                print()
                print(s_out)
            return 0
        if args.command == "search":
            c_data = (
                hi.search_index(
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
                if has_capi_index
                else {"scope": "c_api", "status": "missing", "hit_count": 0, "hits": []}
            )
            capi_only = _capi_only_search_filters(args)
            if sdk_root is None:
                s_data = {"scope": "simt", "status": "missing", "hit_count": 0, "hits": []}
            elif capi_only:
                s_data = {
                    "scope": "simt",
                    "status": "skipped_capi_only_filters",
                    "skipped_filters": capi_only,
                    "hit_count": 0,
                    "hits": [],
                }
            else:
                s_data = ss.search_simt(
                    sdk_root,
                    query=args.query,
                    api=args.api,
                    dtype=args.dtype,
                    header=args.header,
                    arity=args.arity,
                    limit=args.limit,
                )
            if args.format == "json":
                print(json.dumps({"scope": "all", "c_api": c_data, "simt": s_data}, ensure_ascii=False, indent=2))
            else:
                print(hi._format_hits_text(c_data) if has_capi_index else "C API 4-level index: missing")
                print()
                if s_data.get("status") == "skipped_capi_only_filters":
                    print(f"SIMT search skipped (C API-only filters set: {', '.join(capi_only)}).")
                elif sdk_root is None:
                    print("SIMT native headers: missing")
                else:
                    print(ss.format_simt_hits_text(s_data))
            return 0
        if args.command == "lookup":
            if args.read and sdk_root is None:
                return _require_sdk_root_error("lookup --read")
            c_data = (
                hi.lookup_symbol_or_override(
                    idx_dir,
                    args.target,
                    dtype=args.dtype,
                    arity=args.arity,
                    limit=args.limit,
                    include_slice_from_sdk=sdk_root if args.read else None,
                    arch=args.arch,
                    comment_mode=args.comment_mode,
                )
                if has_capi_index
                else {"scope": "c_api", "mode": "index_missing"}
            )
            s_data = (
                ss.lookup_simt(
                    sdk_root,
                    args.target,
                    dtype=args.dtype,
                    arity=args.arity,
                    header=args.header,
                    limit=args.limit,
                    include_slice=args.read,
                )
                if sdk_root is not None
                else {"scope": "simt", "mode": "sdk_missing"}
            )
            if args.format == "text":
                print("=== C API ===")
                print(json.dumps(c_data, ensure_ascii=False, indent=2))
                print("=== SIMT ===")
                print(ss.format_simt_lookup_text(s_data) if sdk_root is not None else "SIMT native headers: missing")
            else:
                print(
                    json.dumps(
                        {"scope": "all", "target": args.target, "c_api": c_data, "simt": s_data},
                        ensure_ascii=False,
                        indent=2,
                    )
                )
            return 0

    # C API query commands: reuse fresh cache or build/refresh on demand from resolved asc-devkit checkout
    if sdk_root is not None and (not args.index_dir or not has_capi_index):
        idx_dir = hi.ensure_index(
            sdk_root, arch=args.arch, index_dir=args.index_dir or idx_dir, comment_mode=args.comment_mode
        )
        has_capi_index = (idx_dir / "overloads.sqlite").is_file()
    if not has_capi_index:
        return _missing_capi_index_error(idx_dir)

    if args.command == "catalog":
        out = hi.read_catalog(
            idx_dir, profile=args.profile, domain=args.domain, output_format="md" if args.format == "text" else "json"
        )
        print(out if isinstance(out, str) else json.dumps(out, ensure_ascii=False, indent=2))
        return 0

    if args.command == "search":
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
            print(json.dumps(data, ensure_ascii=False, indent=2))
        return 0

    if args.command == "lookup":
        if args.read and sdk_root is None:
            return _require_sdk_root_error("lookup --read")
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
        if data.get("mode") == "not_found":
            data["hint"] = (
                "Not found in C API index; if querying a SIMT API, retry with `--scope simt` or `--scope all`."
            )
        print(json.dumps(data, ensure_ascii=False, indent=2))
        return 0

    return 2


if __name__ == "__main__":
    raise SystemExit(main())
