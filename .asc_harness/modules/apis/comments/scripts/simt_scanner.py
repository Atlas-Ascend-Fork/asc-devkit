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

"""Lightweight read-only scanner for native `include/simt_api/**/*.h` headers.

Scans upstream `include/simt_api/` headers directly without modifying SDK files
or requiring a pre-built SQLite index. Extracts function/template prototypes,
public macros, enclosing namespaces/classes, line ranges, and any attached
Doxygen/line comments so both current uncommented SIMT headers and future
comment-enriched SIMT headers are searchable immediately.
"""

from __future__ import annotations

import fnmatch
from pathlib import Path
import re


SIMT_REL_ROOT = Path("include/simt_api")

HEADER_CATEGORIES: dict[str, str] = {
    "asc_simt.h": "entry",
    "common_functions.h": "launch",
    "device_sync_functions.h": "sync",
    "device_warp_functions.h": "warp",
    "device_atomic_functions.h": "atomic",
    "device_functions.h": "cast_mem",
    "device_types.h": "types",
    "math_functions.h": "math",
    "math_constants.h": "constants",
    "vector_functions.h": "vector_types",
    "cooperative_groups.h": "cooperative_groups",
    "asc_fp16.h": "fp16",
    "asc_bf16.h": "bf16",
    "asc_fp8.h": "fp8",
    "kernel_simt_intf.h": "cpp_entry",
    "kernel_simt_common_intf.h": "cpp_thread_index",
    "kernel_simt_utils.h": "cpp_launch",
    "kernel_simt_warp_level_intf.h": "cpp_warp_sync",
    "kernel_simt_atomic_intf.h": "cpp_atomic",
    "kernel_simt_math_intf.h": "cpp_math",
    "kernel_simt_transcendental_intf.h": "cpp_transcendental",
    "kernel_simt_bessel_intf.h": "cpp_bessel",
    "kernel_simt_cast_intf.h": "cpp_cast",
    "kernel_simt_cmp_intf.h": "cpp_compare",
    "kernel_simt_print_intf.h": "cpp_debug",
}

DTYPE_ALIASES: dict[str, tuple[str, ...]] = {
    "fp16": ("half", "half2", "fp16"),
    "f16": ("half", "half2", "fp16"),
    "float16": ("half", "half2", "fp16"),
    "half": ("half", "half2", "fp16"),
    "half2": ("half2",),
    "bf16": ("bfloat16", "bfloat16_t", "bfloat16x2_t", "bf16"),
    "bfloat16": ("bfloat16", "bfloat16_t", "bfloat16x2_t", "bf16"),
    "bfloat16_t": ("bfloat16_t", "bfloat16x2_t", "bfloat16", "bf16"),
    "fp32": ("float", "float2", "float3", "float4", "fp32"),
    "f32": ("float", "float2", "float3", "float4", "fp32"),
    "float32": ("float", "float2", "float3", "float4", "fp32"),
    "float": ("float", "float2", "float3", "float4", "fp32"),
    "fp64": ("double", "fp64"),
    "f64": ("double", "fp64"),
    "float64": ("double", "fp64"),
    "double": ("double", "fp64"),
    "fp8": ("fp8", "hifloat8", "hifloat8x2_t", "float8_e4m3x2_t", "float8_e5m2x2_t", "hif8", "e4m3", "e5m2"),
    "f8": ("fp8", "hifloat8", "hifloat8x2_t", "float8_e4m3x2_t", "float8_e5m2x2_t", "hif8", "e4m3", "e5m2"),
    "i32": ("int32_t", "int"),
    "s32": ("int32_t", "int"),
    "int": ("int32_t", "int"),
    "int32": ("int32_t", "int"),
    "int32_t": ("int32_t", "int"),
    "u32": ("uint32_t",),
    "uint32": ("uint32_t",),
    "uint32_t": ("uint32_t",),
    "i64": ("int64_t",),
    "s64": ("int64_t",),
    "int64": ("int64_t",),
    "int64_t": ("int64_t",),
    "u64": ("uint64_t",),
    "uint64": ("uint64_t",),
    "uint64_t": ("uint64_t",),
    "i16": ("int16_t",),
    "s16": ("int16_t",),
    "int16": ("int16_t",),
    "int16_t": ("int16_t",),
    "u16": ("uint16_t",),
    "uint16": ("uint16_t",),
    "uint16_t": ("uint16_t",),
    "i8": ("int8_t",),
    "s8": ("int8_t",),
    "int8": ("int8_t",),
    "int8_t": ("int8_t",),
    "u8": ("uint8_t",),
    "uint8": ("uint8_t",),
    "uint8_t": ("uint8_t",),
    "long": ("long", "slongtype"),
    "slongtype": ("long", "slongtype"),
    "ulongtype": ("ulongtype",),
    "bool": ("bool",),
    "b1": ("bool",),
}
_SIMT_QUERY_STOPWORDS = frozenset({"to", "for", "of", "the", "a", "an", "in", "on", "with", "from", "and"})
_SIMT_QUERY_SYNONYMS: dict[str, tuple[str, ...]] = {
    "syncthreads": ("sync", "barrier", "threads"),
    "__syncthreads": ("sync", "barrier", "threads"),
    "barrier": ("sync", "fence"),
    "float32": ("float",),
    "fp32": ("float",),
    "f32": ("float",),
    "float16": ("half",),
    "fp16": ("half",),
    "f16": ("half",),
    "bf16": ("bfloat16",),
    "s8": ("int8",),
    "i8": ("int8",),
    "s32": ("int32",),
    "i32": ("int32",),
    "reduction": ("reduce",),
    "multiply": ("mul",),
    "cache": ("ldcg", "ldca", "stcg", "ldcs", "stcs"),
}

