# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Verify engram_gate validation checks remain enforced under python -O."""

from __future__ import annotations

import ast
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
VALIDATE_PATH = ROOT / "engram_gate" / "tests" / "validate.py"


def test_validate_has_no_assert_statements():
    validate_files = sorted(ROOT.glob("*/tests/validate.py"))
    assert len(validate_files) >= 1, f"expected at least 1 validate.py file, found {len(validate_files)}"
    violations = {}
    for path in validate_files:
        tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
        asserts = [node.lineno for node in ast.walk(tree) if isinstance(node, ast.Assert)]
        if asserts:
            violations[path.relative_to(ROOT).as_posix()] = asserts
    assert violations == {}, f"validate.py must not rely on assert statements: {violations}"


def test_validate_rejects_failures_under_python_optimize():
    script = (
        "import importlib.util, sys, types\n"
        "from pathlib import Path\n"
        "class FakeTensor:\n"
        "    def __init__(self, vals):\n"
        "        self.vals = list(vals)\n"
        "    def double(self):\n"
        "        return self\n"
        "    def __sub__(self, other):\n"
        "        return FakeTensor([a - b for a, b in zip(self.vals, other.vals)])\n"
        "    def abs(self):\n"
        "        return FakeTensor([abs(v) for v in self.vals])\n"
        "    def __mul__(self, other):\n"
        "        return FakeTensor([self * v for v in other.vals])\n"
        "    def __rmul__(self, other):\n"
        "        return FakeTensor([other * v for v in self.vals])\n"
        "    def __radd__(self, other):\n"
        "        return FakeTensor([other + v for v in self.vals])\n"
        "    def __le__(self, other):\n"
        "        return FakeTensor([1.0 if a <= b else 0.0 for a, b in zip(self.vals, other.vals)])\n"
        "    def mean(self):\n"
        "        return FakeTensor([sum(self.vals) / len(self.vals)])\n"
        "    def max(self):\n"
        "        return FakeTensor([max(self.vals)])\n"
        "    def item(self):\n"
        "        return self.vals[0]\n"
        "    def view(self, _dtype):\n"
        "        return self\n"
        "    def __getitem__(self, mask):\n"
        "        return FakeTensor([v for v, m in zip(self.vals, mask.vals) if m])\n"
        "fake_torch = types.ModuleType('torch')\n"
        "fake_torch.Tensor = FakeTensor\n"
        "fake_torch.int16 = 'int16'\n"
        "fake_torch.uint8 = 'uint8'\n"
        "fake_torch.equal = lambda a, b: a.vals == b.vals\n"
        "sys.modules['torch'] = fake_torch\n"
        f"spec = importlib.util.spec_from_file_location('engram_validate', {str(VALIDATE_PATH)!r})\n"
        "mod = importlib.util.module_from_spec(spec)\n"
        "spec.loader.exec_module(mod)\n"
        "x = FakeTensor([1.0, 2.0])\n"
        "k = FakeTensor([1.0, 2.0])\n"
        "v = FakeTensor([1.0, 2.0])\n"
        "w = FakeTensor([1.0, 2.0])\n"
        "ok_in = [FakeTensor([1.0, 2.0]) for _ in range(4)]\n"
        "m = FakeTensor([True, False])\n"
        "wm = FakeTensor([True, False])\n"
        "ref = FakeTensor([1.0, 2.0])\n"
        "bad_in = [FakeTensor([9.0, 2.0]), *ok_in[1:]]\n"
        "bad_mask = FakeTensor([False, False])\n"
        "mod.verify_case_result(x, k, v, w, ok_in, m, wm, ref, ref)\n"
        "for label, args in [\n"
        "    ('bad_precision', (x, k, v, w, ok_in, None, None, FakeTensor([10.0, 20.0]), ref)),\n"
        "    ('bad_mask_out', (x, k, v, w, ok_in, m, wm, FakeTensor([1.001, 2.0]), ref)),\n"
        "    ('mutated_mask', (x, k, v, w, ok_in, m, bad_mask, ref, ref)),\n"
        "    ('mutated_input', (x, k, v, w, bad_in, None, None, ref, ref)),\n"
        "]:\n"
        "    try:\n"
        "        mod.verify_case_result(*args)\n"
        "    except RuntimeError:\n"
        "        continue\n"
        "    raise SystemExit(f'expected failure under -O for {label}')\n"
    )
    proc = subprocess.run([sys.executable, "-O", "-c", script], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
