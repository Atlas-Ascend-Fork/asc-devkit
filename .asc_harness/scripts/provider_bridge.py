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

"""Two-repo Capability Provider Bridge & Derived Cache Builder (Python 3.10+ stdlib).

Connects ``asc-devkit/.asc_harness`` (APIs, Samples, Tools, lightweight Upper Skills)
with the two symmetric self-contained bundles in ``cannbot-knowledge``:
  - ``knowledge/common/hardware_bundle/`` (47 normalized hardware & on-core throughput tables + atomic Query Skill)
  - ``knowledge/ops/ascendc/wiki_bundle/`` (curated cards + operator-family topics + index builder + atomic Query Skill)
without copying cards, catalog.json, or CSV data into ``asc-devkit``.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

sys.dont_write_bytecode = True

HARNESS_ROOT = Path(__file__).resolve().parents[1]
LOCAL_PROVIDER_PATH = HARNESS_ROOT / "provider.json"
UPPER_CATEGORIES = ("design", "debug", "optimize", "test", "evaluate")
CACHE_NAMESPACE_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*$")
REQUIRED_MANIFEST_STR_FIELDS = (
    "bundle_id",
    "provider_id",
    "role",
    "contract_version",
    "repository",
    "subpath",
    "license",
    "description",
    "cache_namespace",
)


def load_json(path: Path) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except OSError as exc:
        raise FileNotFoundError(f"cannot read JSON file {path}: {exc}") from None
    except json.JSONDecodeError as exc:
        raise ValueError(f"invalid JSON in {path}: {exc}") from None
    if not isinstance(data, dict):
        raise ValueError(f"expected JSON object in {path}")
    return data


def default_cache_root() -> Path:
    if os.environ.get("ASC_HARNESS_CACHE_DIR"):
        return Path(os.environ["ASC_HARNESS_CACHE_DIR"]).expanduser().resolve()
    if os.environ.get("ASC_DEVKIT_CACHE_DIR"):
        return Path(os.environ["ASC_DEVKIT_CACHE_DIR"]).expanduser().resolve()
    if os.environ.get("XDG_CACHE_HOME"):
        return (Path(os.environ["XDG_CACHE_HOME"]).expanduser() / "asc_harness").resolve()
    if sys.platform == "win32" and os.environ.get("LOCALAPPDATA"):
        return (Path(os.environ["LOCALAPPDATA"]) / "asc_harness" / "cache").resolve()
    return (Path.home() / ".cache" / "asc_harness").resolve()


def _validate_build_cache(raw_cmds: Any, base_dir: Path, *, label: str, allow_empty: bool = False) -> list[list[str]]:
    if not isinstance(raw_cmds, list):
        raise ValueError(f"{label}: build_cache must be a list")
    if not raw_cmds:
        if allow_empty:
            return []
        raise ValueError(f"{label}: build_cache must be a non-empty list of bundle-local Python commands")
    resolved_base = base_dir.resolve()
    validated: list[list[str]] = []
    for idx, raw_cmd in enumerate(raw_cmds):
        if (
            not isinstance(raw_cmd, list)
            or len(raw_cmd) < 2
            or not all(isinstance(part, str) and part.strip() for part in raw_cmd)
        ):
            raise ValueError(
                f"{label}: build_cache[{idx}] must be a non-empty list of strings starting with 'python3 <script.py>'"
            )
        if raw_cmd[0] != "python3":
            raise ValueError(f"{label}: build_cache[{idx}] must invoke 'python3' directly (got {raw_cmd[0]!r})")
        script_arg = raw_cmd[1]
        if script_arg.startswith("-") or Path(script_arg).is_absolute():
            raise ValueError(
                f"{label}: build_cache[{idx}] script must be a local relative .py path (got {script_arg!r})"
            )
        resolved_script = (resolved_base / script_arg).resolve()
        if (
            not resolved_script.is_relative_to(resolved_base)
            or resolved_script.suffix.lower() != ".py"
            or not resolved_script.is_file()
        ):
            raise ValueError(f"{label}: build_cache[{idx}] script escapes root or does not exist: {script_arg!r}")
        validated.append(list(raw_cmd))
    return validated


def _validate_manifest(
    manifest: dict[str, Any],
    manifest_path: Path,
    resolved_repo: Path,
    expected_id: str,
    expected_repo: str | None,
    mod_name: str,
    mod_spec: dict[str, Any],
) -> tuple[dict[str, Any], dict[str, Any]]:
    label = f"{expected_id}/{mod_name} ({manifest_path})"
    sv = manifest.get("schema_version")
    if isinstance(sv, bool) or sv != 1:
        raise ValueError(f"{label}: schema_version={sv!r}, expected 1")
    for field in REQUIRED_MANIFEST_STR_FIELDS:
        val = manifest.get(field)
        if not isinstance(val, str) or not val.strip():
            raise ValueError(f"{label}: missing or empty required field {field!r}")
    if manifest["provider_id"] != expected_id:
        raise ValueError(f"{label}: provider_id={manifest['provider_id']!r} != {expected_id!r}")
    if mod_spec.get("bundle_id") and manifest["bundle_id"] != mod_spec["bundle_id"]:
        raise ValueError(f"{label}: bundle_id={manifest['bundle_id']!r} != {mod_spec['bundle_id']!r}")
    if manifest["contract_version"] != mod_spec["contract_version"]:
        raise ValueError(
            f"{label}: contract_version={manifest['contract_version']!r} != {mod_spec['contract_version']!r}"
        )
    if expected_repo and manifest["repository"] != expected_repo:
        raise ValueError(f"{label}: repository={manifest['repository']!r} != {expected_repo!r}")

    bundle_dir = manifest_path.parent.resolve()
    actual_subpath = bundle_dir.relative_to(resolved_repo).as_posix()
    if manifest["subpath"] != actual_subpath:
        raise ValueError(f"{label}: manifest subpath={manifest['subpath']!r} != actual {actual_subpath!r}")

    cache_ns = manifest["cache_namespace"]
    if not CACHE_NAMESPACE_RE.fullmatch(cache_ns):
        raise ValueError(f"{label}: unsafe cache_namespace={cache_ns!r}")

    validated_cmds = _validate_build_cache(manifest.get("build_cache"), bundle_dir, label=label, allow_empty=False)

    actual_skills = manifest.get("skills")
    if not isinstance(actual_skills, dict):
        raise ValueError(f"{label}: 'skills' must be an object")
    skill_id = mod_spec.get("skill")
    if not isinstance(skill_id, str) or skill_id not in actual_skills:
        raise ValueError(f"{label}: missing required query skill {skill_id!r}")
    skill_cfg = actual_skills[skill_id]
    if not isinstance(skill_cfg, dict):
        raise ValueError(f"{label}: skills[{skill_id!r}] must be an object")
    if skill_cfg.get("category") != "query":
        raise ValueError(f"{label}: skills[{skill_id!r}].category={skill_cfg.get('category')!r}, expected 'query'")
    if skill_cfg.get("contract_version") != manifest["contract_version"]:
        raise ValueError(
            f"{label}: skills[{skill_id!r}].contract_version={skill_cfg.get('contract_version')!r} "
            f"!= {manifest['contract_version']!r}"
        )
    raw_skill_path = skill_cfg.get("path")
    if not isinstance(raw_skill_path, str) or not raw_skill_path.strip() or Path(raw_skill_path).is_absolute():
        raise ValueError(f"{label}: skills[{skill_id!r}].path must be a bundle-relative path (got {raw_skill_path!r})")
    skill_dir = (bundle_dir / raw_skill_path).resolve()
    if not skill_dir.is_relative_to(bundle_dir):
        raise ValueError(f"{label}: skills[{skill_id!r}].path escapes bundle root: {raw_skill_path!r}")
    if not (skill_dir / "SKILL.md").is_file():
        raise FileNotFoundError(f"{label}: missing SKILL.md for {skill_id} at {skill_dir}")

    bundle_info = {
        "bundle_id": manifest["bundle_id"],
        "bundle_dir": str(bundle_dir),
        "resource_mount": mod_spec.get("resource_mount", mod_name),
        "contract_version": manifest["contract_version"],
        "cache_namespace": cache_ns,
        "build_cache": validated_cmds,
        "manifest": manifest,
    }
    skill_info = {
        "module": mod_name,
        "category": skill_cfg["category"],
        "contract_version": skill_cfg["contract_version"],
        "target": str(skill_dir),
    }
    return bundle_info, skill_info


def verify_external_provider(repo_root: Path, expected_id: str, spec: dict[str, Any]) -> dict[str, Any]:
    resolved_repo = repo_root.expanduser().resolve()
    if not resolved_repo.is_dir():
        raise FileNotFoundError(f"external provider checkout does not exist: {resolved_repo}")
    expected_repo = spec.get("repository")
    modules_spec = spec.get("modules")
    if not isinstance(modules_spec, dict) or not modules_spec:
        raise ValueError(f"provider spec for {expected_id!r} declares no modules")

    bundles: dict[str, dict[str, Any]] = {}
    skills: dict[str, dict[str, Any]] = {}
    for mod_name, mod_spec in sorted(modules_spec.items()):
        if not isinstance(mod_spec, dict):
            raise ValueError(f"invalid module spec for {expected_id}/{mod_name}")
        raw_manifest = mod_spec.get("manifest_path")
        if not isinstance(raw_manifest, str) or not raw_manifest.strip() or Path(raw_manifest).is_absolute():
            raise ValueError(f"{expected_id}/{mod_name}: manifest_path must be a repo-relative path")
        manifest_path = (resolved_repo / raw_manifest).resolve()
        if not manifest_path.is_relative_to(resolved_repo):
            raise ValueError(f"{expected_id}/{mod_name}: manifest_path escapes provider repo: {raw_manifest!r}")
        if not manifest_path.is_file():
            raise FileNotFoundError(f"missing external bundle manifest for {mod_name}: {manifest_path}")

        bundle_dir = manifest_path.parent.resolve()
        raw_gate = mod_spec.get("gate_path")
        if not isinstance(raw_gate, str) or not raw_gate.strip() or Path(raw_gate).is_absolute():
            raise ValueError(f"{expected_id}/{mod_name}: gate_path must be a repo-relative path")
        gate_path = (resolved_repo / raw_gate).resolve()
        if not gate_path.is_relative_to(resolved_repo) or not gate_path.is_relative_to(bundle_dir):
            raise ValueError(f"{expected_id}/{mod_name}: gate_path escapes bundle root: {raw_gate!r}")
        if not gate_path.is_file():
            raise FileNotFoundError(f"missing external bundle gate for {mod_name}: {gate_path}")

        manifest = load_json(manifest_path)
        bundle_info, skill_info = _validate_manifest(
            manifest, manifest_path, resolved_repo, expected_id, expected_repo, mod_name, mod_spec
        )
        bundle_info["gate_path"] = str(gate_path)
        bundles[mod_name] = bundle_info
        skills[mod_spec["skill"]] = skill_info

    return {"provider_id": expected_id, "repo_root": str(resolved_repo), "bundles": bundles, "skills": skills}


def build_caches(
    local_provider: dict[str, Any], external_provider: dict[str, Any], cache_root: Path
) -> list[dict[str, Any]]:
    cache_root.mkdir(parents=True, exist_ok=True)
    env = dict(
        os.environ,
        ASC_HARNESS_CACHE_DIR=str(cache_root),
        ASC_DEVKIT_CACHE_DIR=str(cache_root),
        PYTHONDONTWRITEBYTECODE="1",
    )
    runs: list[dict[str, Any]] = []
    # Local asc-devkit caches (apis)
    for mod_name, mod_cfg in (local_provider.get("modules") or {}).items():
        raw_cmds = mod_cfg.get("build_cache")
        if not raw_cmds:
            continue
        valid_cmds = _validate_build_cache(
            raw_cmds, HARNESS_ROOT, label=f"{local_provider['provider_id']}/{mod_name}", allow_empty=True
        )
        for raw_cmd in valid_cmds:
            cmd = [sys.executable if part == "python3" else part for part in raw_cmd]
            proc = subprocess.run(cmd, cwd=str(HARNESS_ROOT), env=env, capture_output=True, text=True)
            if proc.returncode != 0:
                raise RuntimeError(
                    f"cache build failed ({local_provider['provider_id']}/{mod_name}): {' '.join(cmd)}\n"
                    f"stdout: {proc.stdout[-400:]}\nstderr: {proc.stderr[-400:]}"
                )
            runs.append({"provider": local_provider["provider_id"], "module": mod_name, "command": raw_cmd, "ok": True})

    # External symmetric bundles (hardware_bundle, wiki_bundle)
    for mod_name, b_info in sorted((external_provider.get("bundles") or {}).items()):
        bundle_dir = Path(b_info["bundle_dir"]).resolve()
        valid_cmds = _validate_build_cache(
            b_info.get("build_cache") or b_info["manifest"].get("build_cache"),
            bundle_dir,
            label=f"{external_provider['provider_id']}/{mod_name}",
            allow_empty=False,
        )
        for raw_cmd in valid_cmds:
            cmd = [sys.executable if part == "python3" else part for part in raw_cmd]
            proc = subprocess.run(cmd, cwd=str(bundle_dir), env=env, capture_output=True, text=True)
            if proc.returncode != 0:
                raise RuntimeError(
                    f"cache build failed ({external_provider['provider_id']}/{mod_name}): {' '.join(cmd)}\n"
                    f"stdout: {proc.stdout[-400:]}\nstderr: {proc.stderr[-400:]}"
                )
            runs.append(
                {"provider": external_provider["provider_id"], "module": mod_name, "command": raw_cmd, "ok": True}
            )
    return runs


def _ensure_destination_parent(ws: Path, dest: Path, *, create: bool = False) -> None:
    """Ensure every parent component of dest (and nearest existing ancestor) stays inside ws."""
    try:
        rel_parent = dest.parent.relative_to(ws)
    except ValueError:
        raise ValueError(f"destination path is outside workspace ({ws}): {dest}") from None

    current = ws
    for part in rel_parent.parts:
        current = current / part
        if current.is_symlink():
            resolved = current.resolve()
            if not resolved.is_relative_to(ws):
                raise ValueError(f"parent symlink escapes workspace ({ws}): {current} -> {resolved}")
            if not resolved.is_dir():
                raise ValueError(f"parent symlink does not resolve to a directory: {current} -> {resolved}")
        elif current.exists():
            if not current.is_dir():
                raise ValueError(f"destination parent path is not a directory: {current}")
    resolved_parent = dest.parent.resolve()
    if not resolved_parent.is_relative_to(ws):
        raise ValueError(f"resolved destination parent escapes workspace ({ws}): {dest.parent} -> {resolved_parent}")
    if create:
        dest.parent.mkdir(parents=True, exist_ok=True)


def _is_under_any(path: Path, roots: tuple[Path, ...]) -> bool:
    for root in roots:
        try:
            if path == root or path.is_relative_to(root):
                return True
        except ValueError:
            continue
    return False


def _load_prior_managed_state(ws: Path) -> tuple[set[Path], set[Path]]:
    """Read existing providers.json (only if safely inside ws) to discover prior managed roots/links."""
    cfg_path = ws / ".asc_harness" / "config" / "providers.json"
    _ensure_destination_parent(ws, cfg_path, create=False)
    if cfg_path.is_symlink():
        resolved_cfg = cfg_path.resolve()
        if not resolved_cfg.is_relative_to(ws):
            raise ValueError(f"providers.json symlink escapes workspace ({ws}): {cfg_path} -> {resolved_cfg}")
    if not cfg_path.is_file():
        return set(), set()
    try:
        prior = json.loads(cfg_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return set(), set()
    if not isinstance(prior, dict):
        return set(), set()

    extra_roots: set[Path] = set()
    managed_dests: set[Path] = set()

    providers = prior.get("providers") or {}
    if isinstance(providers, dict):
        for p_cfg in providers.values():
            if not isinstance(p_cfg, dict):
                continue
            for key in ("harness_root", "repo_root"):
                val = p_cfg.get(key)
                if isinstance(val, str) and val.strip():
                    extra_roots.add(Path(val).expanduser().resolve())
            for b_cfg in (p_cfg.get("bundles") or {}).values():
                if isinstance(b_cfg, dict) and isinstance(b_cfg.get("bundle_dir"), str):
                    extra_roots.add(Path(b_cfg["bundle_dir"]).expanduser().resolve())

    resources = prior.get("resources") or {}
    if isinstance(resources, dict):
        for mount_name, target in resources.items():
            if isinstance(mount_name, str) and mount_name:
                managed_dests.add(ws / ".asc_harness" / "resources" / mount_name)
            if isinstance(target, str) and target:
                extra_roots.add(Path(target).expanduser().resolve())

    mounted_skills = prior.get("mounted_skills") or {}
    if isinstance(mounted_skills, dict):
        for skill_id, s_cfg in mounted_skills.items():
            if isinstance(skill_id, str) and skill_id:
                managed_dests.add(ws / ".agents" / "skills" / skill_id)
                managed_dests.add(ws / ".agent" / "skills" / skill_id)
            if isinstance(s_cfg, dict) and isinstance(s_cfg.get("target"), str):
                extra_roots.add(Path(s_cfg["target"]).expanduser().resolve())

    return extra_roots, managed_dests


def _plan_link(
    ws: Path,
    dest: Path,
    target: Path,
    managed_roots: tuple[Path, ...],
    prior_managed_dests: set[Path],
    *,
    link_value: Path | None = None,
) -> tuple[str, Path, Path]:
    """Pre-flight check a single symlink without mutating the filesystem."""
    _ensure_destination_parent(ws, dest, create=False)
    resolved_target = target.resolve()
    actual_link_value = link_value if link_value is not None else resolved_target

    if dest.is_symlink():
        existing_resolved = dest.resolve()
        if existing_resolved == resolved_target:
            return ("noop", dest, actual_link_value)
        if dest in prior_managed_dests or _is_under_any(existing_resolved, managed_roots):
            return ("replace", dest, actual_link_value)
        raise ValueError(
            f"refusing to overwrite user-owned symlink: {dest} -> {existing_resolved} (wanted {resolved_target})"
        )
    if dest.exists():
        kind = "directory" if dest.is_dir() else "file"
        raise ValueError(f"refusing to overwrite existing {kind} at mount target: {dest}")
    return ("create", dest, actual_link_value)


def _apply_planned_links(ws: Path, plan: list[tuple[str, Path, Path]]) -> None:
    """Apply pre-validated link operations, rolling back newly created links on unexpected error."""
    applied: list[tuple[str, Path, str | None]] = []
    try:
        for action, dest, link_value in plan:
            if action == "noop":
                continue
            _ensure_destination_parent(ws, dest, create=True)
            prev_target: str | None = None
            if action == "replace":
                prev_target = os.readlink(dest)
                dest.unlink()
            dest.symlink_to(link_value, target_is_directory=True)
            applied.append((action, dest, prev_target))
    except BaseException:
        for action, dest, prev_target in reversed(applied):
            try:
                if dest.is_symlink():
                    dest.unlink()
                if action == "replace" and prev_target is not None:
                    dest.symlink_to(prev_target, target_is_directory=True)
            except OSError:
                pass
        raise


def _atomic_write_json(path: Path, payload: dict[str, Any]) -> None:
    content = json.dumps(payload, ensure_ascii=False, indent=2) + "\n"
    fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=str(path.parent))
    tmp_path = Path(tmp_name)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as handle:
            handle.write(content)
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(tmp_path, path)
    except BaseException:
        try:
            tmp_path.unlink(missing_ok=True)
        except OSError:
            pass
        raise


def parse_categories(raw: str) -> set[str]:
    tokens = [t.strip().lower() for t in raw.split(",") if t.strip()]
    if not tokens or tokens == ["all"]:
        return set(UPPER_CATEGORIES)
    if tokens == ["base"]:
        return set()
    invalid = [t for t in tokens if t not in UPPER_CATEGORIES]
    if invalid:
        raise ValueError(f"unknown categories: {invalid}")
    return set(tokens)


def mount_workspace(
    workspace: Path,
    local_provider: dict[str, Any],
    external_provider: dict[str, Any],
    *,
    mode: str,
    categories: set[str],
    cache_root: Path,
) -> dict[str, Any]:
    raw_ws = workspace.expanduser()
    if raw_ws.exists() and not raw_ws.is_dir():
        raise ValueError(f"workspace path exists and is not a directory: {raw_ws}")
    ws = raw_ws.resolve()

    # Phase 1: Full pre-flight boundary & conflict verification (ZERO mutations)
    cfg_path = ws / ".asc_harness" / "config" / "providers.json"
    _ensure_destination_parent(ws, cfg_path, create=False)
    if cfg_path.exists() and cfg_path.is_dir():
        raise ValueError(f"providers.json target is a directory: {cfg_path}")

    extra_roots, prior_managed_dests = _load_prior_managed_state(ws)
    managed_roots_set: set[Path] = {
        HARNESS_ROOT.resolve(),
        Path(external_provider["repo_root"]).resolve(),
        *extra_roots,
    }
    for b_info in (external_provider.get("bundles") or {}).values():
        managed_roots_set.add(Path(b_info["bundle_dir"]).resolve())
    managed_roots = tuple(sorted(managed_roots_set))

    resources = ws / ".asc_harness" / "resources"
    pending_links: list[tuple[str, Path, Path]] = []
    mounted_resources: dict[str, str] = {}

    for _mod_name, b_info in sorted((external_provider.get("bundles") or {}).items()):
        mount_name = b_info["resource_mount"]
        bundle_dir = Path(b_info["bundle_dir"]).resolve()
        pending_links.append(_plan_link(ws, resources / mount_name, bundle_dir, managed_roots, prior_managed_dests))
        mounted_resources[mount_name] = str(bundle_dir)

    if mode == "standalone":
        for name in ("apis", "samples", "tools", "skills"):
            mod_path = (HARNESS_ROOT / "modules" / name).resolve()
            if mod_path.is_dir():
                pending_links.append(_plan_link(ws, resources / name, mod_path, managed_roots, prior_managed_dests))
                mounted_resources[name] = str(mod_path)

    primary_skill_root = ws / ".agents" / "skills"
    _ensure_destination_parent(ws, primary_skill_root / "_probe", create=False)
    skill_roots = [primary_skill_root]

    compat_link = ws / ".agent" / "skills"
    if mode == "standalone":
        _ensure_destination_parent(ws, compat_link, create=False)
        if compat_link.is_symlink():
            if compat_link.resolve() != primary_skill_root.resolve():
                raise ValueError(f"refusing to overwrite user-owned symlink: {compat_link} -> {compat_link.resolve()}")
        elif compat_link.is_dir():
            _ensure_destination_parent(ws, compat_link / "_probe", create=False)
            skill_roots.append(compat_link)
        elif compat_link.exists():
            raise ValueError(f"refusing to overwrite existing file at compatibility skill root: {compat_link}")
        else:
            pending_links.append(("create", compat_link, Path("../.agents/skills")))
    elif compat_link.exists() and not compat_link.is_symlink():
        if not compat_link.is_dir():
            raise ValueError(f"compatibility skill path is not a directory: {compat_link}")
        _ensure_destination_parent(ws, compat_link / "_probe", create=False)
        skill_roots.append(compat_link)

    linked: dict[str, dict[str, Any]] = {}
    if mode == "standalone":
        allowed_cats = {"query", "tools"} | set(categories)
        for skill_id, s_cfg in sorted((local_provider.get("skills") or {}).items()):
            cat = s_cfg.get("category", "")
            if cat not in allowed_cats:
                continue
            target = (HARNESS_ROOT / s_cfg["path"]).resolve()
            if (target / "SKILL.md").is_file():
                for sroot in skill_roots:
                    pending_links.append(_plan_link(ws, sroot / skill_id, target, managed_roots, prior_managed_dests))
                linked[skill_id] = {"source": local_provider["provider_id"], "category": cat, "target": str(target)}

    for skill_id, s_cfg in sorted((external_provider.get("skills") or {}).items()):
        target = Path(s_cfg["target"]).resolve()
        for sroot in skill_roots:
            pending_links.append(_plan_link(ws, sroot / skill_id, target, managed_roots, prior_managed_dests))
        linked[skill_id] = {
            "source": external_provider["provider_id"],
            "category": s_cfg["category"],
            "contract_version": s_cfg["contract_version"],
            "target": str(target),
        }

    # Phase 2: All pre-flight checks passed -> apply workspace mutations & atomic config publish
    ws.mkdir(parents=True, exist_ok=True)
    _ensure_destination_parent(ws, resources / "_probe", create=True)
    for sroot in skill_roots:
        _ensure_destination_parent(ws, sroot / "_probe", create=True)
    _apply_planned_links(ws, pending_links)

    _ensure_destination_parent(ws, cfg_path, create=True)
    record = {
        "schema_version": 1,
        "mode": mode,
        "cache_root": str(cache_root),
        "resources": mounted_resources,
        "providers": {
            local_provider["provider_id"]: {
                "harness_root": str(HARNESS_ROOT),
                "modules": {m: c["contract_version"] for m, c in (local_provider.get("modules") or {}).items()},
            },
            external_provider["provider_id"]: {
                "repo_root": external_provider["repo_root"],
                "bundles": {
                    m: {
                        "bundle_id": b["bundle_id"],
                        "bundle_dir": b["bundle_dir"],
                        "contract_version": b["contract_version"],
                    }
                    for m, b in sorted((external_provider.get("bundles") or {}).items())
                },
            },
        },
        "mounted_skills": linked,
    }
    _atomic_write_json(cfg_path, record)
    return record


def main(argv: list[str] | None = None) -> int:
    raw_argv = list(sys.argv[1:] if argv is None else argv)
    wants_json = "--json" in raw_argv

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cannbot-knowledge", type=Path, required=True, help="Path to cannbot-knowledge checkout")
    parser.add_argument("--workspace", type=Path, help="Target operator workspace")
    parser.add_argument("--mode", choices=["attach", "standalone"], default="attach")
    parser.add_argument("--categories", default="all", help="Categories used in standalone mode")
    parser.add_argument("--cache-dir", type=Path, default=default_cache_root())
    parser.add_argument("--skip-caches", action="store_true")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(raw_argv)
    wants_json = bool(args.json)

    try:
        local_provider = load_json(LOCAL_PROVIDER_PATH)
        ext_providers = local_provider.get("external_providers") or {}
        if "cannbot-knowledge" not in ext_providers:
            raise ValueError("provider.json missing external_providers['cannbot-knowledge']")
        ext_spec = ext_providers["cannbot-knowledge"]
        external_provider = verify_external_provider(args.cannbot_knowledge, "cannbot-knowledge", ext_spec)

        cache_root = args.cache_dir.expanduser().resolve()
        caches = [] if args.skip_caches else build_caches(local_provider, external_provider, cache_root)
        mounted = None
        if args.workspace:
            mounted = mount_workspace(
                args.workspace,
                local_provider,
                external_provider,
                mode=args.mode,
                categories=parse_categories(args.categories),
                cache_root=cache_root,
            )

        payload = {
            "ok": True,
            "cache_root": str(cache_root),
            "providers": [local_provider["provider_id"], external_provider["provider_id"]],
            "caches_built": caches,
            "workspace": str(args.workspace.expanduser().resolve()) if args.workspace else None,
            "mode": args.mode if args.workspace else None,
            "mounted_skills_count": len(mounted["mounted_skills"]) if mounted else 0,
            "external_query_bindings": (
                {k: v["target"] for k, v in mounted["mounted_skills"].items() if v["source"] == "cannbot-knowledge"}
                if mounted
                else {}
            ),
        }
        if wants_json:
            print(json.dumps(payload, ensure_ascii=False, indent=2))
        else:
            print(f"Verified providers: {', '.join(payload['providers'])}")
            print(f"Caches built: {len(caches)} -> {payload['cache_root']}")
            if mounted:
                print(f"Mounted ({args.mode}): {payload['mounted_skills_count']} skills in {payload['workspace']}")
        return 0
    except Exception as exc:
        if wants_json:
            print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False, indent=2))
        else:
            print(f"provider_bridge error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
