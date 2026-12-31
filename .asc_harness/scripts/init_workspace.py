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

"""Standalone operator workspace initializer for ``asc-devkit/.asc_harness`` (Python 3.10+ stdlib).

Supports two initialization modes:
  - ``minimal`` (default): mounts local ``asc-devkit/.asc_harness`` modules and skills plus
    only ``cannbot-knowledge`` (reusing a local checkout or shallow-cloning into shared worktrees),
    links ``asc-devkit`` and ``cannbot-knowledge`` under ``$ASC_WORKSPACE/.asc_harness/repos/``,
    and builds the 3 derived caches (api-index, hardware.sqlite3, wikis).
  - ``full``: additionally prepares shared worktrees for all 8 CANN operator-dev repositories
    under ``${ASC_HARNESS_SHARED:-$HOME/asc_harness}/repos/`` and links them into
    ``$ASC_WORKSPACE/.asc_harness/repos/``.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

sys.dont_write_bytecode = True

SCRIPTS_DIR = Path(__file__).resolve().parent
HARNESS_ROOT = SCRIPTS_DIR.parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import provider_bridge as pb

FULL_REPOS = (
    "ops-nn",
    "ops-transformer",
    "ops-math",
    "ops-cv",
    "asc-devkit",
    "asc-tools",
    "cannbot-knowledge",
    "cannbot-dsl",
)
COMMIT_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


def _git_value(path: Path, *args: str) -> str:
    try:
        proc = subprocess.run(["git", "-C", str(path), *args], capture_output=True, text=True, check=False)
    except OSError:
        return ""
    return proc.stdout.strip() if proc.returncode == 0 else ""


def _is_managed_harness_modules_target(resolved: Path) -> bool:
    return len(resolved.parts) >= 2 and resolved.parts[-2:] == (".asc_harness", "modules")


def _extract_prior_managed_repos(prior: dict[str, Any] | None) -> dict[str, Path]:
    if not isinstance(prior, dict) or not isinstance(prior.get("repos"), dict):
        return {}
    managed: dict[str, Path] = {}
    for repo_name, raw_target in prior["repos"].items():
        if not pb._is_safe_child_name(repo_name):
            continue
        resolved = pb._safe_resolve_path(raw_target)
        if resolved is not None:
            managed[repo_name] = resolved
    return managed


def _plan_link_dir(
    dest: Path,
    target: Path,
    *,
    boundary_root: Path,
    prior_managed_target: Path | None = None,
    allow_replace_managed_modules: bool = False,
) -> str:
    pb._ensure_destination_parent(boundary_root, dest, create=False)
    if not target.is_dir():
        raise FileNotFoundError(f"missing target directory: {target}")
    resolved_target = target.resolve()
    if dest.is_symlink():
        try:
            existing_resolved: Path | None = dest.resolve()
        except (OSError, RuntimeError):
            existing_resolved = None
        if existing_resolved == resolved_target:
            return "noop"
        if prior_managed_target is not None and existing_resolved == prior_managed_target:
            return "replace"
        if (
            allow_replace_managed_modules
            and existing_resolved is not None
            and _is_managed_harness_modules_target(existing_resolved)
        ):
            return "replace"
        raise ValueError(f"refusing to overwrite existing path: {dest}")
    if dest.exists():
        raise ValueError(f"refusing to overwrite existing path: {dest}")
    return "create"


def _check_link_dir(
    dest: Path,
    target: Path,
    *,
    boundary_root: Path,
    prior_managed_target: Path | None = None,
    allow_replace_managed_modules: bool = False,
) -> None:
    _plan_link_dir(
        dest,
        target,
        boundary_root=boundary_root,
        prior_managed_target=prior_managed_target,
        allow_replace_managed_modules=allow_replace_managed_modules,
    )


def _safe_link_dir(
    dest: Path,
    target: Path,
    *,
    boundary_root: Path,
    relative: bool = False,
    prior_managed_target: Path | None = None,
    allow_replace_managed_modules: bool = False,
) -> None:
    action = _plan_link_dir(
        dest,
        target,
        boundary_root=boundary_root,
        prior_managed_target=prior_managed_target,
        allow_replace_managed_modules=allow_replace_managed_modules,
    )
    if action == "noop":
        return
    resolved_target = target.resolve()
    pb._ensure_destination_parent(boundary_root, dest, create=True)
    if action == "replace":
        dest.unlink()
    link_val = Path(os.path.relpath(resolved_target, dest.parent)) if relative else resolved_target
    dest.symlink_to(link_val, target_is_directory=True)


def _preflight_workspace_repo_links(
    ws: Path, shared: Path, repo_names: tuple[str, ...], prior_managed_repos: dict[str, Path]
) -> None:
    """Reject conflicting files/directories or user-owned symlinks in ws/.asc_harness/repos before mutating shared."""
    for name in repo_names:
        dest = ws / ".asc_harness" / "repos" / name
        pb._ensure_destination_parent(ws, dest, create=False)
        expected_trees = (shared / "repos" / name / "worktrees").resolve()
        if dest.is_symlink():
            try:
                existing_resolved: Path | None = dest.resolve()
            except (OSError, RuntimeError):
                existing_resolved = None
            prior_target = prior_managed_repos.get(name)
            if existing_resolved == expected_trees or (prior_target is not None and existing_resolved == prior_target):
                continue
            raise ValueError(f"refusing to overwrite existing path: {dest}")
        if dest.exists():
            raise ValueError(f"refusing to overwrite existing path: {dest}")


def _validate_workspace_boundaries(ws: Path) -> None:
    for probe in (
        ws / ".asc_harness" / "repos" / "_probe",
        ws / ".asc_harness" / "modules" / "_probe",
        ws / ".asc_harness" / "config" / "providers.json",
        ws / ".agents" / "skills" / "_probe",
        ws / ".agent" / "skills",
    ):
        pb._ensure_destination_parent(ws, probe, create=False)


def _register_local_worktree(shared: Path, repo_name: str, checkout_dir: Path) -> Path:
    """Expose an existing local checkout under shared/repos/<repo_name>/worktrees/<rev>."""
    resolved = checkout_dir.expanduser().resolve()
    trees = shared / "repos" / repo_name / "worktrees"
    trees.mkdir(parents=True, exist_ok=True)
    if resolved.parent == trees.resolve():
        return trees
    commit = _git_value(resolved, "rev-parse", "--verify", "HEAD^{commit}")
    entry_name = commit if COMMIT_SHA_RE.fullmatch(commit) else "local"
    entry = trees / entry_name
    if entry.exists() and not entry.is_symlink() and entry.resolve() != resolved:
        entry = trees / f"{entry_name}-local"
    if entry.is_symlink():
        if entry.resolve() != resolved:
            entry.unlink()
            entry.symlink_to(resolved, target_is_directory=True)
    elif not entry.exists():
        entry.symlink_to(resolved, target_is_directory=True)
    return trees


def _discover_local_repos(scan_home: Path, shared: Path, names: tuple[str, ...]) -> dict[str, Path]:
    local: dict[str, Path] = {}
    if not scan_home.is_dir():
        return local
    name_set = set(names)
    for directory, dirs, _ in os.walk(scan_home):
        path = Path(directory)
        if path == shared:
            dirs.clear()
            continue
        dirs.sort()
        is_worktree = (path / ".git").exists()
        is_bare = (path / "HEAD").is_file() and (path / "objects").is_dir()
        if not is_worktree and not is_bare:
            continue
        dirs.clear()
        url = _git_value(path, "remote", "get-url", "origin").removesuffix(".git")
        repo_name = url.rsplit("/", 1)[-1] if url else path.name.removesuffix(".git")
        if repo_name in name_set and _git_value(path, "rev-parse", "--verify", "HEAD"):
            local.setdefault(repo_name, path)
    return local


def _prepare_shared_repos(shared: Path, scan_home: Path, names: tuple[str, ...]) -> dict[str, Path]:
    repos_dir = shared / "repos"
    repos_dir.mkdir(parents=True, exist_ok=True)
    local_map: dict[str, Path] | None = None
    worktrees: dict[str, Path] = {}

    for name in names:
        root = repos_dir / name
        trees = root / "worktrees"
        bare = root / "objects.git"
        trees.mkdir(parents=True, exist_ok=True)

        existing = [
            p
            for p in sorted(trees.iterdir())
            if COMMIT_SHA_RE.fullmatch(p.name)
            and (p / ".git").exists()
            and _git_value(p, "rev-parse", "HEAD") == p.name
        ]
        if existing:
            worktrees[name] = existing[-1].resolve()
            continue

        if not bare.exists():
            if local_map is None:
                local_map = _discover_local_repos(scan_home, shared, names)
            source = str(local_map.get(name, f"https://gitcode.com/cann/{name}.git"))
            proc = subprocess.run(
                ["git", "clone", "--bare", "--depth=1", "--no-local", source, str(bare)],
                capture_output=True,
                text=True,
                check=False,
            )
            if proc.returncode != 0:
                raise RuntimeError(
                    f"failed to clone {name} from {source}: {proc.stderr.strip() or proc.stdout.strip()}"
                )

        commit = _git_value(bare, "rev-parse", "--verify", "HEAD^{commit}")
        if not commit:
            raise RuntimeError(f"failed to resolve HEAD commit in {bare}")
        wt = trees / commit
        if wt.is_symlink() and not wt.exists():
            wt.unlink()
        proc = subprocess.run(
            ["git", "-C", str(bare), "worktree", "add", "--detach", str(wt), commit],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            raise RuntimeError(
                f"failed to add worktree for {name} at {wt}: {proc.stderr.strip() or proc.stdout.strip()}"
            )
        worktrees[name] = wt.resolve()

    return worktrees


def init_workspace(
    workspace: Path,
    *,
    mode: str = "minimal",
    categories: str = "all",
    cannbot_knowledge: Path | None = None,
    shared_root: Path | None = None,
    cache_root: Path | None = None,
    skip_caches: bool = False,
) -> dict[str, Any]:
    raw_ws = workspace.expanduser()
    if not raw_ws.is_absolute():
        raise ValueError(f"workspace must be an absolute path: {workspace}")
    if raw_ws.exists() and not raw_ws.is_dir():
        raise ValueError(f"workspace path exists and is not a directory: {raw_ws}")
    ws = raw_ws.resolve()
    _validate_workspace_boundaries(ws)

    scan_home = Path(os.environ.get("ASC_HARNESS_HOME") or Path.home()).expanduser().resolve()
    shared = (shared_root or pb.default_shared_root()).expanduser().resolve()
    cache = (cache_root or pb.default_cache_root()).expanduser().resolve()

    prior_cfg = pb._load_prior_providers_config(ws)
    prior_managed_repos = _extract_prior_managed_repos(prior_cfg)
    expected_repo_names = FULL_REPOS if mode == "full" else ("asc-devkit", "cannbot-knowledge")
    _preflight_workspace_repo_links(ws, shared, expected_repo_names, prior_managed_repos)

    local_provider = pb.load_json(pb.LOCAL_PROVIDER_PATH)
    ext_spec = (local_provider.get("external_providers") or {}).get("cannbot-knowledge")
    if not isinstance(ext_spec, dict):
        raise ValueError("provider.json missing external_providers['cannbot-knowledge']")

    repo_targets: list[tuple[str, Path]] = []
    linked_repos: list[str] = []
    ck_checkout: Path
    bootstrap_source: str

    if mode == "full":
        if cannbot_knowledge is not None:
            ck_checkout, bootstrap_source = pb.bootstrap_external_repo(
                "cannbot-knowledge", ext_spec, explicit_path=cannbot_knowledge, workspace=ws, shared_root=shared
            )
            external_provider = pb.verify_external_provider(ck_checkout, "cannbot-knowledge", ext_spec)
            repos_to_prepare = tuple(name for name in FULL_REPOS if name != "cannbot-knowledge")
        else:
            repos_to_prepare = FULL_REPOS

        shared.mkdir(parents=True, exist_ok=True)
        _safe_link_dir(
            shared / "modules", HARNESS_ROOT / "modules", boundary_root=shared, allow_replace_managed_modules=True
        )
        worktrees = _prepare_shared_repos(shared, scan_home, repos_to_prepare)

        if cannbot_knowledge is not None:
            ck_trees = _register_local_worktree(shared, "cannbot-knowledge", ck_checkout)
            for name in FULL_REPOS:
                target_trees = ck_trees if name == "cannbot-knowledge" else shared / "repos" / name / "worktrees"
                repo_targets.append((name, target_trees))
        else:
            ck_checkout = worktrees["cannbot-knowledge"]
            bootstrap_source = "shared_worktree"
            external_provider = pb.verify_external_provider(ck_checkout, "cannbot-knowledge", ext_spec)
            for name in FULL_REPOS:
                repo_targets.append((name, shared / "repos" / name / "worktrees"))
    else:
        ck_checkout, bootstrap_source = pb.bootstrap_external_repo(
            "cannbot-knowledge", ext_spec, explicit_path=cannbot_knowledge, workspace=ws, shared_root=shared
        )
        external_provider = pb.verify_external_provider(ck_checkout, "cannbot-knowledge", ext_spec)
        devkit_trees = _register_local_worktree(shared, "asc-devkit", HARNESS_ROOT.parent)
        ck_trees = _register_local_worktree(shared, "cannbot-knowledge", ck_checkout)
        repo_targets.extend([("asc-devkit", devkit_trees), ("cannbot-knowledge", ck_trees)])

    for name, target_trees in repo_targets:
        _check_link_dir(
            ws / ".asc_harness" / "repos" / name,
            target_trees,
            boundary_root=ws,
            prior_managed_target=prior_managed_repos.get(name),
        )

    caches = [] if skip_caches else pb.build_caches(local_provider, external_provider, cache)
    mount_warnings: list[str] = []
    mounted = pb.mount_workspace(
        ws,
        local_provider,
        external_provider,
        mode="standalone",
        categories=pb.parse_categories(categories),
        cache_root=cache,
        warnings_out=mount_warnings,
    )
    merged_repos: dict[str, str] = {name: str(path) for name, path in prior_managed_repos.items()}
    for name, target_trees in repo_targets:
        _safe_link_dir(
            ws / ".asc_harness" / "repos" / name,
            target_trees,
            boundary_root=ws,
            prior_managed_target=prior_managed_repos.get(name),
        )
        merged_repos[name] = str(target_trees.resolve())
        linked_repos.append(name)

    mounted["repos"] = merged_repos
    pb._atomic_write_json(ws / ".asc_harness" / "config" / "providers.json", mounted)

    return {
        "ok": True,
        "mode": mode,
        "workspace": str(ws),
        "shared_root": str(shared),
        "cache_root": str(cache),
        "external_checkout": external_provider["repo_root"],
        "bootstrap_source": bootstrap_source,
        "linked_repos": linked_repos,
        "caches_built": caches,
        "mounted_skills_count": len(mounted["mounted_skills"]),
        "resources": mounted["resources"],
        "warnings": mount_warnings,
    }


def main(argv: list[str] | None = None) -> int:
    raw_argv = list(sys.argv[1:] if argv is None else argv)
    wants_json = "--json" in raw_argv

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--workspace",
        type=Path,
        default=Path(os.environ["ASC_WORKSPACE"]) if os.environ.get("ASC_WORKSPACE") else None,
        help="Absolute path of target operator workspace (default: $ASC_WORKSPACE)",
    )
    parser.add_argument(
        "--mode",
        choices=("minimal", "full"),
        default="minimal",
        help="minimal: asc-devkit + cannbot-knowledge only (default); full: all 8 shared CANN repos",
    )
    parser.add_argument("--categories", default="all", help="Upper skill categories to mount (all|base|comma-list)")
    parser.add_argument("--cannbot-knowledge", type=Path, default=None, help="Optional existing cannbot-knowledge path")
    parser.add_argument("--shared-root", type=Path, default=None, help="Override shared dir ($ASC_HARNESS_SHARED)")
    parser.add_argument("--cache-dir", type=Path, default=None, help="Override cache root ($ASC_HARNESS_CACHE_DIR)")
    parser.add_argument("--skip-caches", action="store_true", help="Skip derived cache builds")
    parser.add_argument("--json", action="store_true", help="Emit structured JSON output")
    args = parser.parse_args(raw_argv)
    wants_json = bool(args.json)

    try:
        if args.workspace is None:
            raise ValueError("workspace path required: pass --workspace <ABS_PATH> or set ASC_WORKSPACE")
        payload = init_workspace(
            args.workspace,
            mode=args.mode,
            categories=args.categories,
            cannbot_knowledge=args.cannbot_knowledge,
            shared_root=args.shared_root,
            cache_root=args.cache_dir,
            skip_caches=args.skip_caches,
        )
        if wants_json:
            print(json.dumps(payload, ensure_ascii=False, indent=2))
        else:
            print(f"Initialized workspace ({payload['mode']}): {payload['workspace']}")
            print(f"External cannbot-knowledge ({payload['bootstrap_source']}): {payload['external_checkout']}")
            print(f"Mounted skills: {payload['mounted_skills_count']} (.agents/skills & .agent/skills)")
            print(f"Caches built: {len(payload['caches_built'])} -> {payload['cache_root']}")
            if payload["linked_repos"]:
                print(f"Linked shared repos ({len(payload['linked_repos'])}): {', '.join(payload['linked_repos'])}")
            for warn in payload.get("warnings") or []:
                print(f"Warning: {warn}")
        return 0
    except Exception as exc:
        if wants_json:
            print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False, indent=2))
        else:
            print(f"init_workspace error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
