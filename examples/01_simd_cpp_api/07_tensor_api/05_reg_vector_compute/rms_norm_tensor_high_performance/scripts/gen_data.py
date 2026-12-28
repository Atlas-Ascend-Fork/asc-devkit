#!/usr/bin/env python
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

from pathlib import Path

import numpy as np


def gen_data():
    rows, cols = 4096, 8192
    Path("input").mkdir(exist_ok=True)
    Path("output").mkdir(exist_ok=True)
    rng = np.random.RandomState(123)
    x = rng.uniform(-100, 100, (rows, cols)).astype(np.float16)
    gamma = rng.uniform(-100, 100, cols).astype(np.float16)
    x.tofile("input/x.bin")
    gamma.tofile("input/gamma.bin")

    x = x.astype(np.float32)
    variance = np.mean(np.power(x, 2), axis=-1, keepdims=True)
    result = x * (1 / np.sqrt(variance + 1e-6)) * gamma.astype(np.float32)
    result.astype(np.float16).tofile("output/golden.bin")


if __name__ == "__main__":
    gen_data()
