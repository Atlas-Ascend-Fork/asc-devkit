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

"""Generate a half vector, reverse element indices, and an independent golden."""

import struct
from pathlib import Path


def main():
    source = b"".join(struct.pack("<e", i - 64) for i in range(128))
    indices = struct.pack("<128H", *range(127, -1, -1))
    golden = b"".join(source[i : i + 2] for i in range(254, -1, -2))
    Path("input").mkdir(exist_ok=True)
    Path("output").mkdir(exist_ok=True)
    Path("input/input_x.bin").write_bytes(source)
    Path("input/input_index.bin").write_bytes(indices)
    Path("output/golden.bin").write_bytes(golden)


if __name__ == "__main__":
    main()
