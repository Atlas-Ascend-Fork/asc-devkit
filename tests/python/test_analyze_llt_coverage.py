# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts/util"))
import analyze_llt_coverage as coverage


class CoverageTest(unittest.TestCase):
    def setUp(self):
        workspace = tempfile.TemporaryDirectory()
        self.addCleanup(workspace.cleanup)
        self.build = Path(workspace.name)
        self.target = self.build / "CMakeFiles/current.dir"
        self.target.mkdir(parents=True)
        (self.target / "flags.make").write_text("-D__NPU_ARCH__=9201")
        (self.target.parent / "TargetDirectories.txt").write_text(f"{self.target}\n")

    def test_inactive_target_is_ignored_and_missing_notes_fail(self):
        stale = self.target.parent / "old.dir"
        stale.mkdir()
        (stale / "flags.make").write_text("-D__NPU_ARCH__=3510")
        reports, missing = coverage.collect(self.build, "gcov")
        self.assertEqual(set(reports), {"9201"})
        self.assertEqual(missing, ["CMakeFiles/current.dir"])

    def test_conflicting_architectures(self):
        (self.target / "flags.make").write_text("-D__NPU_ARCH__=9201 -D__NPU_ARCH__=3510")
        with self.assertRaisesRegex(ValueError, "Conflicting architecture"):
            coverage.collect(self.build, "gcov")

    def test_empty_translation_unit_has_no_execution_record(self):
        (self.target / "empty.gcno").touch()
        with patch.object(coverage.subprocess, "check_output", return_value='{"files": []}'):
            data, missing = coverage.collect(self.build, "gcov")
        self.assertEqual(missing, [])
        self.assertEqual(coverage.summary(data["9201"])["total"], 0)

    def test_line_union_and_missing_execution(self):
        for name in ("a.gcno", "b.gcno", "a.gcda"):
            (self.target / name).touch()
        reports = []
        for count in (0, 1):
            lines = [{"line_number": 1, "count": count}, {"line_number": 2, "count": 0}]
            reports.append(
                json.dumps(
                    {
                        "current_working_directory": str(coverage.ROOT),
                        "files": [
                            {"file": "impl/kernel.h", "lines": lines},
                            {"file": "tests/stub/a.h", "lines": lines},
                        ],
                    }
                )
            )
        with patch.object(coverage.subprocess, "check_output", side_effect=reports):
            data, missing = coverage.collect(self.build, "gcov")
        self.assertEqual(missing, ["CMakeFiles/current.dir/b.gcno"])
        self.assertEqual(
            coverage.summary(data["9201"]), {"hit": 1, "total": 2, "percent": 50, "uncovered": {"impl/kernel.h": [2]}}
        )


if __name__ == "__main__":
    unittest.main()
