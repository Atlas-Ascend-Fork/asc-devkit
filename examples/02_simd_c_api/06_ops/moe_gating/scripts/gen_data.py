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

"""Generate FP32 inputs and an independent stable full-sort reference."""

import argparse
import math
import random
import struct
from pathlib import Path

EXPERTS, TOP_K = 384, 6
FLOAT = struct.Struct("<f")


def fp32(value):
    return FLOAT.unpack(FLOAT.pack(value))[0]


def generate(tokens, directory, seed, pattern):
    if not 0 < tokens <= 0xFFFFFFFF:
        raise ValueError("Invalid token count")
    inputs, outputs = directory / "input", directory / "output"
    inputs.mkdir(parents=True, exist_ok=True)
    outputs.mkdir(parents=True, exist_ok=True)
    for name in ("weights.bin", "indices.bin"):
        if (outputs / name).exists():
            raise FileExistsError("Use a fresh directory to avoid stale device results")
    rng = random.Random(seed)
    bias = [0.0] * EXPERTS
    if pattern == "random":
        bias = [rng.randint(-2, 2) / 8 for _ in bias]
    elif pattern == "bias":
        bias[-TOP_K:] = range(1, TOP_K + 1)
    (inputs / "bias.bin").write_bytes(struct.pack("<384f", *bias))
    with (inputs / "logits.bin").open("wb") as logits, (outputs / "golden_weights.bin").open("wb") as weights, (
        outputs / "golden_indices.bin"
    ).open("wb") as indices:
        for _ in range(tokens):
            row = [rng.randint(-256, 256) / 16 for _ in bias] if pattern == "random" else [0.0] * EXPERTS
            logits.write(struct.pack("<384f", *row))
            raw = [math.sqrt(max(x, 0.0) + math.log1p(math.exp(-abs(x)))) for x in row]
            ranks = [fp32(fp32(x) + b) for x, b in zip(raw, bias)]
            order = sorted(range(EXPERTS), key=lambda i: -ranks[i])[:TOP_K]
            total = sum(raw[i] for i in order) + 1e-20
            indices.write(struct.pack("<6i", *order))
            weights.write(struct.pack("<6f", *(1.5 * raw[i] / total for i in order)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tokens", type=int, default=17)
    parser.add_argument("--directory", type=Path, required=True)
    parser.add_argument("--seed", type=int, default=9201)
    parser.add_argument("--pattern", choices=("random", "ties", "bias"), default="random")
    args = parser.parse_args()
    generate(args.tokens, args.directory, args.seed, args.pattern)
