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
import provider_bridge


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
        # 1. Real directory at resource mount target
        ws_dir = self.tmp / "ws_real_dir"
        user_dir = ws_dir / ".asc_harness" / "resources" / "facts"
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
