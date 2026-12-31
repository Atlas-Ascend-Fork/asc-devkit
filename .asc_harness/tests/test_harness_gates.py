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

"""Regression tests for provider_bridge.py safety/validation and check_layering.py G2 determinism."""

from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

HARNESS_ROOT = Path(__file__).resolve().parents[1]
SCRIPTS_DIR = HARNESS_ROOT / "scripts"
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import check_layering
import init_workspace
import provider_bridge


def _init_git_repo(repo_dir: Path) -> str:
    repo_dir.mkdir(parents=True, exist_ok=True)
    env = dict(
        os.environ,
        GIT_AUTHOR_NAME="Test User",
        GIT_AUTHOR_EMAIL="test@example.invalid",
        GIT_COMMITTER_NAME="Test User",
        GIT_COMMITTER_EMAIL="test@example.invalid",
    )
    subprocess.run(["git", "init", "-q", str(repo_dir)], env=env, check=True)
    subprocess.run(
        ["git", "-C", str(repo_dir), "-c", "commit.gpgsign=false", "commit", "-q", "--allow-empty", "-m", "init"],
        env=env,
        check=True,
    )
    proc = subprocess.run(["git", "-C", str(repo_dir), "rev-parse", "HEAD"], capture_output=True, text=True, check=True)
    return proc.stdout.strip()


