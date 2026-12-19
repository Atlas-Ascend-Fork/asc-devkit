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

import math
import struct
import sys

RELATIVE_TOL = 1e-4
ABSOLUTE_TOL = 1e-5
ERROR_TOL = 1e-4


def read_float(path):
    data = open(path, "rb").read()
    count = len(data) // 4
    return list(struct.unpack("<%df" % count, data))


def verify_result(output, golden):
    out = read_float(output)
    gold = read_float(golden)
    if len(out) != len(gold):
        print("[ERROR] size mismatch: output=%d golden=%d" % (len(out), len(gold)))
        return False
    print("output:", out[:10], out[-10:])
    print("golden:", gold[:10], gold[-10:])
    bad = 0
    for index, (actual, expected) in enumerate(zip(out, gold)):
        if not math.isclose(actual, expected, rel_tol=RELATIVE_TOL, abs_tol=ABSOLUTE_TOL):
            bad += 1
            if bad <= 20:
                print("data index: %06d, expected: %-.9f, actual: %-.9f" % (index, expected, actual))
    error_ratio = bad / len(gold)
    print("error ratio: %.4f, tolerance: %.4f" % (error_ratio, ERROR_TOL))
    return error_ratio <= ERROR_TOL


if __name__ == "__main__":
    try:
        if not verify_result(sys.argv[1], sys.argv[2]):
            raise ValueError("[ERROR] result error")
        print("test pass!")
    except Exception as exc:
        print(exc)
        sys.exit(1)
