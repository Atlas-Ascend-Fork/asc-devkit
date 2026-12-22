# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class ProfilingSkillRoutingTest(unittest.TestCase):
    def test_upstream_base_capabilities_are_present(self) -> None:
        required = (
            "evals/evals.json",
            "scripts/collect_perf_application.py",
            "scripts/compare_paired_timings.py",
            "scripts/install_compiled_warmup.py",
            "scripts/compute_efficiency.py",
            "scripts/msprof_profile_run.sh",
            "scripts/msprof_perf_summary.py",
            "scripts/perf_summary.py",
        )
        for relative in required:
            self.assertTrue((ROOT / relative).is_file(), relative)

    def test_route_precedence_is_explicit(self) -> None:
        skill = (ROOT / "SKILL.md").read_text(encoding="utf-8")
        ordered_phrases = (
            "先探测工具可用性",
            "外部输入显式指定",
            "只有 msopprof 可用",
            "只有 msprof 可用",
            "两者都可用",
            "两者都不可用",
        )
        positions = [skill.index(phrase) for phrase in ordered_phrases]
        self.assertEqual(positions, sorted(positions))
        self.assertIn("不得凭固定偏好选路", skill)
        self.assertIn("向用户确认，或遵循项目既有约定", skill)
        self.assertIn("CANN / ASCEND_HOME 环境问题", skill)
        self.assertIn("回落到 `msprof op`", skill)
        self.assertIn("本 skill 不解析其业务约束，也不覆盖其选择", skill)
        self.assertNotIn("优先使用 `msprof`", skill)
        self.assertNotIn("默认选中 `msprof`", skill)

    def test_new_protocol_is_scoped_to_msprof_application(self) -> None:
        skill = (ROOT / "SKILL.md").read_text(encoding="utf-8")
        application, single_op = skill.split("**单算子采集**", 1)
        self.assertIn("10 组", application)
        self.assertIn("中位数", application)
        self.assertIn("collect_perf_application.py", application)
        self.assertIn("scripts/perf_summary.py", single_op)
        for term in ("10 组", "collect_perf_application.py", "median_target_total_us"):
            self.assertNotIn(term, single_op)
        self.assertNotIn("必须用 `msprof` 而非 `msprof op`", skill)

    def test_native_operator_routes_have_no_specific_dsl_dependency(self) -> None:
        skill = (ROOT / "SKILL.md").read_text(encoding="utf-8")
        self.assertIn("model_new_ascendc.py", skill)
        self.assertIn("ModelNew", skill)
        self.assertIn("torch 自定义绑定或 aclnn", skill)
        paths = [
            ROOT / "SKILL.md",
            *ROOT.rglob("references/*.md"),
            *ROOT.rglob("assets/**/*.py"),
            *ROOT.rglob("scripts/*.py"),
        ]
        for path in paths:
            text = path.read_text(encoding="utf-8").lower()
            for dependency in ("cannbotdsl", "cannbot-dsl", "cannbot_dsl", "cbd.compile"):
                self.assertNotIn(dependency, text, str(path.relative_to(ROOT)))
        self.assertFalse((ROOT / "references/cannbot-dsl.md").exists())

    def test_legacy_architecture_specific_content_is_absent(self) -> None:
        legacy = re.compile(r"2201|arch22|ascend910b|ascend910_93|\bA[23]\b|asc_set_mask_count|active_bw", re.I)
        for path in ROOT.rglob("*"):
            if "tests" in path.relative_to(ROOT).parts or not path.is_file():
                continue
            if path.suffix in (".md", ".py", ".cpp", ".h", ".sh", ".json") or path.name == "CMakeLists.txt":
                self.assertIsNone(legacy.search(path.read_text(encoding="utf-8")), str(path.relative_to(ROOT)))
        for path in ROOT.rglob("evals/evals.json"):
            for entry in json.loads(path.read_text(encoding="utf-8"))["evals"]:
                self.assertEqual(entry["config"]["ascend_platforms"], ["A5"])


if __name__ == "__main__":
    unittest.main()