_C_TYPE_NORMALIZERS: tuple[tuple[re.Pattern[str], str], ...] = (
    (re.compile(r"(?<![a-z0-9_])unsigned\s+long\s+long(?:\s+int)?(?![a-z0-9_])"), "uint64_t"),
    (re.compile(r"(?<![a-z0-9_])(?:signed\s+)?long\s+long(?:\s+int)?(?![a-z0-9_])"), "int64_t"),
    (re.compile(r"(?<![a-z0-9_])unsigned\s+short(?:\s+int)?(?![a-z0-9_])"), "uint16_t"),
    (re.compile(r"(?<![a-z0-9_])(?:signed\s+)?short(?:\s+int)?(?![a-z0-9_])"), "int16_t"),
    (re.compile(r"(?<![a-z0-9_])unsigned\s+long(?:\s+int)?(?![a-z0-9_])"), "ulongtype"),
    (re.compile(r"(?<![a-z0-9_])(?:signed\s+long(?:\s+int)?|long\s+int)(?![a-z0-9_])"), "slongtype"),
    (re.compile(r"(?<![a-z0-9_])unsigned\s+int(?![a-z0-9_])"), "uint32_t"),
    (re.compile(r"(?<![a-z0-9_])signed\s+int(?![a-z0-9_])"), "int32_t"),
    (re.compile(r"(?<![a-z0-9_])unsigned\s+char(?![a-z0-9_])"), "uint8_t"),
    (re.compile(r"(?<![a-z0-9_])signed\s+char(?![a-z0-9_])"), "int8_t"),
)

INTERNAL_NAMESPACES = frozenset({"__asc_simt_vf"})
SKIPPED_NAMESPACES = frozenset({"details", "detail"})

DECL_HINTS = ("__SIMT_DEVICE_FUNCTIONS_DECL__", "__simt_callee__", "__simt_vf__", "__aicore__", "__global__")

CONTROL_KEYWORDS = frozenset(
    {
        "if",
        "for",
        "while",
        "switch",
        "catch",
        "return",
        "sizeof",
        "alignof",
        "decltype",
        "static_assert",
        "typedef",
        "using",
        "friend",
        "namespace",
        "class",
        "struct",
        "enum",
        "union",
        "operator",
        "new",
        "delete",
    }
)

SKIP_MACRO_PREFIXES = (
    "INCLUDE_SIMT_API_",
    "ASCENDC_MODULE_SIMT_",
    "__ASCENDC_",
    "__UNDEF_",
    "__SIMT_DEVICE_FUNCTIONS_DECL__",
    "SPLIT_CORE_VEC",
)

NS_OPEN_RE = re.compile(r"^\s*namespace\s+([A-Za-z_][A-Za-z0-9_:]*)\s*\{")
TYPE_OPEN_RE = re.compile(r"^\s*(?:class|struct)\s+(?:alignas\s*\([^)]*\)\s+)?([A-Za-z_][A-Za-z0-9_]*)\b")
ACCESS_RE = re.compile(r"^\s*(public|protected|private)\s*:")
DEFINE_RE = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)\b(.*)$")
BRIEF_RE = re.compile(r"(?:@|\\)brief\s+(.+)")
DOXY_TAG_RE = re.compile(
    r"(?:@|\\)(param|tparam|return|ingroup|archs|note|warning|pipeline|"
    r"boundary|max_ulp|rounding|sync|alignment|paired_api)\b\s*(.*)"
)
MAX_INLINE_SLICE_LINES = 30


def _split_subwords(text: str) -> list[str]:
    """Split snake_case, camelCase, and digits-bounded identifiers into lowercase tokens."""
    if not text:
        return []
    tokens: list[str] = []
    seen: set[str] = set()
    for raw in re.findall(r"[A-Za-z0-9]+", text):
        low = raw.lower()
        if low and low not in seen:
            seen.add(low)
            tokens.append(low)
        # Split camelCase: WarpShflXorSync -> Warp, Shfl, Xor, Sync
        parts = re.findall(r"[A-Z]+(?=[A-Z][a-z]|\d|$)|[A-Z]?[a-z]+|\d+", raw)
        for part in parts:
            pl = part.lower()
            if pl and pl not in seen:
                seen.add(pl)
                tokens.append(pl)
    return tokens


def _strip_comments_from_line(line: str) -> str:
    """Remove // comments and single-line /* ... */ comments for structural brace counting."""
    s = re.sub(r"/\*.*?\*/", "", line)
    idx = s.find("//")
    if idx >= 0:
        s = s[:idx]
    return s


def _is_file_header_comment(block_lines: list[str]) -> bool:
    joined = "\n".join(block_lines)
    if "Copyright" in joined or "LICENSE" in joined or "License" in joined:
        return True
    if re.search(r"(?:@|\\)file\b", joined):
        return True
    return False


def _clean_comment_lines(block_lines: list[str]) -> str:
    cleaned: list[str] = []
    for raw in block_lines:
        s = raw.strip()
        s = re.sub(r"^/\*\*?", "", s)
        s = re.sub(r"\*/$", "", s)
        s = re.sub(r"^///?", "", s)
        s = re.sub(r"^\*\s?", "", s)
        s = s.strip()
        if s:
            cleaned.append(s)
    return "\n".join(cleaned)


def _extract_brief(comment_text: str) -> str:
    if not comment_text:
        return ""
    m = BRIEF_RE.search(comment_text)
    if m:
        return m.group(1).strip()
    for line in comment_text.splitlines():
        s = line.strip()
        if s and not s.startswith(("@", "\\")):
            return s
    return ""


def _extract_doxygen_tags(comment_text: str) -> dict[str, list[str]]:
    tags: dict[str, list[str]] = {}
    if not comment_text:
        return tags
    for line in comment_text.splitlines():
        m = DOXY_TAG_RE.search(line)
        if m:
            tag = m.group(1)
            val = m.group(2).strip()
            tags.setdefault(tag, []).append(val)
    return tags


def _skip_macro(name: str) -> bool:
    if any(name.startswith(p) for p in SKIP_MACRO_PREFIXES):
        return True
    if name.endswith(("_H", "_H__")) and name.isupper():
        return True
    return False


def _find_matching_paren(text: str, open_idx: int) -> int:
    depth = 0
    for i in range(open_idx, len(text)):
        ch = text[i]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return i
    return -1


def _count_params(param_str: str) -> int:
    s = param_str.strip()
    if not s or s == "void":
        return 0
    count = 1
    angle = 0
    paren = 0
    for ch in s:
        if ch == "<":
            angle += 1
        elif ch == ">" and angle > 0:
            angle -= 1
        elif ch == "(":
            paren += 1
        elif ch == ")" and paren > 0:
            paren -= 1
        elif ch == "," and angle == 0 and paren == 0:
            count += 1
    return count


