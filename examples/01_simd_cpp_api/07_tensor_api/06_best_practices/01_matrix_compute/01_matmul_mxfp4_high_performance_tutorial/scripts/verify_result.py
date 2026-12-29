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


import os
import sys
import numpy as np
import ml_dtypes

bfloat16 = ml_dtypes.bfloat16

SCENARIO_SHAPES = {
    0: (8448, 12288),
    1: (8448, 12288),
    2: (8192, 1024),
    3: (8448, 4096),
    4: (8448, 4096),
    5: (256, 256),
    6: (128, 4096),
    7: (128, 81920),
}

RELATIVE_TOL = 1e-3
ABSOLUTE_TOL = 1e-3
ERROR_TOL = 1e-3


def verify_result(output, golden, m, n):
    expected = int(m) * int(n) * 2
    for path in (output, golden):
        actual = os.path.getsize(path)
        if actual != expected:
            raise ValueError("%s is %d bytes but m*n*2 is %d bytes" % (path, actual, expected))
    output = np.fromfile(output, dtype=bfloat16).reshape(-1)
    golden = np.fromfile(golden, dtype=bfloat16).reshape(-1)

    # Get total number of elements compared
    total_elements = golden.size

    if not np.isfinite(output.astype(np.float32)).all():
        raise ValueError("output contains NaN or Inf")

    different_element_results = np.isclose(
        output.astype(np.float32), golden.astype(np.float32), rtol=RELATIVE_TOL, atol=ABSOLUTE_TOL, equal_nan=True
    )
    different_element_indexes = np.where(~different_element_results)[0]

    # Get total number of errors
    error_count = different_element_indexes.size

    # Print total comparison count and error count
    print(f"Total elements compared: {total_elements}")
    print(f"Total error elements: {error_count}")

    for index in range(len(different_element_indexes)):
        real_index = different_element_indexes[index]
        golden_data = float(golden[real_index])
        output_data = float(output[real_index])
        denom = abs(golden_data) if abs(golden_data) > 1e-12 else 1.0
        print(
            "data index: %06d, expected: %-.9f, actual: %-.9f, rdiff: %-.6f"
            % (real_index, golden_data, output_data, abs(output_data - golden_data) / denom)
        )
        if index == 100:
            break

    error_ratio = float(different_element_indexes.size) / golden.size
    print("error ratio: %.4f, tolerance: %.4f" % (error_ratio, ERROR_TOL))
    return error_ratio <= ERROR_TOL


if __name__ == "__main__":
    try:
        scenario = os.environ.get("SCENARIO_NUM")
        if len(sys.argv) == 3 and scenario is not None:
            # Same style as the build: export SCENARIO_NUM once, scripts follow it.
            m, n = SCENARIO_SHAPES[int(scenario)]
            res = verify_result(sys.argv[1], sys.argv[2], m, n)
        elif len(sys.argv) == 5:
            res = verify_result(sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4])
        else:
            print(
                "Usage: SCENARIO_NUM=N python3 scripts/verify_result.py output.bin golden.bin | "
                "python3 scripts/verify_result.py output.bin golden.bin m n",
                file=sys.stderr,
            )
            sys.exit(1)
        if not res:
            raise ValueError("[ERROR] result error")
        else:
            print("test pass!")
    except Exception as e:
        print(e)
        sys.exit(1)
