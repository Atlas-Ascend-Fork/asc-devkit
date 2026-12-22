# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

from __future__ import annotations

import csv
import importlib.util
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts/perf_summary.py"
SPEC = importlib.util.spec_from_file_location("perf_summary", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)


class PerfSummaryCacheTest(unittest.TestCase):
    def summary_for(self, fields: list[str], rows: list[list[str]]) -> str:
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            with (directory / "L2Cache.csv").open("w", newline="", encoding="utf-8") as stream:
                writer = csv.writer(stream)
                writer.writerow(fields)
                writer.writerows(rows)
            return MODULE.generate_summary(str(directory), str(directory / "round_001"), str(directory))

    def test_actual_cache_field_names_are_preserved(self) -> None:
        summary = self.summary_for(["read_hits", "read_misses", "hit_ratio"], [["10", "2", "0.5"], ["20", "4", "0.75"]])
        self.assertIn("read_hits: min=10.00, avg=15.00, max=20.00", summary)
        self.assertIn("read_misses: min=2.00, avg=3.00, max=4.00", summary)
        self.assertIn("hit_ratio: min=0.50, avg=0.62, max=0.75", summary)
        self.assertNotIn("%", summary)

    def test_missing_cache_values_are_not_zero_filled(self) -> None:
        summary = self.summary_for(["read_hits", "write_hits"], [["0", "N/A"], ["N/A", "8"], ["nan", "inf"]])
        self.assertIn("read_hits: min=0.00, avg=0.00, max=0.00", summary)
        self.assertIn("write_hits: min=8.00, avg=8.00, max=8.00", summary)

    def test_unavailable_cache_metrics_are_reported(self) -> None:
        for fields, rows in [(["block_id"], [["0"]]), (["read_hits"], [["N/A"]])]:
            with self.subTest(fields=fields):
                summary = self.summary_for(fields, rows)
                self.assertIn("No numeric cache hit/miss metrics available", summary)


if __name__ == "__main__":
    unittest.main()