def _parse_func_signature(proto_text: str, class_name: str | None) -> tuple[str, int] | None:
    """Extract (api_name, arity) from a normalized single-line function prototype."""
    # Remove leading template<...> if present
    s = proto_text.strip()
    while s.startswith("template"):
        lt = s.find("<")
        if lt < 0:
            break
        depth = 0
        end_tpl = -1
        for i in range(lt, len(s)):
            if s[i] == "<":
                depth += 1
            elif s[i] == ">":
                depth -= 1
                if depth == 0:
                    end_tpl = i
                    break
        if end_tpl < 0:
            return None
        after_tpl = end_tpl + 1
        s = s[after_tpl:].strip()

    # Reject operator overloads, using, typedef, friend, static_assert
    if re.search(r"\boperator\b", s):
        return None
    if re.match(r"^(?:using|typedef|friend|static_assert)\b", s):
        return None

    # Find parameter list '(' (skip attribute parens like __attribute__((...)) or alignas(...))
    cleaned = re.sub(r"__attribute__\s*\(\([^)]*\)\)", " ", s)
    cleaned = re.sub(r"alignas\s*\([^)]*\)", " ", cleaned)
    open_idx = cleaned.find("(")
    if open_idx < 0:
        return None
    close_idx = _find_matching_paren(cleaned, open_idx)
    if close_idx < 0:
        return None

    prefix = cleaned[:open_idx].strip()
    param_start = open_idx + 1
    params = cleaned[param_start:close_idx]
    m = re.search(r"([A-Za-z_~][A-Za-z0-9_]*)\s*$", prefix)
    if not m:
        return None
    name = m.group(1)
    if name.startswith("~") or name in CONTROL_KEYWORDS:
        return None
    if class_name and name == class_name:
        return None

    # Require a return type (non-empty prefix before function name after stripping decl qualifiers)
    ret_part = prefix[: m.start()].strip()
    for q in (*DECL_HINTS, "inline", "static", "constexpr", "extern", "virtual", "explicit"):
        ret_part = re.sub(rf"\b{re.escape(q)}\b", "", ret_part)
    ret_part = ret_part.strip()
    if not ret_part:
        return None

    return name, _count_params(params)


def _header_category(rel_posix: str) -> str:
    fname = Path(rel_posix).name
    if fname in HEADER_CATEGORIES:
        return HEADER_CATEGORIES[fname]
    stem = Path(rel_posix).stem
    if "/cpp/" in rel_posix:
        return f"cpp_{stem}"
    return stem


def _list_simt_headers(sdk_root: Path) -> list[Path]:
    simt_root = (sdk_root / SIMT_REL_ROOT).resolve()
    if not simt_root.is_dir():
        return []
    out: list[Path] = []
    for path in sorted(simt_root.rglob("*.h")):
        if path.is_file():
            try:
                path.resolve().relative_to(simt_root)
            except ValueError:
                continue
            out.append(path)
    return out


