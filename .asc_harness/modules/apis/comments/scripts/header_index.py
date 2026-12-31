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

"""Build and query a 4-level C API header-comment index (Schema v1, stdlib only).

Four-level hierarchy derived purely from upstream include/c_api/**/*.h, local
annotations.json, schema.json, group_contracts.json, and rule.md:
  L1: profile / ingroup   (16 pure-domain profiles + rule.md contracts)
  L2: header_relpath      (per-file SHA-256 incremental rebuild unit)
  L3: api_name            (symbol family with dtype/arity/pipeline matrix)
  L4: override_id         (exact overload / macro with line range & atomic tags)

Outputs in <index_dir>:
  - manifest.json         (build provenance, hashes, counts)
  - catalog.json          (lightweight L1->L3 structured directory)
  - catalog.md            (compact human/Agent-readable L1->L3 overview)
  - overloads.sqlite      (SQLite + FTS5 full-text & structured filter DB)
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sqlite3
import subprocess
import sys
import time
import urllib.parse
from bisect import bisect_right
from pathlib import Path
from typing import Any

SCRIPT_DIR = Path(__file__).resolve().parent
COMMENTS_ROOT = SCRIPT_DIR.parent
_PARENT_3 = COMMENTS_ROOT.parents[3] if len(COMMENTS_ROOT.parents) > 3 else COMMENTS_ROOT.parents[-1]
if COMMENTS_ROOT.parents[2].name == ".asc_harness" and (_PARENT_3 / "include" / "c_api").is_dir():
    HARNESS_DOT_DIR: Path | None = COMMENTS_ROOT.parents[2]
    REPO_ROOT = _PARENT_3
else:
    HARNESS_DOT_DIR = None
    REPO_ROOT = COMMENTS_ROOT.parents[2]
SCHEMA_PATH = COMMENTS_ROOT / "schema.json"
RULE_PATH = COMMENTS_ROOT / "rule.md"
SOURCES_ROOT = COMMENTS_ROOT / "sources"

if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

import comment_schema as cs
from filter_validator import InvalidFilterError, validate_arch, validate_domain, validate_profile

INDEX_SCHEMA_VERSION = 1
L2_FIELDS = (
    "pipeline",
    "vf_pipeline",
    "max_ulp",
    "rounding",
    "math_model",
    "num_mode",
    "alignment",
    "overlap",
    "layout",
    "sync",
    "paired_api",
    "boundary",
    "alt_impl",
    "call_scope",
)
ALL_KNOWN_TAGS = frozenset({"ingroup", "brief", "override_id", "archs", "param", "return", *L2_FIELDS})

PILLAR_META = (
    (
        "compute_transform",
        "支柱 1 · 计算与变换",
        (
            "arith_basic",
            "fused_reduce",
            "reg_convert",
            "reg_compare",
            "reg_move_logic",
            "scalar_convert",
            "scalar_bit",
            "ub_sort_transpose",
            "cube_compute",
        ),
    ),
    ("memory_dma_cache", "支柱 2 · 数据搬运与缓存", ("vf_ub_mem", "vector_dma", "scalar_mem_atomic", "cube_dma")),
    ("sync_sys_config", "支柱 3 · 同步与配置", ("core_sync", "vf_sync", "sys_config")),
)

PARAM_LINE_RE = re.compile(
    r"^(?:\[(?P<dir>in|out|in\s*,\s*out|out\s*,\s*in)\]\s+)?(?P<name>[A-Za-z_][A-Za-z0-9_]*)\b\s*(?P<desc>.*)$"
)
TAG_START_RE = re.compile(r"^@([a-z_]+)\b\s*(.*)$")
_CAMEL_BOUNDARY_RE = re.compile(r"(?<=[a-z0-9])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])")
_CONVERSION_2_RE = re.compile(r"^([a-z]+(?:[0-9]+[a-z]*)?)2([a-z]+(?:[0-9]+[a-z]*)?)$")
_HYPHEN_WORD_RE = re.compile(r"\b([A-Za-z][A-Za-z0-9]*)-([A-Za-z][A-Za-z0-9]*)\b")
_QUERY_STOPWORDS = frozenset({"to", "for", "of", "the", "a", "an", "in", "on", "with", "from", "and"})
_DTYPE_SYNONYMS: dict[str, tuple[str, ...]] = {
    "half": ("fp16", "f16", "float16"),
    "bfloat16_t": ("bfloat16", "bf16"),
    "bfloat16": ("bf16",),
    "float": ("fp32", "f32", "float32"),
    "double": ("fp64", "f64", "float64"),
    "int32_t": ("int32", "i32", "s32"),
    "uint32_t": ("uint32", "u32"),
    "int16_t": ("int16", "i16", "s16"),
    "uint16_t": ("uint16", "u16"),
    "int8_t": ("int8", "i8", "s8"),
    "uint8_t": ("uint8", "u8"),
    "int64_t": ("int64", "i64", "s64"),
    "uint64_t": ("uint64", "u64"),
    "int4b_t": ("int4b", "int4", "i4", "s4"),
    "fp8_e4m3fn_t": ("fp8_e4m3fn", "e4m3", "fp8", "f8"),
    "fp8_e5m2_t": ("fp8_e5m2", "e5m2", "fp8", "f8"),
    "hifloat8_t": ("hifloat8", "hifp8", "hf8", "hif8"),
    "bool": ("b1",),
}
_QUERY_TERM_SYNONYMS: dict[str, tuple[str, ...]] = {
    "vexp": ("exp",),
    "vmax": ("max",),
    "vmin": ("min",),
    "vln": ("ln",),
    "vdiv": ("div",),
    "vsqrt": ("sqrt",),
    "vadd": ("add",),
    "vmul": ("mul",),
    "vsub": ("sub",),
    "reduction": ("reduce",),
    "multiply": ("mul",),
    "divide": ("div",),
    "syncthreads": ("sync", "barrier"),
    "__syncthreads": ("sync", "barrier"),
    "shift": ("shl", "shr", "sflbits"),
    "slide": ("permute", "gather", "select"),
    "extract": ("select", "gather", "unpack"),
    "float32": ("float",),
    "fp32": ("float",),
    "f32": ("float",),
    "float16": ("half",),
    "fp16": ("half",),
    "f16": ("half",),
    "bf16": ("bfloat16",),
    "s8": ("int8",),
    "i8": ("int8",),
    "s16": ("int16",),
    "i16": ("int16",),
    "s32": ("int32",),
    "i32": ("int32",),
    "s64": ("int64",),
    "i64": ("int64",),
    "s4": ("int4b", "int4"),
    "i4": ("int4b", "int4"),
}
_DTYPE_ALIAS_TO_CANONICAL: dict[str, tuple[str, ...]] = {}
for _canon, _syns in _DTYPE_SYNONYMS.items():
    for _tok in (_canon, *_syns):
        _low = _tok.lower()
        _prev = _DTYPE_ALIAS_TO_CANONICAL.get(_low, ())
        if _canon not in _prev:
            _DTYPE_ALIAS_TO_CANONICAL[_low] = (*_prev, _canon)


def _expand_dtype_terms(dtype: str) -> list[str]:
    """Expand common dtype shorthands (fp16/bf16/fp32/i32/u32/fp8) to canonical C types."""
    raw = dtype.strip().lower()
    if not raw:
        return []
    canonicals = _DTYPE_ALIAS_TO_CANONICAL.get(raw)
    if canonicals:
        out: list[str] = []
        for c in canonicals:
            if c not in out:
                out.append(c)
        if raw not in out:
            out.append(raw)
        return out
    return [raw]


def _dtype_matches_row(row: sqlite3.Row, dtype: str) -> bool:
    """Match dtype against src_dtype, dst_dtype, or word-bounded C type tokens in signature."""
    terms = _expand_dtype_terms(dtype)
    if not terms:
        return True
    src = (row["src_dtype"] or "").lower()
    dst = (row["dst_dtype"] or "").lower()
    if src in terms or dst in terms:
        return True
    sig = (row["signature"] or "").lower()
    for term in terms:
        if re.search(rf"(?<![a-z0-9_])(?:vector_)?{re.escape(term)}(?![a-z0-9_])", sig):
            return True
    return False


def _dtype_sql_filter(dtype: str, col_prefix: str = "") -> tuple[str, list[Any]]:
    """Build a broad SQL pre-filter for dtype aliases (refined by _dtype_matches_row when needed)."""
    terms = _expand_dtype_terms(dtype)
    clauses: list[str] = []
    params: list[Any] = []
    for term in terms:
        clauses.append(
            f"(LOWER({col_prefix}src_dtype) = ? OR LOWER({col_prefix}dst_dtype) = ? "
            f"OR LOWER({col_prefix}signature) LIKE ?)"
        )
        params.extend([term, term, f"%{term}%"])
    return "(" + " OR ".join(clauses) + ")", params


_PROFILE_SYNONYMS: dict[str, tuple[str, ...]] = {
    "reg_convert": ("convert", "conversion", "cast"),
    "scalar_convert": ("convert", "conversion", "cast"),
    "vf_ub_mem": ("load", "store", "ub", "memory"),
    "vf_sync": ("sync", "barrier", "mem", "bar"),
    "core_sync": ("sync", "barrier"),
    "reg_move_logic": ("mask", "logic", "bitwise"),
}


def _split_camel(token: str) -> list[str]:
    return [part for part in _CAMEL_BOUNDARY_RE.split(token) if part]


def _expand_identifier_tokens(text: str) -> list[str]:
    """Expand underscore, camelCase, X2Y conversion, and hyphenated terms into searchable subwords."""
    out: list[str] = []
    seen: set[str] = set()

    def _add(tok: str) -> None:
        t = tok.strip().lower()
        if t and t not in seen:
            seen.add(t)
            out.append(t)

    # Dehyphenated compounds (e.g., bit-cast -> bitcast, non-saturating -> nonsaturating)
    for m in _HYPHEN_WORD_RE.finditer(text):
        _add(m.group(1) + m.group(2))

    for raw_ident in re.findall(r"[A-Za-z0-9_]+", text):
        parts = [p for p in raw_ident.split("_") if p]
        for p in parts:
            _add(p)
            camel_parts = _split_camel(p)
            if len(camel_parts) > 1:
                for cp in camel_parts:
                    _add(cp)
            # Split X2Y conversion tokens like half2float, bfloat162float, gm2ub, l12l0a
            m2 = _CONVERSION_2_RE.match(p.lower())
            if m2:
                lhs, rhs = m2.group(1), m2.group(2)
                _add(lhs)
                _add(rhs)
                for side in (lhs, rhs):
                    for syn in _DTYPE_SYNONYMS.get(side, ()):
                        _add(syn)
            # Split trailing digits in pattern constants like VL32 -> vl, 32
            md = re.match(r"^([a-z]{2,})([0-9]+)$", p.lower())
            if md:
                _add(md.group(1))
                _add(md.group(2))
            for syn in _DTYPE_SYNONYMS.get(p.lower(), ()):
                _add(syn)
    return out


def _build_search_terms(rec: dict[str, Any]) -> str:
    """Build normalized subword/alias search corpus for an overload record."""
    # Keep raw identifier sequences unbroken at the front so phrase queries like
    # "asc_exp__vf32_vb" or "storealign_pack" always match their exact token order.
    prefix_tokens = [rec["override_id"].lower(), rec["api_name"].lower()]
    source_chunks = [
        rec["override_id"],
        rec["api_name"],
        rec["header_relpath"],
        rec["ingroup"],
        rec["profile_id"],
        rec["signature"],
        rec["brief"],
        rec["params_text"],
        rec["return_desc"],
        rec["boundary"],
        rec["alt_impl"],
        rec["alignment"],
        rec["sync"],
        rec["paired_api"],
        rec["num_mode"],
        rec["rounding"],
        rec["math_model"],
    ]
    tokens = _expand_identifier_tokens(" ".join(c for c in source_chunks if c))
    seen = set(tokens)
    for extra in (
        *_DTYPE_SYNONYMS.get(rec.get("src_dtype", ""), ()),
        *_DTYPE_SYNONYMS.get(rec.get("dst_dtype", ""), ()),
        *_PROFILE_SYNONYMS.get(rec.get("profile_id", ""), ()),
    ):
        if extra not in seen:
            seen.add(extra)
            tokens.append(extra)
    return " ".join(prefix_tokens + tokens)


def arch_to_code(arch: str) -> str:
    match = re.search(r"(\d+)$", arch.strip())
    if not match:
        raise ValueError(f"cannot infer numeric architecture code from {arch!r}")
    return match.group(1)


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _sha256_file(path: Path) -> str:
    return _sha256_bytes(path.read_bytes()) if path.is_file() else ""


def _git_head_rev(root: Path) -> str | None:
    try:
        proc = subprocess.run(
            ["git", "-C", str(root), "rev-parse", "--verify", "HEAD^{commit}"],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode == 0:
            return proc.stdout.strip()
    except OSError:
        pass
    for name in (".asc-harness-sdk-comments.json", ".asc-harness-source.json"):
        marker = root / name
        if marker.is_file():
            try:
                data = json.loads(marker.read_text(encoding="utf-8"))
                commit = data.get("commit") if isinstance(data, dict) else None
                if isinstance(commit, str) and commit.strip():
                    return commit.strip()
            except (OSError, ValueError):
                pass
    return None


def _default_user_cache_root() -> Path:
    env_cache = (os.environ.get("ASC_HARNESS_CACHE_DIR") or os.environ.get("ASC_DEVKIT_CACHE_DIR") or "").strip()
    if env_cache:
        return Path(env_cache).expanduser()
    xdg = os.environ.get("XDG_CACHE_HOME", "").strip()
    if xdg:
        return Path(xdg).expanduser() / "asc_harness"
    if sys.platform == "win32":
        local_app = os.environ.get("LOCALAPPDATA", "").strip()
        if local_app:
            return Path(local_app) / "asc_harness" / "cache"
    return Path.home() / ".cache" / "asc_harness"


def default_index_dir(arch: str, sdk_root: Path | None = None) -> Path:
    env_dir = (os.environ.get("ASC_API_INDEX_DIR") or os.environ.get("ASC_HARNESS_API_INDEX_DIR") or "").strip()
    if env_dir:
        return Path(env_dir).expanduser().resolve()
    if sdk_root is not None:
        resolved_sdk = Path(sdk_root).resolve()
        parts = resolved_sdk.parts
        for idx in range(len(parts) - 4):
            seg_end = idx + 3
            if parts[idx:seg_end] == ("state", "repositories", "asc-devkit") and idx + 4 == len(parts) - 1:
                install_root = Path(*parts[:idx]) if idx > 0 else Path("/")
                bucket, commit = parts[idx + 3], parts[idx + 4]
                return install_root / "state" / "cache" / "api-index" / bucket / commit
        for idx in range(len(parts) - 3):
            seg_end = idx + 3
            if parts[idx:seg_end] == ("repos", "asc-devkit", "worktrees") and idx + 3 == len(parts) - 1:
                install_root = Path(*parts[:idx]) if idx > 0 else Path("/")
                commit = parts[idx + 3]
                return install_root / "state" / "cache" / "api-index" / arch / commit
    sdk_suffix = ""
    if sdk_root is not None:
        sdk_suffix = "-" + hashlib.sha1(str(Path(sdk_root).resolve()).encode("utf-8")).hexdigest()[:8]
    if HARNESS_DOT_DIR is not None:
        return _default_user_cache_root() / "api-index" / f"{arch}{sdk_suffix}"
    asc_home = os.environ.get("ASC_HARNESS", "").strip()
    if asc_home:
        return Path(asc_home).expanduser().resolve() / "state" / "cache" / "api-index" / f"{arch}{sdk_suffix}"
    return _default_user_cache_root() / "api-index" / f"{arch}{sdk_suffix}"


def _build_line_offsets(text: str) -> list[int]:
    offsets = [0]
    pos = 0
    while True:
        nl = text.find("\n", pos)
        if nl == -1:
            break
        offsets.append(nl + 1)
        pos = nl + 1
    return offsets


def _char_to_line(line_offsets: list[int], pos: int) -> int:
    return bisect_right(line_offsets, max(0, pos))


def parse_doxygen_block(comment_text: str | None) -> dict[str, Any]:
    """Parse Doxygen L0 (@brief/@param/@return) and Schema v1 L2 tags from a /** ... */ block."""
    result: dict[str, Any] = {"brief": "", "params": [], "return_desc": "", "fields": {}}
    if not comment_text:
        return result

    raw = comment_text.strip()
    if raw.startswith("/**"):
        raw = raw[3:]
    elif raw.startswith("/*"):
        raw = raw[2:]
    if raw.endswith("*/"):
        raw = raw[:-2]

    current_tag: str | None = None
    current_buf: list[str] = []

    def _flush() -> None:
        nonlocal current_tag, current_buf
        if not current_tag:
            current_buf = []
            return
        joined = " ".join(part.strip() for part in current_buf if part.strip()).strip()
        if current_tag == "brief":
            result["brief"] = f"{result['brief']} {joined}".strip() if result["brief"] else joined
        elif current_tag == "return":
            result["return_desc"] = f"{result['return_desc']} {joined}".strip() if result["return_desc"] else joined
        elif current_tag == "param":
            m = PARAM_LINE_RE.match(joined)
            if m:
                direction = (m.group("dir") or "").replace(" ", "")
                result["params"].append(
                    {"direction": direction, "name": m.group("name"), "description": m.group("desc").strip()}
                )
            elif joined:
                result["params"].append({"direction": "", "name": "", "description": joined})
        elif current_tag in L2_FIELDS:
            if joined:
                prev = result["fields"].get(current_tag)
                result["fields"][current_tag] = f"{prev} {joined}".strip() if prev else joined
        current_tag = None
        current_buf = []

    for raw_line in raw.splitlines():
        line = raw_line.strip()
        if line.startswith("*"):
            line = line[1:].strip()
        if not line:
            _flush()
            continue
        m = TAG_START_RE.match(line)
        if m:
            tag = m.group(1)
            rest = m.group(2).strip()
            _flush()
            if tag in ALL_KNOWN_TAGS:
                current_tag = tag
                current_buf = [rest] if rest else []
            else:
                current_tag = None
                current_buf = []
        elif current_tag is not None:
            current_buf.append(line)

    _flush()
    return result


def _load_group_contracts(arch: str) -> list[dict[str, Any]]:
    path = SOURCES_ROOT / arch / "group_contracts.json"
    if not path.is_file():
        return []
    data = json.loads(path.read_text(encoding="utf-8"))
    return list(data.get("groups") or [])


def _fts5_available(conn: sqlite3.Connection) -> bool:
    try:
        conn.execute("CREATE VIRTUAL TABLE temp._fts5_probe USING fts5(x)")
        conn.execute("DROP TABLE temp._fts5_probe")
        return True
    except sqlite3.OperationalError:
        return False


def _init_db(conn: sqlite3.Connection, use_fts5: bool) -> None:
    conn.executescript(
        """
        PRAGMA journal_mode = DELETE;
        PRAGMA synchronous = NORMAL;

        CREATE TABLE IF NOT EXISTS meta (
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS profiles (
            profile_id TEXT PRIMARY KEY,
            pillar TEXT NOT NULL,
            domain TEXT NOT NULL,
            required_fields_json TEXT NOT NULL,
            ingroups_json TEXT NOT NULL,
            rule_anchor TEXT NOT NULL,
            summary TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS groups (
            ingroup TEXT PRIMARY KEY,
            profile_id TEXT NOT NULL,
            domain TEXT NOT NULL,
            qualifier TEXT NOT NULL,
            contract_json TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS headers (
            header_relpath TEXT PRIMARY KEY,
            raw_sha256 TEXT NOT NULL,
            injected_lines INTEGER NOT NULL,
            api_count INTEGER NOT NULL,
            symbol_count INTEGER NOT NULL,
            profiles_json TEXT NOT NULL,
            ingroups_json TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS symbols (
            api_name TEXT NOT NULL,
            profile_id TEXT NOT NULL,
            kind TEXT NOT NULL,
            header_relpath TEXT NOT NULL,
            ingroup TEXT NOT NULL,
            domain TEXT NOT NULL,
            overload_count INTEGER NOT NULL,
            archs_json TEXT NOT NULL,
            src_dtypes_json TEXT NOT NULL,
            dst_dtypes_json TEXT NOT NULL,
            arities_json TEXT NOT NULL,
            pipelines_json TEXT NOT NULL,
            vf_pipelines_json TEXT NOT NULL,
            has_num_mode INTEGER NOT NULL,
            num_mode_summary TEXT NOT NULL,
            has_paired_api INTEGER NOT NULL,
            paired_api_summary TEXT NOT NULL,
            brief_sample TEXT NOT NULL,
            PRIMARY KEY (api_name, profile_id)
        );
        CREATE INDEX IF NOT EXISTS idx_symbols_api ON symbols(api_name);
        CREATE INDEX IF NOT EXISTS idx_symbols_profile ON symbols(profile_id);

        CREATE TABLE IF NOT EXISTS overloads (
            override_id TEXT PRIMARY KEY,
            api_name TEXT NOT NULL,
            kind TEXT NOT NULL,
            header_relpath TEXT NOT NULL,
            ingroup TEXT NOT NULL,
            profile_id TEXT NOT NULL,
            domain TEXT NOT NULL,
            archs_json TEXT NOT NULL,
            signature TEXT NOT NULL,
            return_type TEXT NOT NULL,
            arity INTEGER NOT NULL,
            src_dtype TEXT NOT NULL,
            dst_dtype TEXT NOT NULL,
            start_line INTEGER NOT NULL,
            end_line INTEGER NOT NULL,
            read_offset INTEGER NOT NULL,
            read_limit INTEGER NOT NULL,
            brief TEXT NOT NULL,
            params_json TEXT NOT NULL,
            return_desc TEXT NOT NULL,
            pipeline TEXT NOT NULL,
            vf_pipeline TEXT NOT NULL,
            max_ulp TEXT NOT NULL,
            rounding TEXT NOT NULL,
            math_model TEXT NOT NULL,
            num_mode TEXT NOT NULL,
            alignment TEXT NOT NULL,
            overlap TEXT NOT NULL,
            layout TEXT NOT NULL,
            sync TEXT NOT NULL,
            paired_api TEXT NOT NULL,
            boundary TEXT NOT NULL,
            alt_impl TEXT NOT NULL,
            call_scope TEXT NOT NULL,
            rule_ref TEXT NOT NULL,
            local_annotated INTEGER NOT NULL
        );

        CREATE INDEX IF NOT EXISTS idx_overloads_api ON overloads(api_name);
        CREATE INDEX IF NOT EXISTS idx_overloads_profile ON overloads(profile_id);
        CREATE INDEX IF NOT EXISTS idx_overloads_domain ON overloads(domain);
        CREATE INDEX IF NOT EXISTS idx_overloads_header ON overloads(header_relpath);
        CREATE INDEX IF NOT EXISTS idx_overloads_src_dtype ON overloads(src_dtype);
        CREATE INDEX IF NOT EXISTS idx_overloads_dst_dtype ON overloads(dst_dtype);
        CREATE INDEX IF NOT EXISTS idx_overloads_pipeline ON overloads(pipeline);
        CREATE INDEX IF NOT EXISTS idx_overloads_vf_pipeline ON overloads(vf_pipeline);
        """
    )
    if use_fts5:
        conn.execute(
            """
            CREATE VIRTUAL TABLE IF NOT EXISTS overloads_fts USING fts5(
                override_id UNINDEXED,
                api_name,
                profile_id,
                domain,
                signature,
                brief,
                params_text,
                return_desc,
                pipeline,
                vf_pipeline,
                alignment,
                overlap,
                layout,
                sync,
                num_mode,
                paired_api,
                boundary,
                alt_impl,
                call_scope,
                math_model,
                rounding,
                max_ulp,
                search_terms,
                tokenize='unicode61'
            )
            """
        )


def _resolve_default_sdk_root() -> Path | None:
    env_sdk = os.environ.get("ASC_DEVKIT_ROOT", "").strip()
    if env_sdk:
        return Path(env_sdk).expanduser().resolve()
    if (REPO_ROOT / "include" / "c_api").is_dir():
        return REPO_ROOT.resolve()
    return None


def _load_optional_bundle(arch: str, comment_mode: str) -> tuple[dict[str, Any] | None, str]:
    if comment_mode == "upstream_only" or not hasattr(cs, "load_generated_bundle"):
        return None, "upstream_only"
    try:
        return cs.load_generated_bundle(arch), comment_mode
    except ValueError:
        return None, "upstream_only"


def _compute_global_fingerprint(
    *,
    arch: str,
    comment_mode: str,
    bundle: dict[str, Any] | None,
    allow_legacy_fallback: bool = False,
    schema_path: Path = SCHEMA_PATH,
    rule_path: Path = RULE_PATH,
) -> dict[str, str]:
    gc_path = SOURCES_ROOT / arch / "group_contracts.json"
    bundle_sha = str(bundle.get("entries_sha256") or cs.content_sha256(bundle)) if bundle else "native-headers"
    return {
        "index_schema_version": str(INDEX_SCHEMA_VERSION),
        "arch": arch,
        "arch_code": arch_to_code(arch),
        "comment_mode": comment_mode,
        "allow_legacy_fallback": "1" if allow_legacy_fallback else "0",
        "schema_sha256": _sha256_file(schema_path),
        "bundle_sha256": bundle_sha,
        "group_contracts_sha256": _sha256_file(gc_path),
        "rule_md_sha256": _sha256_file(rule_path),
        "comment_schema_sha256": _sha256_file(Path(cs.__file__)),
        "header_index_sha256": _sha256_file(Path(__file__)),
    }


def _connect_readonly(db_path: Path) -> sqlite3.Connection:
    """Open an existing SQLite index strictly read-only (safe on read-only mounts/sandboxes)."""
    uri = "file:" + urllib.parse.quote(db_path.resolve().as_posix(), safe="/:") + "?mode=ro"
    conn = sqlite3.connect(uri, uri=True)
    try:
        conn.execute("SELECT 1 FROM sqlite_master LIMIT 1").fetchone()
        return conn
    except sqlite3.OperationalError:
        conn.close()
        return sqlite3.connect(uri + "&immutable=1", uri=True)


def _read_meta(conn: sqlite3.Connection) -> dict[str, str]:
    try:
        rows = conn.execute("SELECT key, value FROM meta").fetchall()
        return {k: v for k, v in rows}
    except sqlite3.OperationalError:
        return {}


def _infer_fallback_ingroup(rel: str, schema: dict[str, Any]) -> str | None:
    """Infer a Schema v1 @ingroup from header relative path for pre-Doxygen asc-devkit releases."""
    parts = Path(rel).parts
    if len(parts) < 3 or parts[0] != "include" or parts[1] != "c_api":
        return None
    sub = list(parts[2:])
    stem = Path(sub[-1]).stem
    dirs = sub[:-1]
    if not dirs:
        cand = f"simd_c_api.{stem}"
    elif dirs[-1] == stem:
        cand = "simd_c_api." + ".".join(dirs)
    else:
        cand = "simd_c_api." + ".".join(dirs + [stem])
    tokens = cand.split(".")
    for n in range(len(tokens), 1, -1):
        prefix = ".".join(tokens[:n])
        if cs.resolve_profile_for_ingroup(prefix, schema) is not None:
            return prefix
    if dirs:
        alt = f"simd_c_api.{dirs[0]}.{stem}"
        if cs.resolve_profile_for_ingroup(alt, schema) is not None:
            return alt
    return None


def _extract_header_records(
    *,
    rel: str,
    raw_text: str,
    bundle: dict[str, Any] | None,
    schema: dict[str, Any],
    arch_code: str,
    comment_mode: str,
    allow_legacy_fallback: bool = False,
) -> tuple[list[dict[str, Any]], int]:
    if bundle is not None and hasattr(cs, "inject_header_annotations") and comment_mode != "upstream_only":
        rendered, stats = cs.inject_header_annotations(
            raw_text, bundle, header_relpath=rel, comment_mode=comment_mode, schema=schema
        )
    else:
        rendered, stats = raw_text, {}
    decls = cs.parse_header_declarations(rendered)
    line_offsets = _build_line_offsets(rendered)
    total_lines = len(line_offsets)
    matched_entries = stats.get("matched_entries") or {}
    matched_decl_keys: set[str] = set()
    for info in matched_entries.values():
        for key in info.get("declarations") or ():
            matched_decl_keys.add(str(key))
    for key in stats.get("l0_backfilled_declarations") or ():
        matched_decl_keys.add(str(key))
    profiles_spec = schema["profiles"]
    # Dominant active @ingroup in this header (used only when upstream forgot Doxygen tags
    # on a declaration that is explicitly annotated for the target arch, e.g. asc_exp_sub_half2float).
    active_ig_counts: dict[str, int] = {}
    for d in decls:
        if d.ingroup and not d.ingroup.startswith("simd_c_api.deprecated") and (not d.archs or arch_code in d.archs):
            active_ig_counts[d.ingroup] = active_ig_counts.get(d.ingroup, 0) + 1
    dominant_active_ingroup = (
        sorted(active_ig_counts.items(), key=lambda kv: (-kv[1], kv[0]))[0][0] if active_ig_counts else None
    )

    has_upstream_doxygen = any(bool(d.ingroup or d.archs) for d in decls)
    use_legacy_fallback = allow_legacy_fallback and not has_upstream_doxygen
    fallback_ingroup: str | None = None
    if use_legacy_fallback:
        if not cs.header_supports_arch_code(raw_text, arch_code):
            return [], total_lines
        fallback_ingroup = _infer_fallback_ingroup(rel, schema)
        if fallback_ingroup is None:
            return [], total_lines

    records: list[dict[str, Any]] = []
    seen_oids: set[str] = set()

    for decl in decls:
        if decl.kind == "macro":
            if not (decl.name.startswith("asc_") or decl.ingroup):
                continue
        elif decl.kind == "function":
            if not decl.name.startswith("asc_"):
                continue
        else:
            continue

        decl_key = decl.override_id or decl.signature or decl.name
        is_explicit_match = (decl_key in matched_decl_keys) or (decl.name in matched_decl_keys)

        eff_ingroup = decl.ingroup
        eff_archs = decl.archs
        if use_legacy_fallback:
            if not eff_ingroup:
                eff_ingroup = fallback_ingroup
            if not eff_archs:
                eff_archs = (arch_code,)
        else:
            if not eff_ingroup and is_explicit_match and dominant_active_ingroup:
                eff_ingroup = dominant_active_ingroup
            if not eff_archs and is_explicit_match:
                eff_archs = (arch_code,)

        if not eff_ingroup or eff_ingroup.startswith("simd_c_api.deprecated"):
            continue
        if arch_code not in eff_archs:
            continue

        profile_id = cs.resolve_profile_for_ingroup(eff_ingroup, schema) or "sys_config"
        prof = profiles_spec.get(profile_id) or {}
        domains = prof.get("domains") or ["Core"]
        domain = str(domains[0])

        if decl.comment_span:
            c_start, c_end = decl.comment_span
            comment_text = rendered[c_start:c_end]
        else:
            comment_text = None
        parsed_doc = parse_doxygen_block(comment_text)
        fields = parsed_doc["fields"]

        start_char = decl.comment_span[0] if decl.comment_span else decl.decl_start
        end_char = max(start_char, decl.decl_end - 1)
        start_line = _char_to_line(line_offsets, start_char)
        end_line = _char_to_line(line_offsets, end_char)

        sig = decl.signature or (f"#define {decl.name}(...)" if decl.kind == "macro" else decl.name)
        oid = decl.override_id
        if not oid:
            if decl.kind == "macro":
                oid = f"macro::{decl.name}"
            else:
                digest = hashlib.sha1(f"{rel}|{sig}".encode()).hexdigest()[:10]
                oid = f"sig::{decl.name}::{digest}"
        if oid in seen_oids:
            suffix = hashlib.sha1(f"{rel}|{sig}|{start_line}".encode()).hexdigest()[:8]
            oid = f"{oid}::{suffix}"
        seen_oids.add(oid)

        local_annotated = (
            1 if (is_explicit_match or any(k in fields for k in L2_FIELDS) or bool(parsed_doc["return_desc"])) else 0
        )

        rec = {
            "override_id": oid,
            "api_name": decl.name,
            "kind": decl.kind,
            "header_relpath": rel,
            "ingroup": eff_ingroup,
            "profile_id": profile_id,
            "domain": domain,
            "archs_json": json.dumps(list(eff_archs), ensure_ascii=False),
            "signature": sig,
            "return_type": decl.return_type or "",
            "arity": len(decl.param_types),
            "src_dtype": decl.src_dtype or "",
            "dst_dtype": decl.dst_dtype or "",
            "start_line": start_line,
            "end_line": end_line,
            "read_offset": max(0, start_line - 1),
            "read_limit": max(1, end_line - start_line + 1),
            "brief": parsed_doc["brief"],
            "params_json": json.dumps(parsed_doc["params"], ensure_ascii=False),
            "params_text": " ".join(f"{p['name']} {p['description']}".strip() for p in parsed_doc["params"]).strip(),
            "return_desc": parsed_doc["return_desc"],
            "pipeline": fields.get("pipeline", ""),
            "vf_pipeline": fields.get("vf_pipeline", ""),
            "max_ulp": fields.get("max_ulp", ""),
            "rounding": fields.get("rounding", ""),
            "math_model": fields.get("math_model", ""),
            "num_mode": fields.get("num_mode", ""),
            "alignment": fields.get("alignment", ""),
            "overlap": fields.get("overlap", ""),
            "layout": fields.get("layout", ""),
            "sync": fields.get("sync", ""),
            "paired_api": fields.get("paired_api", ""),
            "boundary": fields.get("boundary", ""),
            "alt_impl": fields.get("alt_impl", ""),
            "call_scope": fields.get("call_scope", ""),
            "rule_ref": f"rule.md#{profile_id}",
            "local_annotated": local_annotated,
        }
        rec["search_terms"] = _build_search_terms(rec)
        records.append(rec)

    return records, total_lines


def _rebuild_derived_tables_and_catalog(
    conn: sqlite3.Connection,
    *,
    schema: dict[str, Any],
    group_contracts: list[dict[str, Any]],
    index_dir: Path,
    arch: str,
    sdk_git_rev: str | None,
    fingerprint: dict[str, str],
) -> dict[str, Any]:
    """Recompute L1 profiles/groups, L3 symbols, catalog.json, catalog.md, and manifest.json."""
    profiles_spec = schema["profiles"]

    # 1. Populate L1 profiles
    conn.execute("DELETE FROM profiles")
    pillar_by_profile: dict[str, str] = {}
    for pillar_id, _, pids in PILLAR_META:
        for pid in pids:
            pillar_by_profile[pid] = pillar_id

    for pid, pspec in profiles_spec.items():
        domains = pspec.get("domains") or ["Core"]
        conn.execute(
            """
            INSERT INTO profiles (profile_id, pillar, domain, required_fields_json, ingroups_json, rule_anchor, summary)
            VALUES (?, ?, ?, ?, ?, ?, ?)
            """,
            (
                pid,
                pillar_by_profile.get(pid, "other"),
                str(domains[0]),
                json.dumps(pspec.get("required_fields") or [], ensure_ascii=False),
                json.dumps(pspec.get("ingroups") or [], ensure_ascii=False),
                f"rule.md#{pid}",
                str(pspec.get("description") or pspec.get("summary") or ""),
            ),
        )

    # 2. Populate L1 groups
    conn.execute("DELETE FROM groups")
    contract_by_ig: dict[str, dict[str, Any]] = {}
    for g in group_contracts:
        ig = g.get("group_id")
        if ig:
            contract_by_ig[ig] = g

    seen_igs = {row[0] for row in conn.execute("SELECT DISTINCT ingroup FROM overloads").fetchall()} | set(
        contract_by_ig.keys()
    )

    for ig in sorted(seen_igs):
        pid = cs.resolve_profile_for_ingroup(ig, schema) or "sys_config"
        prof = profiles_spec.get(pid) or {}
        domain = str((prof.get("domains") or ["Core"])[0])
        grec = contract_by_ig.get(ig) or {}
        qualifier = str(grec.get("qualifier") or ("__simd_callee__" if domain == "VF" else "__aicore__"))
        conn.execute(
            """
            INSERT INTO groups (ingroup, profile_id, domain, qualifier, contract_json)
            VALUES (?, ?, ?, ?, ?)
            """,
            (ig, pid, domain, qualifier, json.dumps(grec.get("fields") or {}, ensure_ascii=False)),
        )

    # 3. Rebuild L3 symbols keyed by (api_name, profile_id) from L4 overloads
    conn.execute("DELETE FROM symbols")
    rows = conn.execute(
        """
        SELECT api_name, kind, header_relpath, ingroup, profile_id, domain,
               archs_json, src_dtype, dst_dtype, arity, pipeline, vf_pipeline, num_mode, paired_api, brief
        FROM overloads
        ORDER BY api_name, profile_id, header_relpath, start_line
        """
    ).fetchall()

    sym_agg: dict[tuple[str, str], dict[str, Any]] = {}
    for row in rows:
        (
            api_name,
            kind,
            header_relpath,
            ingroup,
            profile_id,
            domain,
            archs_json,
            src_dtype,
            dst_dtype,
            arity,
            pipeline,
            vf_pipeline,
            num_mode,
            paired_api,
            brief,
        ) = row
        skey = (api_name, profile_id)
        item = sym_agg.get(skey)
        if item is None:
            item = {
                "api_name": api_name,
                "kind": kind,
                "header_relpath": header_relpath,
                "ingroup": ingroup,
                "profile_id": profile_id,
                "domain": domain,
                "overload_count": 0,
                "archs": set(),
                "src_dtypes": set(),
                "dst_dtypes": set(),
                "arities": set(),
                "pipelines": set(),
                "vf_pipelines": set(),
                "num_modes": [],
                "paired_apis": [],
                "brief_sample": brief,
            }
            sym_agg[skey] = item
        item["overload_count"] += 1
        item["archs"].update(json.loads(archs_json))
        if src_dtype:
            item["src_dtypes"].add(src_dtype)
        if dst_dtype:
            item["dst_dtypes"].add(dst_dtype)
        item["arities"].add(arity)
        if pipeline:
            item["pipelines"].add(pipeline.split()[0].rstrip("(,.;"))
        if vf_pipeline:
            item["vf_pipelines"].add(vf_pipeline.split()[0].rstrip("(,.;"))
        if num_mode and not num_mode.lower().startswith("none"):
            if num_mode not in item["num_modes"] and len(item["num_modes"]) < 2:
                item["num_modes"].append(num_mode)
        if paired_api and not paired_api.lower().startswith("none"):
            if paired_api not in item["paired_apis"] and len(item["paired_apis"]) < 2:
                item["paired_apis"].append(paired_api)
        if not item["brief_sample"] and brief:
            item["brief_sample"] = brief

    for skey in sorted(sym_agg):
        it = sym_agg[skey]
        num_mode_summary = "; ".join(it["num_modes"])
        paired_api_summary = "; ".join(it["paired_apis"])
        conn.execute(
            """
            INSERT INTO symbols (
                api_name, profile_id, kind, header_relpath, ingroup, domain,
                overload_count, archs_json, src_dtypes_json, dst_dtypes_json,
                arities_json, pipelines_json, vf_pipelines_json,
                has_num_mode, num_mode_summary, has_paired_api, paired_api_summary, brief_sample
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
            """,
            (
                it["api_name"],
                it["profile_id"],
                it["kind"],
                it["header_relpath"],
                it["ingroup"],
                it["domain"],
                it["overload_count"],
                json.dumps(sorted(it["archs"]), ensure_ascii=False),
                json.dumps(sorted(it["src_dtypes"]), ensure_ascii=False),
                json.dumps(sorted(it["dst_dtypes"]), ensure_ascii=False),
                json.dumps(sorted(it["arities"]), ensure_ascii=False),
                json.dumps(sorted(it["pipelines"]), ensure_ascii=False),
                json.dumps(sorted(it["vf_pipelines"]), ensure_ascii=False),
                1 if num_mode_summary else 0,
                num_mode_summary,
                1 if paired_api_summary else 0,
                paired_api_summary,
                it["brief_sample"],
            ),
        )

    # 4. Build lightweight catalog.json & catalog.md
    headers_rows = conn.execute(
        """
        SELECT header_relpath, raw_sha256, injected_lines, api_count, symbol_count, profiles_json, ingroups_json
        FROM headers
        ORDER BY header_relpath
        """
    ).fetchall()
    active_headers = [
        {
            "header": r[0],
            "sha256": r[1],
            "lines": r[2],
            "overloads": r[3],
            "symbols": r[4],
            "profiles": json.loads(r[5]),
            "ingroups": json.loads(r[6]),
        }
        for r in headers_rows
        if r[3] > 0
    ]

    profile_catalog: list[dict[str, Any]] = []
    symbols_by_profile: dict[str, list[dict[str, Any]]] = {}
    for skey in sorted(sym_agg):
        it = sym_agg[skey]
        symbols_by_profile.setdefault(it["profile_id"], []).append(
            {
                "api": it["api_name"],
                "kind": it["kind"],
                "header": it["header_relpath"],
                "overloads": it["overload_count"],
                "dtypes": sorted(it["src_dtypes"] | it["dst_dtypes"]),
                "arities": sorted(it["arities"]),
                "pipelines": sorted(it["pipelines"]),
                "vf_pipelines": sorted(it["vf_pipelines"]),
                "has_num_mode": bool(it["num_modes"]),
                "has_paired_api": bool(it["paired_apis"]),
            }
        )

    distinct_symbol_names = len({api for api, _ in sym_agg})

    for pillar_id, pillar_title, pids in PILLAR_META:
        for pid in pids:
            pspec = profiles_spec[pid]
            syms = symbols_by_profile.get(pid, [])
            hdrs = sorted({s["header"] for s in syms})
            profile_catalog.append(
                {
                    "profile": pid,
                    "pillar": pillar_id,
                    "pillar_title": pillar_title,
                    "domain": str((pspec.get("domains") or ["Core"])[0]),
                    "required_fields": list(pspec.get("required_fields") or []),
                    "rule_ref": f"rule.md#{pid}",
                    "summary": str(pspec.get("description") or pspec.get("summary") or ""),
                    "headers": hdrs,
                    "symbol_count": len(syms),
                    "overload_count": sum(s["overloads"] for s in syms),
                    "symbols": syms,
                }
            )

    total_funcs = conn.execute("SELECT COUNT(*) FROM overloads WHERE kind='function'").fetchone()[0]
    total_macros = conn.execute("SELECT COUNT(*) FROM overloads WHERE kind='macro'").fetchone()[0]
    total_groups = conn.execute("SELECT COUNT(DISTINCT ingroup) FROM overloads").fetchone()[0]
    total_annotated = conn.execute("SELECT COUNT(*) FROM overloads WHERE local_annotated=1").fetchone()[0]

    catalog_data = {
        "index_schema_version": INDEX_SCHEMA_VERSION,
        "architecture": arch,
        "sdk_git_rev": sdk_git_rev,
        "counts": {
            "headers_scanned": len(headers_rows),
            "headers_with_apis": len(active_headers),
            "profiles": len(profile_catalog),
            "groups": total_groups,
            "symbols": distinct_symbol_names,
            "profile_symbol_entries": len(sym_agg),
            "function_overloads": total_funcs,
            "macros": total_macros,
            "total_declarations": total_funcs + total_macros,
            "locally_annotated_declarations": total_annotated,
        },
        "profiles": profile_catalog,
        "headers": active_headers,
    }
    (index_dir / "catalog.json").write_text(
        json.dumps(catalog_data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n"
    )

    md_lines = [
        f"# Ascend C API 头文件注释目录索引（`{arch}` · Schema v1）",
        "",
        (
            f"- **规模**：`{len(active_headers)}/{len(headers_rows)}` 有效头文件 · "
            f"`{len(profile_catalog)}` 类纯执行域 · `{total_groups}` 分组 · "
            f"`{distinct_symbol_names}` 符号 · `{total_funcs}` 函数重载 + `{total_macros}` 公开宏"
            f"（共 `{total_funcs + total_macros}` 条）"
        ),
        (
            "- **真源**：`.asc_harness/modules/apis/comments/rule.md` + `schema.json` + "
            f"`include/c_api/**/*.h`（`sdk_git_rev={sdk_git_rev or 'directory'}`）"
        ),
        "",
    ]
    for pillar_id, pillar_title, _ in PILLAR_META:
        md_lines.append(f"## {pillar_title}")
        md_lines.append("")
        for entry in profile_catalog:
            if entry["pillar"] != pillar_id:
                continue
            fields_str = ", ".join(f"`@{f}`" for f in entry["required_fields"]) or "*(纯 L0)*"
            md_lines.append(
                f"### `{entry['profile']}` (`{entry['domain']}` · "
                f"{entry['symbol_count']} 符号 / {entry['overload_count']} 重载)"
            )
            md_lines.append(f"- 扩展字段：{fields_str} · 常驻规则：`{entry['rule_ref']}`")
            if entry["headers"]:
                md_lines.append("- 头文件：" + ", ".join(f"`{h}`" for h in entry["headers"]))
            if entry["symbols"]:
                sym_preview = ", ".join(f"`{s['api']}`({s['overloads']})" for s in entry["symbols"])
                md_lines.append(f"- 符号族：{sym_preview}")
            md_lines.append("")

    (index_dir / "catalog.md").write_text("\n".join(md_lines) + "\n", encoding="utf-8", newline="\n")

    manifest = {
        **fingerprint,
        "sdk_git_rev": sdk_git_rev,
        "counts": catalog_data["counts"],
        "files": {"sqlite": "overloads.sqlite", "catalog_json": "catalog.json", "catalog_md": "catalog.md"},
    }
    (index_dir / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n"
    )
    return manifest


def build_index(
    sdk_root: str | Path,
    *,
    arch: str = "dav-3510",
    index_dir: str | Path | None = None,
    comment_mode: str = "upstream_plus_local",
    force: bool = False,
) -> dict[str, Any]:
    """Build or incrementally refresh the 4-level C API header-comment index."""
    t0 = time.monotonic()
    sdk_path = Path(sdk_root).resolve(strict=True)
    capi_root = sdk_path / "include" / "c_api"
    if not capi_root.is_dir():
        raise ValueError(f"SDK root has no include/c_api directory: {sdk_path}")

    out_dir = Path(index_dir).expanduser().resolve() if index_dir else default_index_dir(arch, sdk_path)
    out_dir.mkdir(parents=True, exist_ok=True)
    db_path = out_dir / "overloads.sqlite"

    header_paths = sorted(capi_root.rglob("*.h"))
    raw_by_path = {hpath: hpath.read_bytes() for hpath in header_paths}
    allow_legacy_fallback = not any(b"@override_id" in raw for raw in raw_by_path.values())

    schema = cs.load_schema()
    bundle, comment_mode = _load_optional_bundle(arch, comment_mode)
    group_contracts = _load_group_contracts(arch)
    fingerprint = _compute_global_fingerprint(
        arch=arch, comment_mode=comment_mode, bundle=bundle, allow_legacy_fallback=allow_legacy_fallback
    )
    arch_code = fingerprint["arch_code"]
    sdk_git_rev = _git_head_rev(sdk_path)

    conn = sqlite3.connect(str(db_path))
    try:
        use_fts5 = _fts5_available(conn)
        _init_db(conn, use_fts5)
        prev_meta = _read_meta(conn)
        global_changed = force or any(prev_meta.get(k) != v for k, v in fingerprint.items())

        if global_changed:
            conn.execute("DROP TABLE IF EXISTS symbols")
            conn.execute("DROP TABLE IF EXISTS overloads")
            conn.execute("DROP TABLE IF EXISTS headers")
            conn.execute("DROP TABLE IF EXISTS profiles")
            conn.execute("DROP TABLE IF EXISTS groups")
            if use_fts5:
                conn.execute("DROP TABLE IF EXISTS overloads_fts")
            _init_db(conn, use_fts5)

        prev_hashes = dict(conn.execute("SELECT header_relpath, raw_sha256 FROM headers").fetchall())

        current_rels: set[str] = set()
        reindexed = 0
        reused = 0
        deleted = 0

        for hpath in header_paths:
            rel = hpath.relative_to(sdk_path).as_posix()
            current_rels.add(rel)
            raw_bytes = raw_by_path[hpath]
            raw_sha = _sha256_bytes(raw_bytes)
            if not global_changed and prev_hashes.get(rel) == raw_sha:
                reused += 1
                continue

            raw_text = raw_bytes.decode("utf-8", errors="replace")
            records, total_lines = _extract_header_records(
                rel=rel,
                raw_text=raw_text,
                bundle=bundle,
                schema=schema,
                arch_code=arch_code,
                comment_mode=comment_mode,
                allow_legacy_fallback=allow_legacy_fallback,
            )

            if use_fts5:
                conn.execute(
                    "DELETE FROM overloads_fts WHERE override_id IN "
                    "(SELECT override_id FROM overloads WHERE header_relpath = ?)",
                    (rel,),
                )
            conn.execute("DELETE FROM overloads WHERE header_relpath = ?", (rel,))
            conn.execute("DELETE FROM headers WHERE header_relpath = ?", (rel,))

            for rec in records:
                conn.execute(
                    """
                    INSERT INTO overloads (
                        override_id, api_name, kind, header_relpath, ingroup, profile_id, domain,
                        archs_json, signature, return_type, arity, src_dtype, dst_dtype,
                        start_line, end_line, read_offset, read_limit, brief, params_json, return_desc,
                        pipeline, vf_pipeline, max_ulp, rounding, math_model, num_mode, alignment, overlap,
                        layout, sync, paired_api, boundary, alt_impl, call_scope, rule_ref, local_annotated
                    ) VALUES (
                        :override_id, :api_name, :kind, :header_relpath, :ingroup, :profile_id, :domain,
                        :archs_json, :signature, :return_type, :arity, :src_dtype, :dst_dtype,
                        :start_line, :end_line, :read_offset, :read_limit, :brief, :params_json, :return_desc,
                        :pipeline, :vf_pipeline, :max_ulp, :rounding, :math_model, :num_mode, :alignment, :overlap,
                        :layout, :sync, :paired_api, :boundary, :alt_impl, :call_scope, :rule_ref, :local_annotated
                    )
                    """,
                    rec,
                )
                if use_fts5:
                    conn.execute(
                        """
                        INSERT INTO overloads_fts (
                            override_id, api_name, profile_id, domain, signature, brief, params_text,
                            return_desc, pipeline, vf_pipeline, alignment, overlap, layout, sync,
                            num_mode, paired_api, boundary, alt_impl, call_scope, math_model, rounding, max_ulp,
                            search_terms
                        ) VALUES (
                            :override_id, :api_name, :profile_id, :domain, :signature, :brief, :params_text,
                            :return_desc, :pipeline, :vf_pipeline, :alignment, :overlap, :layout, :sync,
                            :num_mode, :paired_api, :boundary, :alt_impl, :call_scope, :math_model, :rounding, :max_ulp,
                            :search_terms
                        )
                        """,
                        rec,
                    )

            profs = sorted({r["profile_id"] for r in records})
            igs = sorted({r["ingroup"] for r in records})
            syms = sorted({r["api_name"] for r in records})
            conn.execute(
                """
                INSERT INTO headers (
                    header_relpath, raw_sha256, injected_lines, api_count,
                    symbol_count, profiles_json, ingroups_json
                )
                VALUES (?, ?, ?, ?, ?, ?, ?)
                """,
                (
                    rel,
                    raw_sha,
                    total_lines,
                    len(records),
                    len(syms),
                    json.dumps(profs, ensure_ascii=False),
                    json.dumps(igs, ensure_ascii=False),
                ),
            )
            reindexed += 1

        # Remove headers deleted upstream
        for stale_rel in sorted(set(prev_hashes) - current_rels):
            if use_fts5:
                conn.execute(
                    "DELETE FROM overloads_fts WHERE override_id IN "
                    "(SELECT override_id FROM overloads WHERE header_relpath = ?)",
                    (stale_rel,),
                )
            conn.execute("DELETE FROM overloads WHERE header_relpath = ?", (stale_rel,))
            conn.execute("DELETE FROM headers WHERE header_relpath = ?", (stale_rel,))
            deleted += 1

        changed_any = global_changed or reindexed > 0 or deleted > 0 or not (out_dir / "manifest.json").is_file()
        if changed_any:
            for k, v in {**fingerprint, "sdk_git_rev": sdk_git_rev or "", "fts5": "1" if use_fts5 else "0"}.items():
                conn.execute("INSERT OR REPLACE INTO meta (key, value) VALUES (?, ?)", (k, v))
            manifest = _rebuild_derived_tables_and_catalog(
                conn,
                schema=schema,
                group_contracts=group_contracts,
                index_dir=out_dir,
                arch=arch,
                sdk_git_rev=sdk_git_rev,
                fingerprint=fingerprint,
            )
        else:
            manifest = json.loads((out_dir / "manifest.json").read_text(encoding="utf-8"))

        conn.commit()
    finally:
        conn.close()

    elapsed_ms = round((time.monotonic() - t0) * 1000.0, 1)
    return {
        "status": "rebuilt" if global_changed else ("incremental" if (reindexed or deleted) else "up_to_date"),
        "index_dir": str(out_dir),
        "sqlite_path": str(db_path),
        "sqlite_bytes": db_path.stat().st_size if db_path.is_file() else 0,
        "fts5_enabled": use_fts5,
        "headers_reindexed": reindexed,
        "headers_reused": reused,
        "headers_deleted": deleted,
        "elapsed_ms": elapsed_ms,
        "counts": manifest["counts"],
        "sdk_git_rev": sdk_git_rev,
    }


def index_status(
    sdk_root: str | Path,
    *,
    arch: str = "dav-3510",
    index_dir: str | Path | None = None,
    comment_mode: str = "upstream_plus_local",
) -> dict[str, Any]:
    sdk_path = Path(sdk_root).resolve(strict=True)
    out_dir = Path(index_dir).expanduser().resolve() if index_dir else default_index_dir(arch, sdk_path)
    db_path = out_dir / "overloads.sqlite"
    manifest_path = out_dir / "manifest.json"
    if not db_path.is_file() or not manifest_path.is_file():
        return {"status": "missing", "index_dir": str(out_dir), "stale_headers": []}

    capi_root = sdk_path / "include" / "c_api"
    header_paths = sorted(capi_root.rglob("*.h")) if capi_root.is_dir() else []
    raw_by_path = {hpath: hpath.read_bytes() for hpath in header_paths}
    allow_legacy_fallback = not any(b"@override_id" in raw for raw in raw_by_path.values())

    bundle, comment_mode = _load_optional_bundle(arch, comment_mode)
    fingerprint = _compute_global_fingerprint(
        arch=arch, comment_mode=comment_mode, bundle=bundle, allow_legacy_fallback=allow_legacy_fallback
    )
    conn = _connect_readonly(db_path)
    try:
        meta = _read_meta(conn)
        global_stale = [k for k, v in fingerprint.items() if meta.get(k) != v]
        prev_hashes = dict(conn.execute("SELECT header_relpath, raw_sha256 FROM headers").fetchall())
    finally:
        conn.close()

    stale_headers: list[str] = []
    current_rels: set[str] = set()
    for hpath in header_paths:
        rel = hpath.relative_to(sdk_path).as_posix()
        current_rels.add(rel)
        if prev_hashes.get(rel) != _sha256_bytes(raw_by_path[hpath]):
            stale_headers.append(rel)
    deleted_headers = sorted(set(prev_hashes) - current_rels)

    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    is_fresh = not global_stale and not stale_headers and not deleted_headers
    return {
        "status": "up_to_date" if is_fresh else "stale",
        "index_dir": str(out_dir),
        "global_stale_keys": global_stale,
        "stale_headers": stale_headers,
        "deleted_headers": deleted_headers,
        "counts": manifest.get("counts") or {},
    }


def ensure_index(
    sdk_root: str | Path,
    *,
    arch: str = "dav-3510",
    index_dir: str | Path | None = None,
    comment_mode: str = "upstream_plus_local",
) -> Path:
    """Ensure the index exists and is incrementally fresh; reuse read-only when up to date."""
    status = index_status(sdk_root, arch=arch, index_dir=index_dir, comment_mode=comment_mode)
    if status.get("status") == "up_to_date":
        return Path(status["index_dir"])
    try:
        info = build_index(sdk_root, arch=arch, index_dir=index_dir, comment_mode=comment_mode, force=False)
        return Path(info["index_dir"])
    except (OSError, sqlite3.OperationalError):
        existing = Path(status["index_dir"])
        if (existing / "overloads.sqlite").is_file():
            print(f"header_index: cache dir {existing} is read-only; reusing existing index.", file=sys.stderr)
            return existing
        raise


def _row_to_overload_dict(row: sqlite3.Row) -> dict[str, Any]:
    fields = {k: row[k] for k in L2_FIELDS if row[k]}
    return {
        "override_id": row["override_id"],
        "api_name": row["api_name"],
        "kind": row["kind"],
        "profile": row["profile_id"],
        "domain": row["domain"],
        "ingroup": row["ingroup"],
        "archs": json.loads(row["archs_json"]),
        "header": row["header_relpath"],
        "location": f"{row['header_relpath']}:{row['start_line']}-{row['end_line']}",
        "start_line": row["start_line"],
        "end_line": row["end_line"],
        "read_offset": row["read_offset"],
        "read_limit": row["read_limit"],
        "signature": row["signature"],
        "return_type": row["return_type"],
        "arity": row["arity"],
        "src_dtype": row["src_dtype"] or None,
        "dst_dtype": row["dst_dtype"] or None,
        "brief": row["brief"],
        "params": json.loads(row["params_json"]),
        "return": row["return_desc"] or None,
        "fields": fields,
        "rule_ref": row["rule_ref"],
        "local_annotated": bool(row["local_annotated"]),
    }


def _query_token_groups(query: str, *, expand_synonyms: bool = False) -> list[list[str]]:
    """Extract normalized token groups (each group = [primary, *synonyms]) for strict/relaxed search."""
    raw_tokens = re.findall(r"[A-Za-z0-9_]+", query)
    if not raw_tokens:
        return []
    filtered = [tok for tok in raw_tokens if tok.lower() not in _QUERY_STOPWORDS]
    tokens = filtered if filtered else raw_tokens

    groups: list[list[str]] = []
    seen_primary: set[str] = set()
    for tok in tokens:
        low = tok.lower()
        if low in seen_primary:
            continue
        seen_primary.add(low)
        group = [tok]
        if expand_synonyms:
            for syn in _QUERY_TERM_SYNONYMS.get(low, ()):
                if syn not in group:
                    group.append(syn)
        groups.append(group)
    return groups


def _fts_clause_for_token(tok: str) -> str:
    if "_" in tok:
        subparts = [p for p in tok.split("_") if p]
        if not subparts:
            return ""
        phrase = " ".join(subparts)
        return f'"{phrase}"*' if len(subparts[-1]) >= 3 else f'"{phrase}"'
    camel_parts = _split_camel(tok)
    if len(camel_parts) > 1:
        phrase = " ".join(camel_parts)
        whole_clause = f'"{tok}"*' if len(tok) >= 3 else f'"{tok}"'
        split_clause = f'"{phrase}"*' if len(camel_parts[-1]) >= 3 else f'"{phrase}"'
        return f"({whole_clause} OR {split_clause})"
    return f'"{tok}"*' if len(tok) >= 3 else f'"{tok}"'


def _sanitize_fts_query(query: str, *, operator: str = "AND", expand_synonyms: bool = False) -> str:
    """Build an FTS5 MATCH expression supporting underscore, camelCase, subword, and optional OR/synonym recall."""
    groups = _query_token_groups(query, expand_synonyms=expand_synonyms)
    if not groups:
        return ""
    clauses: list[str] = []
    for grp in groups:
        sub_clauses = [c for c in (_fts_clause_for_token(t) for t in grp) if c]
        if not sub_clauses:
            continue
        clauses.append(sub_clauses[0] if len(sub_clauses) == 1 else "(" + " OR ".join(sub_clauses) + ")")
    return f" {operator} ".join(clauses)


def _rank_and_diversify_relaxed_rows(
    rows: list[sqlite3.Row], token_groups: list[list[str]], *, limit: int
) -> list[sqlite3.Row]:
    """Rank relaxed candidates by API-name token hits + distinct query-term coverage, diversifying api_name."""
    if not rows:
        return []
    scored: list[tuple[int, int, int, sqlite3.Row]] = []
    for idx, row in enumerate(rows):
        api_low = (row["api_name"] or "").lower()
        oid_low = (row["override_id"] or "").lower()
        api_tokens = set(_expand_identifier_tokens(api_low))
        haystack = " ".join(
            (
                oid_low,
                api_low,
                (row["header_relpath"] or "").lower(),
                (row["profile_id"] or "").lower(),
                (row["signature"] or "").lower(),
                (row["brief"] or "").lower(),
                (row["params_json"] or "").lower(),
                (row["rounding"] or "").lower(),
                (row["sync"] or "").lower(),
                (row["alignment"] or "").lower(),
            )
        )
        matched_groups = 0
        api_action_hits = 0
        api_dtype_hits = 0
        for grp in token_groups:
            group_matched = False
            group_in_api = False
            is_dtype_group = any(term.lower() in _DTYPE_ALIAS_TO_CANONICAL for term in grp)
            for term in grp:
                tl = term.lower()
                if tl in haystack:
                    group_matched = True
                if tl == oid_low or tl in api_tokens or (len(tl) >= 3 and any(t.startswith(tl) for t in api_tokens)):
                    group_in_api = True
            if group_matched:
                matched_groups += 1
            if group_in_api:
                if is_dtype_group:
                    api_dtype_hits += 1
                else:
                    api_action_hits += 1
        # Prioritize operation/action symbol hits over dtype-name hits so queries like
        # "load store float half bfloat16 int8" surface load/store APIs above half2bfloat16 casts.
        composite = api_action_hits * 5 + api_dtype_hits * 1 + matched_groups * 2 + (1 if row["local_annotated"] else 0)
        scored.append((-composite, -matched_groups, idx, row))
    scored.sort(key=lambda item: (item[0], item[1], item[2]))

    # Diversify across distinct api_name first so multi-intent queries surface multiple candidate APIs.
    picked: list[sqlite3.Row] = []
    overflow: list[sqlite3.Row] = []
    seen_apis: set[str] = set()
    for _, _, _, row in scored:
        api_name = row["api_name"]
        if api_name not in seen_apis:
            seen_apis.add(api_name)
            picked.append(row)
            if len(picked) >= limit:
                return picked
        else:
            overflow.append(row)
    for row in overflow:
        if len(picked) >= limit:
            break
        picked.append(row)
    return picked


_FTS_BM25_WEIGHTS = (
    "0.0, 12.0, 2.0, 1.0, 4.0, 3.0, 2.0, 2.0, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 2.0, 2.0, 1.5, 1.5, 1.5, 1.5, 1.0"
)


def search_index(
    index_dir: str | Path,
    *,
    query: str | None = None,
    api: str | None = None,
    profile: str | None = None,
    domain: str | None = None,
    dtype: str | None = None,
    pipeline: str | None = None,
    vf_pipeline: str | None = None,
    num_mode: str | None = None,
    paired_api: str | None = None,
    call_scope: str | None = None,
    header: str | None = None,
    arity: int | None = None,
    limit: int = 20,
) -> dict[str, Any]:
    """Run combined SQL structured filtering and two-stage (strict AND -> relaxed OR/BM25) search."""
    profile = validate_profile(profile)
    domain = validate_domain(domain)
    db_path = Path(index_dir).expanduser().resolve() / "overloads.sqlite"
    if not db_path.is_file():
        raise ValueError(f"header index not found at {db_path}; run build first")

    conn = _connect_readonly(db_path)
    conn.row_factory = sqlite3.Row
    try:
        meta = _read_meta(conn)
        use_fts5 = meta.get("fts5") == "1"

        where: list[str] = []
        params: list[Any] = []

        if api:
            if "*" in api:
                where.append("o.api_name LIKE ?")
                params.append(api.replace("*", "%"))
            else:
                where.append("o.api_name = ?")
                params.append(api)
        if profile:
            where.append("o.profile_id = ?")
            params.append(profile)
        if domain:
            where.append("LOWER(o.domain) = LOWER(?)")
            params.append(domain)
        if dtype:
            d_sql, d_params = _dtype_sql_filter(dtype, "o.")
            where.append(d_sql)
            params.extend(d_params)
        if pipeline:
            where.append("LOWER(o.pipeline) LIKE LOWER(?)")
            params.append(f"%{pipeline}%")
        if vf_pipeline:
            where.append("LOWER(o.vf_pipeline) LIKE LOWER(?)")
            params.append(f"%{vf_pipeline}%")
        if num_mode:
            where.append("LOWER(o.num_mode) LIKE LOWER(?)")
            params.append(f"%{num_mode}%")
        if paired_api:
            where.append("LOWER(o.paired_api) LIKE LOWER(?)")
            params.append(f"%{paired_api}%")
        if call_scope:
            where.append("LOWER(o.call_scope) LIKE LOWER(?)")
            params.append(f"%{call_scope}%")
        if header:
            where.append("o.header_relpath LIKE ?")
            params.append(f"%{header}%")
        if arity is not None:
            where.append("o.arity = ?")
            params.append(int(arity))

        capped_limit = max(1, min(limit, 200))
        fetch_limit = max(capped_limit * 4, 80) if dtype else capped_limit
        relaxed_match = False
        match_mode = "filter_only"

        def _post_filter_dtype(raw_rows: list[sqlite3.Row]) -> list[sqlite3.Row]:
            if not dtype:
                return raw_rows
            return [r for r in raw_rows if _dtype_matches_row(r, dtype)]

        fts_strict = _sanitize_fts_query(query, operator="AND", expand_synonyms=False) if query else ""
        if fts_strict and use_fts5:
            q_clean = (query or "").strip().lower()
            where_sql = (" AND " + " AND ".join(where)) if where else ""
            sql = (
                "SELECT o.* FROM overloads_fts f "
                "JOIN overloads o ON o.override_id = f.override_id "
                f"WHERE overloads_fts MATCH ?{where_sql} "
                "ORDER BY "
                "  CASE "
                "    WHEN LOWER(o.override_id) = ? THEN 0 "
                "    WHEN LOWER(o.api_name) = ? OR LOWER(o.api_name) = ('asc_' || ?) THEN 1 "
                "    WHEN LOWER(o.api_name) LIKE ('asc_' || ? || '_%') OR LOWER(o.api_name) LIKE ('%_' || ?) THEN 2 "
                "    ELSE 3 "
                "  END, "
                f"  (bm25(overloads_fts, {_FTS_BM25_WEIGHTS})"
                " - CASE WHEN o.local_annotated = 1 THEN 6.0 ELSE 0.0 END"
                " - CASE WHEN LOWER(o.api_name) LIKE '%_rn' THEN 0.5"
                "        WHEN LOWER(o.api_name) LIKE '%_rn_sat' OR LOWER(o.api_name) LIKE '%_ro' THEN 0.25"
                "        ELSE 0.0 END), "
                "  o.local_annotated DESC, o.api_name, o.start_line "
                "LIMIT ?"
            )

            def _run_fts(expr: str, row_cap: int) -> list[sqlite3.Row]:
                raw_rows = conn.execute(
                    sql, [expr, *params, q_clean, q_clean, q_clean, q_clean, q_clean, row_cap]
                ).fetchall()
                return _post_filter_dtype(raw_rows)

            match_mode = "strict_and"
            rows = _run_fts(fts_strict, fetch_limit)[:capped_limit]
            if not rows:
                fts_syn_and = _sanitize_fts_query(query or "", operator="AND", expand_synonyms=True)
                if fts_syn_and and fts_syn_and != fts_strict:
                    syn_candidates = _run_fts(fts_syn_and, max(fetch_limit, 40))
                    if syn_candidates:
                        token_groups = _query_token_groups(query or "", expand_synonyms=True)
                        rows = _rank_and_diversify_relaxed_rows(syn_candidates, token_groups, limit=capped_limit)
                        relaxed_match = True
                        match_mode = "relaxed_synonym_and"
            if not rows:
                token_groups = _query_token_groups(query or "", expand_synonyms=True)
                fts_relaxed = _sanitize_fts_query(query or "", operator="OR", expand_synonyms=True)
                if fts_relaxed and (len(token_groups) > 1 or fts_relaxed != fts_strict):
                    candidate_cap = max(capped_limit * 8, 120)
                    candidates = _run_fts(fts_relaxed, candidate_cap)
                    if candidates:
                        rows = _rank_and_diversify_relaxed_rows(candidates, token_groups, limit=capped_limit)
                        relaxed_match = True
                        match_mode = "relaxed_or"
        else:

            def _run_like(token_groups: list[list[str]], *, relaxed_or: bool, row_cap: int) -> list[sqlite3.Row]:
                w = list(where)
                p = list(params)
                if token_groups:
                    group_sqls: list[str] = []
                    for grp in token_groups:
                        term_sqls: list[str] = []
                        for term in grp:
                            like = f"%{term}%"
                            term_sqls.append(
                                "(o.override_id LIKE ? OR o.api_name LIKE ? OR o.signature LIKE ? OR o.brief LIKE ? "
                                "OR o.params_json LIKE ? OR o.return_desc LIKE ? OR o.vf_pipeline LIKE ? "
                                "OR o.rounding LIKE ? OR o.sync LIKE ? OR o.num_mode LIKE ? OR o.paired_api LIKE ? "
                                "OR o.call_scope LIKE ? OR o.boundary LIKE ? OR o.alt_impl LIKE ? "
                                "OR o.alignment LIKE ?)"
                            )
                            p.extend([like] * 15)
                        group_sqls.append("(" + " OR ".join(term_sqls) + ")")
                    joiner = " OR " if relaxed_or else " AND "
                    w.append("(" + joiner.join(group_sqls) + ")")
                where_sql = ("WHERE " + " AND ".join(w)) if w else ""
                sql_like = (
                    f"SELECT o.* FROM overloads o {where_sql} "
                    "ORDER BY o.local_annotated DESC, o.api_name, o.arity, o.start_line "
                    "LIMIT ?"
                )
                return _post_filter_dtype(conn.execute(sql_like, [*p, row_cap]).fetchall())

            groups_strict = _query_token_groups(query, expand_synonyms=False) if query else []
            match_mode = "strict_and" if groups_strict else "filter_only"
            rows = _run_like(groups_strict, relaxed_or=False, row_cap=fetch_limit)[:capped_limit]
            if not rows and query:
                groups_syn = _query_token_groups(query, expand_synonyms=True)
                if len(groups_syn) > 1 or any(len(g) > 1 for g in groups_syn):
                    candidates = _run_like(groups_syn, relaxed_or=True, row_cap=max(capped_limit * 8, 120))
                    if candidates:
                        rows = _rank_and_diversify_relaxed_rows(candidates, groups_syn, limit=capped_limit)
                        relaxed_match = True
                        match_mode = "relaxed_or"

        results = [_row_to_overload_dict(r) for r in rows]
        return {
            "architecture": meta.get("arch", ""),
            "index_dir": str(db_path.parent),
            "query": query,
            "match_mode": match_mode,
            "relaxed_match": relaxed_match,
            "filters": {
                k: v
                for k, v in {
                    "api": api,
                    "profile": profile,
                    "domain": domain,
                    "dtype": dtype,
                    "pipeline": pipeline,
                    "vf_pipeline": vf_pipeline,
                    "num_mode": num_mode,
                    "paired_api": paired_api,
                    "call_scope": call_scope,
                    "header": header,
                    "arity": arity,
                }.items()
                if v is not None
            },
            "hit_count": len(results),
            "hits": results,
        }
    finally:
        conn.close()


def read_overload_slice(
    sdk_root: str | Path,
    header_relpath: str,
    read_offset: int,
    read_limit: int,
    *,
    arch: str = "dav-3510",
    comment_mode: str = "upstream_plus_local",
    _header_lines_cache: dict[str, list[str]] | None = None,
) -> str:
    """Render the comment-injected header in memory and return only the requested slice."""
    cache_key = f"{header_relpath}|{arch}|{comment_mode}"
    lines = _header_lines_cache.get(cache_key) if _header_lines_cache is not None else None
    if lines is None:
        sdk_path = Path(sdk_root).resolve(strict=True)
        header_path = (sdk_path / header_relpath).resolve(strict=True)
        if not header_path.is_relative_to(sdk_path / "include" / "c_api"):
            raise ValueError(f"path outside include/c_api: {header_relpath}")
        raw = header_path.read_text(encoding="utf-8", errors="replace")
        bundle, eff_mode = _load_optional_bundle(arch, comment_mode)
        if bundle is not None and hasattr(cs, "inject_header_annotations") and eff_mode != "upstream_only":
            rendered, _ = cs.inject_header_annotations(
                raw, bundle, header_relpath=header_relpath, comment_mode=eff_mode
            )
        else:
            rendered = raw
        lines = rendered.splitlines()
        if _header_lines_cache is not None:
            _header_lines_cache[cache_key] = lines
    read_end = read_offset + read_limit
    return "\n".join(lines[read_offset:read_end])


def _extract_shared_fields(rows: list[sqlite3.Row]) -> dict[str, str]:
    """Return dominant L2 contract fields shared by >= 60% of matched overloads."""
    if not rows:
        return {}
    n = len(rows)
    min_count = max(2, (n * 3 + 4) // 5) if n > 1 else 1
    shared: dict[str, str] = {}
    for field in L2_FIELDS:
        counts: dict[str, int] = {}
        for r in rows:
            val = r[field]
            if val:
                counts[val] = counts.get(val, 0) + 1
        if not counts:
            continue
        best_val, best_cnt = max(counts.items(), key=lambda kv: (kv[1], kv[0]))
        if best_cnt >= min_count:
            shared[field] = best_val
    return shared


def _row_to_compact_overload(row: sqlite3.Row, shared_fields: dict[str, str]) -> dict[str, Any]:
    """Build a lightweight L4 overload summary row without repeating shared docs/params."""
    diff = {k: row[k] for k in L2_FIELDS if row[k] and shared_fields.get(k) != row[k]}
    entry: dict[str, Any] = {
        "override_id": row["override_id"],
        "signature": row["signature"],
        "arity": row["arity"],
        "src_dtype": row["src_dtype"] or None,
        "dst_dtype": row["dst_dtype"] or None,
        "location": f"{row['header_relpath']}:{row['start_line']}-{row['end_line']}",
        "header": row["header_relpath"],
        "read_offset": row["read_offset"],
        "read_limit": row["read_limit"],
    }
    if diff:
        entry["diff_fields"] = diff
    return entry


def _attach_slice(
    hit: dict[str, Any],
    sdk_root: str | Path,
    *,
    arch: str,
    comment_mode: str,
    omit_redundant_params: bool,
    header_cache: dict[str, list[str]],
) -> dict[str, Any]:
    hit["header_slice"] = read_overload_slice(
        sdk_root,
        hit["header"],
        hit["read_offset"],
        hit["read_limit"],
        arch=arch,
        comment_mode=comment_mode,
        _header_lines_cache=header_cache,
    )
    if omit_redundant_params:
        # The verbatim header_slice already includes @param and @return comments; drop duplicated prose.
        hit.pop("params", None)
        hit.pop("return", None)
    return hit


def lookup_override_ids(
    index_dir: str | Path,
    override_ids: list[str],
    *,
    include_slice_from_sdk: str | Path | None = None,
    arch: str = "dav-3510",
    comment_mode: str = "upstream_plus_local",
    omit_redundant_params: bool = True,
) -> dict[str, Any]:
    """Batch-lookup one or more exact override_ids, attaching each overload's real header slice."""
    db_path = Path(index_dir).expanduser().resolve() / "overloads.sqlite"
    if not db_path.is_file():
        raise ValueError(f"header index not found at {db_path}; run build first")

    ordered: list[str] = []
    seen: set[str] = set()
    for raw in override_ids:
        oid = raw.strip()
        if oid and oid not in seen:
            seen.add(oid)
            ordered.append(oid)
    if not ordered:
        return {"mode": "not_found", "targets": [], "matched_count": 0, "missing_ids": [], "hits": []}

    conn = _connect_readonly(db_path)
    conn.row_factory = sqlite3.Row
    try:
        placeholders = ",".join("?" for _ in ordered)
        rows = conn.execute(f"SELECT * FROM overloads WHERE override_id IN ({placeholders})", ordered).fetchall()
        by_id = {r["override_id"]: r for r in rows}
        header_cache: dict[str, list[str]] = {}
        hits: list[dict[str, Any]] = []
        missing: list[str] = []
        for oid in ordered:
            row = by_id.get(oid)
            if row is None:
                missing.append(oid)
                continue
            hit = _row_to_overload_dict(row)
            if include_slice_from_sdk is not None:
                _attach_slice(
                    hit,
                    include_slice_from_sdk,
                    arch=arch,
                    comment_mode=comment_mode,
                    omit_redundant_params=omit_redundant_params,
                    header_cache=header_cache,
                )
            hits.append(hit)

        if len(ordered) == 1:
            if not hits:
                return {"mode": "not_found", "target": ordered[0], "missing_ids": missing, "hits": []}
            return {"mode": "override_id", "target": ordered[0], "hit": hits[0]}

        return {
            "mode": "override_ids" if hits else "not_found",
            "targets": ordered,
            "matched_count": len(hits),
            "missing_ids": missing,
            "hits": hits,
        }
    finally:
        conn.close()


def lookup_symbol_or_override(
    index_dir: str | Path,
    target: str,
    *,
    dtype: str | None = None,
    arity: int | None = None,
    limit: int = 20,
    include_slice_from_sdk: str | Path | None = None,
    arch: str = "dav-3510",
    comment_mode: str = "upstream_plus_local",
    summary_threshold: int = 3,
    omit_redundant_params: bool = True,
) -> dict[str, Any]:
    """Lookup an exact override_id or an api_name (L3 + L4) with automatic two-stage summary."""
    db_path = Path(index_dir).expanduser().resolve() / "overloads.sqlite"
    if not db_path.is_file():
        raise ValueError(f"header index not found at {db_path}; run build first")

    conn = _connect_readonly(db_path)
    conn.row_factory = sqlite3.Row
    try:
        header_cache: dict[str, list[str]] = {}
        exact = conn.execute("SELECT * FROM overloads WHERE override_id = ?", (target,)).fetchone()
        if exact is not None:
            hit = _row_to_overload_dict(exact)
            if include_slice_from_sdk is not None:
                _attach_slice(
                    hit,
                    include_slice_from_sdk,
                    arch=arch,
                    comment_mode=comment_mode,
                    omit_redundant_params=omit_redundant_params,
                    header_cache=header_cache,
                )
            return {"mode": "override_id", "target": target, "hit": hit}

        syms = conn.execute("SELECT * FROM symbols WHERE api_name = ? ORDER BY profile_id", (target,)).fetchall()
        if not syms:
            return {"mode": "not_found", "target": target, "symbol": None, "symbols": [], "overloads": []}

        def _sym_dict(sym: sqlite3.Row) -> dict[str, Any]:
            return {
                "api_name": sym["api_name"],
                "kind": sym["kind"],
                "header": sym["header_relpath"],
                "ingroup": sym["ingroup"],
                "profile": sym["profile_id"],
                "domain": sym["domain"],
                "overload_count": sym["overload_count"],
                "archs": json.loads(sym["archs_json"]),
                "src_dtypes": json.loads(sym["src_dtypes_json"]),
                "dst_dtypes": json.loads(sym["dst_dtypes_json"]),
                "arities": json.loads(sym["arities_json"]),
                "pipelines": json.loads(sym["pipelines_json"]),
                "vf_pipelines": json.loads(sym["vf_pipelines_json"]),
                "has_num_mode": bool(sym["has_num_mode"]),
                "num_mode_summary": sym["num_mode_summary"],
                "has_paired_api": bool(sym["has_paired_api"]),
                "paired_api_summary": sym["paired_api_summary"],
                "brief_sample": sym["brief_sample"],
                "rule_ref": f"rule.md#{sym['profile_id']}",
            }

        symbol_summaries = [_sym_dict(s) for s in syms]
        symbol_summary = symbol_summaries[0]
        unfiltered_overloads = sum(int(s["overload_count"]) for s in syms)
        avail_dtypes = sorted(
            {dt for s in symbol_summaries for dt in (*(s.get("src_dtypes") or ()), *(s.get("dst_dtypes") or ())) if dt}
        )
        avail_arities = sorted({a for s in symbol_summaries for a in (s.get("arities") or ())})

        where = ["api_name = ?"]
        params: list[Any] = [target]
        if dtype:
            d_sql, d_params = _dtype_sql_filter(dtype)
            where.append(d_sql)
            params.extend(d_params)
        if arity is not None:
            where.append("arity = ?")
            params.append(int(arity))

        all_rows = conn.execute(
            f"SELECT * FROM overloads WHERE {' AND '.join(where)} ORDER BY local_annotated DESC, arity, start_line",
            params,
        ).fetchall()
        if dtype:
            all_rows = [r for r in all_rows if _dtype_matches_row(r, dtype)]

        total_overloads = len(all_rows)
        if total_overloads == 0 and unfiltered_overloads > 0 and (dtype or arity is not None):
            applied: dict[str, Any] = {}
            filter_parts: list[str] = []
            if dtype:
                norm_terms = _expand_dtype_terms(dtype)
                applied["dtype"] = dtype
                applied["dtype_normalized"] = norm_terms
                filter_parts.append(f"--dtype {dtype!r} (normalized: {', '.join(norm_terms)})")
            if arity is not None:
                applied["arity"] = int(arity)
                filter_parts.append(f"--arity {arity}")
            avail_bits: list[str] = []
            if avail_dtypes:
                avail_bits.append(f"available dtypes: {', '.join(avail_dtypes)}")
            else:
                avail_bits.append("no typed vector/scalar dtype metadata (check full signature without --dtype)")
            if avail_arities:
                avail_bits.append(f"available arities: {avail_arities}")
            result = {
                "mode": "symbol",
                "target": target,
                "symbol": symbol_summary,
                "total_overloads": 0,
                "unfiltered_overloads": unfiltered_overloads,
                "matched_overloads": 0,
                "filtered_out": True,
                "applied_filters": applied,
                "available_dtypes": avail_dtypes,
                "available_arities": avail_arities,
                "overloads": [],
                "next_step": (
                    f"Symbol '{target}' has {unfiltered_overloads} overload(s), but 0 matched "
                    f"{' and '.join(filter_parts)}; {'; '.join(avail_bits)}. "
                    f"Retry `lookup {target}` without --dtype/--arity to inspect its overloads."
                ),
            }
            if len(symbol_summaries) > 1:
                result["symbols"] = symbol_summaries
            return result

        capped_limit = max(1, min(limit, 200))
        is_narrowed = bool(dtype) or (arity is not None)
        use_summary = (summary_threshold > 0) and (not is_narrowed) and (total_overloads > summary_threshold)

        if use_summary:
            # Show up to max(limit, 24) compact signature entries so typical multi-overload families
            # (e.g. 14-26 overloads) list all override_ids while huge families (90-445) stay bounded.
            summary_limit = max(capped_limit, 24) if limit == 20 else capped_limit
            selected_rows = all_rows[:summary_limit]
            shared_fields = _extract_shared_fields(all_rows)
            compact_overloads = [_row_to_compact_overload(r, shared_fields) for r in selected_rows]
            sample_ids = [ov["override_id"] for ov in compact_overloads[:2]]
            id_flags = " ".join(f"--override-id {oid}" for oid in sample_ids)
            sample_dtype = (symbol_summary.get("src_dtypes") or symbol_summary.get("dst_dtypes") or ["float"])[0]
            result: dict[str, Any] = {
                "mode": "symbol_summary",
                "target": target,
                "symbol": symbol_summary,
                "total_overloads": total_overloads,
                "matched_overloads": len(compact_overloads),
                "shared_fields": shared_fields,
                "read_deferred": include_slice_from_sdk is not None,
                "overloads": compact_overloads,
                "next_step": (
                    f"Matched {total_overloads} overloads (>{summary_threshold}); "
                    f"narrow with `--dtype {sample_dtype}` (or `--arity`) or read exact slices via "
                    f"`lookup {id_flags} --read`."
                ),
            }
            if len(symbol_summaries) > 1:
                result["symbols"] = symbol_summaries
            return result

        selected_rows = all_rows[:capped_limit]
        overloads = [_row_to_overload_dict(r) for r in selected_rows]
        if include_slice_from_sdk is not None and overloads:
            for item in overloads:
                _attach_slice(
                    item,
                    include_slice_from_sdk,
                    arch=arch,
                    comment_mode=comment_mode,
                    omit_redundant_params=omit_redundant_params,
                    header_cache=header_cache,
                )
        result = {
            "mode": "symbol",
            "target": target,
            "symbol": symbol_summary,
            "total_overloads": total_overloads,
            "unfiltered_overloads": unfiltered_overloads,
            "matched_overloads": len(overloads),
            "overloads": overloads,
        }
        if len(symbol_summaries) > 1:
            result["symbols"] = symbol_summaries
        return result
    finally:
        conn.close()


def lookup_targets(
    index_dir: str | Path,
    targets: list[str],
    *,
    dtype: str | None = None,
    arity: int | None = None,
    limit: int = 20,
    include_slice_from_sdk: str | Path | None = None,
    arch: str = "dav-3510",
    comment_mode: str = "upstream_plus_local",
    summary_threshold: int = 3,
    omit_redundant_params: bool = True,
) -> dict[str, Any]:
    """Batch-lookup multiple symbol names and/or override_ids in one pass."""
    ordered: list[str] = []
    seen: set[str] = set()
    for raw in targets:
        for chunk in raw.split(","):
            tok = chunk.strip()
            if tok and tok not in seen:
                seen.add(tok)
                ordered.append(tok)
    if not ordered:
        return {"mode": "not_found", "targets": [], "results": [], "missing_targets": [], "overloads": []}
    if len(ordered) == 1:
        return lookup_symbol_or_override(
            index_dir,
            ordered[0],
            dtype=dtype,
            arity=arity,
            limit=limit,
            include_slice_from_sdk=include_slice_from_sdk,
            arch=arch,
            comment_mode=comment_mode,
            summary_threshold=summary_threshold,
            omit_redundant_params=omit_redundant_params,
        )

    per_target_limit = min(limit, 8)
    per_target_threshold = min(summary_threshold, 2) if summary_threshold > 0 else 0
    results: list[dict[str, Any]] = []
    missing_targets: list[str] = []
    filtered_targets: list[str] = []
    flat_overloads: list[dict[str, Any]] = []
    for target in ordered:
        sub = lookup_symbol_or_override(
            index_dir,
            target,
            dtype=dtype,
            arity=arity,
            limit=per_target_limit,
            include_slice_from_sdk=include_slice_from_sdk,
            arch=arch,
            comment_mode=comment_mode,
            summary_threshold=per_target_threshold,
            omit_redundant_params=omit_redundant_params,
        )
        results.append(sub)
        if sub.get("filtered_out"):
            filtered_targets.append(target)
        elif sub.get("mode") == "not_found":
            missing_targets.append(target)
        elif sub.get("mode") == "override_id" and isinstance(sub.get("hit"), dict):
            flat_overloads.append(sub["hit"])
        else:
            flat_overloads.extend(sub.get("overloads") or [])
    matched_targets = len(ordered) - len(missing_targets)
    return {
        "mode": "batch_targets",
        "targets": ordered,
        "matched_targets": matched_targets,
        "missing_targets": missing_targets,
        "filtered_targets": filtered_targets,
        "results": results,
        "overloads": flat_overloads,
    }


def read_catalog(
    index_dir: str | Path,
    *,
    profile: str | None = None,
    domain: str | None = None,
    header: str | None = None,
    output_format: str = "md",
) -> str | dict[str, Any]:
    profile = validate_profile(profile)
    domain = validate_domain(domain)
    base = Path(index_dir).expanduser().resolve()
    cat_json = base / "catalog.json"
    cat_md = base / "catalog.md"
    if not cat_json.is_file():
        raise ValueError(f"catalog.json not found in {base}; run build first")
    if output_format == "md" and not profile and not domain and not header and cat_md.is_file():
        return cat_md.read_text(encoding="utf-8")

    data = json.loads(cat_json.read_text(encoding="utf-8"))
    profiles = data["profiles"]
    if profile:
        profiles = [p for p in profiles if p["profile"] == profile]
    if domain:
        profiles = [p for p in profiles if p["domain"].lower() == domain.lower()]
    if header:
        h_low = header.strip().lower()
        narrowed_profiles: list[dict[str, Any]] = []
        for p in profiles:
            matched_syms = [s for s in (p.get("symbols") or []) if h_low in str(s.get("header") or "").lower()]
            if not matched_syms:
                continue
            copied = dict(p)
            copied["symbols"] = matched_syms
            copied["headers"] = sorted({str(s["header"]) for s in matched_syms})
            copied["symbol_count"] = len(matched_syms)
            copied["overload_count"] = sum(int(s.get("overloads", 0)) for s in matched_syms)
            narrowed_profiles.append(copied)
        profiles = narrowed_profiles

    if output_format == "json":
        filtered_headers = sorted({h for p in profiles for h in p["headers"]})
        if header:
            h_low = header.strip().lower()
            headers_out = [h for h in data["headers"] if h_low in str(h.get("header") or "").lower()]
            if profile or domain:
                headers_out = [h for h in headers_out if h["header"] in filtered_headers]
        elif profile or domain:
            headers_out = [h for h in data["headers"] if h["header"] in filtered_headers]
        else:
            headers_out = data["headers"]
        return {
            "index_schema_version": data["index_schema_version"],
            "architecture": data["architecture"],
            "sdk_git_rev": data["sdk_git_rev"],
            "counts": data["counts"],
            "profiles": profiles,
            "headers": headers_out,
        }

    lines = [f"# Ascend C API 目录筛选结果（`{data['architecture']}`）", ""]
    if not profiles:
        lines.append("*(无匹配目录项；请放宽 `--profile` / `--domain` / `--header` 筛选条件)*")
        return "\n".join(lines) + "\n"
    for p in profiles:
        fields_str = ", ".join(f"`@{f}`" for f in p["required_fields"]) or "*(纯 L0)*"
        lines.append(f"## `{p['profile']}` (`{p['domain']}` · {p['symbol_count']} 符号 / {p['overload_count']} 重载)")
        lines.append(f"- 扩展字段：{fields_str} · 常驻规则：`{p['rule_ref']}`")
        if p["headers"]:
            lines.append("- 头文件：" + ", ".join(f"`{h}`" for h in p["headers"]))
        if p["symbols"]:
            lines.append("- 符号族：" + ", ".join(f"`{s['api']}`({s['overloads']})" for s in p["symbols"]))
        lines.append("")
    return "\n".join(lines) + "\n"


def _group_applies_to_profile(
    group_id: str | None, group_profile: str | None, profile: str, schema: dict[str, Any]
) -> bool:
    """Return True if a group contract belongs directly to `profile` or is an umbrella ancestor of `profile`."""
    if group_profile == profile:
        return True
    if not group_id:
        return False
    if cs.resolve_profile_for_ingroup(group_id, schema) == profile:
        return True
    if group_profile is None and "." in group_id:
        prefix = f"{group_id}."
        for rule in schema.get("ingroup_profile_rules") or ():
            rule_prefix = str(rule.get("prefix") or "")
            if rule.get("profile") == profile and rule_prefix.startswith(prefix):
                return True
    return False


RULE_SECTIONS: tuple[str, ...] = ("all", "invariants", "profiles", "schema", "index")
_RULE_SECTION_PREFIX: dict[str, str] = {"invariants": "## 1.", "profiles": "## 2.", "schema": "## 3.", "index": "## 4."}


def _extract_rule_section(rule_text: str, section: str) -> str:
    """Extract a named top-level section from rule.md (preserving the document title)."""
    if section == "all":
        return rule_text
    prefix = _RULE_SECTION_PREFIX.get(section)
    if not prefix:
        raise ValueError(f"invalid --section {section!r}; valid values: {', '.join(RULE_SECTIONS)}")
    lines = rule_text.splitlines()
    title_line = lines[0] if lines and lines[0].startswith("# ") else ""
    start_idx = next((idx for idx, line in enumerate(lines) if line.startswith(prefix)), None)
    if start_idx is None:
        return rule_text
    end_idx = len(lines)
    for idx in range(start_idx + 1, len(lines)):
        if lines[idx].startswith("## "):
            end_idx = idx
            break
    body = "\n".join(lines[start_idx:end_idx]).strip()
    return f"{title_line}\n\n{body}\n" if title_line else f"{body}\n"


def read_rules(profile: str | None = None, arch: str = "dav-3510", section: str = "all") -> dict[str, Any]:
    """Return rule.md (full or by section) or a profile-scoped view with matching group contracts."""
    schema = cs.load_schema()
    arch = validate_arch(arch, schema=schema)
    sec_norm = str(section or "all").strip().lower()
    if sec_norm not in RULE_SECTIONS:
        raise ValueError(f"invalid --section {section!r}; valid values: {', '.join(RULE_SECTIONS)}")
    rule_text = RULE_PATH.read_text(encoding="utf-8")
    if profile is None:
        content = _extract_rule_section(rule_text, sec_norm)
        return {
            "rule_path": ".asc_harness/modules/apis/comments/rule.md",
            "profile": None,
            "section": sec_norm,
            "available_sections": list(RULE_SECTIONS),
            "content": content,
        }
    profile = validate_profile(profile, schema=schema)
    pspec = schema["profiles"][profile]
    contracts = [
        g
        for g in _load_group_contracts(arch)
        if _group_applies_to_profile(g.get("group_id"), g.get("profile"), profile, schema)
    ]
    return {
        "rule_path": f".asc_harness/modules/apis/comments/rule.md#{profile}",
        "profile": profile,
        "domain": (pspec.get("domains") or ["Core"])[0],
        "required_fields": pspec.get("required_fields") or [],
        "summary": pspec.get("description") or pspec.get("summary") or "",
        "group_contracts": contracts,
    }


def _format_hits_text(payload: dict[str, Any]) -> str:
    hits = payload.get("hits") or []
    relaxed_tag = (
        " [relaxed_match=true: strict AND returned 0 hits; ranked by OR/BM25 relevance]"
        if payload.get("relaxed_match")
        else ""
    )
    lines = [f"Found {len(hits)} matching overload(s) in {payload.get('architecture', '')}{relaxed_tag}:"]
    for h in hits:
        lines.append(f"- [{h['profile']} | {h['domain']}] {h['override_id']}")
        lines.append(
            f"  location: {h['location']}  (read {h['header']} --offset {h['read_offset']} --limit {h['read_limit']})"
        )
        lines.append(f"  sig:      {h['signature']}")
        if h.get("brief"):
            lines.append(f"  brief:    {h['brief']}")
        for k, v in h.get("fields", {}).items():
            lines.append(f"  @{k}: {v}")
        lines.append(f"  rule:     {h['rule_ref']}")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Build and query the 4-level Ascend C API header-comment index.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    def _add_common(p: argparse.ArgumentParser, need_sdk: bool = False) -> None:
        default_sdk = _resolve_default_sdk_root()
        p.add_argument("--sdk-root", default=str(default_sdk) if default_sdk else None, required=need_sdk)
        p.add_argument(
            "--arch", default=os.environ.get("ASC_TARGET_ARCH") or os.environ.get("ASC_HARNESS_TARGET_ARCH", "dav-3510")
        )
        p.add_argument("--index-dir", default=None, help="index directory (default: managed cache path)")
        p.add_argument(
            "--comment-mode",
            choices=("upstream_plus_local", "local_only", "upstream_only", "stripped"),
            default=os.environ.get("ASC_COMMENT_MODE") or os.environ.get("ASC_HARNESS_COMMENT_MODE", "upstream_only"),
        )
        p.add_argument("--format", choices=("json", "text"), default="json")

    p_build = sub.add_parser("build", help="build or incrementally refresh the 4-level index")
    _add_common(p_build, need_sdk=False)
    p_build.add_argument("--force", action="store_true", help="force full rebuild ignoring cached file hashes")

    p_status = sub.add_parser("status", help="check whether the cached index is fresh or stale")
    _add_common(p_status, need_sdk=False)

    p_cat = sub.add_parser("catalog", help="print lightweight L1->L3 directory (auto-builds if --sdk-root given)")
    _add_common(p_cat, need_sdk=False)
    p_cat.add_argument(
        "--profile",
        default=None,
        help="API functional profile ID (NOT --arch; e.g. arith_basic, vf_ub_mem, vector_dma, cube_dma)",
    )
    p_cat.add_argument("--domain", default=None, help="execution domain (VF, AIV, AIC, Scalar, Core)")
    p_cat.add_argument("--header", default=None, help="filter by header path substring")

    p_search = sub.add_parser("search", help="filter by structured fields and/or FTS5 full-text query")
    _add_common(p_search, need_sdk=False)
    p_search.add_argument("query", nargs="?", default=None, help="optional FTS5 keyword query")
    p_search.add_argument("--api", default=None)
    p_search.add_argument(
        "--profile",
        default=None,
        help="API functional profile ID (NOT --arch; e.g. arith_basic, vf_ub_mem, vector_dma, cube_dma)",
    )
    p_search.add_argument("--domain", default=None, help="execution domain (VF, AIV, AIC, Scalar, Core)")
    p_search.add_argument("--dtype", default=None)
    p_search.add_argument("--pipeline", default=None)
    p_search.add_argument("--vf-pipeline", dest="vf_pipeline", default=None)
    p_search.add_argument("--num-mode", dest="num_mode", default=None)
    p_search.add_argument("--paired-api", dest="paired_api", default=None)
    p_search.add_argument("--call-scope", dest="call_scope", default=None)
    p_search.add_argument("--header", default=None)
    p_search.add_argument("--arity", type=int, default=None)
    p_search.add_argument("--limit", type=int, default=20)

    p_lookup = sub.add_parser("lookup", help="lookup an exact override_id or all overloads of an api_name")
    _add_common(p_lookup, need_sdk=False)
    p_lookup.add_argument("target", help="exact override_id or api_name")
    p_lookup.add_argument("--dtype", default=None)
    p_lookup.add_argument("--arity", type=int, default=None)
    p_lookup.add_argument("--limit", type=int, default=20)
    p_lookup.add_argument("--read", action="store_true", help="include the comment-injected header slice")

    p_rules = sub.add_parser("rules", help="read rule.md global invariants or a profile-specific group contract")
    p_rules.add_argument(
        "--profile",
        default=None,
        help="API functional profile ID (NOT --arch; e.g. arith_basic, vf_ub_mem, vector_dma, cube_dma)",
    )
    p_rules.add_argument("--arch", default=os.environ.get("ASC_HARNESS_TARGET_ARCH", "dav-3510"))
    p_rules.add_argument("--section", choices=RULE_SECTIONS, default="all")
    p_rules.add_argument("--format", choices=("json", "text"), default="text")

    args = parser.parse_args(argv)

    try:
        if args.cmd == "rules":
            data = read_rules(profile=args.profile, arch=args.arch, section=args.section)
            if args.format == "text" and args.profile is None:
                print(data["content"])
            else:
                print(json.dumps(data, ensure_ascii=False, indent=2))
            return 0

        if args.cmd in ("catalog", "search"):
            validate_arch(args.arch)
            validate_profile(args.profile)
            validate_domain(args.domain)
        else:
            validate_arch(args.arch)

        if args.cmd == "build":
            if not args.sdk_root:
                parser.error("--sdk-root (or ASC_DEVKIT_ROOT) is required for build")
            data = build_index(
                args.sdk_root,
                arch=args.arch,
                index_dir=args.index_dir,
                comment_mode=args.comment_mode,
                force=args.force,
            )
            print(json.dumps(data, ensure_ascii=False, indent=2))
            return 0

        if args.cmd == "status":
            if not args.sdk_root:
                parser.error("--sdk-root (or ASC_DEVKIT_ROOT) is required for status")
            data = index_status(args.sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode)
            print(json.dumps(data, ensure_ascii=False, indent=2))
            return 0

        # For catalog / search / lookup: auto-build incrementally if sdk_root provided
        if args.index_dir and (Path(args.index_dir).expanduser() / "overloads.sqlite").is_file() and not args.sdk_root:
            idx_dir = Path(args.index_dir).expanduser().resolve()
        elif args.sdk_root:
            idx_dir = ensure_index(
                args.sdk_root, arch=args.arch, index_dir=args.index_dir, comment_mode=args.comment_mode
            )
        else:
            parser.error("provide --index-dir (existing index) or --sdk-root (or ASC_DEVKIT_ROOT)")

        if args.cmd == "catalog":
            out = read_catalog(
                idx_dir,
                profile=args.profile,
                domain=args.domain,
                header=args.header,
                output_format="md" if args.format == "text" else "json",
            )
            print(out if isinstance(out, str) else json.dumps(out, ensure_ascii=False, indent=2))
            return 0

        if args.cmd == "search":
            data = search_index(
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
            print(_format_hits_text(data) if args.format == "text" else json.dumps(data, ensure_ascii=False, indent=2))
            return 0

        if args.cmd == "lookup":
            if args.read and not args.sdk_root:
                parser.error("--read requires --sdk-root (or ASC_DEVKIT_ROOT)")
            data = lookup_symbol_or_override(
                idx_dir,
                args.target,
                dtype=args.dtype,
                arity=args.arity,
                limit=args.limit,
                include_slice_from_sdk=args.sdk_root if args.read else None,
                arch=args.arch,
                comment_mode=args.comment_mode,
            )
            print(json.dumps(data, ensure_ascii=False, indent=2))
            return 0
    except InvalidFilterError as err:
        if getattr(args, "format", "text") == "json":
            print(
                json.dumps(
                    {
                        "ok": False,
                        "command": getattr(args, "cmd", None),
                        "count": 0,
                        "items": [],
                        "hits": [],
                        "overloads": [],
                        "error": err.to_dict(),
                    },
                    ensure_ascii=False,
                    indent=2,
                )
            )
        else:
            print(f"header_index.py: {err}", file=sys.stderr)
        return 2
    except ValueError as err:
        if getattr(args, "format", "text") == "json":
            print(
                json.dumps(
                    {
                        "ok": False,
                        "command": getattr(args, "cmd", None),
                        "count": 0,
                        "items": [],
                        "hits": [],
                        "overloads": [],
                        "error": {"code": "invalid_argument", "message": str(err)},
                    },
                    ensure_ascii=False,
                    indent=2,
                )
            )
        else:
            print(f"header_index.py: error: {err}", file=sys.stderr)
        return 2

    return 2


if __name__ == "__main__":
    raise SystemExit(main())
