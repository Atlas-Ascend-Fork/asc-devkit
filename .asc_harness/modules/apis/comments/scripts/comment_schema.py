# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

"""Read-only C API header declaration & Doxygen metadata parser and Schema v6 profile resolver.

Design invariants (schema_version 6):
- Zero tool branding inside rendered comments (no [asc-harness:...] markers); output is pure standard Doxygen.
- @ingroup routes declarations into 3 functional pillars x 13 profiles; shared group contracts live in standalone
  rule.md / group_contracts.json (never injected into .h file tops).
- Two-tier pipeline modeling: outer core @pipeline (PIPE_V/S/M/MTE1/2/3/FIX) plus intra-VF @vf_pipeline
  (VEC_LOAD/VEC_STORE/SCALAR_*), plus unambiguous @num_mode, @paired_api, and @call_scope.
- Compute numerics split into atomic tags (@max_ulp, @rounding, @math_model, @boundary, @alt_impl); subnormal in/out
  lives on @param [in] and @return/@param [out]; compiler flags (--cce-ftz, --enable-simt) are forbidden in comments.
- Aggregates per-parameter rules directly into Doxygen's native @param via idempotent param_additions.
- Strictly forbids non-public/internal symbol names (vexp, pset_b32, mem_bar, __builtin_*, ExpImpl, etc.).
- Keeps @pipeline and @vf_pipeline strictly at declaration level (never in group contracts) for pipeline consistency.
- Guarantees identical non-comment C++ code projection before and after injection, with strict idempotency.
"""

from __future__ import annotations

from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
from typing import Any


COMMENTS_ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = COMMENTS_ROOT / "schema.json"

COMMENT_MODES = ("upstream_plus_local", "local_only", "upstream_only", "stripped")

LEXEMES = re.compile(
    rb'(?P<raw>R"(?P<delimiter>[^ ()\\\t\r\n]{0,16})\(.*?\)(?P=delimiter)")'
    rb'|"(?:[^"\\\r\n]|\\.)*"|\'(?:[^\'\\\r\n]|\\.)*\''
    rb"|(?P<comment>/\*.*?\*/|//[^\r\n]*)",
    re.DOTALL,
)

VOLATILE_PATTERNS = (
    ("host_path", re.compile(r"(?i)(?:/Users/|/home/[^/\s]+/codes/|[A-Z]:\\Users\\)")),
    ("session_id", re.compile(r"(?i)\bdsh-session-session-[0-9a-f-]+\b|\bsession\.v4\.jsonl\b")),
    ("runtime_artifact", re.compile(r"(?i)\.runtime/|/state/export\b")),
    ("tool_branding", re.compile(r"(?i)\[asc-harness:")),
)

INTERNAL_SYMBOL_PATTERNS = (
    ("internal_vector_inst", re.compile(r"\b(?:vexp|vln|vdiv|vsqrt)\b")),
    ("internal_macro_target", re.compile(r"\b(?:pset_b8|pset_b16|pset_b32|mem_bar)\b")),
    ("compiler_builtin", re.compile(r"\b__builtin_[A-Za-z0-9_]+\b")),
    ("sdk_private_impl", re.compile(r"\bExpImpl\b|\b[a-z0-9_]+_intf_impl\.h\b")),
)

COMPILER_FLAG_PATTERNS = (("compiler_flag", re.compile(r"(?:^|[\s(])--(?:cce-ftz|enable-simt)\b")),)

QUALIFIER_TOKENS = frozenset(
    {
        "__simd_callee__",
        "__aicore__",
        "__global__",
        "__vector__",
        "__cube__",
        "inline",
        "__inline",
        "__inline__",
        "__forceinline__",
        "constexpr",
        "static",
        "extern",
        "virtual",
        "explicit",
    }
)

