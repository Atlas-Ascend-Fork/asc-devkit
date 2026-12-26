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

"""Complete admission & layering quality gate for asc-devkit/.asc_harness (stdlib only).

Reads ``contracts/skill-spec.json`` (shared bit-for-bit with cannbot-knowledge)
and ``provider.json`` to enforce:
  G1. Physical Skill directories, registered categories & strict SDK-only query scope.
  G2. Offline verb-object naming (``asc-harness-<cat>-<verb>-<object...>``, no prepositions/stopwords, unique).
  G3. Frontmatter contract (closed ``---``, ``name == dir``, non-empty ``description``, no duplicate keys).
  G4. Two-layer unidirectional topology (Upper -> Base via ``skill:<id>`` or public SKILL.md), zero cycles,
      zero private cross-package paths, all local Markdown links resolve.
  G5. Strict ``## 交接契约`` (4 keys) & ``## 独立验收`` (4 keys), zero placeholders.
  G6. Zero workflow coupling patterns in Skill scripts/docs.
  G7. Strict thin upper-skill budget (<= 100 lines, 0 scripts, 0 references, zero embedded
      ``patterns/``, ``references/``, ``scripts/``, ``workflows/``), zero direct SQLite / facts-view
      coupling outside ``query/`` skills, AND hard anti-backflow ban on ``modules/facts``,
      ``modules/wikis``, ``*.sqlite3``, ``catalog.json``, ``modules-lock.json``, and duplicate
      knowledge/facts query skills inside ``asc-devkit``.
  G8. Cross-repo integration (``--cannbot-knowledge``): runs BOTH ``hardware_bundle/check_bundle.py`` and
      ``wiki_bundle/check_bundle.py``, verifies exact SHA-256 match of ``skill-spec.json`` across both
      repos (``contracts/skill-spec.json`` and ``knowledge/common/skill-spec.json``) with zero
      bundle-local duplicates, global Skill name uniqueness across both repos, external ``skill:<id>``
      resolution, and live 3-cache build via ``provider_bridge.py``.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

sys.dont_write_bytecode = True

HARNESS_ROOT = Path(__file__).resolve().parents[1]
SPEC_PATH = HARNESS_ROOT / "contracts" / "skill-spec.json"
PROVIDER_PATH = HARNESS_ROOT / "provider.json"

LINK_RE = re.compile(r"!?\[[^\]]*\]\((<[^>]+>|[^)\s]+)(?:\s+['\"].*?['\"])?\)")
FENCE_RE = re.compile(r"^\s*(`{3,}|~{3,})")
INLINE_CODE_RE = re.compile(r"(`+)(.*?)(\1)")
PRIVATE_RE = re.compile(r"(?<![a-z0-9-])([a-z0-9-]+)/(?:references/|scripts/|SKILL\.md)")
BLOCK_SCALAR = {">", ">-", ">+", "|", "|-", "|+"}


def load_spec(root: Path) -> tuple[dict, str]:
    raw = (root / "contracts" / "skill-spec.json").read_bytes()
    return json.loads(raw.decode("utf-8")), hashlib.sha256(raw).hexdigest()


def load_extra_wordnet_verbs() -> set[str]:
    """Load optional host WordNet/skill_verbs ONLY when explicitly opted in via ASC_SKILL_ALLOW_LOCAL_VERBS=1."""
    if os.environ.get("ASC_SKILL_ALLOW_LOCAL_VERBS") != "1":
        return set()
    extra: set[str] = set()
    candidates = []
    if os.environ.get("ASC_SKILL_VERBS"):
        candidates.append(Path(os.environ["ASC_SKILL_VERBS"]))
    candidates.extend([Path.home() / ".cache/asc-harness/skill_verbs.txt", Path("/usr/share/wordnet/index.verb")])
    for path in candidates:
        if path.is_file():
            for line in path.read_text(encoding="latin-1", errors="ignore").splitlines():
                if not line.strip() or line.startswith(" "):
                    continue
                word = line.split()[0].replace("_", " ")
                if re.fullmatch(r"[a-z]{2,}", word):
                    extra.add(word)
            break
    return extra


def parse_frontmatter(path: Path, rel_label: str, issues: list[str]) -> dict[str, str]:
    lines = path.read_text(encoding="utf-8").splitlines()
    if not lines or lines[0].strip() != "---":
        issues.append(f"[G3] {rel_label}: SKILL.md must start with '---'")
        return {}
    end = next((i for i in range(1, len(lines)) if lines[i].strip() == "---"), None)
    if end is None:
        issues.append(f"[G3] {rel_label}: frontmatter not closed with '---'")
        return {}
    fields: dict[str, list[str]] = {}
    order: list[str] = []
    key = None
    for line in lines[1:end]:
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if line[0].isspace():
            if key is not None:
                fields[key].append(line.strip())
            continue
        m = re.match(r"([A-Za-z0-9_-]+):[ \t]*(.*)$", line)
        if not m:
            issues.append(f"[G3] {rel_label}: invalid frontmatter line {line!r}")
            continue
        key, val = m.group(1), m.group(2).strip()
        if key in fields:
            issues.append(f"[G3] {rel_label}: duplicate frontmatter key {key!r}")
            continue
        fields[key] = [] if val in BLOCK_SCALAR else [val]
        order.append(key)
    out: dict[str, str] = {}
    for k in order:
        v = " ".join(p for p in fields[k] if p).strip()
        if len(v) >= 2 and v[0] == v[-1] and v[0] in "\"'":
            v = v[1:-1].strip()
        if v:
            out[k] = v
    return out


def check_naming(name: str, category: str, spec: dict, verbs: set[str], issues: list[str]) -> None:
    naming = spec["naming"]
    if f"{category}/{name}" in set(naming.get("legacy_name_exceptions") or []):
        return
    if not re.fullmatch(naming["id_regex"], name):
        issues.append(f"[G2] {category}/{name}: fails identifier regex {naming['id_regex']}")
        return
    prefix = naming["prefix_template"].format(category=category)
    if not name.startswith(prefix):
        issues.append(f"[G2] {category}/{name}: must start with {prefix!r}")
        return
    segments = name.removeprefix(prefix).split("-")
    cat_verb = category in set(naming.get("category_verb_categories") or [])
    preps = set(naming["forbidden_prepositions"])
    stops = set(naming["forbidden_stopwords"])
    if not segments or (not cat_verb and segments[0] not in verbs):
        first_seg = segments[0] if segments else ""
        issues.append(
            f"[G2] {category}/{name}: first segment after {prefix!r} must be a known verb (got {first_seg!r})"
        )
    if len(segments) < naming["min_segments_after_category"] and not cat_verb:
        issues.append(
            f"[G2] {category}/{name}: must contain verb + object (>= {naming['min_segments_after_category']} segments)"
        )
    for seg in segments:
        if seg in preps:
            issues.append(f"[G2] {category}/{name}: forbidden preposition {seg!r}")
        elif seg in stops:
            issues.append(f"[G2] {category}/{name}: forbidden stopword {seg!r}")


def _specified(val: str, placeholders: set[str]) -> bool:
    t = val.strip(" \t`。.")
    return t.casefold() not in placeholders and any(c.isalnum() for c in t)


def _prose_lines(path: Path, rel_label: str, known_skills: set[str], name: str, issues: list[str]):
    fence = None
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        marker = FENCE_RE.match(line) if path.suffix.lower() == ".md" else None
        if marker:
            tok = marker.group(1)
            if fence is None:
                fence = tok[0]
            elif tok[0] == fence:
                fence = None
        prose = path.suffix.lower() == ".md" and not marker and not fence
        if "/references/" in line or "/scripts/" in line or "/SKILL.md" in line:
            raw = line
            if prose:
                visible = INLINE_CODE_RE.sub(lambda m: "x" * len(m[0]), line)
                for link in reversed(list(LINK_RE.finditer(visible))):
                    if link[1].endswith("SKILL.md"):
                        start_idx, end_idx = link.start(1), link.end(1)
                        raw = raw[:start_idx] + raw[end_idx:]
            for other in PRIVATE_RE.findall(unquote(raw).replace("\\", "/")):
                if other != name and (other in known_skills or other.startswith("asc-harness-")):
                    issues.append(f"[G4] {rel_label}:{number}: private path into {other}; use skill:{other}")
        if prose:
            yield number, line


def _check_sections(
    entry_label: str, skill_name: str, lines: list[tuple[int, str]], spec: dict, issues: list[str]
) -> None:
    sec = spec["sections"]
    placeholders = set(sec["forbidden_placeholders"])
    metric_skills = set(sec["metric_skills"])
    handoff_keys = sec["metric_handoff_keys"] if skill_name in metric_skills else sec["handoff_keys"]
    accept_keys = sec["acceptance_keys"]

    active = None
    h_count = 0
    a_count = 0
    seen_h: set[str] = set()
    seen_a: set[str] = set()
    for number, line in lines:
        if re.match(r"^#{1,6}(?:\s|$)", line):
            h = line.rstrip()
            if h == sec["handoff_heading"]:
                active = "handoff"
                h_count += 1
            elif h == sec["acceptance_heading"]:
                active = "accept"
                a_count += 1
            else:
                active = None
            continue
        if not active or not line.startswith("- "):
            continue
        parts = line[2:].split(maxsplit=1)
        if not parts:
            continue
        key, val = parts[0], (parts[1].strip() if len(parts) == 2 else "")
        if active == "handoff" and key in handoff_keys:
            if key in seen_h:
                issues.append(f"[G5] {entry_label}:{number}: duplicate handoff key {key}")
            seen_h.add(key)
            if not _specified(val, placeholders):
                issues.append(f"[G5] {entry_label}:{number}: invalid value for {key}")
            elif key in ("输入字段", "输出字段"):
                seen_f: set[str] = set()
                for item in val.split("、"):
                    fm = re.fullmatch(r"([^（）]+)（([^（）]+)）", item.strip())
                    if not fm or not all(_specified(p, placeholders) for p in fm.groups()):
                        issues.append(f"[G5] {entry_label}:{number}: {key} must use '字段名（说明）' separated by '、'")
                        break
                    fn = fm[1].strip()
                    if fn in seen_f:
                        issues.append(f"[G5] {entry_label}:{number}: duplicate field {fn} in {key}")
                    seen_f.add(fn)
            elif key in ("契约版本", "工具版本"):
                bm = re.fullmatch(r"随来源（([^（）]+)）", val)
                if not (bm and _specified(bm[1], placeholders)) and not re.fullmatch(
                    r"[vV]?\d+(?:[._-][A-Za-z0-9]+)*", val
                ):
                    issues.append(f"[G5] {entry_label}:{number}: invalid {key} {val!r}")
        elif active == "accept" and key in accept_keys:
            if key in seen_a:
                issues.append(f"[G5] {entry_label}:{number}: duplicate acceptance key {key}")
            seen_a.add(key)
            if not _specified(val, placeholders):
                issues.append(f"[G5] {entry_label}:{number}: invalid acceptance value for {key}")

    if h_count != 1:
        issues.append(f"[G5] {entry_label}: expected exactly 1 '{sec['handoff_heading']}', found {h_count}")
    else:
        for k in handoff_keys:
            if k not in seen_h:
                issues.append(f"[G5] {entry_label}: missing handoff key {k}")
    if a_count != 1:
        issues.append(f"[G5] {entry_label}: expected exactly 1 '{sec['acceptance_heading']}', found {a_count}")
    else:
        for k in accept_keys:
            if k not in seen_a:
                issues.append(f"[G5] {entry_label}: missing acceptance key {k}")


def _find_cycles(graph: dict[str, set[str]]) -> list[list[str]]:
    cycles: set[tuple[str, ...]] = set()
    visiting: list[str] = []
    active: set[str] = set()
    visited: set[str] = set()

    def visit(node: str) -> None:
        if node in active:
            start_idx = visiting.index(node)
            cycle = visiting[start_idx:]
            cycles.add(min(tuple(cycle[i:] + cycle[:i]) for i in range(len(cycle))))
            return
        if node in visited:
            return
        visited.add(node)
        active.add(node)
        visiting.append(node)
        for nxt in sorted(graph.get(node, ())):
            visit(nxt)
        visiting.pop()
        active.remove(node)

    for node in sorted(graph):
        visit(node)
    return [list(c) for c in sorted(cycles)]


def check_devkit(harness_root: Path, spec: dict, provider_doc: dict, issues: list[str]) -> dict:
    skills_root = harness_root / "modules" / "skills"
    base_cats = set(spec["categories"]["base"])
    upper_cats = set(spec["categories"]["upper"])
    all_cats = base_cats | upper_cats
    verbs = set(spec["naming"]["allowed_verbs"]) | load_extra_wordnet_verbs()

    declared_skills = provider_doc.get("skills") or {}
    local_sdk_queries = {sname for sname, scfg in declared_skills.items() if scfg.get("category") == "query"}
    external_queries: set[str] = set()
    for p_cfg in (provider_doc.get("external_providers") or {}).values():
        for m_cfg in (p_cfg.get("modules") or {}).values():
            external_queries.add(m_cfg["skill"])
    registered_queries = local_sdk_queries | external_queries

    # G7: Hard anti-backflow ban on facts, wikis, derived caches, and duplicate knowledge query skills
    for rel_forbidden in spec["coupling"]["forbidden_devkit_paths"]:
        if (harness_root / rel_forbidden).exists():
            issues.append(
                f"[G7] .asc_harness/{rel_forbidden}: forbidden in asc-devkit "
                "(SSOT lives in cannbot-knowledge/{hardware_bundle,wiki_bundle})"
            )
    forbidden_suffixes = set(spec["coupling"]["forbidden_committed_suffixes"])
    forbidden_names = set(spec["coupling"]["forbidden_committed_filenames"])
    for path in sorted(harness_root.rglob("*")):
        if not path.is_file() or "__pycache__" in path.parts:
            continue
        if path.suffix.lower() in forbidden_suffixes or path.name in forbidden_names:
            issues.append(f"[G7] {path.relative_to(harness_root)}: derived cache/lock artifact must not be committed")

    # G1: Discover and validate categories & packages
    packages: dict[str, Path] = {}
    groups: dict[str, str] = {}
    for cat_dir in sorted(
        p for p in skills_root.iterdir() if p.is_dir() and not p.name.startswith(".") and p.name != "__pycache__"
    ):
        if cat_dir.name not in all_cats:
            issues.append(f"[G1] unknown skill category directory: {cat_dir.name}")
            continue
        for pkg in sorted(
            p for p in cat_dir.iterdir() if p.is_dir() and not p.name.startswith(".") and p.name != "__pycache__"
        ):
            if pkg.is_symlink():
                issues.append(f"[G1] {cat_dir.name}/{pkg.name}: skill package must be a physical directory")
            if not (pkg / "SKILL.md").is_file():
                issues.append(f"[G1] {cat_dir.name}/{pkg.name}: missing SKILL.md")
                continue
            if pkg.name in packages:
                issues.append(f"[G2] duplicate skill name: {pkg.name}")
            packages[pkg.name] = pkg.resolve()
            groups[pkg.name] = cat_dir.name

    # G1: Strict query scope — asc-devkit may only own local_sdk_queries
    actual_local_queries = {n for n, g in groups.items() if g == "query"}
    if actual_local_queries != local_sdk_queries:
        issues.append(
            f"[G1] modules/skills/query/ has {sorted(actual_local_queries)}, "
            f"expected strictly {sorted(local_sdk_queries)}"
        )

    # G1: Enforce provider.json completeness & exact alignment with modules/skills/
    if provider_doc.get("admission_spec") != "contracts/skill-spec.json":
        issues.append(
            f"[G1] provider.json admission_spec={provider_doc.get('admission_spec')!r}, "
            "expected 'contracts/skill-spec.json'"
        )
    missing_in_provider = sorted(set(packages.keys()) - set(declared_skills.keys()))
    extra_in_provider = sorted(set(declared_skills.keys()) - set(packages.keys()))
    if missing_in_provider:
        issues.append(f"[G1] provider.json skills missing on-disk skills: {missing_in_provider}")
    if extra_in_provider:
        issues.append(f"[G1] provider.json skills declares non-existent skills: {extra_in_provider}")
    for sname, scfg in sorted(declared_skills.items()):
        if sname not in packages:
            continue
        expected_cat = groups[sname]
        expected_layer = "base" if expected_cat in base_cats else "upper"
        if scfg.get("category") != expected_cat:
            issues.append(f"[G1] provider.json skills[{sname}].category={scfg.get('category')!r} != {expected_cat!r}")
        if scfg.get("layer") != expected_layer:
            issues.append(f"[G1] provider.json skills[{sname}].layer={scfg.get('layer')!r} != {expected_layer!r}")
        declared_path = (harness_root / str(scfg.get("path", ""))).resolve()
        if declared_path != packages[sname]:
            issues.append(
                f"[G1] provider.json skills[{sname}].path={scfg.get('path')!r} does not match {packages[sname]}"
            )
    for prov_id, ext_cfg in (provider_doc.get("external_providers") or {}).items():
        for mname, mspec in (ext_cfg.get("modules") or {}).items():
            for field in ("bundle_id", "manifest_path", "gate_path", "resource_mount", "contract_version", "skill"):
                if not mspec.get(field):
                    issues.append(
                        f"[G1] provider.json external_providers[{prov_id}].modules[{mname}] missing {field!r}"
                    )

    known_skills = set(packages.keys()) | registered_queries
    entries = {pkg / "SKILL.md": name for name, pkg in packages.items()}
    calls: dict[str, set[str]] = {name: set() for name in packages}
    seen_casefold: set[str] = set()

    max_lines = spec["budgets"]["max_upper_skill_lines"]
    max_upper_scripts = spec["budgets"].get("max_upper_scripts")
    forbidden_dirs = spec["budgets"]["forbidden_upper_dirs"]
    forbidden_wf = spec["coupling"]["forbidden_workflow_patterns"]
    wf_exceptions = set(spec["coupling"].get("legacy_workflow_coupling_exceptions") or [])
    forbidden_sqlite_imports = spec["coupling"].get("forbidden_non_query_sqlite_imports") or []
    allowed_sqlite_readers = set(spec["coupling"].get("allowed_external_tool_sqlite_readers") or [])
    forbidden_db_patterns = spec["coupling"].get("forbidden_non_query_db_patterns") or []

    for name, pkg in sorted(packages.items()):
        group = groups[name]
        skill_md = pkg / "SKILL.md"
        rel_entry = skill_md.relative_to(skills_root).as_posix()

        if name.casefold() in seen_casefold:
            issues.append(f"[G2] case-insensitive duplicate skill name: {name}")
        seen_casefold.add(name.casefold())

        # G2 & G3: Naming & Frontmatter
        fm = parse_frontmatter(skill_md, rel_entry, issues)
        if fm.get("name") != name:
            issues.append(f"[G3] {rel_entry}: frontmatter name {fm.get('name')!r} != directory {name!r}")
        if len(fm.get("description", "")) < spec["frontmatter"]["min_description_length"]:
            issues.append(f"[G3] {rel_entry}: description missing or too short")
        check_naming(name, group, spec, verbs, issues)

        # G7: Upper-skill lightweight budget
        if group in upper_cats:
            n_lines = len(skill_md.read_text(encoding="utf-8").splitlines())
            if n_lines > max_lines:
                issues.append(f"[G7] {rel_entry}: {n_lines} lines exceeds upper limit ({max_lines})")
            for fdir in forbidden_dirs:
                if (pkg / fdir).is_dir():
                    issues.append(
                        f"[G7] {group}/{name}: forbidden embedded directory '{fdir}' "
                        "(upper skills must stay thin methodology; "
                        "sink refs to wiki_bundle and scripts to tools/*)"
                    )
            if max_upper_scripts is not None:
                upper_scripts = [
                    p
                    for p in pkg.rglob("*")
                    if p.is_file() and "__pycache__" not in p.parts and p.suffix.lower() in {".py", ".sh"}
                ]
                if len(upper_scripts) > max_upper_scripts:
                    issues.append(
                        f"[G7] {group}/{name}: {len(upper_scripts)} script(s) exceeds upper limit ({max_upper_scripts})"
                    )
            refs_dir = pkg / "references"
            if refs_dir.is_dir():
                ref_mds = [p for p in refs_dir.rglob("*.md") if p.is_file()]
                max_ref_docs = spec["budgets"].get("max_upper_ref_docs")
                max_ref_bytes = spec["budgets"].get("max_upper_ref_bytes")
                if max_ref_docs is not None and len(ref_mds) > max_ref_docs:
                    issues.append(
                        f"[G7] {group}/{name}: {len(ref_mds)} reference .md docs exceeds limit ({max_ref_docs})"
                    )
                ref_bytes = sum(p.stat().st_size for p in ref_mds)
                if max_ref_bytes is not None and ref_bytes > max_ref_bytes:
                    issues.append(
                        f"[G7] {group}/{name}: references/ .md size {ref_bytes}B exceeds limit ({max_ref_bytes}B)"
                    )

        # G4, G5, G6 across all skill files
        for source in sorted(pkg.rglob("*")):
            if (
                not source.is_file()
                or "__pycache__" in source.parts
                or source.suffix.lower() not in {".md", ".py", ".sh"}
            ):
                continue
            rel_src = source.relative_to(skills_root).as_posix()
            raw_text = source.read_text(encoding="utf-8", errors="ignore")
            if rel_src not in wf_exceptions:
                for pat in forbidden_wf:
                    if pat in raw_text:
                        issues.append(f"[G6] {rel_src}: forbidden workflow coupling {pat!r}")
            if group != "query" and source.suffix.lower() in {".py", ".sh"}:
                for pat in forbidden_db_patterns:
                    if pat in raw_text:
                        issues.append(
                            f"[G7] {rel_src}: forbidden direct query-DB coupling {pat!r}; "
                            "consume public query JSON instead"
                        )
                if source.suffix.lower() == ".py" and rel_src not in allowed_sqlite_readers:
                    for line_no, raw_line in enumerate(raw_text.splitlines(), 1):
                        stripped = raw_line.strip()
                        if stripped.startswith("#"):
                            continue
                        for imp in forbidden_sqlite_imports:
                            if stripped.startswith(imp):
                                issues.append(
                                    f"[G7] {rel_src}:{line_no}: forbidden direct sqlite3 import "
                                    f"outside query/ ({imp!r})"
                                )

            lines = list(_prose_lines(source, rel_src, known_skills, name, issues))
            if source == skill_md:
                _check_sections(rel_entry, name, lines, spec, issues)
            for number, line in lines:
                if "](" not in line:
                    continue
                prose = INLINE_CODE_RE.sub(lambda m: "x" * len(m[0]), line)
                for match in LINK_RE.finditer(prose):
                    url = urlsplit(match[1].removeprefix("<").removesuffix(">"))
                    target_raw = unquote(url.path)
                    if url.scheme == "skill":
                        if target_raw not in known_skills or url.netloc or url.query or url.fragment:
                            issues.append(f"[G4] {rel_src}:{number}: unknown skill URI {match[1]}")
                            continue
                        target_name = target_raw
                        target_group = "query" if target_name in registered_queries else groups.get(target_name, "")
                    elif not url.scheme and not url.netloc and target_raw:
                        resolved = (source.parent / target_raw).resolve()
                        if resolved.is_relative_to(pkg):
                            if not resolved.exists():
                                issues.append(f"[G4] {rel_src}:{number}: broken local link {target_raw}")
                            continue
                        if (
                            resolved.exists()
                            and resolved.is_relative_to(harness_root / "modules")
                            and not resolved.is_relative_to(skills_root)
                        ):
                            continue
                        if resolved in entries:
                            target_name = entries[resolved]
                            target_group = groups[target_name]
                        else:
                            issues.append(f"[G4] {rel_src}:{number}: invalid cross-package link {target_raw}")
                            continue
                    else:
                        continue
                    calls[name].add(target_name)
                    if group not in upper_cats or target_group not in base_cats:
                        issues.append(
                            f"[G4] {rel_src}:{number}: only Upper->Base calls allowed ({name} -> {target_name})"
                        )

    for cycle in _find_cycles(calls):
        issues.append("[G4] dependency cycle: " + " -> ".join(cycle + [cycle[0]]))

    # Verify declared tool schemas exist and parse as valid JSON
    tool_schemas = ((provider_doc.get("modules") or {}).get("tools") or {}).get("schemas") or {}
    for ver, rel in tool_schemas.items():
        sp = harness_root / rel
        if not sp.is_file():
            issues.append(f"[G7] missing tool schema for {ver}: {rel}")
        else:
            try:
                json.loads(sp.read_text(encoding="utf-8"))
            except ValueError as exc:
                issues.append(f"[G7] invalid JSON in {rel}: {exc}")

    return {
        "local_skills": sorted(packages.keys()),
        "local_skill_count": len(packages),
        "call_edges": sum(len(v) for v in calls.values()),
        "external_queries": sorted(external_queries),
        "by_category": {
            cat: sorted(n for n, g in groups.items() if g == cat)
            for cat in sorted(all_cats)
            if any(g == cat for g in groups.values())
        },
    }


def check_cross_repo(
    harness_root: Path,
    devkit_spec_sha: str,
    provider_doc: dict,
    local_skills: list[str],
    cannbot_knowledge: Path,
    cache_dir: Path | None,
    issues: list[str],
) -> dict:
    ck = cannbot_knowledge.expanduser().resolve()
    ext_provider_cfg = (provider_doc.get("external_providers") or {}).get("cannbot-knowledge", {})
    ext_modules = ext_provider_cfg.get("modules") or {}

    # 1. Verify shared cannbot-knowledge skill-spec.json exists & matches asc-devkit SHA-256
    all_specs_synced = True
    ext_spec_rel = ext_provider_cfg.get("admission_spec")
    if ext_spec_rel:
        ext_spec_path = ck / ext_spec_rel
        if not ext_spec_path.is_file():
            all_specs_synced = False
            issues.append(f"[G8] missing shared cannbot-knowledge skill-spec.json: {ext_spec_path}")
        else:
            ext_spec_sha = hashlib.sha256(ext_spec_path.read_bytes()).hexdigest()
            if ext_spec_sha != devkit_spec_sha:
                all_specs_synced = False
                issues.append(
                    f"[G8] shared skill-spec.json drift! "
                    f"asc-devkit={devkit_spec_sha[:12]} != cannbot-knowledge={ext_spec_sha[:12]}"
                )

    # 2. Run BOTH symmetric self-contained bundle gates (hardware_bundle & wiki_bundle)
    bundle_reports: dict[str, dict] = {}
    ck_skills: set[str] = set()
    for mod_name, mod_cfg in sorted(ext_modules.items()):
        bundle_gate = ck / mod_cfg["gate_path"]
        if not bundle_gate.is_file():
            issues.append(f"[G8] missing cannbot-knowledge {mod_name} bundle gate: {bundle_gate}")
            all_specs_synced = False
            continue
        if (bundle_gate.parent / "skill-spec.json").exists():
            all_specs_synced = False
            issues.append(
                f"[G8] duplicate skill-spec.json inside {mod_name} bundle; "
                f"use shared {ext_spec_rel or 'knowledge/common/skill-spec.json'}"
            )
        proc_bundle = subprocess.run([sys.executable, str(bundle_gate), "--json"], capture_output=True, text=True)
        if proc_bundle.returncode != 0:
            issues.append(
                f"[G8] cannbot-knowledge {mod_name} check_bundle failed: "
                f"{proc_bundle.stdout[-300:]}{proc_bundle.stderr[-200:]}"
            )
            all_specs_synced = False
            continue
        report = json.loads(proc_bundle.stdout)
        bundle_reports[mod_name] = report

        # 3. Enforce exact SHA-256 sync of skill-spec.json loaded by each bundle gate
        if report.get("spec_sha256") != devkit_spec_sha:
            all_specs_synced = False
            issues.append(
                f"[G8] skill-spec.json drift in {mod_name}! "
                f"asc-devkit={devkit_spec_sha[:12]} != {mod_name}={str(report.get('spec_sha256'))[:12]}"
            )

        # 4. Enforce disjoint skills across bundles and against asc-devkit
        mod_skills = set(report.get("skills") or [])
        expected_skill = mod_cfg.get("skill")
        if expected_skill and expected_skill not in mod_skills:
            issues.append(f"[G8] {mod_name} bundle did not expose expected skill {expected_skill!r}")
        dup_within_ck = sorted(ck_skills & mod_skills)
        if dup_within_ck:
            issues.append(f"[G8] duplicate skill names across cannbot-knowledge bundles: {dup_within_ck}")
        ck_skills |= mod_skills

    overlap = sorted(set(local_skills) & ck_skills)
    if overlap:
        issues.append(f"[G8] duplicate skill names across asc-devkit and cannbot-knowledge: {overlap}")

    # 3b. Cross-repo hardware view count parity against hardware_bundle/schema.sql
    hw_mod = ext_modules.get("hardware") or {}
    hw_manifest_rel = hw_mod.get("manifest_path")
    if hw_manifest_rel:
        hw_schema = (ck / hw_manifest_rel).parent / "schema.sql"
        if hw_schema.is_file():
            actual_views = len(re.findall(r"(?m)^CREATE VIEW\b", hw_schema.read_text(encoding="utf-8")))
            view_re = re.compile(r"(\d+)\s*(?:个只读视图|个视图|视图)")
            for doc_rel in ("PROVIDER.md", "README.md"):
                doc_path = harness_root / doc_rel
                if not doc_path.is_file():
                    continue
                for match in view_re.finditer(doc_path.read_text(encoding="utf-8")):
                    claimed = int(match.group(1))
                    if claimed != actual_views:
                        issues.append(
                            f"[G8] {doc_rel}: declares {claimed} views, "
                            f"but hardware_bundle/schema.sql defines {actual_views}"
                        )

    # 4. Run provider_bridge live 3-cache build (apis + hardware + wikis)
    cmd = [
        sys.executable,
        str(harness_root / "scripts" / "provider_bridge.py"),
        "--cannbot-knowledge",
        str(ck),
        "--json",
    ]
    if cache_dir:
        cmd.extend(["--cache-dir", str(cache_dir)])
    proc_bridge = subprocess.run(cmd, capture_output=True, text=True)
    if proc_bridge.returncode != 0:
        issues.append(f"[G8] provider_bridge failed: {proc_bridge.stderr[-300:]}")
        return {"ok": False}
    bridge_report = json.loads(proc_bridge.stdout)

    return {
        "ok": len(issues) == 0,
        "spec_sha256_synced": all_specs_synced and len(bundle_reports) == len(ext_modules),
        "bundles_verified": sorted(bundle_reports.keys()),
        "global_skill_count": len(local_skills) + len(ck_skills),
        "knowledge_skills": sorted(ck_skills),
        "bridge": bridge_report,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--harness-root", type=Path, default=HARNESS_ROOT)
    parser.add_argument(
        "--cannbot-knowledge", type=Path, help="Optional cannbot-knowledge checkout for G8 cross-repo gate"
    )
    parser.add_argument("--cache-dir", type=Path)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()

    root = args.harness_root.expanduser().resolve()
    spec, spec_sha = load_spec(root)
    provider_doc = json.loads((root / "provider.json").read_text(encoding="utf-8"))
    issues: list[str] = []
    summary = check_devkit(root, spec, provider_doc, issues)

    cross = None
    if args.cannbot_knowledge:
        cross = check_cross_repo(
            root, spec_sha, provider_doc, summary["local_skills"], args.cannbot_knowledge, args.cache_dir, issues
        )

    payload = {
        "ok": len(issues) == 0,
        "spec_version": spec.get("spec_version"),
        "spec_sha256": spec_sha,
        "harness_root": str(root),
        **summary,
        "cross_repo": cross,
        "issue_count": len(issues),
        "issues": issues,
    }
    if args.json:
        print(json.dumps(payload, ensure_ascii=False, indent=2))
    else:
        print(
            f"Spec={payload['spec_version']} LocalSkills={summary['local_skill_count']} "
            f"Edges={summary['call_edges']} Issues={len(issues)}"
        )
        for item in issues:
            print(f"  FAIL {item}")
    return 0 if not issues else 1


if __name__ == "__main__":
    raise SystemExit(main())