def parse_simt_header(sdk_root: Path, header_path: Path) -> list[dict]:
    """Parse one native SIMT header file read-only into structured declaration records."""
    rel_posix = header_path.resolve().relative_to(sdk_root.resolve()).as_posix()
    category = _header_category(rel_posix)
    lines = header_path.read_text(encoding="utf-8", errors="replace").splitlines()
    n_lines = len(lines)

    records: list[dict] = []
    # Scope stack entries: {"kind": "namespace"|"type"|"other", "name": str|None, "access": str, "depth": int}
    scopes: list[dict] = []
    brace_depth = 0

    pending_comment_lines: list[str] = []
    pending_comment_start: int | None = None
    pending_comment_end: int | None = None

    pending_template_lines: list[str] = []
    pending_template_start: int | None = None

    def current_namespaces() -> list[str]:
        return [sc["name"] for sc in scopes if sc["kind"] == "namespace" and sc["name"]]

    def in_skipped_namespace() -> bool:
        return any(ns in SKIPPED_NAMESPACES for ns in current_namespaces())

    def current_type_scope() -> dict | None:
        for sc in reversed(scopes):
            if sc["kind"] == "type":
                return sc
        return None

    def take_attached_comment(target_line_1b: int) -> tuple[int | None, str]:
        nonlocal pending_comment_lines, pending_comment_start, pending_comment_end
        if pending_comment_start is None or pending_comment_end is None:
            return None, ""
        gap = target_line_1b - pending_comment_end
        is_doxy = bool(pending_comment_lines and pending_comment_lines[0].lstrip().startswith(("/**", "///", "/*!")))
        max_gap = 2 if is_doxy else 1
        if gap <= max_gap and not _is_file_header_comment(pending_comment_lines):
            start = pending_comment_start
            text = _clean_comment_lines(pending_comment_lines)
        else:
            start = None
            text = ""
        pending_comment_lines = []
        pending_comment_start = None
        pending_comment_end = None
        return start, text

    def clear_pending_template() -> None:
        nonlocal pending_template_lines, pending_template_start
        pending_template_lines = []
        pending_template_start = None

    def push_brace_scopes(
        line_text: str, opening_kind: str | None = None, opening_name: str | None = None, default_access: str = "public"
    ) -> None:
        nonlocal brace_depth
        code = _strip_comments_from_line(line_text)
        # Strip string/char literals for brace safety
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', code)
        code = re.sub(r"'(?:\\.|[^'\\])*'", "''", code)
        used_opening = False
        for ch in code:
            if ch == "{":
                brace_depth += 1
                if opening_kind and not used_opening:
                    scopes.append(
                        {"kind": opening_kind, "name": opening_name, "access": default_access, "depth": brace_depth}
                    )
                    used_opening = True
                else:
                    scopes.append({"kind": "other", "name": None, "access": "public", "depth": brace_depth})
            elif ch == "}":
                while scopes and scopes[-1]["depth"] >= brace_depth:
                    scopes.pop()
                if brace_depth > 0:
                    brace_depth -= 1

    i = 0
    while i < n_lines:
        raw = lines[i]
        stripped = raw.strip()
        line_no = i + 1

        # 1. Blank line
        if not stripped:
            if pending_comment_end is not None and line_no - pending_comment_end > 2:
                pending_comment_lines = []
                pending_comment_start = None
                pending_comment_end = None
            i += 1
            continue

        # 2. Block comment /* ... */
        if stripped.startswith("/*"):
            c_start = line_no
            block = [raw]
            if "*/" not in stripped[2:]:
                i += 1
                while i < n_lines:
                    block.append(lines[i])
                    if "*/" in lines[i]:
                        break
                    i += 1
            c_end = i + 1
            pending_comment_lines = block
            pending_comment_start = c_start
            pending_comment_end = c_end
            i += 1
            continue

        # 3. Line comment // ...
        if stripped.startswith("//"):
            if (
                pending_comment_end == line_no - 1
                and pending_comment_lines
                and pending_comment_lines[-1].lstrip().startswith("//")
            ):
                pending_comment_lines.append(raw)
                pending_comment_end = line_no
            else:
                pending_comment_lines = [raw]
                pending_comment_start = line_no
                pending_comment_end = line_no
            i += 1
            continue

        # 4. Preprocessor directive (#define / #if / #include / ...)
        if stripped.startswith("#"):
            m_def = DEFINE_RE.match(raw)
            if m_def:
                macro_name = m_def.group(1)
                macro_lines = [raw]
                while macro_lines[-1].rstrip().endswith("\\") and i + 1 < n_lines:
                    i += 1
                    macro_lines.append(lines[i])
                end_line = i + 1
                if not _skip_macro(macro_name) and not in_skipped_namespace():
                    c_start, c_text = take_attached_comment(line_no)
                    sig = " ".join(ln.rstrip("\\").strip() for ln in macro_lines)
                    sig = re.sub(r"\s+", " ", sig).strip()
                    slice_start = c_start if c_start is not None else line_no
                    records.append(
                        {
                            "scope": "simt",
                            "kind": "macro",
                            "api_name": macro_name,
                            "qualified_name": macro_name,
                            "namespace": "",
                            "class_name": "",
                            "header": rel_posix,
                            "category": category,
                            "comment_start_line": c_start,
                            "decl_start_line": line_no,
                            "decl_end_line": end_line,
                            "slice_start_line": slice_start,
                            "slice_end_line": end_line,
                            "read_offset": slice_start - 1,
                            "read_limit": end_line - slice_start + 1,
                            "arity": None,
                            "signature": sig,
                            "has_comment": bool(c_text),
                            "brief": _extract_brief(c_text),
                            "comment_text": c_text,
                            "doxygen_tags": _extract_doxygen_tags(c_text),
                        }
                    )
                else:
                    pending_comment_lines = []
                    pending_comment_start = None
                    pending_comment_end = None
            clear_pending_template()
            i += 1
            continue

        # 5. Access specifier inside class/struct
        m_acc = ACCESS_RE.match(stripped)
        if m_acc:
            tscope = current_type_scope()
            if tscope is not None:
                tscope["access"] = m_acc.group(1)
            clear_pending_template()
            i += 1
            continue

        # 6. Namespace opening
        m_ns = NS_OPEN_RE.match(raw)
        if m_ns:
            clear_pending_template()
            pending_comment_lines = []
            pending_comment_start = None
            pending_comment_end = None
            push_brace_scopes(raw, opening_kind="namespace", opening_name=m_ns.group(1))
            i += 1
            continue

        # 7. Template prefix line(s)
        if stripped.startswith("template") and re.match(r"^template\s*<", stripped):
            tpl_start = line_no
            tpl_lines = [raw]
            angle_balance = stripped.count("<") - stripped.count(">")
            while angle_balance > 0 and i + 1 < n_lines:
                i += 1
                tpl_lines.append(lines[i])
                ln_code = _strip_comments_from_line(lines[i])
                angle_balance += ln_code.count("<") - ln_code.count(">")
            # Could be single-line `template <...> __SIMT_... inline ...;`
            joined_tpl = " ".join(_strip_comments_from_line(ln).strip() for ln in tpl_lines)
            # Check if there is trailing declaration text after closing '>'
            lt = joined_tpl.find("<")
            end_gt = -1
            if lt >= 0:
                d = 0
                for idx_c in range(lt, len(joined_tpl)):
                    if joined_tpl[idx_c] == "<":
                        d += 1
                    elif joined_tpl[idx_c] == ">":
                        d -= 1
                        if d == 0:
                            end_gt = idx_c
                            break
            if end_gt >= 0:
                after_gt = end_gt + 1
                trailing = joined_tpl[after_gt:].strip()
            else:
                trailing = ""
            if not trailing:
                pending_template_lines = tpl_lines
                pending_template_start = tpl_start
                i += 1
                continue
            # Fall through if declaration continues on the same line
            pending_template_lines = []
            pending_template_start = None

        # 8. Class / struct opening (track scope so public methods inside cooperative_groups work)
        m_type = TYPE_OPEN_RE.match(raw)
        if m_type and not any(h in raw for h in DECL_HINTS):
            kind_kw = "struct" if stripped.startswith("struct") else "class"
            default_acc = "public" if kind_kw == "struct" else "private"
            type_name = m_type.group(1)
            clear_pending_template()
            pending_comment_lines = []
            pending_comment_start = None
            pending_comment_end = None
            # Forward declaration `class foo;` vs definition spanning lines to `{`
            code_here = _strip_comments_from_line(raw)
            if "{" in code_here:
                push_brace_scopes(raw, opening_kind="type", opening_name=type_name, default_access=default_acc)
                i += 1
                continue
            if ";" not in code_here:
                # Multi-line inheritance list before `{`
                while i + 1 < n_lines:
                    i += 1
                    next_code = _strip_comments_from_line(lines[i])
                    if "{" in next_code:
                        push_brace_scopes(
                            lines[i], opening_kind="type", opening_name=type_name, default_access=default_acc
                        )
                        break
                    if ";" in next_code:
                        break
                i += 1
                continue
            i += 1
            continue

        # 9. Function / method declaration or inline definition
        has_decl_hint = any(h in raw for h in DECL_HINTS)
        tscope = current_type_scope()
        inside_function_body = any(sc["kind"] == "other" for sc in scopes)
        if has_decl_hint and not inside_function_body:
            decl_start = pending_template_start if pending_template_start is not None else line_no
            decl_buf = list(pending_template_lines) + [raw]
            clear_pending_template()

            # Accumulate until `;` or `{`
            code_accum = _strip_comments_from_line(raw)
            while ";" not in code_accum and "{" not in code_accum and i + 1 < n_lines:
                i += 1
                decl_buf.append(lines[i])
                code_accum += " " + _strip_comments_from_line(lines[i])

            decl_end = i + 1
            has_body = "{" in code_accum and (";" not in code_accum or code_accum.index("{") < code_accum.index(";"))

            proto_parts = []
            for ln in decl_buf:
                c = _strip_comments_from_line(ln)
                if "{" in c:
                    c = c[: c.index("{")]
                proto_parts.append(c.strip())
            proto_norm = re.sub(r"\s+", " ", " ".join(p for p in proto_parts if p)).strip()
            if proto_norm.endswith(";"):
                proto_clean = proto_norm
            else:
                proto_clean = proto_norm

            # If inline body exists, advance through matching `}` cleanly
            body_end_line = decl_end
            if has_body:
                # Count braces from the line containing `{`
                body_depth = 0
                j = i
                # Backtrack to find exact line with `{` in decl_buf if needed
                first_brace_idx = i
                for k_idx in range(decl_end - 1, decl_start - 2, -1):
                    if "{" in _strip_comments_from_line(lines[k_idx]):
                        first_brace_idx = k_idx
                j = first_brace_idx
                while j < n_lines:
                    ln_code = _strip_comments_from_line(lines[j])
                    ln_code = re.sub(r'"(?:\\.|[^"\\])*"', '""', ln_code)
                    ln_code = re.sub(r"'(?:\\.|[^'\\])*'", "''", ln_code)
                    for ch in ln_code:
                        if ch == "{":
                            body_depth += 1
                        elif ch == "}":
                            body_depth -= 1
                    body_end_line = j + 1
                    if body_depth <= 0:
                        break
                    j += 1
                i = max(i, j)

            # Decide whether to keep this declaration
            keep = not in_skipped_namespace()
            if tscope is not None and tscope["access"] != "public":
                keep = False

            cls_name = tscope["name"] if tscope is not None else None
            parsed = _parse_func_signature(proto_clean, cls_name) if keep else None
            if parsed is not None:
                api_name, arity = parsed
                c_start, c_text = take_attached_comment(decl_start)
                public_ns = [ns for ns in current_namespaces() if ns not in INTERNAL_NAMESPACES]
                ns_str = "::".join(public_ns)
                qual_parts = [*public_ns, *([cls_name] if cls_name else []), api_name]
                qualified_name = "::".join(qual_parts)
                slice_start = c_start if c_start is not None else decl_start
                slice_end = min(body_end_line, decl_end + MAX_INLINE_SLICE_LINES)
                records.append(
                    {
                        "scope": "simt",
                        "kind": "function",
                        "api_name": api_name,
                        "qualified_name": qualified_name,
                        "namespace": ns_str,
                        "class_name": cls_name or "",
                        "header": rel_posix,
                        "category": category,
                        "comment_start_line": c_start,
                        "decl_start_line": decl_start,
                        "decl_end_line": decl_end,
                        "slice_start_line": slice_start,
                        "slice_end_line": slice_end,
                        "read_offset": slice_start - 1,
                        "read_limit": slice_end - slice_start + 1,
                        "arity": arity,
                        "signature": proto_clean,
                        "has_comment": bool(c_text),
                        "brief": _extract_brief(c_text),
                        "comment_text": c_text,
                        "doxygen_tags": _extract_doxygen_tags(c_text),
                    }
                )
            else:
                pending_comment_lines = []
                pending_comment_start = None
                pending_comment_end = None
            i += 1
            continue

        # 10. Other lines: track braces and reset stale pending template
        if not stripped.startswith(("template", "using", "friend")):
            clear_pending_template()
        push_brace_scopes(raw)
        i += 1

    return records


