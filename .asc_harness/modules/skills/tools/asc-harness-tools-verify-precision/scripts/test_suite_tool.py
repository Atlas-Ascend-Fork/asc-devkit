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

"""Behavior checks for budgets, replay identity and manifest failure handling."""

import copy
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).with_name("suite_tool.py")


class SuiteToolTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def invoke(self, *args, ok=True):
        result = subprocess.run([sys.executable, str(TOOL), *map(str, args)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0 if ok else 1, result.stderr)
        return json.loads(result.stdout) if ok else result.stderr

    def budget(self, *args):
        return self.invoke("plan", "--mode", "hidden-suite", "--operator", "add", "--contract-version", "v1", *args)

    def write(self, name, value):
        path = self.root / name
        path.write_text(json.dumps(value), encoding="utf-8")
        return path

    def case(self, index, split="dev"):
        return {
            "id": f"case-{index}",
            "operator": "add",
            "contract_version": "v1",
            "cohort": "generalization",
            "split": split,
            "expectation": "success",
            "uses": ["accuracy"],
            "seed": index,
            "attrs": {},
            "inputs": {
                "x": {
                    "shape": [index + 1],
                    "dtype": "float32",
                    "layout": "contiguous",
                    "recipe": {"kind": "constant", "value": 1},
                }
            },
            "mechanisms": ["shape.scale"],
            "contract_refs": ["user-description"],
            "oracle_ref": "cpu.py",
        }

    def validate(self, budget, cases, ok=True):
        p = self.write("plan.json", budget)
        c = self.root / "cases.jsonl"
        c.write_text("\n".join(json.dumps(case) for case in cases), encoding="utf-8")
        return self.invoke("validate", "--plan", p, "--cases", c, ok=ok)

    def test_initial_80_and_separate_public(self):
        budget = self.budget()
        self.assertEqual(budget["split_counts"], {"dev": 64, "holdout": 16})
        cases = [self.case(i, "dev" if i < 64 else "holdout") for i in range(80)]
        public = copy.deepcopy(cases[0])
        public.update(id="public-0", cohort="public")
        result = self.validate(budget, cases + [public])
        self.assertEqual(result["unique_generalization_replays"], 80)
        self.assertEqual(result["cohort_counts"]["public"], 1)
        self.assertIn("cpu_npu_results", result["not_verified"])

    def test_update_with_source_and_history(self):
        old = self.write("old.json", self.budget())
        new = self.budget("--hidden-count", 120, "--count-source", "operator-report-v1", "--previous", old)
        self.assertEqual(new["target_case_count"], 120)
        self.assertEqual(new["split_counts"], {"dev": 96, "holdout": 24})
        self.assertEqual(new["previous"]["delta"], 40)
        self.assertEqual(len(new["previous"]["sha256"]), 64)
        smaller = self.budget("--hidden-count", 3, "--count-source", "report", "--previous", old)
        self.assertEqual(smaller["previous"]["delta"], -77)

    def test_hidden_count_requires_source(self):
        self.assertIn(
            "count-source",
            self.invoke(
                "plan",
                "--mode",
                "hidden-suite",
                "--operator",
                "add",
                "--contract-version",
                "v1",
                "--hidden-count",
                100,
                ok=False,
            ),
        )

    def test_general_has_no_fixed_default(self):
        self.invoke("plan", "--mode", "general", "--operator", "add", "--contract-version", "v1", ok=False)
        result = self.invoke("plan", "--mode", "general", "--operator", "add", "--contract-version", "v1", "--count", 7)
        self.assertEqual(result["target_case_count"], 7)

    def test_budget_mismatch_and_version_mismatch(self):
        budget = self.budget("--count", 2, "--holdout-fraction", 0)
        self.assertIn("planned", self.validate(budget, [self.case(0)], ok=False))
        cases = [self.case(0), self.case(1)]
        cases[1]["contract_version"] = "v2"
        self.assertIn("differs", self.validate(budget, cases, ok=False))

    def test_duplicate_id_and_deterministic_seed_only_replay(self):
        budget = self.budget("--count", 2, "--holdout-fraction", 0)
        cases = [self.case(0), self.case(0)]
        self.assertIn("duplicate id", self.validate(budget, cases, ok=False))
        cases[1].update(id="new-id", seed=555)
        self.assertIn("duplicate replay", self.validate(budget, cases, ok=False))

    def test_random_seeds_and_split_configuration_overlap(self):
        budget = self.budget("--count", 2, "--holdout-fraction", 0.5)
        cases = [self.case(0), self.case(0, "holdout")]
        cases[1].update(id="new-id", seed=1)
        for case in cases:
            case["inputs"]["x"]["recipe"] = {"kind": "uniform", "low": -1, "high": 1}
        result = self.validate(budget, cases)
        self.assertEqual(result["unique_parameter_configurations"], 1)
        self.assertEqual(result["parameter_configurations_shared_by_dev_holdout"], 1)

    def test_invalid_concrete_shape_and_nonfinite_data(self):
        budget = self.budget("--count", 1)
        case = self.case(0)
        case["inputs"]["x"]["shape"] = [True]
        self.assertIn("shape", self.validate(budget, [case], ok=False))
        case["inputs"]["x"]["shape"] = [1]
        case["inputs"]["x"]["recipe"]["value"] = float("nan")
        self.assertIn("JSON", self.validate(budget, [case], ok=False))

    def test_rejection_requires_contract_and_cannot_be_performance(self):
        budget = self.budget("--count", 1)
        case = self.case(0)
        case["expectation"] = "reject"
        self.assertIn("rejection_ref", self.validate(budget, [case], ok=False))
        case["rejection_ref"] = "contract:C-invalid-axis"
        self.validate(budget, [case])
        case["uses"].append("performance")
        self.assertIn("performance", self.validate(budget, [case], ok=False))

    def test_scalar_and_empty_tensorlist(self):
        case = self.case(0)
        case["inputs"]["x"]["shape"] = []
        case["inputs"]["optional_list"] = {"items": []}
        self.validate(self.budget("--count", 1), [case])

    def test_zero_and_invalid_counts(self):
        zero = self.budget("--hidden-count", 0, "--count-source", "confirmed-no-hidden")
        self.validate(zero, [])
        for flag, value in [("--count", -1), ("--holdout-fraction", 1), ("--holdout-fraction", "nan")]:
            self.invoke(
                "plan", "--mode", "hidden-suite", "--operator", "add", "--contract-version", "v1", flag, value, ok=False
            )


if __name__ == "__main__":
    unittest.main()