VECTOR_TYPE_TO_DTYPE = {
    "vector_float": "float",
    "vector_half": "half",
    "vector_bfloat16_t": "bfloat16_t",
    "vector_int8_t": "int8_t",
    "vector_uint8_t": "uint8_t",
    "vector_int16_t": "int16_t",
    "vector_uint16_t": "uint16_t",
    "vector_int32_t": "int32_t",
    "vector_uint32_t": "uint32_t",
    "vector_int64_t": "int64_t",
    "vector_uint64_t": "uint64_t",
    "vector_fp8_e4m3fn_t": "fp8_e4m3fn_t",
    "vector_fp8_e5m2_t": "fp8_e5m2_t",
    "vector_hifloat8_t": "hifloat8_t",
    "vector_fp4x2_e2m1_t": "fp4x2_e2m1_t",
    "vector_fp4x2_e1m2_t": "fp4x2_e1m2_t",
}

SCALAR_DTYPES = frozenset(
    {
        "float",
        "half",
        "bfloat16_t",
        "int8_t",
        "uint8_t",
        "int16_t",
        "uint16_t",
        "int32_t",
        "uint32_t",
        "int64_t",
        "uint64_t",
        "fp8_e4m3fn_t",
        "fp8_e5m2_t",
        "hifloat8_t",
        "fp4x2_e2m1_t",
        "fp4x2_e1m2_t",
        "int4b_t",
    }
)

SPACE_QUALIFIERS = frozenset(
    {
        "__gm__",
        "__ubuf__",
        "__cbuf__",
        "__ca__",
        "__cb__",
        "__cc__",
        "__fbuf__",
        "const",
        "volatile",
        "restrict",
        "__restrict__",
    }
)

OVERRIDE_ID_RE = re.compile(r"@override_id\s+([A-Za-z0-9_]+)")
ARCHS_RE = re.compile(r"@archs\s+([^\r\n*]+)")
INGROUP_RE = re.compile(r"@ingroup\s+([A-Za-z0-9_.]+)")
MACRO_RE = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)")
WRAPPER_BLOCK_RE = re.compile(r'^(?:extern\s+"[^"]+"\s*\{|namespace\b[^{]*\{)')
ATTR_RE = re.compile(r"__attribute__\s*\(\(.*?\)\)", re.DOTALL)
PIPE_TOKEN_RE = re.compile(r"\b(PIPE_[A-Z0-9_]+)\b")


def load_schema(path: Path = SCHEMA_PATH) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8"))


def field_order(schema: dict[str, Any] | None = None) -> tuple[str, ...]:
    data = schema or load_schema()
    return tuple(item["name"] for item in data["fields"])


def resolve_profile_for_ingroup(ingroup: str | None, schema: dict[str, Any] | None = None) -> str | None:
    """Resolve an @ingroup identifier to its Schema v6 profile via longest-prefix matching."""
    if not ingroup or ingroup.startswith("simd_c_api.deprecated"):
        return None
    spec = schema or load_schema()
    rules = spec.get("ingroup_profile_rules") or []
    best_profile: str | None = None
    best_len = -1
    for rule in rules:
        prefix = rule["prefix"]
        if ingroup == prefix or ingroup.startswith(prefix + "."):
            if len(prefix) > best_len:
                best_len = len(prefix)
                best_profile = rule["profile"]
    return best_profile


def profile_allowed_fields(profile: str, schema: dict[str, Any] | None = None) -> set[str]:
    spec = schema or load_schema()
    profiles = spec.get("profiles") or {}
    if profile not in profiles:
        raise ValueError(f"unknown schema profile: {profile!r}")
    return set(profiles[profile]["allowed_fields"])


def header_supports_arch_code(content: str, arch_code: str) -> bool:
    """Whether preprocessor __NPU_ARCH__ guards in a header allow arch_code (e.g. '3510')."""
    if not arch_code:
        return True
    guarded = set(re.findall(r"__NPU_ARCH__\s*==\s*(\d+)", content))
    return (not guarded) or (arch_code in guarded)


