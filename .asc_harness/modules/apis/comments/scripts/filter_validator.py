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

"""Schema-driven validation and diagnostics for C API index `--profile` and `--domain` filters.

Derives all valid profiles, execution domains, pillars, and umbrella ingroup mappings directly
from `schema.json` so every query entrypoint (`rules`, `catalog`, `search` across `header_index.py`,
`access.py`, and `api_query.py`) enforces one consistent contract with zero duplicated tables.
"""

from __future__ import annotations

import difflib
import re
from typing import Any

import comment_schema as cs

_ARCH_PATTERN = re.compile(
    r"^(?:"
    r"dav[-_]?[a-z0-9_-]+"
    r"|ascend[a-z0-9_-]*"
    r"|npu[-_]?\d+[a-z0-9_-]*"
    r"|d\d{3,4}(?:[-_][a-z0-9_-]+)?"
    r"|(?:310|910|950|3510|2201)[a-z0-9_-]*"
    r"|(?:c220|m200|c310)(?:[-_][a-z0-9_-]+)?"
    r")$",
    re.IGNORECASE,
)
_SCOPE_VALUES = frozenset({"simt", "simt_api", "c_api", "all"})


class InvalidFilterError(ValueError):
    """Structured filter validation error with actionable recovery guidance."""

    def __init__(
        self,
        *,
        param: str,
        value: str,
        reason: str,
        summary: str,
        hint: str,
        valid_values: list[str],
        suggestions: list[str] | None = None,
    ) -> None:
        self.param = param
        self.value = value
        self.reason = reason
        self.summary = summary
        self.hint = hint
        self.valid_values = list(valid_values)
        self.suggestions = list(suggestions or [])
        super().__init__(self.format_text())

    def to_dict(self) -> dict[str, Any]:
        return {
            "code": f"invalid_{self.param}",
            "param": self.param,
            "value": self.value,
            "reason": self.reason,
            "message": self.summary,
            "hint": self.hint,
            "suggestions": list(self.suggestions),
            "valid_values": list(self.valid_values),
        }

    def format_text(self) -> str:
        lines = [self.summary]
        if self.hint:
            lines.append(f"  hint: {self.hint}")
        if self.suggestions:
            lines.append(f"  did you mean: {', '.join(self.suggestions)}")
        lines.append(f"  valid --{self.param} values ({len(self.valid_values)}): {', '.join(self.valid_values)}")
        return "\n".join(lines)


