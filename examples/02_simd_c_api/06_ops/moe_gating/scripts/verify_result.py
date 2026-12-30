#!/usr/bin/env python3
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Check device expert IDs and weights against the CPU full-sort reference."""

import argparse
import math
import struct
from pathlib import Path

EXPERTS, TOP_K = 384, 6


def read(path, count, fmt):
    if path.stat().st_size != count * 4:
        raise ValueError(f"Wrong file size for {path}, expected {count * 4} bytes")
    return struct.unpack(f"<{count}{fmt}", path.read_bytes())


def verify(directory, tokens):
    if not 0 < tokens <= 0xFFFFFFFF:
        raise ValueError("Invalid token count")
    count = tokens * TOP_K
    out = directory / "output"
    ids = read(out / "indices.bin", count, "i")
    golden_ids = read(out / "golden_indices.bin", count, "i")
    weights = read(out / "weights.bin", count, "f")
    golden_weights = read(out / "golden_weights.bin", count, "f")
    for i, (idx, weight) in enumerate(zip(ids, weights)):
        row, slot = divmod(i, TOP_K)
        row_start = i - slot
        if idx != golden_ids[i] or not 0 <= idx < EXPERTS or idx in ids[row_start:i]:
            raise ValueError(f"row={row} slot={slot} id={idx} expected={golden_ids[i]}")
        ref = golden_weights[i]
        if not math.isfinite(weight) or not math.isfinite(ref) or abs(weight - ref) > 1e-6 + 1e-5 * abs(ref):
            raise ValueError(f"row={row} slot={slot} weight={weight} expected={ref}")
    print(f"PASS: {tokens} rows, {count} device IDs and weights")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("--tokens", type=int, required=True)
    args = parser.parse_args()
    verify(args.directory, args.tokens)