def scan_simt_headers(sdk_root: Path, *, header_filter: str | None = None) -> tuple[list[Path], list[dict]]:
    """Scan all native headers under `include/simt_api/` read-only."""
    sdk_root = Path(sdk_root).resolve()
    headers = _list_simt_headers(sdk_root)
    if header_filter:
        hf = header_filter.lower()
        headers = [h for h in headers if hf in h.resolve().relative_to(sdk_root).as_posix().lower()]
    records: list[dict] = []
    for h in headers:
        records.extend(parse_simt_header(sdk_root, h))
    return headers, records


def _normalize_c_types(text: str) -> str:
    """Normalize multi-word C integer types into canonical single-token names."""
    norm = text.lower()
    for pat, repl in _C_TYPE_NORMALIZERS:
        norm = pat.sub(repl, norm)
    return norm


_STRICT_IDENT_DTYPES = frozenset(
    {
        "int",
        "int32_t",
        "uint32_t",
        "int64_t",
        "uint64_t",
        "int16_t",
        "uint16_t",
        "int8_t",
        "uint8_t",
        "long",
        "slongtype",
        "ulongtype",
        "bool",
    }
)


def _dtype_matches(record: dict, dtype: str) -> bool:
    d_low = _normalize_c_types(dtype.strip())
    if not d_low:
        return True
    aliases = DTYPE_ALIASES.get(d_low, (d_low,))
    norm_sig = _normalize_c_types(record["signature"])
    haystack = f"{norm_sig} {record['api_name'].lower()} {record['header'].lower()}"
    for alias in aliases:
        if alias in _STRICT_IDENT_DTYPES:
            if re.search(rf"(?<![a-z0-9_]){re.escape(alias)}(?![a-z0-9_])", norm_sig):
                return True
        elif re.search(rf"(?<![a-z0-9]){re.escape(alias)}(?![a-z0-9])", haystack):
            return True
    return False


def _read_header_slice(sdk_root: Path, record: dict) -> str:
    path = (Path(sdk_root).resolve() / record["header"]).resolve()
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    start = max(0, record["slice_start_line"] - 1)
    end = min(len(lines), record["slice_end_line"])
    return "\n".join(lines[start:end])


def _public_record(record: dict, *, sdk_root: Path | None = None, include_slice: bool = False) -> dict:
    out = {
        "scope": "simt",
        "kind": record["kind"],
        "api_name": record["api_name"],
        "qualified_name": record["qualified_name"],
        "namespace": record["namespace"],
        "class_name": record["class_name"],
        "header": record["header"],
        "category": record["category"],
        "decl_start_line": record["decl_start_line"],
        "decl_end_line": record["decl_end_line"],
        "slice_start_line": record["slice_start_line"],
        "slice_end_line": record["slice_end_line"],
        "read_offset": record["read_offset"],
        "read_limit": record["read_limit"],
        "arity": record["arity"],
        "signature": record["signature"],
        "has_comment": record["has_comment"],
        "brief": record["brief"],
    }
    if record.get("doxygen_tags"):
        out["doxygen_tags"] = record["doxygen_tags"]
    if include_slice and sdk_root is not None:
        out["header_slice"] = _read_header_slice(sdk_root, record)
    return out


