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

"""Allowlisted asc-devkit resource reader, 4-level C API index CLI, and native SIMT scanner.

Shares the exact same rendering, JSON envelope, output-budget, SIMT header scanner, and
CLI validation/guidance libraries (`comments/scripts/{output_renderer,cli_guidance,simt_scanner,header_index}`)
as `api_query.py`, while also exposing index maintenance commands (`index-build`, `index-status`).
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys

CATALOG = Path(__file__).with_name("skills.json")
COMMENT_SCRIPTS = Path(__file__).resolve().parent / "comments" / "scripts"
if str(COMMENT_SCRIPTS) not in sys.path:
    sys.path.insert(0, str(COMMENT_SCRIPTS))

import cli_guidance  # noqa: E402
import output_renderer  # noqa: E402

RULE_SECTIONS = ("all", "invariants", "profiles", "schema", "index")
_ACCESS_DEFAULT_JSON_CMDS = frozenset({"search", "lookup", "discover", "index-build", "index-status"})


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
        if (parent / "include" / "c_api").is_dir() or (parent / "include" / "simt_api").is_dir():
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
    import header_index as hi

    return hi


def _load_simt_scanner():
    import simt_scanner as ss

    return ss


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


def _parse_targets(raw_targets: list[str] | None) -> list[str]:
    out: list[str] = []
    seen: set[str] = set()
    for chunk in raw_targets or []:
        for part in chunk.split(","):
            tok = part.strip()
            if tok and tok not in seen:
                seen.add(tok)
                out.append(tok)
    return out


def _capi_only_filters(args) -> list[str]:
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


def _add_shared_overrides(subparser: argparse.ArgumentParser) -> None:
    """Allow placing shared flags either before or after the subcommand."""
    subparser.add_argument("--root", default=argparse.SUPPRESS)
    subparser.add_argument("--arch", default=argparse.SUPPRESS, help="target NPU architecture, NOT --profile")
    subparser.add_argument(
        "--scope",
        choices=("c_api", "simt", "all"),
        default=argparse.SUPPRESS,
        help="API scope: c_api (default), simt (native include/simt_api scan), or all",
    )
    subparser.add_argument(
        "--comment-mode",
        choices=("upstream_only", "upstream_plus_local", "local_only", "stripped"),
        default=argparse.SUPPRESS,
    )
    subparser.add_argument("--index-dir", default=argparse.SUPPRESS)
    subparser.add_argument(
        "--max-chars",
        type=int,
        default=argparse.SUPPRESS,
        help="hard output character cap (default: 8000; 0 = unlimited)",
    )


def main(argv: list[str] | None = None) -> int:
    default_arch = (
        os.environ.get("ASC_TARGET_ARCH") or os.environ.get("ASC_HARNESS_TARGET_ARCH") or "dav-3510"
    ).strip() or "dav-3510"
    default_mode = (
        os.environ.get("ASC_COMMENT_MODE") or os.environ.get("ASC_HARNESS_COMMENT_MODE") or "upstream_only"
    ).strip() or "upstream_only"

    def _subparser_factory(*p_args, **p_kwargs):
        return cli_guidance.GuidedArgumentParser(*p_args, default_json_commands=_ACCESS_DEFAULT_JSON_CMDS, **p_kwargs)

    parser = cli_guidance.GuidedArgumentParser(
        prog="access.py", description=__doc__, default_json_commands=_ACCESS_DEFAULT_JSON_CMDS
    )
    parser.add_argument("--root", default=os.environ.get("ASC_DEVKIT_ROOT"))
    parser.add_argument(
        "--arch", default=default_arch, help="target NPU architecture, NOT --profile (default: dav-3510)"
    )
    parser.add_argument(
        "--scope",
        choices=("c_api", "simt", "all"),
        default="c_api",
        help="API scope: c_api (default), simt (native include/simt_api scan), or all",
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
    parser.add_argument(
        "--max-chars",
        type=int,
        default=output_renderer.DEFAULT_MAX_CHARS,
        help="hard output character cap (default: 8000; 0 = unlimited)",
    )

    sub = parser.add_subparsers(dest="action", required=True, parser_class=_subparser_factory)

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
    p_rules.add_argument("--section", choices=RULE_SECTIONS, default="all")
    p_rules.add_argument("--format", choices=("text", "json"), default="text")

    p_cat = sub.add_parser("catalog", help="show lightweight L1->L3 C API or SIMT header catalog")
    _add_shared_overrides(p_cat)
    p_cat.add_argument("--profile", default=None, help=profile_help)
    p_cat.add_argument("--domain", default=None, help=domain_help)
    p_cat.add_argument("--header", default=None, help="filter by header path substring")
    p_cat.add_argument("--format", choices=("text", "json"), default="text")

    p_search = sub.add_parser("search", help="query the 4-level C API index or native SIMT headers")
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
        "lookup", help="lookup override_id(s) or one/more api_names (auto-summarizes >3 overloads)"
    )
    _add_shared_overrides(p_lookup)
    p_lookup.add_argument("targets", nargs="*")
    p_lookup.add_argument("--override-id", action="append", dest="override_ids", default=None)
    p_lookup.add_argument("--dtype", default=None)
    p_lookup.add_argument("--arity", type=int, default=None)
    p_lookup.add_argument("--header", default=None)
    p_lookup.add_argument("--limit", type=int, default=20)
    p_lookup.add_argument("--read", action="store_true", help="include the header declaration slice(s)")
    p_lookup.add_argument("--format", choices=("json", "text"), default="json")

    p_build = sub.add_parser("index-build", help="build or incrementally refresh the 4-level header-comment index")
    _add_shared_overrides(p_build)
    p_build.add_argument("--force", action="store_true")
    p_build.add_argument("--format", choices=("json", "text"), default="json")

    p_status = sub.add_parser("index-status", help="check freshness of the cached 4-level header-comment index")
    _add_shared_overrides(p_status)
    p_status.add_argument("--format", choices=("json", "text"), default="json")

    p_st_alias = sub.add_parser("status", help="alias of index-status (also supports --scope simt|all)")
    _add_shared_overrides(p_st_alias)
    p_st_alias.add_argument("--format", choices=("json", "text"), default="json")

    args = parser.parse_args(argv)
    out_fmt = getattr(args, "format", "json")
    renderer = output_renderer

    if args.max_chars < 0:
        return cli_guidance.emit_error(
            prog="access.py",
            command=args.action,
            code="invalid_argument",
            message="--max-chars must be >= 0 (0 = unlimited)",
            output_format=out_fmt,
            exit_code=2,
        )
    if out_fmt == "json" and 0 < args.max_chars < renderer.MIN_JSON_MAX_CHARS:
        return cli_guidance.emit_error(
            prog="access.py",
            command=args.action,
            code="invalid_argument",
            message=(
                f"--max-chars must be 0 (unlimited) or >= {renderer.MIN_JSON_MAX_CHARS} "
                f"in --format json mode (got {args.max_chars})"
            ),
            output_format="json",
            exit_code=2,
        )

    if args.action == "discover":
        doc = json.loads(CATALOG.read_text(encoding="utf-8"))
        print(renderer.render_discover(doc, output_format=out_fmt, max_chars=args.max_chars))
        return 0

    try:
        if args.action in ("search", "lookup"):
            if args.limit < 1:
                raise ValueError("--limit must be >= 1")
            if args.arity is not None and args.arity < 0:
                raise ValueError("--arity must be >= 0")

        targets = _parse_targets(getattr(args, "targets", None)) if args.action == "lookup" else []
        override_ids = _parse_override_ids(getattr(args, "override_ids", None)) if args.action == "lookup" else []
        if args.action == "lookup" and not targets and not override_ids:
            raise ValueError("provide one or more targets or at least one --override-id")

        if args.scope == "simt" and args.action in ("catalog", "search", "lookup", "status", "index-status"):
            sdk_path = Path(_resolve_sdk_root(args.root))
            ss = _load_simt_scanner()
            if args.action in ("status", "index-status"):
                simt_info = ss.simt_status(sdk_path)
                ok = simt_info["status"] == "available"
                print(
                    renderer.render_status(
                        simt_info,
                        ok=ok,
                        scope="simt",
                        output_format=out_fmt,
                        max_chars=args.max_chars,
                        command=args.action,
                    )
                )
                return 0 if ok else 1
            if args.action in ("catalog", "search"):
                bad = _capi_only_filters(args)
                if bad:
                    raise ValueError(
                        f"{', '.join(bad)} apply to `--scope c_api` only and cannot be used with `--scope simt`."
                    )
            if args.action == "catalog":
                out = ss.catalog_simt(sdk_path, header=args.header, output_format=out_fmt)
                print(renderer.render_catalog(out, scope="simt", output_format=out_fmt, max_chars=args.max_chars))
                return 0
            if args.action == "search":
                data = ss.search_simt(
                    sdk_path,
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
                        output_format=out_fmt,
                        max_chars=args.max_chars,
                        format_text_fn=ss.format_simt_hits_text,
                    )
                )
                return 0
            if override_ids:
                raise ValueError(
                    "`--override-id` applies to `--scope c_api` only and cannot be used with `--scope simt`."
                )
            data = ss.lookup_simt_targets(
                sdk_path,
                targets,
                dtype=args.dtype,
                arity=args.arity,
                header=args.header,
                limit=args.limit,
                include_slice=args.read,
            )
            print(renderer.render_lookup(data, scope="simt", output_format=out_fmt, max_chars=args.max_chars))
            return 0

        if args.action == "rules":
            hi = _load_header_index()
            data = hi.read_rules(profile=args.profile, arch=args.arch, section=args.section)
            print(renderer.render_rules(data, output_format=out_fmt, profile=args.profile, max_chars=args.max_chars))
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
            print(renderer.render_read(payload, output_format=out_fmt, max_chars=args.max_chars))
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
            print(
                renderer.render_status(
                    data, ok=True, scope="c_api", output_format=out_fmt, max_chars=args.max_chars, command="index-build"
                )
            )
            return 0

        if args.action in ("index-status", "status"):
            sdk_root = _resolve_sdk_root(args.root)
            data = hi.index_status(sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode)
            ok = data.get("status") == "up_to_date"
            if args.scope == "all":
                simt_info = _load_simt_scanner().simt_status(Path(sdk_root))
                combined = {"scope": "all", "c_api": data, "simt": simt_info}
                all_ok = ok and simt_info["status"] == "available"
                print(
                    renderer.render_status(
                        combined,
                        ok=all_ok,
                        scope="all",
                        output_format=out_fmt,
                        max_chars=args.max_chars,
                        command=args.action,
                    )
                )
                return 0 if all_ok else 1
            print(
                renderer.render_status(
                    data, ok=ok, scope="c_api", output_format=out_fmt, max_chars=args.max_chars, command=args.action
                )
            )
            return 0 if ok else 1

        if args.index_dir and (Path(args.index_dir).expanduser() / "overloads.sqlite").is_file() and not args.root:
            idx_dir = Path(args.index_dir).expanduser().resolve()
            sdk_root = _enclosing_sdk_root()
        else:
            sdk_root = Path(_resolve_sdk_root(args.root))
            idx_dir = hi.ensure_index(
                sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode
            )

        if args.scope == "all":
            ss = _load_simt_scanner()
            if args.action == "catalog":
                c_out = hi.read_catalog(
                    idx_dir,
                    profile=args.profile,
                    domain=args.domain,
                    header=args.header,
                    output_format="md" if out_fmt == "text" else "json",
                )
                s_out = (
                    ss.catalog_simt(sdk_root, header=args.header, output_format=out_fmt)
                    if sdk_root is not None
                    else ({"status": "missing"} if out_fmt == "json" else "SIMT native headers: missing")
                )
                if out_fmt == "json":
                    wrapped = renderer.build_json_envelope(
                        "catalog", {"scope": "all", "c_api": c_out, "simt": s_out}, scope="all"
                    )
                    print(renderer.apply_json_budget(wrapped, max_chars=args.max_chars))
                else:
                    print(renderer.apply_text_budget(f"{c_out}\n\n{s_out}", max_chars=args.max_chars))
                return 0
            if args.action == "search":
                c_data = hi.search_index(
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
                capi_only = _capi_only_filters(args)
                if sdk_root is None or capi_only:
                    s_data = {"scope": "simt", "hit_count": 0, "hits": []}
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
                if out_fmt == "json":
                    wrapped = renderer.build_json_envelope(
                        "search", {"scope": "all", "c_api": c_data, "simt": s_data}, scope="all"
                    )
                    print(renderer.apply_json_budget(wrapped, max_chars=args.max_chars))
                else:
                    c_txt = hi._format_hits_text(c_data)
                    s_txt = ss.format_simt_hits_text(s_data) if s_data.get("hits") else "No SIMT hits."
                    print(renderer.apply_text_budget(f"{c_txt}\n\n{s_txt}", max_chars=args.max_chars))
                return 0
            if args.action == "lookup":
                if args.read and sdk_root is None:
                    sdk_root = Path(_resolve_sdk_root(args.root))
                if override_ids:
                    c_data = hi.lookup_override_ids(
                        idx_dir,
                        override_ids,
                        include_slice_from_sdk=sdk_root if args.read else None,
                        arch=args.arch,
                        comment_mode=args.comment_mode,
                    )
                else:
                    c_data = hi.lookup_targets(
                        idx_dir,
                        targets,
                        dtype=args.dtype,
                        arity=args.arity,
                        limit=args.limit,
                        include_slice_from_sdk=sdk_root if args.read else None,
                        arch=args.arch,
                        comment_mode=args.comment_mode,
                    )
                s_data = (
                    ss.lookup_simt_targets(
                        sdk_root,
                        targets,
                        dtype=args.dtype,
                        arity=args.arity,
                        header=args.header,
                        limit=args.limit,
                        include_slice=args.read,
                    )
                    if (sdk_root is not None and targets)
                    else {"scope": "simt", "mode": "skipped_capi_override_ids", "count": 0, "overloads": []}
                )
                target_label = ",".join(targets) if targets else ",".join(override_ids)
                print(
                    renderer.render_lookup(
                        scope="all",
                        output_format=out_fmt,
                        max_chars=args.max_chars,
                        c_data=c_data,
                        s_data=s_data,
                        target=target_label,
                    )
                )
                return 0

        if args.action == "catalog":
            out = hi.read_catalog(
                idx_dir,
                profile=args.profile,
                domain=args.domain,
                header=args.header,
                output_format="md" if out_fmt == "text" else "json",
            )
            print(renderer.render_catalog(out, scope="c_api", output_format=out_fmt, max_chars=args.max_chars))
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
            print(
                renderer.render_search(
                    data,
                    scope="c_api",
                    output_format=out_fmt,
                    max_chars=args.max_chars,
                    format_text_fn=hi._format_hits_text,
                )
            )
            return 0

        if args.action == "lookup":
            if args.read and sdk_root is None:
                sdk_root = Path(_resolve_sdk_root(args.root))
            if override_ids:
                data = hi.lookup_override_ids(
                    idx_dir,
                    override_ids,
                    include_slice_from_sdk=sdk_root if args.read else None,
                    arch=args.arch,
                    comment_mode=args.comment_mode,
                )
            else:
                data = hi.lookup_targets(
                    idx_dir,
                    targets,
                    dtype=args.dtype,
                    arity=args.arity,
                    limit=args.limit,
                    include_slice_from_sdk=sdk_root if args.read else None,
                    arch=args.arch,
                    comment_mode=args.comment_mode,
                )
            print(renderer.render_lookup(data, scope="c_api", output_format=out_fmt, max_chars=args.max_chars))
            return 0

        raise ValueError(f"unsupported action: {args.action}")
    except (OSError, ValueError, KeyError, TypeError) as error:
        return cli_guidance.emit_exception_error(
            error, prog="access.py", command=args.action, output_format=out_fmt, exit_code=2
        )


if __name__ == "__main__":
    raise SystemExit(main())
