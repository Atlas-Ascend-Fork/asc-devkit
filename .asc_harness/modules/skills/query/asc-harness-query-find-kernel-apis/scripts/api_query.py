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
directory (`~/.cache/asc_harness/api-index/` by default, overridable via
`ASC_API_INDEX_DIR` / `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR`) and built or incrementally refreshed on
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
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import cli_guidance

QUERY_COMMANDS = frozenset({"rules", "catalog", "search", "lookup", "read", "discover", "status"})
MAINTENANCE_COMMANDS = frozenset({"build", "index-build", "prepare", "audit", "generate", "refresh"})
DEFAULT_ARCH = "dav-3510"
DEFAULT_COMMENT_MODE = "upstream_only"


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
    import access as api_access
    import header_index as hi

    return hi, api_access


def _load_simt_scanner():
    here_str = str(HERE)
    if here_str not in sys.path:
        sys.path.insert(0, here_str)
    import simt_scanner

    return simt_scanner


def _load_output_renderer():
    here_str = str(HERE)
    if here_str not in sys.path:
        sys.path.insert(0, here_str)
    import output_renderer

    return output_renderer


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


def _add_shared_args(subparser: argparse.ArgumentParser) -> None:
    subparser.add_argument("--root", default=argparse.SUPPRESS, help="optional asc-devkit checkout root")
    subparser.add_argument("--index-dir", default=argparse.SUPPRESS, help="optional pre-built 4-level index directory")
    subparser.add_argument(
        "--arch", default=argparse.SUPPRESS, help=f"target NPU architecture, NOT --profile (default: {DEFAULT_ARCH})"
    )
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
    parser = cli_guidance.GuidedArgumentParser(
        prog="api_query.py",
        description="Read-only query tool for the pre-built 4-level C API comment index and native SIMT headers.",
    )
    parser.add_argument("--root", default=None, help="optional asc-devkit checkout root")
    parser.add_argument("--index-dir", default=None, help="optional pre-built 4-level index directory")
    parser.add_argument(
        "--arch",
        default=(os.environ.get("ASC_TARGET_ARCH") or os.environ.get("ASC_HARNESS_TARGET_ARCH") or DEFAULT_ARCH),
        help=f"target NPU architecture, NOT --profile (default: {DEFAULT_ARCH})",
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
    sub = parser.add_subparsers(dest="command", required=True, parser_class=cli_guidance.GuidedArgumentParser)

    profile_help = "API functional profile ID (NOT --arch; e.g. arith_basic, vf_ub_mem, vector_dma, cube_dma)"
    domain_help = "execution domain (VF, AIV, AIC, Scalar, Core)"

    p_rules = sub.add_parser("rules", help="read persistent C API global invariants and 16-profile group contracts")
    _add_shared_args(p_rules)
    p_rules.add_argument("--profile", default=None, help=profile_help)
    p_rules.add_argument("--format", choices=("text", "json"), default="text")

    p_cat = sub.add_parser("catalog", help="list C API 16-profile catalog or native SIMT header catalog (--scope simt)")
    _add_shared_args(p_cat)
    p_cat.add_argument("--profile", default=None, help=f"{profile_help} (c_api)")
    p_cat.add_argument("--domain", default=None, help=f"{domain_help} (c_api)")
    p_cat.add_argument("--header", default=None, help="filter by header path substring (simt)")
    p_cat.add_argument(
        "--max-chars", type=int, default=8000, help="hard output character cap (default: 8000; 0 = unlimited)"
    )
    p_cat.add_argument("--format", choices=("text", "json"), default="text")

    p_search = sub.add_parser("search", help="query C API 4-level index or scan native SIMT headers (--scope simt|all)")
    _add_shared_args(p_search)
    p_search.add_argument("query", nargs="?", default=None, help="free-text or subword query")
    p_search.add_argument("--api", default=None, help="exact api_name or wildcard (e.g. asc_load*, asc_shfl*)")
    p_search.add_argument("--profile", default=None, help=profile_help)
    p_search.add_argument("--domain", default=None, help=domain_help)
    p_search.add_argument("--dtype", default=None, help="dtype filter (e.g. float, half/fp16, bfloat16_t/bf16, int8)")
    p_search.add_argument("--pipeline", default=None, help="outer core pipeline filter (e.g. PIPE_MTE2, PIPE_V)")
    p_search.add_argument("--vf-pipeline", default=None, help="intra-VF UB sub-pipeline filter (VEC_LOAD/VEC_STORE)")
    p_search.add_argument("--num-mode", default=None, help="filter by @num_mode substring (e.g. FLOAT, hf32)")
    p_search.add_argument("--paired-api", default=None, help="filter by @paired_api substring")
    p_search.add_argument("--call-scope", default=None, help="filter by @call_scope substring (e.g. __mix__)")
    p_search.add_argument("--header", default=None, help="filter by header path substring")
    p_search.add_argument("--arity", type=int, default=None, help="exact parameter count (>= 0)")
    p_search.add_argument("--limit", type=int, default=20, help="maximum hits to return (>= 1, default: 20)")
    p_search.add_argument(
        "--max-chars", type=int, default=8000, help="hard output character cap (default: 8000; 0 = unlimited)"
    )
    p_search.add_argument("--format", choices=("text", "json"), default="text")

    p_lookup = sub.add_parser(
        "lookup",
        help="look up an api_name or exact override_id(s) (auto-summarizes >3 overloads; add --read for header slices)",
    )
    _add_shared_args(p_lookup)
    p_lookup.add_argument(
        "target",
        nargs="?",
        default=None,
        help="symbol name (e.g. asc_fma, asc_shfl_xor) or exact override_id (optional when --override-id is given)",
    )
    p_lookup.add_argument(
        "--override-id",
        action="append",
        dest="override_ids",
        default=None,
        help="exact C API override_id(s) for batch read (repeatable or comma-separated)",
    )
    p_lookup.add_argument("--dtype", default=None, help="dtype filter (e.g. float, fp16, bf16, int32)")
    p_lookup.add_argument("--arity", type=int, default=None, help="exact parameter count (>= 0)")
    p_lookup.add_argument("--header", default=None, help="optional header path substring filter (simt)")
    p_lookup.add_argument("--limit", type=int, default=20, help="maximum overloads to return (>= 1, default: 20)")
    p_lookup.add_argument("--read", action="store_true", help="include the exact .h declaration slice(s)")
    p_lookup.add_argument(
        "--max-chars", type=int, default=8000, help="hard output character cap (default: 8000; 0 = unlimited)"
    )
    p_lookup.add_argument("--format", choices=("text", "json"), default="text")

    p_read = sub.add_parser("read", help="read a bounded line slice from an allowlisted asc-devkit file")
    _add_shared_args(p_read)
    p_read.add_argument("path", help="checkout-relative POSIX path allowed by modules/apis/skills.json")
    p_read.add_argument("--offset", type=int, default=0, help="0-based starting line offset (>= 0)")
    p_read.add_argument("--limit", type=int, default=120, help="number of lines to read (1..500, default: 120)")
    p_read.add_argument("--format", choices=("json", "text"), default="json")

    p_disc = sub.add_parser("discover", help="print the allowlisted asc-devkit paths from skills.json")
    _add_shared_args(p_disc)
    p_disc.add_argument("--format", choices=("json", "text"), default="json")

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


def _require_sdk_root_error(action: str, *, command: str | None = None, output_format: str = "text") -> int:
    return cli_guidance.emit_error(
        command=command,
        code="missing_sdk_root",
        message=f"`{action}` requires a resolved asc-devkit checkout.",
        hint="Run inside an asc-devkit checkout, set `ASC_DEVKIT_ROOT`, or pass `--root <asc-devkit>`.",
        output_format=output_format,
        exit_code=1,
        raw_text=(
            f"api_query.py: `{action}` requires a resolved asc-devkit checkout. "
            "Run inside an asc-devkit checkout, set `ASC_DEVKIT_ROOT`, or pass `--root <asc-devkit>`."
        ),
    )


def _missing_capi_index_error(idx_dir: Path | None, *, command: str | None = None, output_format: str = "text") -> int:
    checked = idx_dir or "default cache"
    return cli_guidance.emit_error(
        command=command,
        code="missing_capi_index",
        message=f"C API 4-level index not found (checked {checked}) and no asc-devkit checkout was resolved.",
        hint="Run inside asc-devkit, set `ASC_DEVKIT_ROOT`, or pass `--root <asc-devkit>` / `--index-dir DIR`.",
        output_format=output_format,
        exit_code=1,
        raw_text=(
            f"api_query.py: C API 4-level index not found (checked {checked}) "
            "and no asc-devkit checkout was resolved. "
            "Run inside asc-devkit, set `ASC_DEVKIT_ROOT`, or pass `--root <asc-devkit>` / `--index-dir DIR`."
        ),
    )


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
        if getattr(args, attr, None) is not None:
            active.append(flag)
    return active


def _handle_simt_command(args, sdk_root: Path | None) -> int:
    """Handle read-only native SIMT header commands without requiring modules/apis."""
    if sdk_root is None:
        return _require_sdk_root_error(f"{args.command} --scope simt", command=args.command, output_format=args.format)
    ss = _load_simt_scanner()
    renderer = _load_output_renderer()
    if args.command == "status":
        simt_info = ss.simt_status(sdk_root)
        ok = simt_info["status"] == "available"
        if args.format == "json":
            print(renderer.render_status(simt_info, ok=ok, scope="simt", output_format="json"))
        else:
            c = simt_info["counts"]
            print(
                f"SIMT native headers status: {simt_info['status']} "
                f"(headers={c['headers']}, funcs={c['functions']}, "
                f"macros={c['macros']}, documented={c['documented']})"
            )
        return 0 if ok else 1
    if args.command == "catalog":
        bad_filters = _capi_only_search_filters(args)
        if bad_filters:
            bad_csv = ", ".join(bad_filters)
            return cli_guidance.emit_error(
                command="catalog",
                code="capi_only_filter",
                message=f"{bad_csv} apply to `--scope c_api` only and cannot be used with `--scope simt`.",
                hint="Omit C API-only filters when using `--scope simt`, or switch to `--scope c_api`.",
                output_format=args.format,
                exit_code=2,
            )
        out = ss.catalog_simt(sdk_root, header=args.header, output_format=args.format)
        print(renderer.render_catalog(out, scope="simt", output_format=args.format, max_chars=args.max_chars))
        return 0
    if args.command == "search":
        bad_filters = _capi_only_search_filters(args)
        if bad_filters:
            bad_csv = ", ".join(bad_filters)
            return cli_guidance.emit_error(
                command="search",
                code="capi_only_filter",
                message=f"{bad_csv} apply to `--scope c_api` only and cannot be used with `--scope simt`.",
                hint="Omit C API-only filters when using `--scope simt`, or switch to `--scope c_api`.",
                output_format=args.format,
                exit_code=2,
            )
        data = ss.search_simt(
            sdk_root,
            query=args.query,
            api=args.api,
            dtype=args.dtype,
            header=args.header,
            arity=args.arity,
            limit=args.limit,
        )
        print(
            renderer.render_search(
                data,
                scope="simt",
                output_format=args.format,
                max_chars=args.max_chars,
                format_text_fn=ss.format_simt_hits_text,
            )
        )
        return 0
    if args.command == "lookup":
        if _parse_override_ids(args.override_ids):
            return cli_guidance.emit_error(
                command="lookup",
                code="capi_only_filter",
                message="`--override-id` applies to `--scope c_api` only and cannot be used with `--scope simt`.",
                hint="Use a SIMT symbol name with `--scope simt`, or switch to `--scope c_api` for `--override-id`.",
                output_format=args.format,
                exit_code=2,
            )
        data = ss.lookup_simt(
            sdk_root,
            args.target,
            dtype=args.dtype,
            arity=args.arity,
            header=args.header,
            limit=args.limit,
            include_slice=args.read,
        )
        print(renderer.render_lookup(data, scope="simt", output_format=args.format, max_chars=args.max_chars))
        return 0
    return cli_guidance.emit_error(
        command=args.command,
        code="unsupported_simt_command",
        message=f"`{args.command}` is not supported with `--scope simt`.",
        output_format=args.format,
        exit_code=2,
    )


def main(argv: list[str] | None = None) -> int:
    raw_argv = list(sys.argv[1:] if argv is None else argv)
    cmd_hint = _first_positional(raw_argv)
    if cmd_hint in MAINTENANCE_COMMANDS:
        return cli_guidance.emit_error(
            command=cmd_hint,
            code="maintenance_command_forbidden",
            message=f"'{cmd_hint}' is a maintenance command and is not allowed in the read-only Skill entrypoint.",
            hint="Use `.asc_harness/modules/apis/comments/scripts/header_index.py build` instead.",
            output_format="json" if cli_guidance.explicit_json_requested(raw_argv) else "text",
            exit_code=2,
        )

    parser = _build_parser()
    args = parser.parse_args(raw_argv)
    out_fmt = getattr(args, "format", "text")

    renderer = _load_output_renderer()

    if hasattr(args, "max_chars") and args.max_chars < 0:
        return cli_guidance.emit_error(
            command=args.command,
            code="invalid_argument",
            message="--max-chars must be >= 0 (0 = unlimited)",
            output_format=out_fmt,
            exit_code=2,
        )
    if hasattr(args, "max_chars") and out_fmt == "json" and 0 < args.max_chars < renderer.MIN_JSON_MAX_CHARS:
        return cli_guidance.emit_error(
            command=args.command,
            code="invalid_argument",
            message=(
                f"--max-chars must be 0 (unlimited) or >= {renderer.MIN_JSON_MAX_CHARS} "
                f"in --format json mode (got {args.max_chars})"
            ),
            hint=f"Pass --max-chars 0 for unlimited JSON output or --max-chars >= {renderer.MIN_JSON_MAX_CHARS}.",
            output_format="json",
            exit_code=2,
        )
    if args.command in ("search", "lookup") and args.limit < 1:
        return cli_guidance.emit_error(
            command=args.command,
            code="invalid_argument",
            message="--limit must be >= 1",
            output_format=out_fmt,
            exit_code=2,
        )
    if args.command in ("search", "lookup") and args.arity is not None and args.arity < 0:
        return cli_guidance.emit_error(
            command=args.command,
            code="invalid_argument",
            message="--arity must be >= 0",
            output_format=out_fmt,
            exit_code=2,
        )
    if args.command == "lookup":
        override_ids = _parse_override_ids(args.override_ids)
        if not args.target and not override_ids:
            return cli_guidance.emit_error(
                command="lookup",
                code="missing_target",
                message="provide a symbol/override_id target or at least one --override-id",
                hint="Example: `lookup asc_fma --read` or `lookup --override-id <id1> --read`.",
                output_format=out_fmt,
                exit_code=2,
            )
    else:
        override_ids = []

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
            ok = simt_info["status"] == "available"
            if args.format == "json":
                print(renderer.render_status(combined, ok=ok, scope="all", output_format="json"))
            else:
                print(f"C API index status ({args.arch}): missing (modules/apis not installed)")
                print(f"SIMT native headers status: {simt_info['status']} (root={simt_info.get('simt_root')})")
            return 0 if ok else 1
        return cli_guidance.emit_error(
            command=args.command,
            code="missing_apis_module",
            message="cannot locate modules/apis (missing skills.json or header_index.py).",
            hint="Set ASC_APIS_HOME for C API index queries, or use `--scope simt` for native SIMT headers.",
            output_format=out_fmt,
            exit_code=1,
        )

    if args.command == "discover":
        catalog_doc = json.loads((apis_root / "skills.json").read_text(encoding="utf-8"))
        print(renderer.render_discover(catalog_doc, output_format=args.format))
        return 0

    hi, api_access = _load_modules(apis_root)

    try:
        if args.command == "rules":
            data = hi.read_rules(profile=args.profile, arch=args.arch)
            print(renderer.render_rules(data, output_format=args.format, profile=args.profile))
            return 0

        if args.command == "read":
            if args.offset < 0 or not 1 <= args.limit <= 500:
                return cli_guidance.emit_error(
                    command="read",
                    code="invalid_read_range",
                    message="nonnegative --offset and --limit 1..500 required",
                    hint="Use `--offset >= 0` and `1 <= --limit <= 500` (paginate with returned `next_offset`).",
                    output_format=args.format,
                    exit_code=2,
                )
            if sdk_root is None:
                return _require_sdk_root_error("read", command="read", output_format=args.format)
            try:
                target_path = api_access.allowed(sdk_root, args.path)
                lines = target_path.read_text(encoding="utf-8").splitlines()
            except (OSError, ValueError) as error:
                return cli_guidance.emit_error(
                    command="read",
                    code="read_error",
                    message=str(error),
                    hint="Run `discover` to inspect allowlisted checkout-relative paths.",
                    output_format=args.format,
                    exit_code=2,
                )
            slice_start = args.offset
            slice_end = args.offset + args.limit
            payload = {
                "path": args.path,
                "offset": args.offset,
                "next_offset": min(slice_end, len(lines)),
                "content": "\n".join(lines[slice_start:slice_end]),
            }
            print(renderer.render_read(payload, output_format=args.format))
            return 0

        args.arch = hi.validate_arch(args.arch)
        if args.command in ("catalog", "search"):
            args.profile = hi.validate_profile(args.profile)
            args.domain = hi.validate_domain(args.domain)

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
                capi_ok = info["status"] in ("up_to_date", "prebuilt_offline")
                simt_ok = simt_info["status"] == "available"
                ok = capi_ok or simt_ok
                if args.format == "json":
                    print(renderer.render_status(combined, ok=ok, scope="all", output_format="json"))
                else:
                    print(f"C API index status ({args.arch}): {info['status']} (dir={info.get('index_dir')})")
                    print(f"SIMT native headers status: {simt_info['status']} (root={simt_info.get('simt_root')})")
                return 0 if ok else 1

            if sdk_root is not None and (sdk_root / "include" / "simt_api").is_dir():
                simt_headers = list((sdk_root / "include" / "simt_api").rglob("*.h"))
                info["simt_native_headers"] = {"status": "available", "headers": len(simt_headers)}
            ok = info["status"] in ("up_to_date", "prebuilt_offline")
            if args.format == "json":
                print(renderer.render_status(info, ok=ok, scope="c_api", output_format="json"))
            else:
                print(f"C API index status ({args.arch}): {info['status']} (dir={info.get('index_dir')})")
            return 0 if ok else 1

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
                return _missing_capi_index_error(idx_dir, command=args.command, output_format=out_fmt)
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
                    wrapped = renderer.build_json_envelope(
                        "catalog", {"scope": "all", "c_api": c_out, "simt": s_out}, scope="all"
                    )
                    print(renderer.apply_json_budget(wrapped, max_chars=args.max_chars))
                else:
                    print(renderer.apply_text_budget(f"{c_out}\n\n{s_out}", max_chars=args.max_chars))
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
                    wrapped = renderer.build_json_envelope(
                        "search", {"scope": "all", "c_api": c_data, "simt": s_data}, scope="all"
                    )
                    print(renderer.apply_json_budget(wrapped, max_chars=args.max_chars))
                else:
                    c_txt = hi._format_hits_text(c_data) if has_capi_index else "C API 4-level index: missing"
                    if s_data.get("status") == "skipped_capi_only_filters":
                        s_txt = f"SIMT search skipped (C API-only filters set: {', '.join(capi_only)})."
                    elif sdk_root is None:
                        s_txt = "SIMT native headers: missing"
                    else:
                        s_txt = ss.format_simt_hits_text(s_data)
                    print(renderer.apply_text_budget(f"{c_txt}\n\n{s_txt}", max_chars=args.max_chars))
                return 0
            if args.command == "lookup":
                if args.read and sdk_root is None:
                    return _require_sdk_root_error("lookup --read", command="lookup", output_format=out_fmt)
                if has_capi_index:
                    if override_ids:
                        c_data = hi.lookup_override_ids(
                            idx_dir,
                            override_ids,
                            include_slice_from_sdk=sdk_root if args.read else None,
                            arch=args.arch,
                            comment_mode=args.comment_mode,
                        )
                    else:
                        c_data = hi.lookup_symbol_or_override(
                            idx_dir,
                            args.target,
                            dtype=args.dtype,
                            arity=args.arity,
                            limit=args.limit,
                            include_slice_from_sdk=sdk_root if args.read else None,
                            arch=args.arch,
                            comment_mode=args.comment_mode,
                        )
                else:
                    c_data = {"scope": "c_api", "mode": "index_missing"}
                if override_ids and not args.target:
                    s_data = {"scope": "simt", "mode": "skipped_capi_override_ids", "count": 0, "overloads": []}
                elif sdk_root is not None:
                    s_data = ss.lookup_simt(
                        sdk_root,
                        args.target,
                        dtype=args.dtype,
                        arity=args.arity,
                        header=args.header,
                        limit=args.limit,
                        include_slice=args.read,
                    )
                else:
                    s_data = {"scope": "simt", "mode": "sdk_missing"}
                print(
                    renderer.render_lookup(
                        scope="all",
                        output_format=args.format,
                        max_chars=args.max_chars,
                        c_data=c_data,
                        s_data=s_data,
                        target=args.target or ",".join(override_ids),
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
            return _missing_capi_index_error(idx_dir, command=args.command, output_format=out_fmt)

        if args.command == "catalog":
            out = hi.read_catalog(
                idx_dir,
                profile=args.profile,
                domain=args.domain,
                output_format="md" if args.format == "text" else "json",
            )
            print(renderer.render_catalog(out, scope="c_api", output_format=args.format, max_chars=args.max_chars))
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
            print(
                renderer.render_search(
                    data,
                    scope="c_api",
                    output_format=args.format,
                    max_chars=args.max_chars,
                    format_text_fn=hi._format_hits_text,
                )
            )
            return 0

        if args.command == "lookup":
            if args.read and sdk_root is None:
                return _require_sdk_root_error("lookup --read", command="lookup", output_format=out_fmt)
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
            if data.get("mode") == "not_found":
                data["hint"] = (
                    "Not found in C API index; if querying a SIMT API, retry with `--scope simt` or `--scope all`."
                )
            print(renderer.render_lookup(data, scope="c_api", output_format=args.format, max_chars=args.max_chars))
            return 0
    except (hi.InvalidFilterError, ValueError) as err:
        return cli_guidance.emit_exception_error(
            err, prog="api_query.py", command=args.command, output_format=out_fmt, exit_code=2
        )

    return 2


if __name__ == "__main__":
    raise SystemExit(main())