def simt_status(sdk_root: Path) -> dict:
    sdk_root = Path(sdk_root).resolve()
    simt_root = sdk_root / SIMT_REL_ROOT
    if not simt_root.is_dir():
        return {
            "scope": "simt",
            "status": "missing",
            "simt_root": str(simt_root),
            "counts": {"headers": 0, "functions": 0, "macros": 0, "documented": 0},
        }
    headers, records = scan_simt_headers(sdk_root)
    funcs = sum(1 for r in records if r["kind"] == "function")
    macros = sum(1 for r in records if r["kind"] == "macro")
    docs = sum(1 for r in records if r["has_comment"])
    return {
        "scope": "simt",
        "status": "available",
        "mode": "live_native_header_scan",
        "simt_root": str(simt_root),
        "counts": {
            "headers": len(headers),
            "functions": funcs,
            "macros": macros,
            "total": len(records),
            "documented": docs,
        },
    }


def catalog_simt(sdk_root: Path, *, header: str | None = None, output_format: str = "text") -> dict | str:
    sdk_root = Path(sdk_root).resolve()
    headers, records = scan_simt_headers(sdk_root, header_filter=header)
    by_header: dict[str, list[dict]] = {h.resolve().relative_to(sdk_root).as_posix(): [] for h in headers}
    for rec in records:
        by_header.setdefault(rec["header"], []).append(rec)

    entries: list[dict] = []
    for rel_posix, recs in by_header.items():
        funcs = [r for r in recs if r["kind"] == "function"]
        macros = [r for r in recs if r["kind"] == "macro"]
        documented = sum(1 for r in recs if r["has_comment"])
        namespaces = sorted({r["namespace"] for r in recs if r["namespace"]})
        unique_syms: list[str] = []
        seen: set[str] = set()
        for r in recs:
            sym = r["api_name"]
            if sym not in seen:
                seen.add(sym)
                unique_syms.append(sym)
        entries.append(
            {
                "header": rel_posix,
                "category": _header_category(rel_posix),
                "namespaces": namespaces,
                "function_count": len(funcs),
                "macro_count": len(macros),
                "unique_symbols": len(unique_syms),
                "documented_count": documented,
                "sample_symbols": unique_syms[:8],
            }
        )

    payload = {
        "scope": "simt",
        "mode": "live_native_header_scan",
        "header_count": len(entries),
        "total_declarations": len(records),
        "documented_declarations": sum(e["documented_count"] for e in entries),
        "headers": entries,
    }
    if output_format == "json":
        return payload

    lines = [
        f"SIMT Native Headers Catalog ({len(entries)} headers, {len(records)} declarations, "
        f"{payload['documented_declarations']} with comments):"
    ]
    for e in entries:
        ns_tag = f" ns={','.join(e['namespaces'])}" if e["namespaces"] else ""
        samples = ", ".join(e["sample_symbols"][:5]) if e["sample_symbols"] else "(umbrella/types)"
        lines.append(
            f"- {e['header']} [{e['category']}] funcs={e['function_count']} macros={e['macro_count']}"
            f" syms={e['unique_symbols']}{ns_tag} | {samples}"
        )
    return "\n".join(lines)


def _score_record(record: dict, query: str, q_tokens: list[str]) -> float:
    q_low = query.strip().lower()
    api_low = record["api_name"].lower()
    qual_low = record["qualified_name"].lower()
    hdr_low = record["header"].lower()
    cat_low = record["category"].lower()
    sig_low = record["signature"].lower()
    cmt_low = record["comment_text"].lower()

    api_words = set(_split_subwords(record["api_name"]))
    qual_words = set(_split_subwords(record["qualified_name"]))
    all_words = (
        api_words
        | qual_words
        | set(_split_subwords(hdr_low))
        | set(_split_subwords(cat_low))
        | set(_split_subwords(sig_low))
        | set(_split_subwords(cmt_low))
    )
    combined = f"{qual_low} {hdr_low} {cat_low} {sig_low} {cmt_low}"

    # Every query token must match somewhere (word or substring)
    for tok in q_tokens:
        if tok not in all_words and tok not in combined:
            return 0.0

    score = 0.0
    if q_low == api_low or q_low == qual_low:
        score += 1000.0
    elif api_low.startswith(q_low) or qual_low.startswith(q_low):
        score += 450.0
    elif q_low in api_low:
        score += 320.0
    elif q_low in qual_low:
        score += 260.0

    for tok in q_tokens:
        if tok in api_words:
            score += 90.0
        elif tok in api_low:
            score += 65.0
        elif tok in qual_words:
            score += 55.0
        elif tok in cmt_low:
            score += 40.0
        elif tok in cat_low or tok in hdr_low:
            score += 30.0
        elif tok in sig_low:
            score += 20.0

    # Slight preference for documented declarations and top-level/free APIs on ties
    if record["has_comment"]:
        score += 5.0
    if not record["class_name"]:
        score += 3.0
    return score


def _score_record_relaxed(record: dict, raw_idents: set[str], term_groups: list[list[str]]) -> tuple[int, float]:
    """Score a SIMT record under relaxed OR matching (distinct term groups matched + relevance score)."""
    api_low = record["api_name"].lower()
    qual_low = record["qualified_name"].lower()
    hdr_low = record["header"].lower()
    cat_low = record["category"].lower()
    sig_low = record["signature"].lower()
    cmt_low = record["comment_text"].lower()

    api_words = set(_split_subwords(record["api_name"]))
    qual_words = set(_split_subwords(record["qualified_name"]))
    all_words = (
        api_words
        | qual_words
        | set(_split_subwords(hdr_low))
        | set(_split_subwords(cat_low))
        | set(_split_subwords(sig_low))
        | set(_split_subwords(cmt_low))
    )
    combined = f"{qual_low} {hdr_low} {cat_low} {sig_low} {cmt_low}"

    score = 0.0
    matched_groups = 0
    if api_low in raw_idents or qual_low in raw_idents:
        score += 700.0
        matched_groups += 2

    for grp in term_groups:
        best_term_score = 0.0
        for idx_t, tok in enumerate(grp):
            if tok == "asc":
                continue
            discount = 1.0 if idx_t == 0 else 0.75
            if tok in api_words:
                cand = 95.0 * discount
            elif tok in api_low:
                cand = 70.0 * discount
            elif tok in qual_words:
                cand = 60.0 * discount
            elif tok in cat_low or tok in hdr_low:
                cand = 45.0 * discount
            elif tok in cmt_low:
                cand = 40.0 * discount
            elif tok in all_words or tok in combined:
                cand = 20.0 * discount
            else:
                cand = 0.0
            if cand > best_term_score:
                best_term_score = cand
        if best_term_score > 0.0:
            matched_groups += 1
            score += best_term_score

    if score <= 0.0:
        return 0, 0.0
    if record["has_comment"]:
        score += 5.0
    if not record["class_name"]:
        score += 3.0
    return matched_groups, score


