#!/usr/bin/python3
# coding=utf-8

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
import sys

import numpy as np


def verify_result(scenario_num, output_path, golden_path):
    output_type = np.int32 if scenario_num == 5 else np.float32
    output = np.fromfile(output_path, dtype=output_type)
    golden = np.fromfile(golden_path, dtype=output_type)
    expected_size = 30 * 70
    if output.size != expected_size or golden.size != expected_size:
        raise ValueError(
            f"Invalid data size: expected {expected_size} values, got output={output.size}, golden={golden.size}"
        )
    if not np.isfinite(output).all() or not np.isfinite(golden).all():
        raise ValueError("Output and reference must contain only finite values")

    if scenario_num == 5:
        matches = output == golden
    else:
        matches = np.isclose(output, golden, rtol=1e-6, atol=1e-9)

    different_indices = np.flatnonzero(~matches)
    for index in different_indices[:100]:
        print(f"data index: {index:06d}, expected: {golden[index]}, actual: {output[index]}")
    return different_indices.size / golden.size <= 1e-4


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("-scenarioNum", dest="scenario_num", type=int, default=4, choices=range(1, 6))
    parser.add_argument("output")
    parser.add_argument("golden")
    args = parser.parse_args()
    try:
        if not verify_result(args.scenario_num, args.output, args.golden):
            raise ValueError("result error")
    except (OSError, ValueError) as error:
        print(f"[ERROR] {error}", file=sys.stderr)
        sys.exit(1)
    print("test pass!")
