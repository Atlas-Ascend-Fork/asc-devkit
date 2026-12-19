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
import os
import random
import struct

TOTAL_M = 256
TOTAL_N = 32
COEFF_TANH_CUBIC = 0.044715
CHECK_INPUTS = [-3.0, -2.0, -1.0, 0.0, 1.0, 2.0, 3.0]


def gen_golden_data_simple():
    random.seed(0)
    total = TOTAL_M * TOTAL_N
    input_x = [random.uniform(-10.0, 10.0) for _ in range(total)]
    input_x[: len(CHECK_INPUTS)] = CHECK_INPUTS
    golden = []
    for x in input_x:
        tanh_arg = math.sqrt(2.0 / math.pi) * (x + COEFF_TANH_CUBIC * x**3)
        golden.append(0.5 * x * (1.0 + math.tanh(tanh_arg)))
    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)
    with open("./input/input_x.bin", "wb") as f:
        f.write(struct.pack("<%df" % total, *input_x))
    with open("./output/golden.bin", "wb") as f:
        f.write(struct.pack("<%df" % total, *golden))


if __name__ == "__main__":
    gen_golden_data_simple()