def _schema_vocabulary(schema: dict[str, Any] | None = None) -> dict[str, Any]:
    """Build dynamic profile, domain, pillar, and umbrella lookup tables from schema.json."""
    loaded = schema if schema is not None else cs.load_schema()
    profiles_spec = loaded.get("profiles") or {}
    valid_profiles = sorted(profiles_spec.keys())
    profiles_lower = {pid.lower(): pid for pid in valid_profiles}

    domain_to_profiles: dict[str, set[str]] = {}
    profile_to_domain: dict[str, str] = {}
    pillar_to_profiles: dict[str, set[str]] = {}

    for pid in valid_profiles:
        spec = profiles_spec[pid] or {}
        domains = list(spec.get("domains") or ["Core"])
        primary_domain = str(domains[0])
        profile_to_domain[pid] = primary_domain
        for dom in domains:
            domain_to_profiles.setdefault(str(dom), set()).add(pid)
        pillar = str(spec.get("pillar") or "").strip()
        if pillar:
            pillar_to_profiles.setdefault(pillar.lower(), set()).add(pid)

    valid_domains = sorted(domain_to_profiles.keys())
    domains_lower = {dom.lower(): dom for dom in valid_domains}

    umbrella_to_profiles: dict[str, set[str]] = {}

    def _register_umbrella(key: str, pid: str) -> None:
        norm = key.strip().lower()
        if norm and norm not in profiles_lower and norm not in domains_lower:
            umbrella_to_profiles.setdefault(norm, set()).add(pid)

    for pillar_key, pids in pillar_to_profiles.items():
        for pid in pids:
            _register_umbrella(pillar_key, pid)

    for rule in loaded.get("ingroup_profile_rules") or ():
        prefix = str(rule.get("prefix") or "").strip()
        pid = str(rule.get("profile") or "").strip()
        if not prefix or pid not in profiles_spec:
            continue
        _register_umbrella(prefix, pid)
        parts = [p for p in prefix.split(".") if p]
        trimmed = parts[1:] if parts and parts[0] == "simd_c_api" else parts
        for end in range(1, len(trimmed) + 1):
            _register_umbrella(".".join(trimmed[:end]), pid)
        for seg in trimmed:
            _register_umbrella(seg, pid)

    # Map high-frequency colloquial terms strictly to schema-derived profile sets.
    colloquial_sources: dict[str, set[str]] = {
        "regbase": domain_to_profiles.get("VF", set()),
        "reg_base": domain_to_profiles.get("VF", set()),
        "simd": domain_to_profiles.get("VF", set()) | domain_to_profiles.get("AIV", set()),
        "vector": domain_to_profiles.get("VF", set()) | domain_to_profiles.get("AIV", set()),
        "cube": domain_to_profiles.get("AIC", set()),
        "dma": {p for p in ("vector_dma", "cube_dma") if p in profiles_spec},
        "datamove": {p for p in ("vector_dma", "cube_dma") if p in profiles_spec},
        "data_move": {p for p in ("vector_dma", "cube_dma") if p in profiles_spec},
        "arith": {p for p in ("arith_basic", "fused_reduce") if p in profiles_spec},
        "math": {p for p in ("arith_basic", "fused_reduce") if p in profiles_spec},
        "reduce": {p for p in ("fused_reduce",) if p in profiles_spec},
        "convert": {p for p in ("reg_convert", "scalar_convert") if p in profiles_spec},
        "cast": {p for p in ("reg_convert", "scalar_convert") if p in profiles_spec},
        "compare": {p for p in ("reg_compare",) if p in profiles_spec},
        "mem": {p for p in ("vf_ub_mem", "vector_dma", "scalar_mem_atomic", "cube_dma") if p in profiles_spec},
        "memory": {p for p in ("vf_ub_mem", "vector_dma", "scalar_mem_atomic", "cube_dma") if p in profiles_spec},
        "sort": {p for p in ("ub_sort_transpose",) if p in profiles_spec},
        "transpose": {p for p in ("ub_sort_transpose",) if p in profiles_spec},
    }
    for alias, pids in colloquial_sources.items():
        for pid in pids:
            _register_umbrella(alias, pid)

    return {
        "valid_profiles": valid_profiles,
        "profiles_lower": profiles_lower,
        "valid_domains": valid_domains,
        "domains_lower": domains_lower,
        "domain_to_profiles": {k: sorted(v) for k, v in domain_to_profiles.items()},
        "profile_to_domain": profile_to_domain,
        "umbrella_to_profiles": {k: sorted(v) for k, v in umbrella_to_profiles.items()},
    }


def _arch_topic_suggestions(lowered: str, vocab: dict[str, Any]) -> list[str]:
    """If an arch string carries a topic suffix (e.g. d352-cube), suggest matching profiles."""
    tokens = {tok for tok in re.split(r"[-_.\s]+", lowered) if tok}
    out: set[str] = set()
    if "cube" in tokens:
        out.update(vocab["domain_to_profiles"].get("AIC", ()))
    if tokens & {"vec", "vector", "aiv"}:
        out.update(vocab["domain_to_profiles"].get("AIV", ()))
    if "vf" in tokens:
        out.update(vocab["domain_to_profiles"].get("VF", ()))
    return sorted(out)


def _token_overlap_suggestions(lowered: str, valid_values: list[str]) -> list[str]:
    tokens = [tok for tok in re.split(r"[-_.\s]+", lowered) if len(tok) >= 3]
    if not tokens:
        return []
    scored: list[tuple[int, str]] = []
    for candidate in valid_values:
        cand_lower = candidate.lower()
        hits = sum(1 for tok in tokens if tok in cand_lower)
        if hits:
            scored.append((-hits, candidate))
    scored.sort()
    return [cand for _, cand in scored[:4]]


