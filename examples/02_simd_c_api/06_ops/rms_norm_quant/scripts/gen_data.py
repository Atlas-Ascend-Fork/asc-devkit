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
from pathlib import Path

import numpy as np


def parse_shape(text):
    shape = tuple(int(dim) for dim in text.split(","))
    if not shape or any(dim <= 0 or dim > 0xFFFFFFFF for dim in shape):
        raise ValueError("Shape dimensions must be positive uint32 values")
    return shape


def float_to_half_odd(values):
    values = np.asarray(values, dtype=np.float32)
    with np.errstate(over="ignore", invalid="ignore"):
        nearest = values.astype(np.float16)
    bits = nearest.view(np.uint16).copy()
    finite = np.isfinite(values)
    rounded_away = finite & (np.abs(nearest.astype(np.float32)) > np.abs(values))
    bits[rounded_away] -= np.uint16(1)
    truncated = bits.view(np.float16).astype(np.float32)
    inexact = finite & (truncated != values)
    bits[inexact] |= np.uint16(1)
    return bits.view(np.float16)


def reference(x, gamma, scale, zero_point, epsilon):
    with np.errstate(divide="ignore", invalid="ignore", over="ignore"):
        mean_square = np.mean(x.astype(np.float64) ** 2, axis=1, keepdims=True)
        variance = mean_square.astype(np.float32) + np.float32(epsilon)
        rstd = (1.0 / np.sqrt(variance.astype(np.float64))).astype(np.float32)
        normalized = x.astype(np.float32) * rstd
        normalized = normalized * gamma.astype(np.float32)
        quantized = normalized * np.float32(scale)
        quantized = quantized + np.float32(zero_point)
        half_values = float_to_half_odd(quantized)
        rounded = np.rint(half_values.astype(np.float32))
        # Match dav-3510's default global CAST saturation in this standalone
        # kernel, including finite overflow and +Inf/-Inf/NaN.
        rounded = np.nan_to_num(rounded, nan=0.0, posinf=127.0, neginf=-128.0)
        golden = np.clip(rounded, -128, 127).astype(np.int8)
    return golden, quantized


def generate(
    x_shape, gamma_shape, directory, pattern="random", epsilon=1.0e-6, seed=2026, scale_value=None, zero_value=None
):
    gamma_start = -len(gamma_shape)
    if len(gamma_shape) > len(x_shape) or x_shape[gamma_start:] != gamma_shape:
        raise ValueError("Gamma must match trailing x dimensions")
    r = int(np.prod(gamma_shape, dtype=object))
    a = int(np.prod(x_shape[:gamma_start], dtype=object))
    if r > 16384 or a > 0xFFFFFFFF:
        raise ValueError("Shape exceeds the FullLoad scenario")
    rng = np.random.default_rng(seed)
    x = rng.uniform(-2, 2, size=(a, r)).astype(np.float16)
    gamma = rng.uniform(-3, 3, size=r).astype(np.float16)
    scale = np.float16(2.25)
    zero_point = np.int8(-3)
    if pattern == "zeros":
        x.fill(0)
    elif pattern == "rounding":
        x.fill(1)
        gamma = np.resize(np.array([-2.5, -1.75, -1.5, -0.5, 0.5, 1.5, 1.75, 2.5], dtype=np.float16), r)
        scale = np.float16(1)
        zero_point = np.int8(0)
        epsilon = 0.0
    elif pattern == "overflow":
        x.fill(1)
        gamma = np.resize(np.array([-65504, -200, -129, -128, 127, 128, 200, 65504], dtype=np.float16), r)
        scale = np.float16(1)
        zero_point = np.int8(0)
        epsilon = 0.0
    elif pattern == "special":
        x.fill(1)
        gamma = np.resize(np.array([np.inf, -np.inf, np.nan, 0, -0.0, 1], dtype=np.float16), r)
        scale = np.float16(1)
        zero_point = np.int8(0)
        epsilon = 0.0
    elif pattern == "x_special":
        x.fill(0)
        for row in range(a):
            if row % 4 == 1:
                x[row, 0] = np.inf
            elif row % 4 == 2:
                x[row, 0] = np.nan
            elif row % 4 == 3:
                x[row].fill(-0.0)
        gamma.fill(1)
        scale = np.float16(1)
        zero_point = np.int8(0)
        epsilon = 0.0
    elif pattern != "random":
        raise ValueError("Unknown input pattern")
    if scale_value is not None:
        scale = np.float16(scale_value)
    if zero_value is not None:
        if not -128 <= zero_value <= 127:
            raise ValueError("zeroPoint must fit INT8")
        zero_point = np.int8(zero_value)
    directory = Path(directory)
    input_dir = directory / "input"
    output_dir = directory / "output"
    input_dir.mkdir(parents=True, exist_ok=True)
    output_dir.mkdir(parents=True, exist_ok=True)
    x.tofile(input_dir / "x.bin")
    gamma.tofile(input_dir / "gamma.bin")
    np.array([scale], dtype=np.float16).tofile(input_dir / "scale.bin")
    np.array([zero_point], dtype=np.int8).tofile(input_dir / "zero_point.bin")
    golden, quantized = reference(x, gamma, scale, zero_point, epsilon)
    golden.tofile(output_dir / "golden.bin")
    quantized.tofile(output_dir / "precast.bin")
    metadata = dict(x_shape=x_shape, gamma_shape=gamma_shape, a=a, r=r, epsilon=epsilon, pattern=pattern, seed=seed)
    (directory / "case.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    return metadata


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--x-shape", type=parse_shape, default=(13, 8192))
    parser.add_argument("--gamma-shape", type=parse_shape, default=(8192,))
    parser.add_argument("--directory", default=".")
    parser.add_argument(
        "--pattern", choices=("random", "zeros", "rounding", "overflow", "special", "x_special"), default="random"
    )
    parser.add_argument("--epsilon", type=float, default=1.0e-6)
    parser.add_argument("--seed", type=int, default=2026)
    parser.add_argument("--scale", type=float)
    parser.add_argument("--zero-point", type=int)
    args = parser.parse_args()
    print(
        generate(
            args.x_shape,
            args.gamma_shape,
            args.directory,
            args.pattern,
            args.epsilon,
            args.seed,
            args.scale,
            args.zero_point,
        )
    )