def resolve_group_contract(ingroup: str | None, group_contracts: list[dict[str, Any]]) -> dict[str, Any] | None:
    """Resolve an @ingroup identifier to its most specific group contract via longest-prefix matching."""
    if not ingroup:
        return None
    best: dict[str, Any] | None = None
    best_len = -1
    for grp in group_contracts:
        gid = grp["group_id"]
        if ingroup == gid or ingroup.startswith(gid + "."):
            if len(gid) > best_len:
                best_len = len(gid)
                best = grp
    return best


def splice_lines(content: bytes) -> bytes:
    return re.sub(rb"\\[ \t]*\r?\n", b"", content)


def code_projection(content: bytes) -> bytes:
    """Project bytes to non-comment code while treating whole-line comments as blank."""
    parts: list[bytes] = []
    end = 0
    for match in LEXEMES.finditer(content):
        if not match.group("comment"):
            continue
        match_start = match.start()
        match_end = match.end()
        start = content.rfind(b"\n", 0, match_start) + 1
        newline = content.find(b"\n", match_end)
        if (
            start >= end
            and newline >= 0
            and not content[start:match_start].strip(b" \t")
            and not content[match_end:newline].strip(b" \t\r")
        ):
            parts.append(content[end:start])
            end = newline + 1
        else:
            parts.extend((content[end:match_start], b" "))
            end = match_end
    parts.append(content[end:])
    return b"".join(parts)


def strip_all_comments(content: bytes) -> bytes:
    """Remove all C/C++ comments while preserving exact non-comment code and line continuations."""
    return code_projection(content)


def assert_comment_only_change(before: bytes, after: bytes, label: str = "<buffer>") -> None:
    if code_projection(before) != code_projection(after) or code_projection(splice_lines(before)) != code_projection(
        splice_lines(after)
    ):
        raise ValueError(f"comment injection changed non-comment code: {label}")


def normalize_type_expr(raw: str) -> str:
    text = raw.strip()
    text = re.sub(r"\s+", " ", text)
    text = re.sub(r"\s*([*&<>,])\s*", r"\1", text)
    text = re.sub(r",", ", ", text)
    text = re.sub(r"(?<=[\w>])([*&])", r"\1", text)
    text = re.sub(
        r"\b(const|volatile|__gm__|__ubuf__|__cbuf__|__ca__|__cb__|__cc__|__fbuf__|struct|enum|unsigned|signed)\s*",
        r"\1 ",
        text,
    )
    return re.sub(r"\s+", " ", text).strip()


def strip_param_name(param: str) -> str:
    text = param.strip()
    if not text or text == "void":
        return ""
    depth = 0
    for idx, ch in enumerate(text):
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth = max(0, depth - 1)
        elif ch == "=" and depth == 0:
            text = text[:idx].strip()
            break
    text = re.sub(r"\s+", " ", text)
    match = re.match(r"^(.*?)([A-Za-z_][A-Za-z0-9_]*)\s*(\[\s*[^\]]*\s*\])?$", text)
    if match:
        prefix = match.group(1).strip()
        tail = match.group(2)
        arr = match.group(3) or ""
        if (
            prefix
            and tail not in SPACE_QUALIFIERS
            and tail not in SCALAR_DTYPES
            and tail not in VECTOR_TYPE_TO_DTYPE
            and tail
            not in {
                "void",
                "bool",
                "char",
                "short",
                "int",
                "long",
                "double",
                "vector_bool",
                "addr_reg_t",
                "pipe_t",
                "asc_unit_flag_mode",
                "asc_round_mode",
            }
        ):
            return normalize_type_expr(prefix + arr)
    return normalize_type_expr(text)


def split_top_level(text: str, sep: str = ",") -> list[str]:
    parts: list[str] = []
    depth = 0
    start = 0
    for idx, ch in enumerate(text):
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth = max(0, depth - 1)
        elif ch == sep and depth == 0:
            parts.append(text[start:idx])
            start = idx + 1
    parts.append(text[start:])
    return parts


