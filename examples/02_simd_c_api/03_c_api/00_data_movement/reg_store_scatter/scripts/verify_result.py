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

import argparse
import os
import sys


EXPECTED_BYTES = 256


def _read_exact(path: str, label: str) -> bytes:
    if not os.path.exists(path):
        raise FileNotFoundError("missing %s: %s" % (label, path))
    with open(path, "rb") as file:
        data = file.read()
    if len(data) == 0:
        raise ValueError("empty %s: %s" % (label, path))
    if len(data) != EXPECTED_BYTES:
        raise ValueError("%s must be exactly %d bytes (got %d)" % (label, EXPECTED_BYTES, len(data)))
    return data


def verify_result(output_path: str, golden_path: str) -> bool:
    output = _read_exact(output_path, "output")
    golden = _read_exact(golden_path, "golden")
    mismatches = [index for index, (actual, expected) in enumerate(zip(output, golden)) if actual != expected]
    if not mismatches:
        return True

    print("mismatched bytes: %d" % len(mismatches))
    for index in mismatches[:101]:
        print("byte index: %06d, expected: %d, actual: %d" % (index, golden[index], output[index]))
    return False


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Compare all 256 output bytes.")
    parser.add_argument("output_path")
    parser.add_argument("golden_path")
    args = parser.parse_args()
    try:
        if not verify_result(args.output_path, args.golden_path):
            raise ValueError("[ERROR] result error")
        print("test pass!")
    except (IndexError, OSError, ValueError) as error:
        print(error)
        sys.exit(1)
