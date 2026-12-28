#!/usr/bin/env python
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import argparse
from pathlib import Path

import numpy as np


def verify_result(output, golden):
    size = 4096 * 8192 * np.dtype(np.float16).itemsize
    if golden.stat().st_size != size or output.stat().st_size != size:
        print(f"Expected {size} bytes in each FP16 file")
        return False

    actual = np.memmap(output, dtype=np.float16, mode="r")
    expected = np.memmap(golden, dtype=np.float16, mode="r")
    total = maximum = 0.0
    count = 0
    chunk = 1024 * 1024
    for start in range(0, actual.size, chunk):
        window = slice(start, start + chunk)
        a = actual[window].astype(np.float32)
        b = expected[window].astype(np.float32)
        finite = np.isfinite(a) & np.isfinite(b)
        if not np.all(finite | (a == b) | (np.isnan(a) & np.isnan(b))):
            print("NaN or infinity mismatch")
            return False
        if finite.any():
            error = np.abs(a[finite] - b[finite]) / (np.abs(b[finite]).astype(np.float64) + 1e-7)
            total += error.sum()
            maximum = max(maximum, error.max())
            count += error.size

    mean = total / max(count, 1)
    print(f"MERE={mean:.8g}, MARE={maximum:.8g}")
    return mean < 1 / 1024 and maximum < 10 / 1024


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Compare RMSNorm float16 output")
    parser.add_argument("output", type=Path)
    parser.add_argument("golden", type=Path)
    args = parser.parse_args()
    passed = verify_result(args.output, args.golden)
    print("test pass" if passed else "test failed")
    raise SystemExit(0 if passed else 1)