def extract_dtype(type_expr: str) -> str | None:
    cleaned = type_expr.replace("&", " ").replace("*", " ")
    tokens = [tok for tok in cleaned.split() if tok not in SPACE_QUALIFIERS]
    for tok in tokens:
        if tok in VECTOR_TYPE_TO_DTYPE:
            return VECTOR_TYPE_TO_DTYPE[tok]
    for tok in tokens:
        if tok in SCALAR_DTYPES:
            return tok
    return None


def infer_src_dst_dtypes(return_type: str, param_types: tuple[str, ...]) -> tuple[str | None, str | None]:
    if return_type == "vector_bool":
        src_dtype = None
        for p in param_types:
            if "vector_bool" in p:
                continue
            dt = extract_dtype(p)
            if dt:
                src_dtype = dt
                break
        return (src_dtype or "bool", "bool")
    ret_dtype = extract_dtype(return_type)
    if ret_dtype:
        src_dtype = None
        for p in param_types:
            if "vector_bool" in p:
                continue
            dt = extract_dtype(p)
            if dt:
                src_dtype = dt
                break
        return (src_dtype or ret_dtype, ret_dtype)
    if return_type == "void" and param_types:
        first = param_types[0]
        if first.startswith("vector_bool&"):
            dst_dtype = "bool"
        else:
            dst_dtype = extract_dtype(first) if ("&" in first or "*" in first) else None
        src_dtype = None
        for p in param_types[1:]:
            if "vector_bool" in p:
                continue
            dt = extract_dtype(p)
            if dt:
                src_dtype = dt
                break
        if dst_dtype and src_dtype:
            return (src_dtype, dst_dtype)
        if dst_dtype:
            return (dst_dtype, dst_dtype)
        if src_dtype:
            return (src_dtype, src_dtype)
    return (None, None)


def _strip_balanced_macro_calls(text: str, macro_name: str) -> str:
    out: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        idx = text.find(macro_name, i)
        if idx == -1:
            out.append(text[i:])
            break
        macro_end = idx + len(macro_name)
        if idx > 0 and (text[idx - 1].isalnum() or text[idx - 1] == "_"):
            out.append(text[i:macro_end])
            i = macro_end
            continue
        j = macro_end
        while j < n and text[j].isspace():
            j += 1
        if j >= n or text[j] != "(":
            out.append(text[i:j])
            i = j
            continue
        depth = 0
        k = j
        while k < n:
            ch = text[k]
            if ch in ('"', "'"):
                q = ch
                k += 1
                while k < n and text[k] != q:
                    k += 2 if text[k] == "\\" else 1
                k = min(n, k + 1)
                continue
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    k += 1
                    break
            k += 1
        out.append(text[i:idx])
        out.append(" ")
        i = k
    return "".join(out)


def _skip_balanced_call(text: str, pos: int, name: str) -> int | None:
    if not text.startswith(name, pos):
        return None
    n = len(text)
    j = pos + len(name)
    while j < n and text[j].isspace():
        j += 1
    if j >= n or text[j] != "(":
        return None
    depth = 0
    k = j
    while k < n:
        ch = text[k]
        if ch in ('"', "'"):
            q = ch
            k += 1
            while k < n and text[k] != q:
                k += 2 if text[k] == "\\" else 1
            k = min(n, k + 1)
            continue
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return k + 1
        k += 1
    return None


