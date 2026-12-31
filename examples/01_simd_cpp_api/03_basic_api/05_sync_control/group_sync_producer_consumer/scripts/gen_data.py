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


PRODUCER_COUNT = 5
CONSUMER_COUNT = 3
TILE_LENGTH = 8
PRODUCED_LENGTH = PRODUCER_COUNT * TILE_LENGTH
CONSUMED_LENGTH = CONSUMER_COUNT * PRODUCED_LENGTH
BUFFER_SIZE = 2 * PRODUCED_LENGTH + (PRODUCER_COUNT + 1) * CONSUMED_LENGTH
DATA_BASE = 100


def gen_golden_data():
    input_data = np.zeros(BUFFER_SIZE, dtype=np.int32)
    input_data[:PRODUCED_LENGTH] = np.arange(DATA_BASE, DATA_BASE + PRODUCED_LENGTH, dtype=np.int32)
    golden = np.tile(input_data[:PRODUCED_LENGTH], CONSUMER_COUNT * (PRODUCER_COUNT + 1))

    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)
    input_data.tofile("./input/input_x.bin")
    golden.tofile("./output/golden.bin")


if __name__ == "__main__":
    gen_golden_data()
