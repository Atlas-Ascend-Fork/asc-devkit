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

"""Check exact file sizes and every byte of this sample's binary16 result."""

import argparse
import sys
from pathlib import Path


SCENARIO_LENGTHS = {0: 256000, 1: 260096, 2: 256064, 3: 258112}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("golden", type=Path)
    parser.add_argument("-scenarioNum", type=int, choices=SCENARIO_LENGTHS, default=0)
    args = parser.parse_args()
    expected_bytes = 2 * SCENARIO_LENGTHS[args.scenarioNum]
    try:
        output = args.output.read_bytes()
        golden = args.golden.read_bytes()
    except OSError as error:
        print(f"test failed: {error}", file=sys.stderr)
        return 1
    for path, data in ((args.output, output), (args.golden, golden)):
        if len(data) != expected_bytes:
            print(f"test failed: {path}: expected {expected_bytes} bytes, got {len(data)}", file=sys.stderr)
            return 1
    if output != golden:
        print("test failed: output differs from golden", file=sys.stderr)
        return 1
    print("test pass!")
    return 0


if __name__ == "__main__":
    sys.exit(main())