def parse_function_declaration(raw_decl: str) -> tuple[str, str, tuple[str, ...], str] | None:
    cleaned = re.sub(r"/\*.*?\*/|//[^\r\n]*", " ", raw_decl, flags=re.DOTALL)
    cleaned = _strip_balanced_macro_calls(cleaned, "ASC_DEPRECATED")
    cleaned = ATTR_RE.sub(" ", cleaned)
    cleaned = cleaned.strip()
    if not cleaned:
        return None
    if cleaned.startswith("template"):
        lt = cleaned.find("<")
        if lt == -1:
            return None
        depth = 0
        end = -1
        for idx in range(lt, len(cleaned)):
            if cleaned[idx] == "<":
                depth += 1
            elif cleaned[idx] == ">":
                depth -= 1
                if depth == 0:
                    end = idx
                    break
        if end == -1:
            return None
        after_tpl = end + 1
        cleaned = cleaned[after_tpl:].strip()
    if re.match(r"^(?:typedef|using|struct|enum|union|class|static_assert|namespace|friend)\b", cleaned):
        return None
    open_paren = cleaned.find("(")
    if open_paren == -1:
        return None
    depth = 0
    close_paren = -1
    for idx in range(open_paren, len(cleaned)):
        if cleaned[idx] == "(":
            depth += 1
        elif cleaned[idx] == ")":
            depth -= 1
            if depth == 0:
                close_paren = idx
                break
    if close_paren == -1:
        return None
    head = cleaned[:open_paren].strip()
    params_start = open_paren + 1
    params_raw = cleaned[params_start:close_paren].strip()
    head_match = re.match(r"^(.*?)\b([A-Za-z_][A-Za-z0-9_]*)$", head)
    if not head_match:
        return None
    ret_raw = head_match.group(1).strip()
    func_name = head_match.group(2)
    if not ret_raw:
        return None
    ret_tokens = [tok for tok in ret_raw.split() if tok not in QUALIFIER_TOKENS]
    if not ret_tokens:
        return None
    return_type = normalize_type_expr(" ".join(ret_tokens))
    if not params_raw or params_raw == "void":
        param_types: tuple[str, ...] = ()
    else:
        parsed_params = [strip_param_name(part) for part in split_top_level(params_raw, ",")]
        param_types = tuple(p for p in parsed_params if p)
    sig = f"{return_type} {func_name}({', '.join(param_types)})"
    return func_name, return_type, param_types, sig


@dataclass(frozen=True)
class HeaderDeclaration:
    kind: str  # "function" or "macro"
    name: str
    decl_start: int
    decl_end: int
    indent: str
    comment_span: tuple[int, int] | None
    override_id: str | None
    archs: tuple[str, ...]
    signature: str | None
    return_type: str | None
    param_types: tuple[str, ...]
    src_dtype: str | None
    dst_dtype: str | None
    ingroup: str | None = None
    is_deprecated: bool = False


def _line_indent(text: str, pos: int) -> str:
    line_start = text.rfind("\n", 0, pos) + 1
    segment = text[line_start:pos]
    return segment if segment.strip() == "" else ""


def _parse_comment_metadata(comment_text: str) -> tuple[str | None, tuple[str, ...], str | None]:
    oid_match = OVERRIDE_ID_RE.search(comment_text)
    arch_match = ARCHS_RE.search(comment_text)
    ig_match = INGROUP_RE.search(comment_text)
    archs: tuple[str, ...] = ()
    if arch_match:
        archs = tuple(tok for tok in re.split(r"[\s,;/]+", arch_match.group(1).strip()) if tok)
    return (oid_match.group(1) if oid_match else None, archs, ig_match.group(1) if ig_match else None)


