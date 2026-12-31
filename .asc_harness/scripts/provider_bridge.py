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
COMMIT_SHA_RE = re.compile(r"^[0-9a-f]{40}$")
MCP_GUIDE_REF = ".asc_harness/README.md#cannbot-knowledge-知识查询-mcp-接入指南"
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


def default_shared_root() -> Path:
    if os.environ.get("ASC_HARNESS_SHARED"):
        return Path(os.environ["ASC_HARNESS_SHARED"]).expanduser().resolve()
    home = Path(os.environ.get("ASC_HARNESS_HOME") or Path.home()).expanduser().resolve()
    return (home / "asc_harness").resolve()


def _git_output(path: Path, *args: str) -> str:
    try:
        proc = subprocess.run(["git", "-C", str(path), *args], capture_output=True, text=True, check=False)
    except OSError:
        return ""
    return proc.stdout.strip() if proc.returncode == 0 else ""


def _repo_has_expected_manifests(repo_root: Path, ext_spec: dict[str, Any]) -> bool:
    if not repo_root.is_dir():
        return False
    modules_spec = ext_spec.get("modules") or {}
    if not isinstance(modules_spec, dict) or not modules_spec:
        return False
    for mod_spec in modules_spec.values():
        if not isinstance(mod_spec, dict):
            return False
        raw_manifest = mod_spec.get("manifest_path")
        if not isinstance(raw_manifest, str) or not raw_manifest.strip():
            return False
        if not (repo_root / raw_manifest).is_file():
            return False
    return True


def _iter_valid_worktrees(trees_dir: Path, ext_spec: dict[str, Any]) -> list[Path]:
    if not trees_dir.is_dir():
        return []
    found: list[Path] = []
    for entry in sorted(trees_dir.iterdir()):
        if entry.is_dir() and _repo_has_expected_manifests(entry, ext_spec):
            found.append(entry.resolve())
    found.sort(key=lambda p: p.stat().st_mtime, reverse=True)
    return found


def discover_external_checkout(
    repo_name: str,
    ext_spec: dict[str, Any],
    *,
    explicit_path: Path | None = None,
    workspace: Path | None = None,
    shared_root: Path | None = None,
) -> Path | None:
    """Locate an existing local checkout of an external provider without touching the network."""
    if explicit_path is not None:
        resolved = explicit_path.expanduser().resolve()
        return resolved if resolved.is_dir() else None

    candidates: list[Path] = []
    for env_key in ("ASC_CANNBOT_KNOWLEDGE_ROOT", "CANNBOT_KNOWLEDGE_ROOT"):
        env_val = os.environ.get(env_key, "").strip()
        if env_val:
            candidates.append(Path(env_val).expanduser())

    if workspace is not None:
        ws = workspace.expanduser().resolve()
        try:
            prior = _load_prior_providers_config(ws)
        except (OSError, ValueError):
            prior = None
        if isinstance(prior, dict):
            providers = prior.get("providers")
            if isinstance(providers, dict):
                prov_entry = providers.get(repo_name)
                prior_root: Any = None
                if isinstance(prov_entry, dict):
                    prior_root = prov_entry.get("repo_root")
                elif isinstance(prov_entry, str):
                    prior_root = prov_entry
                if isinstance(prior_root, str) and prior_root.strip():
                    candidates.append(Path(prior_root).expanduser())
        ws_trees = ws / ".asc_harness" / "repos" / repo_name
        candidates.extend(_iter_valid_worktrees(ws_trees, ext_spec))

    sroot = (shared_root or default_shared_root()).expanduser().resolve()
    candidates.extend(_iter_valid_worktrees(sroot / "repos" / repo_name / "worktrees", ext_spec))

    devkit_root = HARNESS_ROOT.parent
    candidates.append(devkit_root.parent / repo_name)

    seen: set[Path] = set()
    for cand in candidates:
        try:
            resolved = cand.resolve()
        except (OSError, RuntimeError):
            continue
        if resolved in seen:
            continue
        seen.add(resolved)
        if _repo_has_expected_manifests(resolved, ext_spec):
            return resolved
    return None