def search_simt(
    sdk_root: Path,
    *,
    query: str | None = None,
    api: str | None = None,
    dtype: str | None = None,
    header: str | None = None,
    arity: int | None = None,
    limit: int = 20,
) -> dict:
    sdk_root = Path(sdk_root).resolve()
    _, records = scan_simt_headers(sdk_root, header_filter=header)

    filtered: list[dict] = []
    api_pat = api.strip().lower() if api else None
    for rec in records:
        if api_pat:
            an = rec["api_name"].lower()
            qn = rec["qualified_name"].lower()
            if "*" in api_pat or "?" in api_pat:
                if not (fnmatch.fnmatchcase(an, api_pat) or fnmatch.fnmatchcase(qn, api_pat)):
                    continue
            else:
                if an != api_pat and qn != api_pat:
                    continue
        if dtype and not _dtype_matches(rec, dtype):
            continue
        if arity is not None and rec["arity"] != arity:
            continue
        filtered.append(rec)

    relaxed_match = False
    match_mode = "filter_only"

    if query and query.strip():
        q_tokens = [t for t in _split_subwords(query) if t not in _SIMT_QUERY_STOPWORDS] or _split_subwords(query)
        match_mode = "strict_and"
        scored: list[tuple[float, dict]] = []
        for rec in filtered:
            sc = _score_record(rec, query, q_tokens)
            if sc > 0:
                scored.append((sc, rec))
        scored.sort(key=lambda item: (-item[0], item[1]["header"], item[1]["decl_start_line"]))
        matched = [rec for _, rec in scored]

        if not matched:
            raw_idents: set[str] = set()
            for tok in re.findall(r"[A-Za-z0-9_]+", query):
                low_tok = tok.lower()
                if low_tok not in _SIMT_QUERY_STOPWORDS:
                    raw_idents.add(low_tok)
            term_groups: list[list[str]] = []
            seen_g: set[str] = set()
            for tok in raw_idents | set(q_tokens):
                if tok in seen_g or tok == "asc":
                    continue
                seen_g.add(tok)
                grp = [tok]
                for sub_t in _split_subwords(tok):
                    if sub_t != "asc" and sub_t not in grp:
                        grp.append(sub_t)
                for syn in _SIMT_QUERY_SYNONYMS.get(tok, ()):
                    if syn not in grp:
                        grp.append(syn)
                term_groups.append(grp)
            relaxed_scored: list[tuple[int, float, dict]] = []
            for rec in filtered:
                m_cnt, sc = _score_record_relaxed(rec, raw_idents, term_groups)
                if sc > 0:
                    relaxed_scored.append((m_cnt, sc, rec))
            relaxed_scored.sort(key=lambda item: (-item[0], -item[1], item[2]["header"], item[2]["decl_start_line"]))
            if relaxed_scored:
                # Diversify distinct api_name first so multi-symbol queries surface all matching families.
                picked: list[dict] = []
                overflow: list[dict] = []
                seen_apis: set[str] = set()
                for _, _, rec in relaxed_scored:
                    an = rec["api_name"]
                    if an not in seen_apis:
                        seen_apis.add(an)
                        picked.append(rec)
                    else:
                        overflow.append(rec)
                matched = picked + overflow
                relaxed_match = True
                match_mode = "relaxed_or"
    else:
        matched = filtered

    hits = [_public_record(rec) for rec in matched[:limit]]
    return {
        "scope": "simt",
        "mode": "live_native_header_scan",
        "query": query,
        "match_mode": match_mode,
        "relaxed_match": relaxed_match,
        "filters": {"api": api, "dtype": dtype, "header": header, "arity": arity},
        "total_matches": len(matched),
        "hit_count": len(hits),
        "hits": hits,
    }


def _lookup_simt_in_records(
    sdk_root: Path,
    records: list[dict],
    target: str,
    *,
    dtype: str | None = None,
    arity: int | None = None,
    header: str | None = None,
    limit: int = 20,
    include_slice: bool = False,
    summary_threshold: int = 3,
) -> dict:
    clean_target = target.strip()
    macro_only = False
    if clean_target.startswith("macro::"):
        macro_prefix_len = len("macro::")
        clean_target = clean_target[macro_prefix_len:]
        macro_only = True

    def matches_name(rec: dict, *, case_sensitive: bool) -> bool:
        if macro_only and rec["kind"] != "macro":
            return False
        if case_sensitive:
            return rec["api_name"] == clean_target or rec["qualified_name"] == clean_target
        low = clean_target.lower()
        return rec["api_name"].lower() == low or rec["qualified_name"].lower() == low

    def matches_filters(rec: dict) -> bool:
        if header and header.lower() not in rec["header"].lower():
            return False
        if dtype and not _dtype_matches(rec, dtype):
            return False
        if arity is not None and rec["arity"] != arity:
            return False
        return True

    unfiltered = [r for r in records if matches_name(r, case_sensitive=True)]
    if not unfiltered:
        unfiltered = [r for r in records if matches_name(r, case_sensitive=False)]

    matched = [r for r in unfiltered if matches_filters(r)]

    if not matched:
        res: dict = {"scope": "simt", "mode": "not_found", "target": target, "count": 0, "overloads": []}
        if unfiltered and (dtype or arity is not None or header):
            avail_headers = sorted({r["header"] for r in unfiltered})
            avail_arities = sorted({r["arity"] for r in unfiltered if r.get("arity") is not None})
            filter_bits = []
            if dtype:
                filter_bits.append(f"--dtype {dtype!r}")
            if arity is not None:
                filter_bits.append(f"--arity {arity}")
            if header:
                filter_bits.append(f"--header {header!r}")
            res["filtered_out"] = True
            res["unfiltered_count"] = len(unfiltered)
            res["available_headers"] = avail_headers
            res["available_arities"] = avail_arities
            res["hint"] = (
                f"SIMT symbol '{target}' has {len(unfiltered)} declaration(s) in "
                f"{', '.join(avail_headers[:4])}, but 0 matched {' and '.join(filter_bits)}; "
                f"retry `lookup {target} --scope simt` without those filters."
            )
        return res

    available_headers = sorted({r["header"] for r in matched})
    available_arities = sorted({r["arity"] for r in matched if r.get("arity") is not None})
    is_narrowed = bool(dtype) or (arity is not None) or bool(header)
    use_summary = (summary_threshold > 0) and (not is_narrowed) and (len(matched) > summary_threshold)

    if use_summary:
        summary_limit = max(limit, 24) if limit == 20 else limit
        overloads = [_public_record(r, sdk_root=sdk_root, include_slice=False) for r in matched[:summary_limit]]
        return {
            "scope": "simt",
            "mode": "symbol_summary",
            "target": target,
            "count": len(matched),
            "returned": len(overloads),
            "available_headers": available_headers,
            "available_arities": available_arities,
            "read_deferred": bool(include_slice),
            "overloads": overloads,
            "next_step": (
                f"Matched {len(matched)} SIMT declarations (>{summary_threshold}); "
                f"narrow with `--dtype <type>`, `--arity <n>`, or `--header <subpath>` with `--read`, "
                f"or read a specific location via `read <header> --offset <N> --limit <M>`."
            ),
        }

    overloads = [_public_record(r, sdk_root=sdk_root, include_slice=include_slice) for r in matched[:limit]]
    return {
        "scope": "simt",
        "mode": "symbol",
        "target": target,
        "count": len(matched),
        "returned": len(overloads),
        "available_headers": available_headers,
        "available_arities": available_arities,
        "overloads": overloads,
    }