def _make_fake_cannbot(root: Path) -> Path:
    ck = root / "fake_ck"
    for subpath, bundle_id, role, contract, ns, skill_id in (
        (
            "knowledge/common/hardware_bundle",
            "common-hardware",
            "hardware_facts_bundle",
            "facts.v1",
            "hardware",
            "asc-harness-query-find-hardware-facts",
        ),
        (
            "knowledge/ops/ascendc/wiki_bundle",
            "ascendc-wikis",
            "knowledge_bundle",
            "wikis.v1",
            "wikis",
            "asc-harness-query-find-wikis",
        ),
    ):
        bdir = ck / subpath
        sdir = bdir / "skills" / skill_id
        sdir.mkdir(parents=True, exist_ok=True)
        (sdir / "SKILL.md").write_text(f"---\nname: {skill_id}\ndescription: demo skill\n---\n", encoding="utf-8")
        (bdir / "check_bundle.py").write_text("print('{}')\n", encoding="utf-8")
        (bdir / "build_dummy.py").write_text("print('ok')\n", encoding="utf-8")
        manifest = {
            "schema_version": 1,
            "bundle_id": bundle_id,
            "provider_id": "cannbot-knowledge",
            "role": role,
            "contract_version": contract,
            "repository": "https://gitcode.com/cann/cannbot-knowledge.git",
            "subpath": subpath,
            "license": "CANN Open Software License Agreement Version 2.0",
            "description": "synthetic test bundle",
            "cache_namespace": ns,
            "build_cache": [["python3", "build_dummy.py"]],
            "skills": {
                skill_id: {
                    "category": "query",
                    "module": "hardware" if ns == "hardware" else "wikis",
                    "contract_version": contract,
                    "path": f"skills/{skill_id}",
                }
            },
        }
        (bdir / "bundle.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return ck


class ProviderBridgeSecurityTests(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory(prefix="asc-harness-bridge-test-")
        self.tmp = Path(self._tmp.name).resolve()
        self.ck = _make_fake_cannbot(self.tmp)
        self.cache = self.tmp / "cache"
        local_provider = provider_bridge.load_json(provider_bridge.LOCAL_PROVIDER_PATH)
        self.expected_local_skills = len(local_provider["skills"])
        self.expected_total_skills = self.expected_local_skills + 2

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def _run_bridge(self, *args: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, str(SCRIPTS_DIR / "provider_bridge.py"), *args],
            capture_output=True,
            text=True,
            check=False,
        )

    def test_refuses_real_dir_regular_file_and_user_symlink_without_mutating(self) -> None:
        # 1. Real directory at module mount target
        ws_dir = self.tmp / "ws_real_dir"
        user_dir = ws_dir / ".asc_harness" / "modules" / "facts"
        user_dir.mkdir(parents=True)
        sentinel = user_dir / "keep.txt"
        sentinel.write_text("user-data", encoding="utf-8")

        p1 = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws_dir),
            "--mode",
            "standalone",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertNotEqual(p1.returncode, 0)
        self.assertNotIn("Traceback", p1.stdout + p1.stderr)
        self.assertFalse(json.loads(p1.stdout)["ok"])
        self.assertTrue(sentinel.is_file())
        self.assertFalse((ws_dir / ".asc_harness" / "config" / "providers.json").exists())
        self.assertFalse((ws_dir / ".agents" / "skills" / "asc-harness-query-find-wikis").exists())

        # 2. Regular file at skill mount target
        ws_file = self.tmp / "ws_reg_file"
        skill_file = ws_file / ".agents" / "skills" / "asc-harness-query-find-wikis"
        skill_file.parent.mkdir(parents=True)
        skill_file.write_text("do-not-delete", encoding="utf-8")

        p2 = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws_file),
            "--mode",
            "attach",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertNotEqual(p2.returncode, 0)
        self.assertNotIn("Traceback", p2.stdout + p2.stderr)
        self.assertFalse(json.loads(p2.stdout)["ok"])
        self.assertEqual(skill_file.read_text(encoding="utf-8"), "do-not-delete")
        self.assertFalse((ws_file / ".asc_harness" / "modules" / "facts").exists())
        self.assertFalse((ws_file / ".asc_harness" / "resources" / "facts").exists())

        # 3. User-owned symlink pointing elsewhere
        ws_sym = self.tmp / "ws_user_sym"
        user_target = self.tmp / "my_custom_skill"
        user_target.mkdir()
        user_link = ws_sym / ".agents" / "skills" / "asc-harness-query-find-hardware-facts"
        user_link.parent.mkdir(parents=True)
        user_link.symlink_to(user_target, target_is_directory=True)

        p3 = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws_sym),
            "--mode",
            "attach",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertNotEqual(p3.returncode, 0)
        self.assertNotIn("Traceback", p3.stdout + p3.stderr)
        self.assertFalse(json.loads(p3.stdout)["ok"])
        self.assertEqual(user_link.resolve(), user_target.resolve())

    def test_idempotent_rerun_preserves_user_skill_and_atomic_providers_json_rollback(self) -> None:
        ws = self.tmp / "ws_ok"
        user_skill = ws / ".agents" / "skills" / "my-user-skill"
        user_skill.mkdir(parents=True)
        (user_skill / "SKILL.md").write_text("user skill", encoding="utf-8")

        for _ in range(2):
            p = self._run_bridge(
                "--cannbot-knowledge",
                str(self.ck),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            )
            self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
            self.assertTrue(json.loads(p.stdout)["ok"])
        self.assertTrue((user_skill / "SKILL.md").is_file())

        cfg_path = ws / ".asc_harness" / "config" / "providers.json"
        original_cfg = cfg_path.read_text(encoding="utf-8")
        local_provider = provider_bridge.load_json(provider_bridge.LOCAL_PROVIDER_PATH)
        ext_spec = local_provider["external_providers"]["cannbot-knowledge"]
        external_provider = provider_bridge.verify_external_provider(self.ck, "cannbot-knowledge", ext_spec)

        with patch.object(provider_bridge.os, "replace", side_effect=OSError("disk full")):
            with self.assertRaises(OSError):
                provider_bridge.mount_workspace(
                    ws,
                    local_provider,
                    external_provider,
                    mode="standalone",
                    categories=set(provider_bridge.UPPER_CATEGORIES),
                    cache_root=self.cache,
                )
        self.assertEqual(cfg_path.read_text(encoding="utf-8"), original_cfg)

    def test_blocks_parent_symlink_escape_outside_workspace(self) -> None:
        for parent_name in (".asc_harness", ".agents"):
            with self.subTest(parent=parent_name):
                ws = self.tmp / f"ws_escape_{parent_name.lstrip('.')}"
                outside = self.tmp / f"outside_{parent_name.lstrip('.')}"
                ws.mkdir()
                outside.mkdir()
                (ws / parent_name).symlink_to(outside, target_is_directory=True)

                p = self._run_bridge(
                    "--cannbot-knowledge",
                    str(self.ck),
                    "--workspace",
                    str(ws),
                    "--mode",
                    "standalone",
                    "--cache-dir",
                    str(self.cache),
                    "--skip-caches",
                    "--json",
                )
                self.assertNotEqual(p.returncode, 0)
                self.assertNotIn("Traceback", p.stdout + p.stderr)
                self.assertFalse(json.loads(p.stdout)["ok"])
                self.assertEqual(list(outside.iterdir()), [], f"wrote outside workspace via {parent_name}")

    def test_rejects_external_manifest_and_gate_mutations_with_structured_json(self) -> None:
        hw_manifest = self.ck / "knowledge" / "common" / "hardware_bundle" / "bundle.json"
        hw_gate = self.ck / "knowledge" / "common" / "hardware_bundle" / "check_bundle.py"
        orig_manifest = json.loads(hw_manifest.read_text(encoding="utf-8"))

        mutations = [
            ("missing_role", lambda d: d.pop("role")),
            ("missing_repository", lambda d: d.pop("repository")),
            ("wrong_subpath", lambda d: d.__setitem__("subpath", "knowledge/common/wrong_dir")),
            ("unsafe_cache_ns", lambda d: d.__setitem__("cache_namespace", "../escape")),
            ("shell_build_cache", lambda d: d.__setitem__("build_cache", [["sh", "-c", "id"]])),
            ("escape_build_cache", lambda d: d.__setitem__("build_cache", [["python3", "../evil.py"]])),
            ("empty_build_cache", lambda d: d.__setitem__("build_cache", [])),
            (
                "skill_path_escape",
                lambda d: d["skills"]["asc-harness-query-find-hardware-facts"].__setitem__("path", "../../outside"),
            ),
        ]
        for label, mutate in mutations:
            with self.subTest(mutation=label):
                mutated = json.loads(json.dumps(orig_manifest))
                mutate(mutated)
                hw_manifest.write_text(json.dumps(mutated, indent=2) + "\n", encoding="utf-8")
                p = self._run_bridge("--cannbot-knowledge", str(self.ck), "--skip-caches", "--json")
                self.assertNotEqual(p.returncode, 0, label)
                self.assertNotIn("Traceback", p.stdout + p.stderr)
                payload = json.loads(p.stdout)
                self.assertFalse(payload["ok"])
                self.assertTrue(payload.get("error"))

        # Restore manifest and remove gate_path
        hw_manifest.write_text(json.dumps(orig_manifest, indent=2) + "\n", encoding="utf-8")
        hw_gate.unlink()
        p_gate = self._run_bridge("--cannbot-knowledge", str(self.ck), "--skip-caches", "--json")
        self.assertNotEqual(p_gate.returncode, 0)
        self.assertNotIn("Traceback", p_gate.stdout + p_gate.stderr)
        self.assertFalse(json.loads(p_gate.stdout)["ok"])

    def _make_isolated_bridge(self) -> tuple[Path, Path]:
        """Stage provider_bridge.py under an isolated parent dir immune to host sibling checkouts."""
        parent = self.tmp / "isolated_parent"
        harness_dir = parent / "asc-devkit" / ".asc_harness"
        scripts_dir = harness_dir / "scripts"
        scripts_dir.mkdir(parents=True, exist_ok=True)
        (harness_dir / "provider.json").symlink_to(HARNESS_ROOT / "provider.json")
        (harness_dir / "modules").symlink_to(HARNESS_ROOT / "modules", target_is_directory=True)
        bridge_copy = scripts_dir / "provider_bridge.py"
        shutil.copy2(SCRIPTS_DIR / "provider_bridge.py", bridge_copy)
        return parent, bridge_copy

    def test_status_reports_unattached_sibling_then_mounted_and_bootstrap_reuses_shared_worktree(self) -> None:
        empty_shared = self.tmp / "empty_shared"
        empty_shared.mkdir()
        isolated_parent, isolated_bridge = self._make_isolated_bridge()
        env_clean = {
            k: v
            for k, v in os.environ.items()
            if k not in ("ASC_CANNBOT_KNOWLEDGE_ROOT", "CANNBOT_KNOWLEDGE_ROOT", "ASC_HARNESS_SHARED")
        }

        # 1. Unattached status in isolated parent (zero network, immune to developer sibling checkout)
        p_unattached = subprocess.run(
            [
                sys.executable,
                str(isolated_bridge),
                "--status",
                "--shared-root",
                str(empty_shared),
                "--cache-dir",
                str(self.cache),
                "--json",
            ],
            env=env_clean,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_unattached.returncode, 0, p_unattached.stdout + p_unattached.stderr)
        st0 = json.loads(p_unattached.stdout)
        self.assertTrue(st0["ok"])
        self.assertEqual(st0["summary"]["local_skills_total"], self.expected_local_skills)
        self.assertEqual(st0["summary"]["external_skills_total"], 2)
        self.assertEqual(st0["summary"]["total_skills"], self.expected_total_skills)
        self.assertFalse(st0["summary"]["all_external_attached"])
        self.assertEqual(st0["skills"]["asc-harness-query-find-wikis"]["status"], "not_attached")
        self.assertEqual(st0["skills"]["asc-harness-query-find-hardware-facts"]["status"], "not_attached")
        self.assertIn("mcp_guide", st0["next_actions"])
        self.assertNotIn("mcp_fallback_url", st0["next_actions"])

        # 2. Sibling checkout next to asc-devkit is auto-discovered as checkout_ready
        sibling_ck = isolated_parent / "cannbot-knowledge"
        sibling_ck.symlink_to(self.ck, target_is_directory=True)
        p_sibling = subprocess.run(
            [
                sys.executable,
                str(isolated_bridge),
                "--status",
                "--shared-root",
                str(empty_shared),
                "--cache-dir",
                str(self.cache),
                "--json",
            ],
            env=env_clean,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_sibling.returncode, 0, p_sibling.stdout + p_sibling.stderr)
        st_sib = json.loads(p_sibling.stdout)
        self.assertTrue(st_sib["external_providers"]["cannbot-knowledge"]["verified"])
        self.assertEqual(st_sib["external_providers"]["cannbot-knowledge"]["detected_checkout"], str(self.ck))
        self.assertEqual(st_sib["skills"]["asc-harness-query-find-wikis"]["status"], "checkout_ready")
        self.assertEqual(st_sib["skills"]["asc-harness-query-find-hardware-facts"]["status"], "checkout_ready")
        sibling_ck.unlink()

        # 3. Place fake cannbot-knowledge under shared worktree and run --bootstrap without --cannbot-knowledge
        shared_with_ck = self.tmp / "shared_with_ck"
        wt_target = shared_with_ck / "repos" / "cannbot-knowledge" / "worktrees" / ("a" * 40)
        wt_target.parent.mkdir(parents=True)
        wt_target.symlink_to(self.ck, target_is_directory=True)
        ws = self.tmp / "ws_bootstrapped"

        p_boot = subprocess.run(
            [
                sys.executable,
                str(isolated_bridge),
                "--bootstrap",
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--shared-root",
                str(shared_with_ck),
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            env=env_clean,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_boot.returncode, 0, p_boot.stdout + p_boot.stderr)
        boot_data = json.loads(p_boot.stdout)
        self.assertTrue(boot_data["ok"])
        self.assertEqual(boot_data["bootstrap_source"], "reused_local")
        self.assertEqual(boot_data["mounted_skills_count"], self.expected_total_skills)

        # 4. --status against mounted workspace reports all external skills mounted
        p_mounted = subprocess.run(
            [
                sys.executable,
                str(isolated_bridge),
                "--status",
                "--workspace",
                str(ws),
                "--shared-root",
                str(empty_shared),
                "--cache-dir",
                str(self.cache),
                "--json",
            ],
            env=env_clean,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_mounted.returncode, 0, p_mounted.stdout + p_mounted.stderr)
        st1 = json.loads(p_mounted.stdout)
        self.assertTrue(st1["summary"]["all_external_attached"])
        self.assertEqual(st1["skills"]["asc-harness-query-find-wikis"]["status"], "mounted")
        self.assertEqual(st1["skills"]["asc-harness-query-find-hardware-facts"]["status"], "mounted")

    def test_bootstrap_fails_fast_on_invalid_explicit_cannbot_knowledge_without_cloning(self) -> None:
        empty_shared = self.tmp / "shared_no_clone"
        empty_shared.mkdir()
        missing_path = self.tmp / "does_not_exist_ck"
        empty_dir = self.tmp / "empty_ck_dir"
        empty_dir.mkdir()

        for label, bad_path in (("nonexistent", missing_path), ("missing_manifests", empty_dir)):
            with self.subTest(case=label):
                p = self._run_bridge(
                    "--bootstrap",
                    "--cannbot-knowledge",
                    str(bad_path),
                    "--shared-root",
                    str(empty_shared),
                    "--cache-dir",
                    str(self.cache),
                    "--skip-caches",
                    "--json",
                )
                self.assertNotEqual(p.returncode, 0, label)
                self.assertNotIn("Traceback", p.stdout + p.stderr)
                payload = json.loads(p.stdout)
                self.assertFalse(payload["ok"])
                self.assertTrue(payload.get("error"))
                self.assertEqual(list(empty_shared.iterdir()), [], f"must not clone or write shared_root for {label}")

        p_status = self._run_bridge(
            "--status",
            "--cannbot-knowledge",
            str(missing_path),
            "--shared-root",
            str(empty_shared),
            "--cache-dir",
            str(self.cache),
            "--json",
        )
        self.assertEqual(p_status.returncode, 0, p_status.stdout + p_status.stderr)
        st = json.loads(p_status.stdout)
        ck_info = st["external_providers"]["cannbot-knowledge"]
        self.assertFalse(ck_info["verified"])
        self.assertIn("does not exist", ck_info["verify_error"] or "")

    def test_init_workspace_blocks_parent_symlink_escape_outside_workspace(self) -> None:
        cases = (
            ("minimal_harness", "minimal", ".asc_harness"),
            ("minimal_repos", "minimal", ".asc_harness/repos"),
            ("full_harness", "full", ".asc_harness"),
            ("full_repos", "full", ".asc_harness/repos"),
        )
        for label, mode, escape_rel in cases:
            with self.subTest(case=label):
                ws = self.tmp / f"ws_init_escape_{label}"
                outside = self.tmp / f"outside_init_{label}"
                shared = self.tmp / f"shared_init_escape_{label}"
                ws.mkdir()
                outside.mkdir()
                escape_path = ws / escape_rel
                escape_path.parent.mkdir(parents=True, exist_ok=True)
                escape_path.symlink_to(outside, target_is_directory=True)

                p = subprocess.run(
                    [
                        sys.executable,
                        str(SCRIPTS_DIR / "init_workspace.py"),
                        "--workspace",
                        str(ws),
                        "--mode",
                        mode,
                        "--cannbot-knowledge",
                        str(self.ck),
                        "--shared-root",
                        str(shared),
                        "--cache-dir",
                        str(self.cache),
                        "--skip-caches",
                        "--json",
                    ],
                    capture_output=True,
                    text=True,
                    check=False,
                )
                self.assertNotEqual(p.returncode, 0, label)
                self.assertNotIn("Traceback", p.stdout + p.stderr)
                self.assertFalse(json.loads(p.stdout)["ok"])
                self.assertEqual(list(outside.iterdir()), [], f"wrote outside workspace via {escape_rel}")
                self.assertFalse(shared.exists(), f"mutated shared_root before rejecting escape in {label}")

    def test_init_workspace_full_offline_reuses_explicit_cannbot_knowledge(self) -> None:
        shared = self.tmp / "shared_full_offline"
        scan_home = self.tmp / "empty_scan_home"
        scan_home.mkdir()

        # Pre-populate the other 7 repos in FULL_REPOS as valid offline git worktrees
        for name in init_workspace.FULL_REPOS:
            if name == "cannbot-knowledge":
                continue
            tmp_repo = self.tmp / f"seed_{name}"
            sha = _init_git_repo(tmp_repo)
            wt_dir = shared / "repos" / name / "worktrees" / sha
            wt_dir.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(tmp_repo), str(wt_dir))

        # Turn fake cannbot-knowledge into a git repo outside scan_home
        ck_sha = _init_git_repo(self.ck)
        ws = self.tmp / "ws_full_offline"
        env = dict(os.environ, ASC_HARNESS_HOME=str(scan_home), GIT_TERMINAL_PROMPT="0")

        p = subprocess.run(
            [
                sys.executable,
                str(SCRIPTS_DIR / "init_workspace.py"),
                "--workspace",
                str(ws),
                "--mode",
                "full",
                "--cannbot-knowledge",
                str(self.ck),
                "--shared-root",
                str(shared),
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            env=env,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        payload = json.loads(p.stdout)
        self.assertTrue(payload["ok"])
        self.assertEqual(payload["mode"], "full")
        self.assertEqual(payload["external_checkout"], str(self.ck))
        self.assertEqual(payload["bootstrap_source"], "reused_local")
        self.assertEqual(payload["linked_repos"], list(init_workspace.FULL_REPOS))
        self.assertEqual(payload["mounted_skills_count"], self.expected_total_skills)
        self.assertFalse((shared / "repos" / "cannbot-knowledge" / "objects.git").exists())

        ws_ck_commit = ws / ".asc_harness" / "repos" / "cannbot-knowledge" / ck_sha
        self.assertTrue(ws_ck_commit.is_dir())
        self.assertEqual(ws_ck_commit.resolve(), self.ck.resolve())
        cfg = json.loads((ws / ".asc_harness" / "config" / "providers.json").read_text(encoding="utf-8"))
        self.assertEqual(cfg["providers"]["cannbot-knowledge"]["repo_root"], str(self.ck))

    def test_init_workspace_minimal_mounts_all_resources_and_skills_idempotently(self) -> None:
        ws = self.tmp / "ws_init_minimal"
        shared = self.tmp / "shared_minimal"
        for _ in range(2):
            p = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPTS_DIR / "init_workspace.py"),
                    "--workspace",
                    str(ws),
                    "--mode",
                    "minimal",
                    "--cannbot-knowledge",
                    str(self.ck),
                    "--shared-root",
                    str(shared),
                    "--cache-dir",
                    str(self.cache),
                    "--skip-caches",
                    "--json",
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
            payload = json.loads(p.stdout)
            self.assertTrue(payload["ok"])
            self.assertEqual(payload["mode"], "minimal")
            self.assertEqual(payload["mounted_skills_count"], self.expected_total_skills)
            self.assertEqual(payload["linked_repos"], ["asc-devkit", "cannbot-knowledge"])
        self.assertTrue((ws / ".asc_harness" / "resources").is_symlink())
        self.assertEqual(os.readlink(ws / ".asc_harness" / "resources"), "modules")
        for res_name in ("apis", "samples", "tools", "skills", "facts", "wikis"):
            self.assertTrue((ws / ".asc_harness" / "modules" / res_name).is_dir(), res_name)
            self.assertTrue((ws / ".asc_harness" / "resources" / res_name).is_dir(), res_name)
        for repo_name in ("asc-devkit", "cannbot-knowledge"):
            repo_trees = ws / ".asc_harness" / "repos" / repo_name
            self.assertTrue(repo_trees.is_dir(), repo_name)
            self.assertTrue(any(child.is_dir() for child in repo_trees.iterdir()), repo_name)
        self.assertTrue((ws / ".agents" / "skills" / "asc-harness-query-find-wikis" / "SKILL.md").is_file())
        self.assertTrue((ws / ".agent" / "skills" / "asc-harness-query-find-hardware-facts" / "SKILL.md").is_file())

    def _make_checkout_harness(self, name: str) -> tuple[Path, Path, Path]:
        """Create an independent asc-devkit/.asc_harness checkout with distinct real module/skill paths."""
        checkout_root = self.tmp / name
        harness_dir = checkout_root / ".asc_harness"
        scripts_dir = harness_dir / "scripts"
        scripts_dir.mkdir(parents=True, exist_ok=True)
        shutil.copy2(HARNESS_ROOT / "provider.json", harness_dir / "provider.json")
        shutil.copy2(SCRIPTS_DIR / "provider_bridge.py", scripts_dir / "provider_bridge.py")
        shutil.copy2(SCRIPTS_DIR / "init_workspace.py", scripts_dir / "init_workspace.py")
        local_provider = provider_bridge.load_json(HARNESS_ROOT / "provider.json")
        for mod_name in ("apis", "samples", "tools", "skills"):
            (harness_dir / "modules" / mod_name).mkdir(parents=True, exist_ok=True)
        for skill_id, s_cfg in (local_provider.get("skills") or {}).items():
            sdir = harness_dir / s_cfg["path"]
            sdir.mkdir(parents=True, exist_ok=True)
            (sdir / "SKILL.md").write_text(f"---\nname: {skill_id}\ndescription: {name}\n---\n", encoding="utf-8")
        return harness_dir, scripts_dir / "provider_bridge.py", scripts_dir / "init_workspace.py"

    def test_attach_preserves_local_state_across_checkout_switch_and_standalone_migration(self) -> None:
        harness_a, bridge_a, _ = self._make_checkout_harness("checkout_a")
        harness_b, bridge_b, _ = self._make_checkout_harness("checkout_b")
        ck1 = _make_fake_cannbot(self.tmp / "ck1_root")
        ck2 = _make_fake_cannbot(self.tmp / "ck2_root")
        ws = self.tmp / "ws_attach_migrate"

        p1 = subprocess.run(
            [
                sys.executable,
                str(bridge_a),
                "--cannbot-knowledge",
                str(ck1),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p1.returncode, 0, p1.stdout + p1.stderr)
        self.assertEqual(
            (ws / ".asc_harness" / "modules" / "apis").resolve(), (harness_a / "modules" / "apis").resolve()
        )
        self.assertEqual(
            (ws / ".asc_harness" / "resources" / "apis").resolve(), (harness_a / "modules" / "apis").resolve()
        )

        # Refresh external bundles from checkout_b in attach mode
        p2 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws),
                "--mode",
                "attach",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p2.returncode, 0, p2.stdout + p2.stderr)
        cfg_after_attach = json.loads((ws / ".asc_harness" / "config" / "providers.json").read_text(encoding="utf-8"))
        self.assertEqual(cfg_after_attach["mode"], "standalone")
        self.assertEqual(
            Path(cfg_after_attach["providers"]["asc-devkit-harness"]["harness_root"]).resolve(), harness_a.resolve()
        )
        self.assertEqual(Path(cfg_after_attach["providers"]["cannbot-knowledge"]["repo_root"]).resolve(), ck2.resolve())
        for res_name in ("apis", "samples", "tools", "skills"):
            self.assertEqual(
                Path(cfg_after_attach["resources"][res_name]).resolve(), (harness_a / "modules" / res_name).resolve()
            )
            self.assertEqual(
                (ws / ".asc_harness" / "modules" / res_name).resolve(), (harness_a / "modules" / res_name).resolve()
            )
            self.assertEqual(
                (ws / ".asc_harness" / "resources" / res_name).resolve(), (harness_a / "modules" / res_name).resolve()
            )
        self.assertEqual(
            (ws / ".asc_harness" / "modules" / "facts").resolve(),
            (ck2 / "knowledge" / "common" / "hardware_bundle").resolve(),
        )
        self.assertEqual(
            (ws / ".asc_harness" / "resources" / "facts").resolve(),
            (ck2 / "knowledge" / "common" / "hardware_bundle").resolve(),
        )
        self.assertEqual(len(cfg_after_attach["mounted_skills"]), self.expected_total_skills)

        # Now migrate the workspace to checkout_b in standalone mode
        p3 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p3.returncode, 0, p3.stdout + p3.stderr)
        cfg_after_migrate = json.loads((ws / ".asc_harness" / "config" / "providers.json").read_text(encoding="utf-8"))
        self.assertEqual(
            Path(cfg_after_migrate["providers"]["asc-devkit-harness"]["harness_root"]).resolve(), harness_b.resolve()
        )
        for res_name in ("apis", "samples", "tools", "skills"):
            self.assertEqual(
                (ws / ".asc_harness" / "modules" / res_name).resolve(), (harness_b / "modules" / res_name).resolve()
            )
            self.assertEqual(
                (ws / ".asc_harness" / "resources" / res_name).resolve(), (harness_b / "modules" / res_name).resolve()
            )
        self.assertEqual(len(cfg_after_migrate["mounted_skills"]), self.expected_total_skills)

    def test_attach_does_not_weaken_user_symlink_protection_or_fabricate_local_provider(self) -> None:
        _, bridge_a, _ = self._make_checkout_harness("checkout_neg_a")
        _, bridge_b, _ = self._make_checkout_harness("checkout_neg_b")
        ck1 = _make_fake_cannbot(self.tmp / "ck_neg_1")
        ck2 = _make_fake_cannbot(self.tmp / "ck_neg_2")

        # 1. Pure attach on an empty workspace must NOT record asc-devkit-harness or allow overwriting user apis symlink
        ws_attach_only = self.tmp / "ws_attach_only"
        p_att = subprocess.run(
            [
                sys.executable,
                str(bridge_a),
                "--cannbot-knowledge",
                str(ck1),
                "--workspace",
                str(ws_attach_only),
                "--mode",
                "attach",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_att.returncode, 0, p_att.stdout + p_att.stderr)
        cfg_only = json.loads(
            (ws_attach_only / ".asc_harness" / "config" / "providers.json").read_text(encoding="utf-8")
        )
        self.assertEqual(cfg_only["mode"], "attach")
        self.assertNotIn("asc-devkit-harness", cfg_only["providers"])

        user_apis = self.tmp / "user_custom_apis"
        user_apis.mkdir()
        (ws_attach_only / ".asc_harness" / "resources" / "apis").symlink_to(user_apis, target_is_directory=True)
        p_fail1 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck1),
                "--workspace",
                str(ws_attach_only),
                "--mode",
                "standalone",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(p_fail1.returncode, 0)
        self.assertFalse(json.loads(p_fail1.stdout)["ok"])
        self.assertEqual((ws_attach_only / ".asc_harness" / "resources" / "apis").resolve(), user_apis.resolve())

        # 2. standalone(base) + user symlink on unmounted upper skill -> attach -> standalone(all) must still refuse
        ws_partial = self.tmp / "ws_partial_protect"
        p_base = subprocess.run(
            [
                sys.executable,
                str(bridge_a),
                "--cannbot-knowledge",
                str(ck1),
                "--workspace",
                str(ws_partial),
                "--mode",
                "standalone",
                "--categories",
                "base",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_base.returncode, 0, p_base.stdout + p_base.stderr)
        user_skill_target = self.tmp / "user_custom_tiling"
        user_skill_target.mkdir()
        custom_link = ws_partial / ".agents" / "skills" / "asc-harness-design-plan-tiling"
        custom_link.symlink_to(user_skill_target, target_is_directory=True)

        p_att2 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws_partial),
                "--mode",
                "attach",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_att2.returncode, 0, p_att2.stdout + p_att2.stderr)

        p_all_fail = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws_partial),
                "--mode",
                "standalone",
                "--categories",
                "all",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(p_all_fail.returncode, 0)
        self.assertFalse(json.loads(p_all_fail.stdout)["ok"])
        self.assertEqual(custom_link.resolve(), user_skill_target.resolve())

    def test_standalone_category_narrowing_prunes_managed_skills_and_preserves_user_override(self) -> None:
        harness_a, bridge_a, _ = self._make_checkout_harness("checkout_cat_a")
        harness_b, bridge_b, _ = self._make_checkout_harness("checkout_cat_b")
        ck1 = _make_fake_cannbot(self.tmp / "ck_cat_1")
        ck2 = _make_fake_cannbot(self.tmp / "ck_cat_2")
        ws = self.tmp / "ws_category_switch"

        # 1. Mount all from checkout_a
        p1 = subprocess.run(
            [
                sys.executable,
                str(bridge_a),
                "--cannbot-knowledge",
                str(ck1),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--categories",
                "all",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p1.returncode, 0, p1.stdout + p1.stderr)
        tiling_link = ws / ".agents" / "skills" / "asc-harness-design-plan-tiling"
        self.assertTrue(tiling_link.is_symlink())

        # Replace one upper skill with a user-owned symlink before narrowing to base
        user_override = self.tmp / "my_custom_validate"
        user_override.mkdir()
        validate_link = ws / ".agents" / "skills" / "asc-harness-test-validate-operator"
        validate_link.unlink()
        validate_link.symlink_to(user_override, target_is_directory=True)

        # 2. Switch to checkout_b with --categories base: managed upper skills must be pruned, user override untouched
        p2 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--categories",
                "base",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p2.returncode, 0, p2.stdout + p2.stderr)
        self.assertFalse(tiling_link.exists() or tiling_link.is_symlink())
        self.assertEqual(validate_link.resolve(), user_override.resolve())

        # 3. Re-enabling --categories design succeeds cleanly (no orphaned checkout_a symlink!)
        p3 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--categories",
                "design",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p3.returncode, 0, p3.stdout + p3.stderr)
        self.assertTrue(tiling_link.is_symlink())
        self.assertTrue(tiling_link.resolve().is_relative_to(harness_b.resolve()))
        # User override for test skill still blocks --categories all
        p4 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws),
                "--mode",
                "standalone",
                "--categories",
                "all",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(p4.returncode, 0)
        self.assertEqual(validate_link.resolve(), user_override.resolve())

    def test_status_and_attach_handle_asc_harness_style_providers_json(self) -> None:
        ck1 = _make_fake_cannbot(self.tmp / "ck_ah_1")
        ck2 = _make_fake_cannbot(self.tmp / "ck_ah_2")
        ws = self.tmp / "ws_asc_harness_schema"
        (ws / ".asc_harness" / "config").mkdir(parents=True)
        (ws / ".asc_harness" / "resources").mkdir(parents=True)
        (ws / ".agents" / "skills").mkdir(parents=True)

        fake_install_root = self.tmp / "fake_asc_harness_install"
        fake_workflow = fake_install_root / "modules" / "workflow"
        fake_workflow.mkdir(parents=True)
        (ws / ".asc_harness" / "resources" / "workflow").symlink_to(fake_workflow, target_is_directory=True)
        (ws / ".asc_harness" / "resources" / "facts").symlink_to(
            ck1 / "knowledge" / "common" / "hardware_bundle", target_is_directory=True
        )
        (ws / ".asc_harness" / "resources" / "wikis").symlink_to(
            ck1 / "knowledge" / "ops" / "ascendc" / "wiki_bundle", target_is_directory=True
        )
        (ws / ".agents" / "skills" / "asc-harness-query-find-hardware-facts").symlink_to(
            Path("../../.asc_harness/resources/facts/skills/asc-harness-query-find-hardware-facts"),
            target_is_directory=True,
        )
        (ws / ".agents" / "skills" / "asc-harness-query-find-wikis").symlink_to(
            Path("../../.asc_harness/resources/wikis/skills/asc-harness-query-find-wikis"), target_is_directory=True
        )
        asc_harness_cfg = {
            "schema_version": 1,
            "install_root": str(fake_install_root),
            "cache_root": str(self.cache),
            "resources": {
                "workflow": str(fake_workflow),
                "facts": str(ck1 / "knowledge" / "common" / "hardware_bundle"),
                "wikis": str(ck1 / "knowledge" / "ops" / "ascendc" / "wiki_bundle"),
            },
            "providers": {
                "asc-harness": str(fake_install_root / "harness"),
                "asc-devkit": str(HARNESS_ROOT.parent),
                "cannbot-knowledge": str(ck1),
            },
        }
        cfg_path = ws / ".asc_harness" / "config" / "providers.json"
        cfg_path.write_text(json.dumps(asc_harness_cfg, indent=2) + "\n", encoding="utf-8")

        empty_shared = self.tmp / "empty_shared_ah"
        empty_shared.mkdir()
        env_clean = {
            k: v
            for k, v in os.environ.items()
            if k not in ("ASC_CANNBOT_KNOWLEDGE_ROOT", "CANNBOT_KNOWLEDGE_ROOT", "ASC_HARNESS_SHARED")
        }
        p_st = subprocess.run(
            [
                sys.executable,
                str(SCRIPTS_DIR / "provider_bridge.py"),
                "--status",
                "--workspace",
                str(ws),
                "--shared-root",
                str(empty_shared),
                "--cache-dir",
                str(self.cache),
                "--json",
            ],
            env=env_clean,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_st.returncode, 0, p_st.stdout + p_st.stderr)
        st = json.loads(p_st.stdout)
        self.assertTrue(st["ok"])
        self.assertEqual(
            Path(st["external_providers"]["cannbot-knowledge"]["detected_checkout"]).resolve(), ck1.resolve()
        )

        p_att = self._run_bridge(
            "--cannbot-knowledge",
            str(ck2),
            "--workspace",
            str(ws),
            "--mode",
            "attach",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertEqual(p_att.returncode, 0, p_att.stdout + p_att.stderr)
        merged = json.loads(cfg_path.read_text(encoding="utf-8"))
        self.assertEqual(merged["install_root"], str(fake_install_root))
        self.assertEqual(merged["providers"]["asc-harness"], str(fake_install_root / "harness"))
        self.assertEqual(merged["providers"]["asc-devkit"], str(HARNESS_ROOT.parent))
        self.assertEqual(Path(merged["providers"]["cannbot-knowledge"]["repo_root"]).resolve(), ck2.resolve())
        self.assertEqual(merged["resources"]["workflow"], str(fake_workflow))
        self.assertEqual(
            (ws / ".asc_harness" / "resources" / "facts").resolve(),
            (ck2 / "knowledge" / "common" / "hardware_bundle").resolve(),
        )

    def test_init_workspace_handles_checkout_switch_shared_root_migration_and_repo_conflict_preflight(self) -> None:
        harness_a, bridge_a, init_a = self._make_checkout_harness("checkout_init_a")
        harness_b, bridge_b, init_b = self._make_checkout_harness("checkout_init_b")
        ck1 = _make_fake_cannbot(self.tmp / "ck_init_1")
        ck2 = _make_fake_cannbot(self.tmp / "ck_init_2")
        shared_a = self.tmp / "shared_mig_a"
        shared_b = self.tmp / "shared_mig_b"
        ws = self.tmp / "ws_init_mig"

        # 1. minimal with shared_a -> attach(ck2) -> minimal with shared_b from checkout_b
        p1 = subprocess.run(
            [
                sys.executable,
                str(init_a),
                "--workspace",
                str(ws),
                "--mode",
                "minimal",
                "--cannbot-knowledge",
                str(ck1),
                "--shared-root",
                str(shared_a),
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p1.returncode, 0, p1.stdout + p1.stderr)
        self.assertEqual(
            (ws / ".asc_harness" / "repos" / "asc-devkit").resolve(),
            (shared_a / "repos" / "asc-devkit" / "worktrees").resolve(),
        )

        p2 = subprocess.run(
            [
                sys.executable,
                str(bridge_b),
                "--cannbot-knowledge",
                str(ck2),
                "--workspace",
                str(ws),
                "--mode",
                "attach",
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p2.returncode, 0, p2.stdout + p2.stderr)

        p3 = subprocess.run(
            [
                sys.executable,
                str(init_b),
                "--workspace",
                str(ws),
                "--mode",
                "minimal",
                "--cannbot-knowledge",
                str(ck2),
                "--shared-root",
                str(shared_b),
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p3.returncode, 0, p3.stdout + p3.stderr)
        self.assertEqual(
            (ws / ".asc_harness" / "repos" / "asc-devkit").resolve(),
            (shared_b / "repos" / "asc-devkit" / "worktrees").resolve(),
        )
        self.assertEqual(
            (ws / ".asc_harness" / "resources" / "apis").resolve(), (harness_b / "modules" / "apis").resolve()
        )

        # 2. full mode across checkout_a -> checkout_b sharing the same shared_root updates shared/modules cleanly
        shared_full = self.tmp / "shared_full_switch"
        scan_home = self.tmp / "scan_home_switch"
        scan_home.mkdir()
        for name in init_workspace.FULL_REPOS:
            if name == "cannbot-knowledge":
                continue
            tmp_repo = self.tmp / f"seed_sw_{name}"
            sha = _init_git_repo(tmp_repo)
            wt_dir = shared_full / "repos" / name / "worktrees" / sha
            wt_dir.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(tmp_repo), str(wt_dir))
        _init_git_repo(ck2)
        env = dict(os.environ, ASC_HARNESS_HOME=str(scan_home), GIT_TERMINAL_PROMPT="0")
        for init_script, expected_harness, ws_name in (
            (init_a, harness_a, "ws_full_sw_1"),
            (init_b, harness_b, "ws_full_sw_2"),
        ):
            pf = subprocess.run(
                [
                    sys.executable,
                    str(init_script),
                    "--workspace",
                    str(self.tmp / ws_name),
                    "--mode",
                    "full",
                    "--cannbot-knowledge",
                    str(ck2),
                    "--shared-root",
                    str(shared_full),
                    "--cache-dir",
                    str(self.cache),
                    "--skip-caches",
                    "--json",
                ],
                env=env,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(pf.returncode, 0, pf.stdout + pf.stderr)
            self.assertEqual((shared_full / "modules").resolve(), (expected_harness / "modules").resolve())

        # 3. Conflicting real dir under ws/.asc_harness/repos/ fails BEFORE touching shared_root
        ws_conflict = self.tmp / "ws_repo_conflict"
        (ws_conflict / ".asc_harness" / "repos" / "asc-devkit").mkdir(parents=True)
        untouched_shared = self.tmp / "shared_must_stay_absent"
        pc = subprocess.run(
            [
                sys.executable,
                str(init_a),
                "--workspace",
                str(ws_conflict),
                "--mode",
                "minimal",
                "--cannbot-knowledge",
                str(ck1),
                "--shared-root",
                str(untouched_shared),
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(pc.returncode, 0)
        self.assertFalse(json.loads(pc.stdout)["ok"])
        self.assertFalse(untouched_shared.exists())

    def test_self_contained_discovery_docs_exist(self) -> None:
        for rel in (
            "README.md",
            "AGENT_GUIDE.md",
            "external/cannbot-knowledge.md",
            "modules/README.md",
            "modules/skills/query/README.md",
        ):
            target = HARNESS_ROOT / rel
            self.assertTrue(target.is_file(), f"missing discovery entrypoint: {rel}")
            self.assertGreater(target.stat().st_size, 100, f"empty discovery entrypoint: {rel}")

    def test_standalone_mount_writes_managed_agents_md_and_clean_status(self) -> None:
        ws = self.tmp / "ws_agents"
        ws.mkdir()
        (ws / "AGENTS.md").write_text("# User Rules\nKeep me.\n", encoding="utf-8")
        p = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws),
            "--mode",
            "standalone",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        agents_text = (ws / "AGENTS.md").read_text(encoding="utf-8")
        self.assertIn("# User Rules\nKeep me.", agents_text)
        self.assertIn(provider_bridge.AGENTS_GUIDE_BEGIN, agents_text)
        self.assertIn("asc-harness-query-find-kernel-apis", agents_text)
        self.assertIn("asc-harness-query-find-wikis", agents_text)
        # Re-run must be idempotent without duplicating the managed block
        p2 = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws),
            "--mode",
            "standalone",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertEqual(p2.returncode, 0, p2.stdout + p2.stderr)
        agents_text2 = (ws / "AGENTS.md").read_text(encoding="utf-8")
        self.assertEqual(agents_text2.count(provider_bridge.AGENTS_GUIDE_BEGIN), 1)
        # Status reports samples cache_dir as None (no cache builder) and all_external_mounted=True
        st_proc = self._run_bridge(
            "--status",
            "--workspace",
            str(ws),
            "--cannbot-knowledge",
            str(self.ck),
            "--cache-dir",
            str(self.cache),
            "--json",
        )
        self.assertEqual(st_proc.returncode, 0, st_proc.stdout + st_proc.stderr)
        st = json.loads(st_proc.stdout)
        self.assertIsNone(st["local_modules"]["samples"]["cache_dir"])
        self.assertIsNone(st["local_modules"]["samples"]["cache_present"])
        self.assertTrue(st["summary"]["all_external_mounted"])

    def test_standalone_mount_skips_symlink_or_non_utf8_agents_md_with_warning(self) -> None:
        # 1. Symlink AGENTS.md -> CLAUDE.md must not abort standalone mount
        ws_sym = self.tmp / "ws_agents_sym"
        ws_sym.mkdir()
        claude_md = ws_sym / "CLAUDE.md"
        claude_md.write_text("# Claude rules\n", encoding="utf-8")
        (ws_sym / "AGENTS.md").symlink_to("CLAUDE.md")
        p_sym = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws_sym),
            "--mode",
            "standalone",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertEqual(p_sym.returncode, 0, p_sym.stdout + p_sym.stderr)
        res_sym = json.loads(p_sym.stdout)
        self.assertTrue(res_sym["ok"])
        self.assertEqual(res_sym["mounted_skills_count"], self.expected_total_skills)
        self.assertTrue(any("AGENTS.md" in w for w in res_sym.get("warnings", [])))
        self.assertTrue((ws_sym / "AGENTS.md").is_symlink())
        self.assertEqual(claude_md.read_text(encoding="utf-8"), "# Claude rules\n")

        # 2. Non-UTF-8 AGENTS.md must also skip with warning instead of failing the mount
        ws_bin = self.tmp / "ws_agents_bin"
        ws_bin.mkdir()
        raw_bytes = b"\xff\xfe\x00invalid-utf8"
        (ws_bin / "AGENTS.md").write_bytes(raw_bytes)
        p_bin = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws_bin),
            "--mode",
            "standalone",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertEqual(p_bin.returncode, 0, p_bin.stdout + p_bin.stderr)
        res_bin = json.loads(p_bin.stdout)
        self.assertTrue(res_bin["ok"])
        self.assertEqual(res_bin["mounted_skills_count"], self.expected_total_skills)
        self.assertTrue(any("AGENTS.md" in w for w in res_bin.get("warnings", [])))
        self.assertEqual((ws_bin / "AGENTS.md").read_bytes(), raw_bytes)

    def test_standalone_agents_md_reflects_mounted_subset_and_init_warnings(self) -> None:
        # 1. --categories base only advertises actually mounted categories & warns on pre-existing resources/ dir
        ws_base = self.tmp / "ws_agents_base"
        ws_base.mkdir()
        legacy_res = ws_base / ".asc_harness" / "resources"
        legacy_res.mkdir(parents=True)
        (legacy_res / "keep.txt").write_text("legacy", encoding="utf-8")
        p_base = self._run_bridge(
            "--cannbot-knowledge",
            str(self.ck),
            "--workspace",
            str(ws_base),
            "--mode",
            "standalone",
            "--categories",
            "base",
            "--cache-dir",
            str(self.cache),
            "--skip-caches",
            "--json",
        )
        self.assertEqual(p_base.returncode, 0, p_base.stdout + p_base.stderr)
        res_base = json.loads(p_base.stdout)
        self.assertTrue(res_base["ok"])
        self.assertTrue(any("resources -> modules" in w for w in res_base.get("warnings", [])))
        self.assertEqual((legacy_res / "keep.txt").read_text(encoding="utf-8"), "legacy")
        base_agents = (ws_base / "AGENTS.md").read_text(encoding="utf-8")
        self.assertIn("asc-harness-tools-*/SKILL.md", base_agents)
        self.assertNotIn("design,debug,optimize", base_agents)
        self.assertNotIn("vf_preflight", base_agents)
        self.assertNotIn(".asc_harness/resources -> modules", base_agents)

        # 2. init_workspace.py propagates AGENTS.md skip warnings in JSON payload
        ws_init = self.tmp / "ws_init_warn"
        ws_init.mkdir()
        (ws_init / "CLAUDE.md").write_text("# Claude\n", encoding="utf-8")
        (ws_init / "AGENTS.md").symlink_to("CLAUDE.md")
        p_init = subprocess.run(
            [
                sys.executable,
                str(SCRIPTS_DIR / "init_workspace.py"),
                "--workspace",
                str(ws_init),
                "--mode",
                "minimal",
                "--cannbot-knowledge",
                str(self.ck),
                "--shared-root",
                str(self.tmp / "shared_warn"),
                "--cache-dir",
                str(self.cache),
                "--skip-caches",
                "--json",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_init.returncode, 0, p_init.stdout + p_init.stderr)
        res_init = json.loads(p_init.stdout)
        self.assertTrue(res_init["ok"])
        self.assertTrue(any("AGENTS.md" in w for w in res_init.get("warnings", [])))


class CheckLayeringDeterminismTests(unittest.TestCase):
    def test_g2_ignores_host_skill_verbs_by_default(self) -> None:
        with tempfile.TemporaryDirectory(prefix="g2-verbs-") as tmp:
            verbs_file = Path(tmp) / "verbs.txt"
            verbs_file.write_text("frobnicate\n", encoding="utf-8")
            spec, _ = check_layering.load_spec(HARNESS_ROOT)

            with patch.dict(os.environ, {"ASC_SKILL_VERBS": str(verbs_file)}, clear=False):
                os.environ.pop("ASC_SKILL_ALLOW_LOCAL_VERBS", None)
                extra_default = check_layering.load_extra_wordnet_verbs()
                self.assertEqual(extra_default, set())
                issues_default: list[str] = []
                verbs_default = set(spec["naming"]["allowed_verbs"]) | extra_default
                check_layering.check_naming(
                    "asc-harness-design-frobnicate-kernel", "design", spec, verbs_default, issues_default
                )
                self.assertTrue(issues_default, "unknown verb must fail G2 by default")

            with patch.dict(
                os.environ, {"ASC_SKILL_VERBS": str(verbs_file), "ASC_SKILL_ALLOW_LOCAL_VERBS": "1"}, clear=False
            ):
                extra_opt_in = check_layering.load_extra_wordnet_verbs()
                self.assertIn("frobnicate", extra_opt_in)


if __name__ == "__main__":
    unittest.main()