def bootstrap_external_repo(
    repo_name: str,
    ext_spec: dict[str, Any],
    *,
    explicit_path: Path | None = None,
    workspace: Path | None = None,
    shared_root: Path | None = None,
) -> tuple[Path, str]:
    """Reuse an existing valid checkout or shallow-clone only the single external provider repo."""
    if explicit_path is not None:
        resolved = explicit_path.expanduser().resolve()
        if not resolved.is_dir():
            raise FileNotFoundError(f"explicit {repo_name} path does not exist or is not a directory: {resolved}")
        if not _repo_has_expected_manifests(resolved, ext_spec):
            raise ValueError(f"explicit {repo_name} checkout is missing expected bundle manifests: {resolved}")
        return resolved, "reused_local"

    existing = discover_external_checkout(
        repo_name, ext_spec, explicit_path=None, workspace=workspace, shared_root=shared_root
    )
    if existing is not None:
        return existing, "reused_local"

    repo_url = ext_spec.get("repository")
    if not isinstance(repo_url, str) or not repo_url.strip():
        raise ValueError(f"external provider {repo_name!r} has no repository URL in provider.json")

    sroot = (shared_root or default_shared_root()).expanduser().resolve()
    repo_root = sroot / "repos" / repo_name
    bare = repo_root / "objects.git"
    trees = repo_root / "worktrees"
    trees.mkdir(parents=True, exist_ok=True)

    if not bare.exists():
        proc = subprocess.run(
            ["git", "clone", "--bare", "--depth=1", "--no-local", repo_url, str(bare)],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            raise RuntimeError(
                f"failed to clone {repo_name} from {repo_url}: {proc.stderr.strip() or proc.stdout.strip()}"
            )

    commit = _git_output(bare, "rev-parse", "--verify", "HEAD^{commit}")
    if not commit or not COMMIT_SHA_RE.fullmatch(commit):
        raise RuntimeError(f"unable to resolve HEAD commit from bare repo {bare}")

    wt_dir = trees / commit
    if wt_dir.is_symlink() and not wt_dir.exists():
        wt_dir.unlink()
    if not (wt_dir / ".git").exists():
        proc = subprocess.run(
            ["git", "-C", str(bare), "worktree", "add", "--detach", str(wt_dir), commit],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            raise RuntimeError(
                f"failed to create worktree for {repo_name} at {wt_dir}: {proc.stderr.strip() or proc.stdout.strip()}"
            )
    return wt_dir.resolve(), "cloned_shared_worktree"


def _skill_mount_state(ws: Path | None, skill_id: str) -> str | None:
    if ws is None:
        return None
    for sroot in (ws / ".agents" / "skills", ws / ".agent" / "skills"):
        entry = sroot / skill_id
        if entry.exists() and (entry / "SKILL.md").is_file():
            return str(entry.resolve())
    return None


def _resource_mount_state(ws: Path | None, mount_name: str) -> str | None:
    if ws is None:
        return None
    for parent_name in ("modules", "resources"):
        entry = ws / ".asc_harness" / parent_name / mount_name
        if entry.exists() and entry.is_dir():
            return str(entry.resolve())
    return None


def inspect_status(
    local_provider: dict[str, Any],
    *,
    cache_root: Path,
    workspace: Path | None = None,
    cannbot_knowledge: Path | None = None,
    shared_root: Path | None = None,
) -> dict[str, Any]:
    """Inspect local and external capabilities without modifying files or touching the network."""
    ws = workspace.expanduser().resolve() if workspace is not None else None
    sroot = (shared_root or default_shared_root()).expanduser().resolve()

    local_modules: dict[str, dict[str, Any]] = {}
    for mod_name, mod_cfg in sorted((local_provider.get("modules") or {}).items()):
        mod_dir = (HARNESS_ROOT / str(mod_cfg.get("root", ""))).resolve()
        has_cache_builder = bool(mod_cfg.get("build_cache"))
        cache_ns = mod_cfg.get("cache_namespace") if has_cache_builder else None
        cache_dir = (cache_root / str(cache_ns)).resolve() if cache_ns else None
        local_modules[mod_name] = {
            "contract_version": mod_cfg.get("contract_version"),
            "root": str(mod_dir),
            "ready": mod_dir.is_dir(),
            "mounted_in_workspace": _resource_mount_state(ws, mod_name),
            "cache_dir": str(cache_dir) if cache_dir else None,
            "cache_present": (bool(cache_dir.is_dir() and any(cache_dir.iterdir())) if cache_dir is not None else None),
        }

    local_skills: dict[str, dict[str, Any]] = {}
    for skill_id, scfg in sorted((local_provider.get("skills") or {}).items()):
        sdir = (HARNESS_ROOT / str(scfg.get("path", ""))).resolve()
        mounted = _skill_mount_state(ws, skill_id)
        local_skills[skill_id] = {
            "source": local_provider["provider_id"],
            "layer": scfg.get("layer"),
            "category": scfg.get("category"),
            "status": "mounted" if mounted else ("ready" if (sdir / "SKILL.md").is_file() else "missing"),
            "path": str(sdir),
            "mounted_target": mounted,
        }

    external_providers_status: dict[str, dict[str, Any]] = {}
    external_skills: dict[str, dict[str, Any]] = {}
    missing_external: list[str] = []

    for prov_id, ext_spec in sorted((local_provider.get("external_providers") or {}).items()):
        explicit = cannbot_knowledge if prov_id == "cannbot-knowledge" else None
        detected = discover_external_checkout(
            prov_id, ext_spec, explicit_path=explicit, workspace=ws, shared_root=sroot
        )
        verified: dict[str, Any] | None = None
        verify_error: str | None = None
        if detected is not None:
            try:
                verified = verify_external_provider(detected, prov_id, ext_spec)
            except Exception as exc:
                verify_error = str(exc)
        elif explicit is not None:
            resolved_explicit = explicit.expanduser().resolve()
            verify_error = f"explicit {prov_id} path does not exist or is not a directory: {resolved_explicit}"

        mod_states: dict[str, dict[str, Any]] = {}
        for mod_name, mod_spec in sorted((ext_spec.get("modules") or {}).items()):
            skill_id = str(mod_spec["skill"])
            mount_name = str(mod_spec.get("resource_mount", mod_name))
            mounted_res = _resource_mount_state(ws, mount_name)
            mounted_skill = _skill_mount_state(ws, skill_id)
            bundle_info = (verified["bundles"].get(mod_name) if verified else None) or {}
            cache_ns = bundle_info.get("cache_namespace") or ("hardware" if mod_name == "hardware" else mod_name)
            cache_dir = (cache_root / str(cache_ns)).resolve()
            cache_present = cache_dir.is_dir() and any(cache_dir.iterdir())

            if mounted_skill:
                skill_status = "mounted"
            elif verified is not None:
                skill_status = "checkout_ready"
            else:
                skill_status = "not_attached"
                missing_external.append(skill_id)

            mod_states[mod_name] = {
                "bundle_id": mod_spec.get("bundle_id"),
                "contract_version": mod_spec.get("contract_version"),
                "resource_mount": mount_name,
                "skill": skill_id,
                "status": skill_status,
                "mounted_in_workspace": mounted_res,
                "cache_dir": str(cache_dir),
                "cache_present": cache_present,
            }
            external_skills[skill_id] = {
                "source": prov_id,
                "layer": "base",
                "category": "query",
                "module": mod_name,
                "contract_version": mod_spec.get("contract_version"),
                "status": skill_status,
                "target": (verified["skills"][skill_id]["target"] if verified else None),
                "mounted_target": mounted_skill,
            }

        external_providers_status[prov_id] = {
            "repository": ext_spec.get("repository"),
            "detected_checkout": str(detected) if detected else None,
            "verified": verified is not None,
            "verify_error": verify_error,
            "modules": mod_states,
        }

    ws_placeholder = str(ws) if ws is not None else "$ASC_WORKSPACE"
    all_ext_mounted = (
        bool(ws is not None)
        and bool(external_skills)
        and all(s["status"] == "mounted" for s in external_skills.values())
    )
    all_ext_checkout_ready = bool(external_providers_status) and all(
        p["verified"] for p in external_providers_status.values()
    )
    return {
        "ok": True,
        "harness_root": str(HARNESS_ROOT),
        "cache_root": str(cache_root),
        "shared_root": str(sroot),
        "workspace": str(ws) if ws is not None else None,
        "summary": {
            "local_skills_total": len(local_skills),
            "external_skills_total": len(external_skills),
            "total_skills": len(local_skills) + len(external_skills),
            "external_skills_not_attached": len(missing_external),
            "all_external_attached": len(missing_external) == 0,
            "all_external_mounted": all_ext_mounted,
            "all_external_checkout_ready": all_ext_checkout_ready,
        },
        "local_modules": local_modules,
        "external_providers": external_providers_status,
        "skills": {**local_skills, **external_skills},
        "next_actions": {
            "bootstrap_minimal": (
                f"python3 .asc_harness/scripts/provider_bridge.py --bootstrap "
                f"--workspace {ws_placeholder} --mode standalone"
            ),
            "init_minimal": (
                f"python3 .asc_harness/scripts/init_workspace.py --workspace {ws_placeholder} --mode minimal"
            ),
            "init_full": f"python3 .asc_harness/scripts/init_workspace.py --workspace {ws_placeholder} --mode full",
            "mcp_guide": MCP_GUIDE_REF,
            "entrypoints": {
                "human": ".asc_harness/README.md",
                "agent": ".asc_harness/AGENT_GUIDE.md",
                "external_guide": ".asc_harness/external/cannbot-knowledge.md",
                "provider_manifest": ".asc_harness/provider.json",
            },
        },
    }


def _format_status_text(payload: dict[str, Any]) -> str:
    summary = payload["summary"]
    lines = [
        f"Ascend C Harness Capability Status ({payload['harness_root']})",
        f"  Cache root:   {payload['cache_root']}",
        f"  Workspace:    {payload['workspace'] or '(not specified; pass --workspace <PATH> to inspect mounts)'}",
        f"  Skills:       {summary['total_skills']} total "
        f"({summary['local_skills_total']} local asc-devkit + "
        f"{summary['external_skills_total']} external cannbot-knowledge)",
        "",
        "Local modules (asc-devkit/.asc_harness):",
    ]
    for mod_name, info in payload["local_modules"].items():
        flag = "READY" if info["ready"] else "MISSING"
        cache_flag = f" cache={'yes' if info['cache_present'] else 'no'}" if info["cache_dir"] else ""
        lines.append(f"  - {mod_name:<8} [{flag}] ({info['contract_version']}){cache_flag}")

    lines.append("")
    lines.append("External providers:")
    for prov_id, pinfo in payload["external_providers"].items():
        checkout = pinfo["detected_checkout"] or "not found locally"
        lines.append(f"  * {prov_id} ({pinfo['repository']})")
        lines.append(f"    checkout: {checkout}")
        if pinfo["verify_error"]:
            lines.append(f"    error:    {pinfo['verify_error']}")
        for mod_name, minfo in pinfo["modules"].items():
            cache_flag = "yes" if minfo["cache_present"] else "no"
            lines.append(
                f"    - {mod_name:<8} [{minfo['status'].upper():<14}] "
                f"skill={minfo['skill']} ({minfo['contract_version']}) cache={cache_flag}"
            )

    if not summary["all_external_attached"]:
        nxt = payload["next_actions"]
        lines.extend(
            [
                "",
                "How to enable external hardware/wiki Query Skills (choose one):",
                f"  1) Minimal local bootstrap (clones only cannbot-knowledge): {nxt['bootstrap_minimal']}",
                f"  2) Remote read-only MCP fallback guide: {nxt['mcp_guide']}",
                f"  3) Agent entrypoint & full guide: {nxt['entrypoints']['agent']} / {nxt['entrypoints']['human']}",
            ]
        )
    return "\n".join(lines)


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


def _safe_resolve_path(raw: Any) -> Path | None:
    if not isinstance(raw, str) or not raw.strip():
        return None
    try:
        return Path(raw).expanduser().resolve()
    except (OSError, RuntimeError, ValueError):
        return None


def _is_safe_child_name(name: Any) -> bool:
    return (
        isinstance(name, str)
        and bool(name)
        and name not in (".", "..")
        and "/" not in name
        and "\\" not in name
        and Path(name).name == name
    )


def _load_prior_providers_config(ws: Path) -> dict[str, Any] | None:
    """Read existing providers.json (only if safely inside ws)."""
    cfg_path = ws / ".asc_harness" / "config" / "providers.json"
    _ensure_destination_parent(ws, cfg_path, create=False)
    if cfg_path.is_symlink():
        try:
            resolved_cfg = cfg_path.resolve()
        except (OSError, RuntimeError):
            raise ValueError(f"providers.json symlink cannot be resolved safely: {cfg_path}") from None
        if not resolved_cfg.is_relative_to(ws):
            raise ValueError(f"providers.json symlink escapes workspace ({ws}): {cfg_path} -> {resolved_cfg}")
    if not cfg_path.is_file():
        return None
    try:
        prior = json.loads(cfg_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None
    return prior if isinstance(prior, dict) else None


def _extract_prior_managed_state(ws: Path, prior: dict[str, Any] | None) -> tuple[set[Path], set[Path]]:
    """Extract previously managed roots and link destinations from a loaded providers.json."""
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
                resolved = _safe_resolve_path(p_cfg.get(key))
                if resolved is not None:
                    extra_roots.add(resolved)
            bundles = p_cfg.get("bundles") or {}
            if isinstance(bundles, dict):
                for b_cfg in bundles.values():
                    if isinstance(b_cfg, dict):
                        resolved = _safe_resolve_path(b_cfg.get("bundle_dir"))
                        if resolved is not None:
                            extra_roots.add(resolved)

    resources = prior.get("resources") or {}
    if isinstance(resources, dict):
        for mount_name, target in resources.items():
            if _is_safe_child_name(mount_name):
                managed_dests.add(ws / ".asc_harness" / "modules" / mount_name)
                managed_dests.add(ws / ".asc_harness" / "resources" / mount_name)
            resolved = _safe_resolve_path(target)
            if resolved is not None:
                extra_roots.add(resolved)

    mounted_skills = prior.get("mounted_skills") or {}
    if isinstance(mounted_skills, dict):
        for skill_id, s_cfg in mounted_skills.items():
            if _is_safe_child_name(skill_id):
                managed_dests.add(ws / ".agents" / "skills" / skill_id)
                managed_dests.add(ws / ".agent" / "skills" / skill_id)
            if isinstance(s_cfg, dict):
                resolved = _safe_resolve_path(s_cfg.get("target"))
                if resolved is not None:
                    extra_roots.add(resolved)

    return extra_roots, managed_dests


def _load_prior_managed_state(ws: Path) -> tuple[set[Path], set[Path]]:
    """Read existing providers.json (only if safely inside ws) to discover prior managed roots/links."""
    return _extract_prior_managed_state(ws, _load_prior_providers_config(ws))


def _prior_provider_roots(prior: dict[str, Any] | None, provider_id: str) -> tuple[Path, ...]:
    if not isinstance(prior, dict):
        return ()
    providers = prior.get("providers")
    if not isinstance(providers, dict):
        return ()
    p_cfg = providers.get(provider_id)
    roots: set[Path] = set()
    if isinstance(p_cfg, dict):
        for key in ("harness_root", "repo_root"):
            resolved = _safe_resolve_path(p_cfg.get(key))
            if resolved is not None:
                roots.add(resolved)
        bundles = p_cfg.get("bundles")
        if isinstance(bundles, dict):
            for b_cfg in bundles.values():
                if isinstance(b_cfg, dict):
                    resolved = _safe_resolve_path(b_cfg.get("bundle_dir"))
                    if resolved is not None:
                        roots.add(resolved)
    elif isinstance(p_cfg, str):
        resolved = _safe_resolve_path(p_cfg)
        if resolved is not None:
            roots.add(resolved)
    return tuple(sorted(roots))


def _prior_external_bundle_dirs(prior: dict[str, Any] | None, external_provider_id: str) -> tuple[Path, ...]:
    if not isinstance(prior, dict):
        return ()
    providers = prior.get("providers")
    if not isinstance(providers, dict):
        return ()
    p_cfg = providers.get(external_provider_id)
    if not isinstance(p_cfg, dict):
        return ()
    bundles = p_cfg.get("bundles")
    if not isinstance(bundles, dict):
        return ()
    dirs: set[Path] = set()
    for b_cfg in bundles.values():
        if isinstance(b_cfg, dict):
            resolved = _safe_resolve_path(b_cfg.get("bundle_dir"))
            if resolved is not None:
                dirs.add(resolved)
    return tuple(sorted(dirs))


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
        try:
            existing_resolved: Path | None = dest.resolve()
        except (OSError, RuntimeError):
            existing_resolved = None
        if existing_resolved == resolved_target:
            return ("noop", dest, actual_link_value)
        if dest in prior_managed_dests or (
            existing_resolved is not None and _is_under_any(existing_resolved, managed_roots)
        ):
            return ("replace", dest, actual_link_value)
        display_existing = existing_resolved if existing_resolved is not None else os.readlink(dest)
        raise ValueError(
            f"refusing to overwrite user-owned symlink: {dest} -> {display_existing} (wanted {resolved_target})"
        )
    if dest.exists():
        kind = "directory" if dest.is_dir() else "file"
        raise ValueError(f"refusing to overwrite existing {kind} at mount target: {dest}")
    return ("create", dest, actual_link_value)


def _plan_remove_managed_link(
    ws: Path, dest: Path, expected_target: Path | None, provider_roots: tuple[Path, ...]
) -> tuple[str, Path, Path] | None:
    """Plan removal of a stale managed symlink only if it still points into its prior managed target/roots."""
    _ensure_destination_parent(ws, dest, create=False)
    if not dest.is_symlink():
        return None
    try:
        existing_resolved = dest.resolve()
    except (OSError, RuntimeError):
        return None
    if (expected_target is not None and existing_resolved == expected_target) or _is_under_any(
        existing_resolved, provider_roots
    ):
        return ("remove", dest, Path())
    return None


def _rollback_applied_links(applied: list[tuple[str, Path, str | None]]) -> None:
    for action, dest, prev_target in reversed(applied):
        try:
            if dest.is_symlink():
                dest.unlink()
            if action in ("replace", "remove") and prev_target is not None:
                dest.symlink_to(prev_target, target_is_directory=True)
        except OSError:
            pass


def _apply_planned_links(ws: Path, plan: list[tuple[str, Path, Path]]) -> list[tuple[str, Path, str | None]]:
    """Apply pre-validated link operations, rolling back newly created/replaced/removed links on error."""
    applied: list[tuple[str, Path, str | None]] = []
    try:
        for action, dest, link_value in plan:
            if action == "noop":
                continue
            if action == "remove":
                if dest.is_symlink():
                    prev_target = os.readlink(dest)
                    dest.unlink()
                    applied.append((action, dest, prev_target))
                continue
            _ensure_destination_parent(ws, dest, create=True)
            prev_target = None
            if action == "replace":
                prev_target = os.readlink(dest)
                dest.unlink()
            dest.symlink_to(link_value, target_is_directory=True)
            applied.append((action, dest, prev_target))
    except BaseException:
        _rollback_applied_links(applied)
        raise
    return applied


STANDARD_RECORD_KEYS = frozenset({"schema_version", "mode", "cache_root", "resources", "providers", "mounted_skills"})


def _preserve_extra_record_fields(prior: dict[str, Any] | None) -> dict[str, Any]:
    if not isinstance(prior, dict):
        return {}
    return {k: v for k, v in prior.items() if isinstance(k, str) and k not in STANDARD_RECORD_KEYS}


def _merge_attach_record(
    prior: dict[str, Any] | None,
    *,
    local_provider_id: str,
    external_provider_id: str,
    external_provider_entry: dict[str, Any],
    external_resources: dict[str, str],
    external_skills: dict[str, dict[str, Any]],
    cache_root: Path,
) -> dict[str, Any]:
    """Merge refreshed external bindings into prior providers.json without losing local mounts or foreign metadata."""
    merged_providers: dict[str, Any] = {}
    if isinstance(prior, dict) and isinstance(prior.get("providers"), dict):
        for prov_id, prov_cfg in prior["providers"].items():
            if not isinstance(prov_id, str) or not prov_id or prov_id == external_provider_id:
                continue
            if prov_id == local_provider_id:
                if (
                    isinstance(prov_cfg, dict)
                    and isinstance(prov_cfg.get("harness_root"), str)
                    and prov_cfg["harness_root"].strip()
                ):
                    merged_providers[prov_id] = dict(prov_cfg)
            elif isinstance(prov_cfg, dict):
                merged_providers[prov_id] = dict(prov_cfg)
            elif isinstance(prov_cfg, str) or prov_cfg is None:
                merged_providers[prov_id] = prov_cfg
    merged_providers[external_provider_id] = external_provider_entry

    prior_ext_bundle_dirs = _prior_external_bundle_dirs(prior, external_provider_id)
    merged_resources: dict[str, str] = {}
    if isinstance(prior, dict) and isinstance(prior.get("resources"), dict):
        for mount_name, target in prior["resources"].items():
            if not _is_safe_child_name(mount_name) or not isinstance(target, str) or not target.strip():
                continue
            if mount_name in external_resources:
                continue
            resolved = _safe_resolve_path(target)
            if resolved is not None and _is_under_any(resolved, prior_ext_bundle_dirs):
                continue
            merged_resources[mount_name] = target
    merged_resources.update(external_resources)

    merged_skills: dict[str, dict[str, Any]] = {}
    if isinstance(prior, dict) and isinstance(prior.get("mounted_skills"), dict):
        for skill_id, s_cfg in prior["mounted_skills"].items():
            if not _is_safe_child_name(skill_id) or not isinstance(s_cfg, dict):
                continue
            src = s_cfg.get("source")
            tgt = s_cfg.get("target")
            if not isinstance(src, str) or not src.strip() or not isinstance(tgt, str) or not tgt.strip():
                continue
            if src == external_provider_id or skill_id in external_skills:
                continue
            merged_skills[skill_id] = dict(s_cfg)
    merged_skills.update(external_skills)

    has_preserved_local = local_provider_id in merged_providers or any(
        s.get("source") == local_provider_id for s in merged_skills.values()
    )
    effective_mode = (
        "standalone"
        if isinstance(prior, dict) and prior.get("mode") == "standalone" and has_preserved_local
        else "attach"
    )

    record = _preserve_extra_record_fields(prior)
    record.update(
        {
            "schema_version": 1,
            "mode": effective_mode,
            "cache_root": str(cache_root),
            "resources": merged_resources,
            "providers": merged_providers,
            "mounted_skills": merged_skills,
        }
    )
    return record


AGENTS_GUIDE_BEGIN = "<!-- asc-devkit-harness:start -->"
AGENTS_GUIDE_END = "<!-- asc-devkit-harness:end -->"
_AGENTS_QUERY_ROUTES: tuple[tuple[str, str, str], ...] = (
    (
        "asc-harness-query-find-kernel-apis",
        "Ascend C Kernel C API 签名、重载、L0/L2 注释约束与 SIMT 原生头文件",
        "`python3 .agents/skills/asc-harness-query-find-kernel-apis/scripts/api_query.py`",
    ),
    (
        "asc-harness-query-find-samples",
        "独立可编译 C API 算子样例与索引检索（`list` / `show`）",
        "`python3 .asc_harness/modules/samples/cli.py list`",
    ),
    (
        "asc-harness-query-find-hardware-facts",
        "多代 NPU 硬件规格、UB/L1/L0 容量、核内指令吞吐与硬约束",
        "`python3 .agents/skills/asc-harness-query-find-hardware-facts/scripts/hardware_query.py`",
    ),
    (
        "asc-harness-query-find-wikis",
        "Ascend C 精品知识卡与 16 类算子族优化/Tiling/排障分册",
        "`python3 .agents/skills/asc-harness-query-find-wikis/scripts/wiki_query.py`",
    ),
)
_AGENTS_MODULE_ORDER = ("apis", "samples", "tools", "skills", "facts", "wikis")
_AGENTS_NON_QUERY_CATS = ("design", "debug", "optimize", "test", "tools")


def _render_standalone_agents_block(
    mounted_resources: dict[str, str], mounted_skills: dict[str, dict[str, Any]], *, has_resources_compat: bool
) -> str:
    ordered_mods = [m for m in _AGENTS_MODULE_ORDER if m in mounted_resources]
    ordered_mods.extend(sorted(m for m in mounted_resources if m not in _AGENTS_MODULE_ORDER))
    mods_text = "、".join(f"`{m}`" for m in ordered_mods)
    compat_note = "，附 `.asc_harness/resources -> modules` 兼容链接" if has_resources_compat else ""
    route_rows = [
        f"| {desc} | `.agents/skills/{sid}/SKILL.md` | {cmd} |"
        for sid, desc, cmd in _AGENTS_QUERY_ROUTES
        if sid in mounted_skills
    ]
    mounted_cats = {s.get("category") for s in mounted_skills.values() if isinstance(s, dict)}
    non_query = [c for c in _AGENTS_NON_QUERY_CATS if c in mounted_cats]
    lines = [
        AGENTS_GUIDE_BEGIN,
        "## Ascend C 独立算子开发能力入口（`asc-devkit` + `cannbot-knowledge`）",
        "",
        f"本工作区已独立挂载 `.agents/skills/`（共 {len(mounted_skills)} 个原子与方法论 Skill，"
        f"含 `.agent/skills` 兼容链接）与 `.asc_harness/modules/`（{mods_text}{compat_note}），"
        "不依赖 `asc-harness` CLI。",
        "",
    ]
    if route_rows:
        lines.extend(
            ["### 核心查询路由", "", "| 查询需求 | Skill 入口 | 命令入口 |", "| --- | --- | --- |", *route_rows, ""]
        )
    lines.append("### 独立开发与只读纪律")
    lines.append("")
    if non_query:
        cat_glob = f"{{{','.join(non_query)}}}" if len(non_query) > 1 else non_query[0]
        lines.append(
            f"- 设计、调试、性能评估、验证与工具调用按需读取 `.agents/skills/asc-harness-{cat_glob}-*/SKILL.md`。"
        )
    lines.extend(
        [
            "- 所有本地派生缓存位于 `~/.cache/asc_harness/`（可通过 `ASC_HARNESS_CACHE_DIR` 覆盖），"
            "绝不修改上游 SDK 或知识仓源码。",
            "- 禁止凭记忆编造 API 签名、硬件参数或跨接口约束；未命中或缺少 NPU/外部证据时如实报告缺项。",
            AGENTS_GUIDE_END,
            "",
        ]
    )
    return "\n".join(lines)


def _plan_standalone_agents_md(
    ws: Path,
    mounted_resources: dict[str, str],
    mounted_skills: dict[str, dict[str, Any]],
    *,
    has_resources_compat: bool,
) -> tuple[tuple[Path, str] | None, str | None]:
    target = ws / "AGENTS.md"
    _ensure_destination_parent(ws, target, create=False)
    if target.is_symlink() or target.is_dir():
        return None, f"skipped AGENTS.md update: non-regular path {target}"
    if target.exists():
        try:
            existing = target.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError) as exc:
            return None, f"skipped AGENTS.md update: unreadable or non-UTF-8 {target} ({exc})"
    else:
        existing = ""
    block = _render_standalone_agents_block(
        mounted_resources, mounted_skills, has_resources_compat=has_resources_compat
    )
    start = existing.find(AGENTS_GUIDE_BEGIN)
    end = existing.find(AGENTS_GUIDE_END)
    if start != -1 and end != -1 and start < end:
        finish = end + len(AGENTS_GUIDE_END)
        if finish < len(existing) and existing[finish] == "\n":
            finish += 1
        updated = existing[:start] + block + existing[finish:]
    elif start != -1 or end != -1:
        return None, f"skipped AGENTS.md update: malformed asc-devkit-harness markers in {target}"
    else:
        base = existing.rstrip("\r\n")
        updated = (base + "\n\n" + block) if base else block
    return (target, updated), None


def _atomic_write_bytes(path: Path, data: bytes) -> None:
    fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=str(path.parent))
    tmp_path = Path(tmp_name)
    try:
        with os.fdopen(fd, "wb") as handle:
            handle.write(data)
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(tmp_path, path)
    except BaseException:
        try:
            tmp_path.unlink(missing_ok=True)
        except OSError:
            pass
        raise


def _restore_file_backup(path: Path, backup_bytes: bytes | None) -> None:
    try:
        if backup_bytes is None:
            path.unlink(missing_ok=True)
        else:
            _atomic_write_bytes(path, backup_bytes)
    except OSError:
        pass


def _atomic_write_text(path: Path, content: str) -> None:
    _atomic_write_bytes(path, content.encode("utf-8"))


def _atomic_write_json(path: Path, payload: dict[str, Any]) -> None:
    content = json.dumps(payload, ensure_ascii=False, indent=2) + "\n"
    _atomic_write_bytes(path, content.encode("utf-8"))


def _plan_resources_compat_link(
    ws: Path, legacy_resources: Path, *, use_legacy_dir: bool, warnings_out: list[str] | None
) -> tuple[tuple[str, Path, Path] | None, bool]:
    """Plan `.asc_harness/resources -> modules` compat symlink without touching any existing user path."""
    if use_legacy_dir:
        return None, False
    if not legacy_resources.exists() and not legacy_resources.is_symlink():
        _ensure_destination_parent(ws, legacy_resources, create=False)
        return ("create", legacy_resources, Path("modules")), True
    if legacy_resources.is_symlink() and os.readlink(legacy_resources) == "modules":
        return None, True
    if warnings_out is not None:
        warnings_out.append(
            f"skipped .asc_harness/resources -> modules compat symlink: existing path {legacy_resources}"
        )
    return None, False


def _publish_workspace_outputs(
    ws: Path,
    cfg_path: Path,
    record: dict[str, Any],
    agents_plan: tuple[Path, str] | None,
    applied: list[tuple[str, Path, Path | None]],
) -> None:
    agents_backup: tuple[Path, bytes | None] | None = None
    try:
        if agents_plan is not None:
            agents_path, agents_text = agents_plan
            agents_backup = (agents_path, agents_path.read_bytes() if agents_path.exists() else None)
            _atomic_write_text(agents_path, agents_text)
        _ensure_destination_parent(ws, cfg_path, create=True)
        _atomic_write_json(cfg_path, record)
    except BaseException:
        if agents_backup is not None:
            _restore_file_backup(*agents_backup)
        _rollback_applied_links(applied)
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
    warnings_out: list[str] | None = None,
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

    prior_cfg = _load_prior_providers_config(ws)
    extra_roots, prior_managed_dests = _extract_prior_managed_state(ws, prior_cfg)
    managed_roots_set: set[Path] = {
        HARNESS_ROOT.resolve(),
        Path(external_provider["repo_root"]).resolve(),
        *extra_roots,
    }
    for b_info in (external_provider.get("bundles") or {}).values():
        managed_roots_set.add(Path(b_info["bundle_dir"]).resolve())
    managed_roots = tuple(sorted(managed_roots_set))

    local_provider_id = local_provider["provider_id"]
    external_provider_id = external_provider["provider_id"]
    prior_local_roots = _prior_provider_roots(prior_cfg, local_provider_id)
    prior_ext_roots = _prior_provider_roots(prior_cfg, external_provider_id)
    prior_ext_bundle_dirs = _prior_external_bundle_dirs(prior_cfg, external_provider_id)

    modules_dir = ws / ".asc_harness" / "modules"
    legacy_resources = ws / ".asc_harness" / "resources"
    use_legacy_dir = (
        mode == "attach"
        and not modules_dir.exists()
        and not modules_dir.is_symlink()
        and legacy_resources.is_dir()
        and not legacy_resources.is_symlink()
    )
    resources = legacy_resources if use_legacy_dir else modules_dir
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

    compat_op, has_resources_compat = _plan_resources_compat_link(
        ws, legacy_resources, use_legacy_dir=use_legacy_dir, warnings_out=warnings_out
    )
    if compat_op is not None:
        pending_links.append(compat_op)

    # Prune stale external resource mounts (e.g., if a bundle renamed its resource_mount)
    if isinstance(prior_cfg, dict) and isinstance(prior_cfg.get("resources"), dict) and prior_ext_bundle_dirs:
        for mount_name, target in prior_cfg["resources"].items():
            if not _is_safe_child_name(mount_name) or mount_name in mounted_resources:
                continue
            resolved_prior = _safe_resolve_path(target)
            if resolved_prior is not None and _is_under_any(resolved_prior, prior_ext_bundle_dirs):
                removal = _plan_remove_managed_link(ws, resources / mount_name, resolved_prior, prior_ext_bundle_dirs)
                if removal is not None:
                    pending_links.append(removal)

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
                linked[skill_id] = {"source": local_provider_id, "category": cat, "target": str(target)}

    for skill_id, s_cfg in sorted((external_provider.get("skills") or {}).items()):
        target = Path(s_cfg["target"]).resolve()
        for sroot in skill_roots:
            pending_links.append(_plan_link(ws, sroot / skill_id, target, managed_roots, prior_managed_dests))
        linked[skill_id] = {
            "source": external_provider_id,
            "category": s_cfg["category"],
            "contract_version": s_cfg["contract_version"],
            "target": str(target),
        }

    # Prune deselected/retired managed skills so disk and providers.json never diverge across category/checkout changes
    if isinstance(prior_cfg, dict) and isinstance(prior_cfg.get("mounted_skills"), dict):
        for skill_id, s_cfg in sorted(prior_cfg["mounted_skills"].items()):
            if not _is_safe_child_name(skill_id) or skill_id in linked or not isinstance(s_cfg, dict):
                continue
            src = s_cfg.get("source")
            if src == external_provider_id:
                owner_roots = prior_ext_roots
            elif mode == "standalone" and src == local_provider_id:
                owner_roots = prior_local_roots
            else:
                continue
            prior_target = _safe_resolve_path(s_cfg.get("target"))
            for sroot in skill_roots:
                removal = _plan_remove_managed_link(ws, sroot / skill_id, prior_target, owner_roots)
                if removal is not None:
                    pending_links.append(removal)

    external_provider_entry = {
        "repo_root": external_provider["repo_root"],
        "bundles": {
            m: {"bundle_id": b["bundle_id"], "bundle_dir": b["bundle_dir"], "contract_version": b["contract_version"]}
            for m, b in sorted((external_provider.get("bundles") or {}).items())
        },
    }
    if mode == "attach":
        record = _merge_attach_record(
            prior_cfg,
            local_provider_id=local_provider_id,
            external_provider_id=external_provider_id,
            external_provider_entry=external_provider_entry,
            external_resources=mounted_resources,
            external_skills=linked,
            cache_root=cache_root,
        )
    else:
        record = _preserve_extra_record_fields(prior_cfg)
        record.update(
            {
                "schema_version": 1,
                "mode": mode,
                "cache_root": str(cache_root),
                "resources": mounted_resources,
                "providers": {
                    local_provider_id: {
                        "harness_root": str(HARNESS_ROOT),
                        "modules": {m: c["contract_version"] for m, c in (local_provider.get("modules") or {}).items()},
                    },
                    external_provider_id: external_provider_entry,
                },
                "mounted_skills": linked,
            }
        )

    agents_plan: tuple[Path, str] | None = None
    if mode == "standalone":
        agents_plan, agents_warning = _plan_standalone_agents_md(
            ws, mounted_resources, linked, has_resources_compat=has_resources_compat
        )
        if agents_warning and warnings_out is not None:
            warnings_out.append(agents_warning)

    # Phase 2: All pre-flight checks passed -> apply workspace mutations & atomic config publish
    ws.mkdir(parents=True, exist_ok=True)
    _ensure_destination_parent(ws, resources / "_probe", create=True)
    for sroot in skill_roots:
        _ensure_destination_parent(ws, sroot / "_probe", create=True)
    applied = _apply_planned_links(ws, pending_links)
    _publish_workspace_outputs(ws, cfg_path, record, agents_plan, applied)
    return record


def main(argv: list[str] | None = None) -> int:
    raw_argv = list(sys.argv[1:] if argv is None else argv)
    wants_json = "--json" in raw_argv

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cannbot-knowledge", type=Path, default=None, help="Path to cannbot-knowledge checkout")
    parser.add_argument("--workspace", type=Path, default=None, help="Target operator workspace")
    parser.add_argument("--mode", choices=["attach", "standalone"], default="attach")
    parser.add_argument("--categories", default="all", help="Categories used in standalone mode")
    parser.add_argument("--cache-dir", type=Path, default=default_cache_root())
    parser.add_argument("--shared-root", type=Path, default=None, help="Shared worktree root for --bootstrap")
    parser.add_argument(
        "--status", action="store_true", help="Read-only capability & mount status check (no network, no writes)"
    )
    parser.add_argument(
        "--bootstrap",
        action="store_true",
        help="Reuse local checkout or shallow-clone only cannbot-knowledge, build caches, and mount workspace",
    )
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
        cache_root = args.cache_dir.expanduser().resolve()

        if args.status:
            status_payload = inspect_status(
                local_provider,
                cache_root=cache_root,
                workspace=args.workspace,
                cannbot_knowledge=args.cannbot_knowledge,
                shared_root=args.shared_root,
            )
            if wants_json:
                print(json.dumps(status_payload, ensure_ascii=False, indent=2))
            else:
                print(_format_status_text(status_payload))
            return 0

        bootstrap_source: str | None = None
        if args.bootstrap:
            ck_path, bootstrap_source = bootstrap_external_repo(
                "cannbot-knowledge",
                ext_spec,
                explicit_path=args.cannbot_knowledge,
                workspace=args.workspace,
                shared_root=args.shared_root,
            )
        elif args.cannbot_knowledge is not None:
            ck_path = args.cannbot_knowledge
        else:
            raise ValueError("provide --cannbot-knowledge <path>, or pass --bootstrap (or --status to inspect)")

        external_provider = verify_external_provider(ck_path, "cannbot-knowledge", ext_spec)

        caches = [] if args.skip_caches else build_caches(local_provider, external_provider, cache_root)
        mounted = None
        mount_warnings: list[str] = []
        if args.workspace:
            mounted = mount_workspace(
                args.workspace,
                local_provider,
                external_provider,
                mode=args.mode,
                categories=parse_categories(args.categories),
                cache_root=cache_root,
                warnings_out=mount_warnings,
            )

        payload = {
            "ok": True,
            "cache_root": str(cache_root),
            "providers": [local_provider["provider_id"], external_provider["provider_id"]],
            "external_checkout": external_provider["repo_root"],
            "bootstrap_source": bootstrap_source,
            "caches_built": caches,
            "workspace": str(args.workspace.expanduser().resolve()) if args.workspace else None,
            "mode": args.mode if args.workspace else None,
            "mounted_skills_count": len(mounted["mounted_skills"]) if mounted else 0,
            "external_query_bindings": (
                {k: v["target"] for k, v in mounted["mounted_skills"].items() if v["source"] == "cannbot-knowledge"}
                if mounted
                else {}
            ),
            "warnings": mount_warnings,
        }
        if wants_json:
            print(json.dumps(payload, ensure_ascii=False, indent=2))
        else:
            print(f"Verified providers: {', '.join(payload['providers'])}")
            if bootstrap_source:
                print(f"External checkout ({bootstrap_source}): {payload['external_checkout']}")
            print(f"Caches built: {len(caches)} -> {payload['cache_root']}")
            if mounted:
                print(f"Mounted ({args.mode}): {payload['mounted_skills_count']} skills in {payload['workspace']}")
            for warn in mount_warnings:
                print(f"Warning: {warn}")
        return 0
    except Exception as exc:
        if wants_json:
            print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False, indent=2))
        else:
            print(f"provider_bridge error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
