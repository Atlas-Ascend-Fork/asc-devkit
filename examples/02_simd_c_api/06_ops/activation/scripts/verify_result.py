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

import numpy as np
import torch

from gen_data import parse_shape

ABSOLUTE_TOL = 0.001
RELATIVE_TOL = 0.008


def read_bfloat16(path, elements):
    if path.stat().st_size != elements * 2:
        raise ValueError(f"Wrong BF16 file size: {path}, expected {elements * 2} bytes")
    bits = np.fromfile(path, dtype=np.int16)
    return torch.from_numpy(bits).view(torch.bfloat16).float()


def verify_result(output_path, golden_path, shape):
    elements = math.prod(shape)
    output = read_bfloat16(output_path, elements)
    golden = read_bfloat16(golden_path, elements)
    difference = (output - golden).abs()
    matched = (
        torch.isfinite(output) & torch.isfinite(golden) & (difference <= ABSOLUTE_TOL + RELATIVE_TOL * golden.abs())
    )
    mismatches = torch.nonzero(~matched).flatten()
    for index in mismatches[:10].tolist():
        print(f"Mismatch at {index}: output={output[index].item()} golden={golden[index].item()}")
    print(
        f"Torch golden: elements={elements} mismatches={mismatches.numel()} "
        f"max_error={difference.max().item()} {'PASS' if mismatches.numel() == 0 else 'FAIL'}"
    )
    return mismatches.numel() == 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Verify BF16 activation output against Torch golden")
    parser.add_argument("output", type=Path)
    parser.add_argument("golden", type=Path)
    parser.add_argument("--shape", type=parse_shape, default=parse_shape("32,128"))
    arguments = parser.parse_args()
    raise SystemExit(0 if verify_result(arguments.output, arguments.golden, arguments.shape) else 1)