def validate_profile(profile: str | None, *, schema: dict[str, Any] | None = None) -> str | None:
    """Validate and canonicalize a `--profile` value against schema.json's 16 profiles."""
    if profile is None:
        return None
    vocab = _schema_vocabulary(schema)
    valid_profiles: list[str] = vocab["valid_profiles"]
    raw = str(profile).strip()
    if not raw:
        raise InvalidFilterError(
            param="profile",
            value=str(profile),
            reason="empty_profile",
            summary="invalid --profile '' (empty value).",
            hint="Omit `--profile` to query all profiles, or pass one of the 16 functional profile IDs.",
            valid_values=valid_profiles,
        )

    lowered = raw.lower()
    canonical = vocab["profiles_lower"].get(lowered)
    if canonical is not None:
        return canonical

    if lowered in _SCOPE_VALUES:
        scope_arg = "simt" if lowered == "simt_api" else lowered
        raise InvalidFilterError(
            param="profile",
            value=raw,
            reason="scope_confused_with_profile",
            summary=f"invalid --profile {raw!r} (API scope passed to --profile).",
            hint=(
                f"{raw!r} is an API scope, not a C API `--profile`. "
                f"Use `--scope {scope_arg}` (and omit `--profile`) instead."
            ),
            valid_values=valid_profiles,
        )

    if _ARCH_PATTERN.match(raw):
        raise InvalidFilterError(
            param="profile",
            value=raw,
            reason="arch_confused_with_profile",
            summary=f"invalid --profile {raw!r} (architecture/SoC passed to --profile).",
            hint=(
                f"{raw!r} looks like a target architecture or SoC, not an API functional profile. "
                "Use `--arch <arch>` (default: dav-3510) for architecture, and omit `--profile` "
                "or pick one of the 16 functional profiles below."
            ),
            suggestions=_arch_topic_suggestions(lowered, vocab),
            valid_values=valid_profiles,
        )

    domain_match = vocab["domains_lower"].get(lowered)
    if domain_match is not None:
        dom_profiles = vocab["domain_to_profiles"].get(domain_match, [])
        raise InvalidFilterError(
            param="profile",
            value=raw,
            reason="domain_confused_with_profile",
            summary=f"invalid --profile {raw!r} (execution domain passed to --profile).",
            hint=(
                f"{raw!r} is an execution domain, not a `--profile`. "
                f"Use `--domain {domain_match}` (in `search`/`catalog`), or pick a specific "
                f"profile in domain {domain_match}."
            ),
            suggestions=dom_profiles,
            valid_values=valid_profiles,
        )

    normalized_sep = lowered.replace("-", "_")
    umbrella_hits = vocab["umbrella_to_profiles"].get(lowered) or vocab["umbrella_to_profiles"].get(normalized_sep)
    if umbrella_hits:
        raise InvalidFilterError(
            param="profile",
            value=raw,
            reason="umbrella_group_not_profile",
            summary=f"invalid --profile {raw!r} (umbrella group/alias, not a leaf profile).",
            hint=(
                f"{raw!r} maps to a broader header/ingroup category rather than one leaf `--profile`. "
                "Omit `--profile` to search across all profiles, or pick one of the leaf profiles below."
            ),
            suggestions=umbrella_hits,
            valid_values=valid_profiles,
        )

    close = difflib.get_close_matches(normalized_sep, valid_profiles, n=3, cutoff=0.5)
    if not close:
        close = _token_overlap_suggestions(normalized_sep, valid_profiles)
    raise InvalidFilterError(
        param="profile",
        value=raw,
        reason="unknown_profile",
        summary=f"invalid --profile {raw!r} (unknown functional profile).",
        hint="Pick one of the 16 functional profiles below (run `catalog --format text` to inspect them).",
        suggestions=close,
        valid_values=valid_profiles,
    )


