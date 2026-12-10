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

"""Generate deterministic inputs and independent golden output for two scenarios."""

import argparse
from pathlib import Path

import numpy as np


def generate(scenario_num):
    if scenario_num == 1:
        source = np.asarray([(i * 37 % 1021) - 510 for i in range(1024)], dtype="<f4")
        golden = bytearray(4096)
        golden[4 : 129 * 4] = source[1:129].tobytes()
    elif scenario_num == 2:
        source = np.asarray([(i * 137 + 29) % 65536 for i in range(14 * 255)], dtype="<u2")
        rows = source.reshape(14, 255)
        result = np.asarray(
            [max(row[start : min(start + 16, 255)]) for row in rows for start in range(0, 255, 16)], dtype="<u2"
        )
        golden = result.tobytes()
    else:
        raise ValueError("scenario number must be 1 or 2")
    return source.tobytes(), bytes(golden)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("-scenarioNum", type=int, choices=[1, 2], default=1)
    args = parser.parse_args()
    source, golden = generate(args.scenarioNum)
    Path("input").mkdir(exist_ok=True)
    Path("output").mkdir(exist_ok=True)
    Path("input/input_x.bin").write_bytes(source)
    Path("output/golden.bin").write_bytes(golden)


if __name__ == "__main__":
    main()
