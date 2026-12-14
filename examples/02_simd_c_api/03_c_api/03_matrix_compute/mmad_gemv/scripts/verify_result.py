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


# for float32
RELATIVE_TOL = 1e-6
ABSOLUTE_TOL = 1e-9
ERROR_TOL = 1e-4


def verify_result(output, golden):
    expected_size = 32
    output = np.fromfile(output, dtype=np.float32)
    golden = np.fromfile(golden, dtype=np.float32)
    if output.size != expected_size or golden.size != expected_size:
        raise ValueError(
            f"Invalid data size: expected {expected_size} values, got output={output.size}, golden={golden.size}"
        )
    if not np.isfinite(output).all() or not np.isfinite(golden).all():
        raise ValueError("Output and reference must contain only finite values")

    matches = np.isclose(output, golden, rtol=RELATIVE_TOL, atol=ABSOLUTE_TOL)
    different_indices = np.flatnonzero(~matches)
    for index in different_indices[:100]:
        print(f"data index: {index:06d}, expected: {golden[index]:.9f}, actual: {output[index]:.9f}")
    error_ratio = different_indices.size / expected_size
    print("error ratio: %.4f, tolerance: %.4f" % (error_ratio, ERROR_TOL))
    return error_ratio <= ERROR_TOL


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=str)
    parser.add_argument("golden", type=str)
    args = parser.parse_args()
    try:
        res = verify_result(args.output, args.golden)
        if not res:
            raise ValueError("[ERROR] result error")
        else:
            print("test pass!")
    except Exception as e:
        print(e)
        sys.exit(1)
