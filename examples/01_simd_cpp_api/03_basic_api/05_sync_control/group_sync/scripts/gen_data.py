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
import numpy as np


BLOCK_COUNT = 8
GROUP_SIZE = 4
TILE_LENGTH = 1024
VECTOR_INCREMENT = 1


def gen_golden_data():
    block_values = np.arange(BLOCK_COUNT, dtype=np.int32)
    input_x = np.repeat(block_values, TILE_LENGTH)
    work = np.zeros(BLOCK_COUNT * TILE_LENGTH, dtype=np.int32)
    vector_result = input_x + VECTOR_INCREMENT
    golden = np.empty(BLOCK_COUNT, dtype=np.int32)

    for group_start in range(0, BLOCK_COUNT, GROUP_SIZE):
        data_start = group_start * TILE_LENGTH
        data_end = (group_start + GROUP_SIZE) * TILE_LENGTH
        group_sum = np.sum(vector_result[data_start:data_end], dtype=np.int32)
        golden[group_start:group_start + GROUP_SIZE] = group_sum  # fmt: skip

    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)
    input_x.tofile("./input/input_x.bin")
    work.tofile("./input/input_work.bin")
    golden.tofile("./output/golden.bin")


if __name__ == "__main__":
    gen_golden_data()
