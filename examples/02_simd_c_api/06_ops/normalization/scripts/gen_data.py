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
import json
import math
import os
from pathlib import Path

os.environ.setdefault("TORCH_DEVICE_BACKEND_AUTOLOAD", "0")
import numpy as np
import torch


def parse_shape(text):
    parts = text.split(",")
    if not parts or any(not part.isascii() or not part.isdecimal() or int(part) <= 0 for part in parts):
        raise ValueError("Shape must contain positive comma-separated dimensions")
    return tuple(map(int, parts))


def generate(shape, normalized_shape, epsilon, data_dir, pattern="random", seed=2026):
    if not shape or not normalized_shape or any(value <= 0 for value in shape + normalized_shape):
        raise ValueError("Shape must contain positive dimensions")
    normalized_start = -len(normalized_shape)
    if len(normalized_shape) > len(shape) or shape[normalized_start:] != normalized_shape:
        raise ValueError("Normalized shape must match the trailing dimensions of x")
    if (
        not math.isfinite(epsilon)
        or epsilon < np.finfo(np.float32).smallest_subnormal
        or epsilon > np.finfo(np.float32).max
    ):
        raise ValueError("Epsilon must be positive and finite")
    rows = math.prod(shape[:normalized_start])
    length = math.prod(normalized_shape)
    if rows > 2**32 - 1 or length > 9504:
        raise ValueError("Shape exceeds the FP32 Two Pass sample capacity")
    torch.manual_seed(seed)
    x = torch.randn(rows, length, dtype=torch.float32)
    if pattern == "constant":
        x = torch.arange(rows, dtype=torch.float32).remainder(7).sub(3).unsqueeze(1).expand(rows, length).clone()
    elif pattern == "offset":
        x = x * 0.5 + 32.0
    elif pattern == "large":
        x = x * 1e12
    elif pattern == "alternating":
        x = torch.arange(length).remainder(2).float().mul(2).sub(1).expand(rows, length).clone()
    elif pattern != "random":
        raise ValueError("Unknown data pattern")
    gamma = torch.randn(length, dtype=torch.float32) * 0.5 + 1.0
    beta = torch.randn(length, dtype=torch.float32) * 0.25
    wide = x.double()
    mean = wide.mean(dim=1)
    variance = (wide - mean[:, None]).square().mean(dim=1)
    rstd = torch.rsqrt(variance + float(np.float32(epsilon)))
    y = (wide - mean[:, None]) * rstd[:, None] * gamma.double() + beta.double()
    data_dir = Path(data_dir)
    (data_dir / "input").mkdir(parents=True, exist_ok=True)
    (data_dir / "output").mkdir(parents=True, exist_ok=True)
    for name, tensor in (("x", x), ("gamma", gamma), ("beta", beta)):
        tensor.numpy().astype("<f4").tofile(data_dir / "input" / f"{name}.bin")
    for name, tensor in (("y", y), ("mean", mean), ("rstd", rstd)):
        tensor.numpy().astype("<f4").tofile(data_dir / "output" / f"golden_{name}.bin")
    metadata = {
        "shape": shape,
        "normalized_shape": normalized_shape,
        "epsilon": epsilon,
        "pattern": pattern,
        "seed": seed,
        "a": rows,
        "r": length,
        "dtype": "float32",
    }
    (data_dir / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n")
    print(f"Generated FP32 A={rows} R={length} pattern={pattern}: {data_dir}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--shape", default="13,1000", type=parse_shape)
    parser.add_argument("--normalized-shape", default="1000", type=parse_shape)
    parser.add_argument("--epsilon", type=float, default=1e-5)
    parser.add_argument("--pattern", choices=("random", "constant", "offset", "large", "alternating"), default="random")
    parser.add_argument("--seed", type=int, default=2026)
    parser.add_argument("--data-dir", type=Path, default=Path("data"))
    args = parser.parse_args()
    generate(args.shape, args.normalized_shape, args.epsilon, args.data_dir, args.pattern, args.seed)


if __name__ == "__main__":
    main()