def lookup_simt(
    sdk_root: Path,
    target: str,
    *,
    dtype: str | None = None,
    arity: int | None = None,
    header: str | None = None,
    limit: int = 20,
    include_slice: bool = False,
    summary_threshold: int = 3,
) -> dict:
    sdk_root = Path(sdk_root).resolve()
    _, records = scan_simt_headers(sdk_root)
    return _lookup_simt_in_records(
        sdk_root,
        records,
        target,
        dtype=dtype,
        arity=arity,
        header=header,
        limit=limit,
        include_slice=include_slice,
        summary_threshold=summary_threshold,
    )


def lookup_simt_targets(
    sdk_root: Path,
    targets: list[str],
    *,
    dtype: str | None = None,
    arity: int | None = None,
    header: str | None = None,
    limit: int = 20,
    include_slice: bool = False,
    summary_threshold: int = 3,
) -> dict:
    """Batch-lookup multiple SIMT symbols in a single read-only header scan."""
    ordered: list[str] = []
    seen: set[str] = set()
    for raw in targets:
        for chunk in raw.split(","):
            tok = chunk.strip()
            if tok and tok not in seen:
                seen.add(tok)
                ordered.append(tok)
    if not ordered:
        return {"scope": "simt", "mode": "not_found", "targets": [], "results": [], "overloads": []}
    sdk_root = Path(sdk_root).resolve()
    _, records = scan_simt_headers(sdk_root)
    if len(ordered) == 1:
        return _lookup_simt_in_records(
            sdk_root,
            records,
            ordered[0],
            dtype=dtype,
            arity=arity,
            header=header,
            limit=limit,
            include_slice=include_slice,
            summary_threshold=summary_threshold,
        )
    per_limit = min(limit, 8)
    per_threshold = min(summary_threshold, 2) if summary_threshold > 0 else 0
    results: list[dict] = []
    missing_targets: list[str] = []
    filtered_targets: list[str] = []
    flat_overloads: list[dict] = []
    for target in ordered:
        sub = _lookup_simt_in_records(
            sdk_root,
            records,
            target,
            dtype=dtype,
            arity=arity,
            header=header,
            limit=per_limit,
            include_slice=include_slice,
            summary_threshold=per_threshold,
        )
        results.append(sub)
        if sub.get("filtered_out"):
            filtered_targets.append(target)
        elif sub.get("mode") == "not_found":
            missing_targets.append(target)
        else:
            flat_overloads.extend(sub.get("overloads") or [])
    return {
        "scope": "simt",
        "mode": "batch_targets",
        "targets": ordered,
        "matched_targets": len(ordered) - len(missing_targets),
        "missing_targets": missing_targets,
        "filtered_targets": filtered_targets,
        "results": results,
        "overloads": flat_overloads,
    }


def format_simt_hits_text(data: dict) -> str:
    hits = data.get("hits") or []
    if not hits:
        return f"No SIMT hits (query={data.get('query')!r})."
    relaxed_tag = (
        " [relaxed_match=true: strict AND returned 0 hits; ranked by OR relevance]" if data.get("relaxed_match") else ""
    )
    lines = [
        f"SIMT native header search: {data['hit_count']}/{data['total_matches']} hits "
        f"(query={data.get('query')!r}){relaxed_tag}:"
    ]
    for h in hits:
        loc = f"{h['header']}:{h['slice_start_line']}-{h['slice_end_line']}"
        name = h["qualified_name"]
        cmt_mark = " [doc]" if h["has_comment"] else ""
        brief = f" — {h['brief']}" if h["brief"] else ""
        lines.append(
            f"- {name} ({h['kind']}{cmt_mark}) @ {loc} "
            f"[read --offset {h['read_offset']} --limit {h['read_limit']}]{brief}"
        )
        lines.append(f"    {h['signature']}")
    return "\n".join(lines)


def format_simt_lookup_text(data: dict) -> str:
    if data.get("mode") != "symbol":
        return f"SIMT lookup: '{data.get('target')}' not found."
    overloads = data.get("overloads") or []
    lines = [f"SIMT lookup '{data['target']}': {data['returned']}/{data['count']} match(es):"]
    for ov in overloads:
        loc = f"{ov['header']}:{ov['slice_start_line']}-{ov['slice_end_line']}"
        lines.append(f"--- {ov['qualified_name']} ({ov['kind']}) @ {loc} ---")
        if "header_slice" in ov:
            lines.append(ov["header_slice"])
        else:
            lines.append(ov["signature"])
    return "\n".join(lines)
