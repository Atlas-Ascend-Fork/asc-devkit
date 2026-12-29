#!/usr/bin/python3
# coding=utf-8

# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Generate MxFP4 matmul inputs and a float64 golden for a user supplied shape.

Usage: python3 scripts/gen_data.py m k n

A is stored as [m, k_pad] packed FP4 (low nibble first), B as [n, k_pad] packed
FP4, and the scale matrices as E8M0 bytes covering 32 K elements each. K is
padded with zero so that every MMAD sees an aligned K; the padded values never
contribute to the golden.
"""

import os
import sys

import numpy as np
import en_dtypes
import ml_dtypes

SCENARIO_SHAPES = {
    0: (8448, 4096, 12288),
    1: (8448, 4096, 12288),
    2: (8192, 1024, 1024),
    3: (8448, 4096, 4096),
    4: (8448, 4096, 4096),
    5: (256, 4096, 256),
    6: (128, 8192, 4096),
    7: (128, 4096, 81920),
}

MX_K_ALIGN = 64  # K must be padded to 64 for MX MMAD
SCALE_GROUP_K = 32  # one E8M0 scale covers 32 K elements
GOLDEN_K_BLOCK = 512  # golden is accumulated in K blocks to bound host memory


def pack_two_fp4(matrix):
    """Pack consecutive K elements into one byte: low nibble = element 0."""
    rows, cols = matrix.shape
    packed = matrix.reshape(rows, cols // 2, 2).copy()
    low = packed[:, :, 0].copy().view(np.uint8)
    high = packed[:, :, 1].copy().view(np.uint8)
    combined = (low & 0x0F) | ((high & 0x0F) << 4)
    return combined.reshape(rows, cols // 2)


def check_en_dtypes():
    codes = np.arange(16, dtype=np.uint8)
    values = codes.view(en_dtypes.float4_e1m2)
    expect = np.array(
        [0.0, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 1.75, -0.0, -0.25, -0.5, -0.75, -1.0, -1.25, -1.5, -1.75],
        dtype=np.float32,
    )
    assert np.array_equal(values.astype(np.float32), expect), "unexpected en_dtypes FP4 encoding"


def main():
    scenario = os.environ.get("SCENARIO_NUM")
    if len(sys.argv) == 1 and scenario is not None:
        # Same style as the build: export SCENARIO_NUM once, scripts follow it.
        m, k, n = SCENARIO_SHAPES[int(scenario)]
    elif len(sys.argv) == 3 and sys.argv[1] == "--scenario":
        scenario = int(sys.argv[2])
        if scenario not in SCENARIO_SHAPES:
            print("scenario must be in [0, 7]", file=sys.stderr)
            sys.exit(1)
        m, k, n = SCENARIO_SHAPES[scenario]
    elif len(sys.argv) == 4:
        m, k, n = (int(x) for x in sys.argv[1:])
    else:
        print(
            "Usage: SCENARIO_NUM=N python3 scripts/gen_data.py | python3 scripts/gen_data.py --scenario N | m k n",
            file=sys.stderr,
        )
        sys.exit(1)
    if m <= 0 or k <= 0 or n <= 0:
        print("m, k and n must be positive integers", file=sys.stderr)
        sys.exit(1)
    k_pad = (k + MX_K_ALIGN - 1) // MX_K_ALIGN * MX_K_ALIGN
    scale_k = k_pad // SCALE_GROUP_K
    check_en_dtypes()

    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)

    rng = np.random.default_rng(42)
    x1_gm = rng.integers(0, 16, [m, k_pad]).astype(np.uint8)
    x2_gm = rng.integers(0, 16, [n, k_pad]).astype(np.uint8)
    # ScaleA is [m, scale_k] row-major; ScaleB is [n, scale_k] row-major so
    # that it matches the device-side scaleb_dn layout consumed by GM->L1.
    x1_scale = rng.integers(127, 130, [m, scale_k]).astype(np.uint8)
    x2_scale = rng.integers(127, 130, [n, scale_k]).astype(np.uint8)

    if k_pad > k:
        # Zero data padding keeps padded lanes inert. Scales of fully padded
        # groups are set to 1.0; the partially used group keeps its real scale.
        valid_scale = (k + SCALE_GROUP_K - 1) // SCALE_GROUP_K
        x1_gm[:, k:] = 0
        x2_gm[:, k:] = 0
        x1_scale[:, valid_scale:] = 127
        x2_scale[:, valid_scale:] = 127

    print("Generating m=%d k=%d n=%d k_pad=%d scale_k=%d" % (m, k, n, k_pad, scale_k), flush=True)

    a_pack = pack_two_fp4(x1_gm.view(en_dtypes.float4_e1m2))
    b_pack = pack_two_fp4(x2_gm.view(en_dtypes.float4_e1m2))

    a_pack.tofile("./input/x1_gm.bin")
    b_pack.tofile("./input/x2_gm.bin")
    x1_scale.tofile("./input/x1_scale_gm.bin")
    # The device reads ScaleB with the scaleb_dn layout: n-major, then scale_k.
    x2_scale.tofile("./input/x2_scale_gm.bin")

    golden = np.zeros([m, n], dtype=np.float64)
    for k0 in range(0, k_pad, GOLDEN_K_BLOCK):
        k1 = min(k0 + GOLDEN_K_BLOCK, k_pad)
        a_blk = x1_gm[:, k0:k1].view(en_dtypes.float4_e1m2).astype(np.float64)
        b_blk = x2_gm[:, k0:k1].view(en_dtypes.float4_e1m2).astype(np.float64)
        s0, s1 = k0 // SCALE_GROUP_K, k1 // SCALE_GROUP_K
        a_blk = a_blk * np.exp2(np.repeat(x1_scale[:, s0:s1], SCALE_GROUP_K, axis=1).astype(np.float64) - 127.0)
        b_blk = b_blk * np.exp2(np.repeat(x2_scale[:, s0:s1], SCALE_GROUP_K, axis=1).astype(np.float64) - 127.0)
        golden += a_blk @ b_blk.T
    golden.astype(ml_dtypes.bfloat16).tofile("./output/golden.bin")

    print("golden: m=%d n=%d, written to ./output/golden.bin" % (m, n))


if __name__ == "__main__":
    main()
