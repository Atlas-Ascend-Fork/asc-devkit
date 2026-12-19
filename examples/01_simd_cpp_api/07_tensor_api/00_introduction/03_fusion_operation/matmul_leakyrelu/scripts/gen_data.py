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
import random
import struct

M, N, K = 512, 128, 128


def pack_half(value):
    return struct.pack("<e", value)


def write_half_matrix(path, rows):
    with open(path, "wb") as f:
        for row in rows:
            f.write(b"".join(pack_half(v) for v in row))


def gen_golden_data():
    random.seed(0)
    x1 = [[random.randint(-10, 9) for _ in range(K)] for _ in range(M)]
    x2 = [[random.randint(-10, 9) for _ in range(N)] for _ in range(K)]
    golden = [[0.0] * N for _ in range(M)]
    for i in range(M):
        for kk in range(K):
            a = x1[i][kk]
            if a == 0:
                continue
            row2 = x2[kk]
            gi = golden[i]
            for j in range(N):
                gi[j] += a * row2[j]
    for i in range(M):
        for j in range(N):
            if golden[i][j] < 0:
                golden[i][j] *= 0.001
    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)
    write_half_matrix("./input/x1_gm.bin", x1)
    write_half_matrix("./input/x2_gm.bin", x2)
    write_half_matrix("./output/golden.bin", golden)


if __name__ == "__main__":
    gen_golden_data()