def parse_header_declarations(text: str) -> list[HeaderDeclaration]:
    """Parse top-level C/C++ function declarations and #define macros with attached Doxygen blocks."""
    declarations: list[HeaderDeclaration] = []
    n = len(text)
    i = 0
    pending_comment: tuple[int, int] | None = None
    pending_deprecated = False

    while i < n:
        if text[i].isspace():
            i += 1
            continue
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            if end == -1:
                break
            end += 2
            if text.startswith("/**", i) and not text.startswith("/***", i):
                block = text[i:end]
                if not re.search(r"(?m)^\s*\*?\s*@(?:file|defgroup)\b", block):
                    pending_comment = (i, end)
            i = end
            continue
        if text.startswith("//", i):
            nl = text.find("\n", i)
            i = n if nl == -1 else nl + 1
            continue
        if text[i] == "#":
            start = i
            while i < n:
                nl = text.find("\n", i)
                if nl == -1:
                    i = n
                    break
                line = text[i:nl]
                i = nl + 1
                if not line.rstrip("\r").endswith("\\"):
                    break
            directive = text[start:i]
            macro_match = MACRO_RE.match(directive)
            if macro_match:
                name = macro_match.group(1)
                if pending_comment:
                    c_start, c_end = pending_comment
                    oid, archs, ingroup = _parse_comment_metadata(text[c_start:c_end])
                else:
                    oid, archs, ingroup = None, (), None
                declarations.append(
                    HeaderDeclaration(
                        kind="macro",
                        name=name,
                        decl_start=start,
                        decl_end=i,
                        indent=_line_indent(text, start),
                        comment_span=pending_comment,
                        override_id=oid,
                        archs=archs,
                        signature=None,
                        return_type=None,
                        param_types=(),
                        src_dtype=None,
                        dst_dtype=None,
                        ingroup=ingroup,
                    )
                )
            pending_comment = None
            pending_deprecated = False
            continue
        if text[i] in ("}", ";"):
            pending_comment = None
            pending_deprecated = False
            i += 1
            continue
        if text.startswith("[[", i):
            end_attr = text.find("]]", i + 2)
            if end_attr != -1:
                i = end_attr + 2
                continue
        if text.startswith("ASC_DEPRECATED", i):
            after_dep = _skip_balanced_call(text, i, "ASC_DEPRECATED")
            if after_dep is not None:
                pending_deprecated = True
                i = after_dep
                continue

        decl_start = i
        brace_depth = 0
        paren_depth = 0
        body_open = -1
        is_wrapper = False
        while i < n:
            ch = text[i]
            if text.startswith("/*", i):
                end = text.find("*/", i + 2)
                i = n if end == -1 else end + 2
                continue
            if text.startswith("//", i):
                nl = text.find("\n", i)
                i = n if nl == -1 else nl + 1
                continue
            if ch in ('"', "'"):
                quote = ch
                i += 1
                while i < n and text[i] != quote:
                    i += 2 if text[i] == "\\" else 1
                i = min(n, i + 1)
                continue
            if ch == "(":
                paren_depth += 1
            elif ch == ")":
                paren_depth = max(0, paren_depth - 1)
            elif ch == "{":
                if brace_depth == 0:
                    prefix_end = i + 1
                    prefix = text[decl_start:prefix_end].strip()
                    if WRAPPER_BLOCK_RE.match(prefix):
                        is_wrapper = True
                        i += 1
                        break
                    body_open = i
                brace_depth += 1
            elif ch == "}":
                brace_depth -= 1
                if brace_depth == 0:
                    i += 1
                    break
            elif ch == ";" and brace_depth == 0 and paren_depth == 0:
                i += 1
                break
            i += 1

        if is_wrapper:
            pending_comment = None
            pending_deprecated = False
            continue

        decl_end = i
        header_end = body_open if body_open != -1 else decl_end - 1
        header_part = text[decl_start:header_end]
        parsed = parse_function_declaration(header_part)
        if parsed is not None:
            func_name, return_type, param_types, signature = parsed
            if pending_comment:
                c_start, c_end = pending_comment
                oid, archs, ingroup = _parse_comment_metadata(text[c_start:c_end])
            else:
                oid, archs, ingroup = None, (), None
            src_dtype, dst_dtype = infer_src_dst_dtypes(return_type, param_types)
            declarations.append(
                HeaderDeclaration(
                    kind="function",
                    name=func_name,
                    decl_start=decl_start,
                    decl_end=decl_end,
                    indent=_line_indent(text, decl_start),
                    comment_span=pending_comment,
                    override_id=oid,
                    archs=archs,
                    signature=signature,
                    return_type=return_type,
                    param_types=param_types,
                    src_dtype=src_dtype,
                    dst_dtype=dst_dtype,
                    ingroup=ingroup,
                    is_deprecated=pending_deprecated,
                )
            )
        pending_comment = None
        pending_deprecated = False

    return declarations


def content_sha256(obj: Any) -> str:
    payload = json.dumps(obj, sort_keys=True, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(payload).hexdigest()