def validate_domain(domain: str | None, *, schema: dict[str, Any] | None = None) -> str | None:
    """Validate and canonicalize a `--domain` value against schema.json's execution domains."""
    if domain is None:
        return None
    vocab = _schema_vocabulary(schema)
    valid_domains: list[str] = vocab["valid_domains"]
    raw = str(domain).strip()
    if not raw:
        raise InvalidFilterError(
            param="domain",
            value=str(domain),
            reason="empty_domain",
            summary="invalid --domain '' (empty value).",
            hint="Omit `--domain` or pass one of the valid execution domains below.",
            valid_values=valid_domains,
        )

    lowered = raw.lower()
    canonical = vocab["domains_lower"].get(lowered)
    if canonical is not None:
        return canonical

    if lowered in _SCOPE_VALUES:
        scope_arg = "simt" if lowered == "simt_api" else lowered
        raise InvalidFilterError(
            param="domain",
            value=raw,
            reason="scope_confused_with_domain",
            summary=f"invalid --domain {raw!r} (API scope passed to --domain).",
            hint=f"{raw!r} is an API scope, not an execution domain. Use `--scope {scope_arg}` instead.",
            valid_values=valid_domains,
        )

    if _ARCH_PATTERN.match(raw):
        raise InvalidFilterError(
            param="domain",
            value=raw,
            reason="arch_confused_with_domain",
            summary=f"invalid --domain {raw!r} (architecture/SoC passed to --domain).",
            hint=f"{raw!r} looks like a target architecture or SoC. Use `--arch <arch>` instead.",
            valid_values=valid_domains,
        )

    matched_profile = vocab["profiles_lower"].get(lowered)
    if matched_profile is not None:
        owning_domain = vocab["profile_to_domain"][matched_profile]
        raise InvalidFilterError(
            param="domain",
            value=raw,
            reason="profile_confused_with_domain",
            summary=f"invalid --domain {raw!r} (functional profile passed to --domain).",
            hint=(
                f"{raw!r} is a `--profile` (domain: {owning_domain}), not a `--domain`. "
                f"Use `--profile {matched_profile}` or `--domain {owning_domain}`."
            ),
            suggestions=[owning_domain],
            valid_values=valid_domains,
        )

    close_lower = difflib.get_close_matches(lowered, list(vocab["domains_lower"].keys()), n=3, cutoff=0.5)
    suggestions = [vocab["domains_lower"][k] for k in close_lower]
    raise InvalidFilterError(
        param="domain",
        value=raw,
        reason="unknown_domain",
        summary=f"invalid --domain {raw!r} (unknown execution domain).",
        hint="Pass one of the 5 execution domains below.",
        suggestions=suggestions,
        valid_values=valid_domains,
    )


def validate_arch(arch: str | None, *, schema: dict[str, Any] | None = None) -> str:
    """Validate `--arch` has a numeric architecture suffix and was not confused with --profile/--domain."""
    raw = "" if arch is None else str(arch).strip()
    valid_examples = ["dav-3510"]
    if not raw:
        raise InvalidFilterError(
            param="arch",
            value=str(arch or ""),
            reason="empty_arch",
            summary="invalid --arch '' (empty value).",
            hint="Use `--arch dav-3510` (default) or another numeric-coded architecture such as `dav-2201`.",
            valid_values=valid_examples,
        )
    vocab = _schema_vocabulary(schema)
    lowered = raw.lower()
    if lowered in vocab["profiles_lower"]:
        canonical = vocab["profiles_lower"][lowered]
        raise InvalidFilterError(
            param="arch",
            value=raw,
            reason="profile_confused_with_arch",
            summary=f"invalid --arch {raw!r} (API functional profile passed to --arch).",
            hint=(
                f"{raw!r} is a `--profile`, not a target architecture. "
                f"Use `--profile {canonical}` and `--arch dav-3510`."
            ),
            suggestions=valid_examples,
            valid_values=valid_examples,
        )
    if lowered in vocab["domains_lower"]:
        canonical_dom = vocab["domains_lower"][lowered]
        raise InvalidFilterError(
            param="arch",
            value=raw,
            reason="domain_confused_with_arch",
            summary=f"invalid --arch {raw!r} (execution domain passed to --arch).",
            hint=(
                f"{raw!r} is a `--domain`, not a target architecture. "
                f"Use `--domain {canonical_dom}` and `--arch dav-3510`."
            ),
            suggestions=valid_examples,
            valid_values=valid_examples,
        )
    if not re.search(r"\d+$", raw):
        hint = (
            f"{raw!r} does not end with a numeric architecture code (for Ascend 950 / 950DT, use `--arch dav-3510`)."
            if "950" in lowered or "ascend" in lowered
            else f"{raw!r} must end with a numeric architecture code (e.g. `dav-3510`)."
        )
        raise InvalidFilterError(
            param="arch",
            value=raw,
            reason="invalid_arch_format",
            summary=f"invalid --arch {raw!r} (cannot infer numeric architecture code).",
            hint=hint,
            suggestions=valid_examples,
            valid_values=valid_examples,
        )
    return raw
