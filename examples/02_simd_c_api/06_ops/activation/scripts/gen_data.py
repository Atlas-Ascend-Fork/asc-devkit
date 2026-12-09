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

import argparse
import math
import os
from pathlib import Path

os.environ.setdefault("TORCH_DEVICE_BACKEND_AUTOLOAD", "0")

import torch


def parse_shape(text):
    dimensions = text.split(",")
    if not 1 <= len(dimensions) <= 4 or any(not value.isascii() or not value.isdigit() for value in dimensions):
        raise argparse.ArgumentTypeError("Shape must contain 1..4 positive comma-separated integers")
    shape = tuple(int(value) for value in dimensions)
    if any(value <= 0 for value in shape) or math.prod(shape) > 2147483647:
        raise argparse.ArgumentTypeError("Shape product must be in [1, INT32_MAX]")
    return shape


def activation_golden(gate, up, activation):
    value = gate.float()
    if activation in ("gelu", "geglu"):
        scaled = (value * 0.7071067811865476).bfloat16().double()
        erf_value = torch.erf(scaled).float().bfloat16().float()
        result = (value * 0.5) * (erf_value + 1.0)
    else:
        sigmoid = torch.sigmoid(value.double()).float().bfloat16().float()
        result = value * sigmoid
    if activation in ("swiglu", "geglu"):
        result = result * up.float()
    return result.bfloat16()


def save_bfloat16(path, tensor):
    tensor.contiguous().view(torch.int16).numpy().tofile(path)


def gen_golden_data(activation, shape, data_dir, seed):
    data_dir = Path(data_dir)
    input_dir = data_dir / "input"
    output_dir = data_dir / "output"
    input_dir.mkdir(parents=True, exist_ok=True)
    output_dir.mkdir(parents=True, exist_ok=True)
    generator = torch.Generator(device="cpu").manual_seed(seed)
    count = math.prod(shape)
    gate = (torch.rand(count, generator=generator) * 32.0 - 16.0).bfloat16()
    up = (torch.rand(count, generator=generator) * 8.0 - 4.0).bfloat16()
    indices = torch.arange(count)
    gate[indices % 7 == 0] *= 0.00001
    boundaries = torch.tensor(
        [0.0, -0.0, -16.0, 16.0, -1.421875, -1.4140625, 1.4140625, 1.421875, -0.00390625, 0.00390625],
        dtype=torch.bfloat16,
    )
    copied = min(count, boundaries.numel())
    gate[:copied] = boundaries[:copied]
    gate = gate.reshape(shape)
    up = up.reshape(shape)
    golden = activation_golden(gate, up, activation)
    save_bfloat16(input_dir / "gate.bin", gate)
    save_bfloat16(input_dir / "up.bin", up)
    save_bfloat16(output_dir / "golden.bin", golden)
    print(f"Generated {activation} shape={shape} dtype=bfloat16 seed={seed} in {data_dir}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate BF16 activation inputs and Torch golden data")
    parser.add_argument("--activation", choices=["silu", "gelu", "swiglu", "geglu"], default="silu")
    parser.add_argument("--shape", type=parse_shape, default=parse_shape("32,128"))
    parser.add_argument("--data-dir", type=Path, default=Path("."))
    parser.add_argument("--seed", type=int, default=20261026)
    arguments = parser.parse_args()
    gen_golden_data(arguments.activation, arguments.shape, arguments.data_dir, arguments.seed)
