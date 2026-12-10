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

"""Generate reproducible little-endian binary16 inputs and exact Add results."""

import argparse
import random
import struct
from pathlib import Path


SCENARIO_LENGTHS = {0: 256000, 1: 260096, 2: 256064, 3: 258112}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-scenarioNum", type=int, choices=SCENARIO_LENGTHS, default=0)
    scenario = parser.parse_args().scenarioNum
    rng = random.Random(20261203 + scenario)
    input_x, input_y, golden = bytearray(), bytearray(), bytearray()
    for _ in range(SCENARIO_LENGTHS[scenario]):
        x = rng.randint(-512, 512)
        y = rng.randint(-512, 512)
        input_x.extend(struct.pack("<e", x))
        input_y.extend(struct.pack("<e", y))
        golden.extend(struct.pack("<e", x + y))
    Path("input").mkdir(exist_ok=True)
    Path("output").mkdir(exist_ok=True)
    Path("input/input_x.bin").write_bytes(input_x)
    Path("input/input_y.bin").write_bytes(input_y)
    Path("output/golden.bin").write_bytes(golden)


if __name__ == "__main__":
    main()
