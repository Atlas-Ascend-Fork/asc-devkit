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
from pathlib import Path

import numpy as np


M = 30
K = 40
N = 70


def gen_golden_data(scenario_num):
    np.random.seed(9)
    if scenario_num <= 2:
        input_type = np.float16
    elif scenario_num <= 4:
        input_type = np.float32
    else:
        input_type = np.int8

    matrix_a = np.random.uniform(1, 10, (M, K)).astype(input_type)
    matrix_b = np.random.uniform(1, 10, (K, N)).astype(input_type)
    if scenario_num == 5:
        golden = matrix_a.astype(np.int32) @ matrix_b.astype(np.int32)
    else:
        golden = matrix_a.astype(np.float32) @ matrix_b.astype(np.float32)

    if scenario_num in (2, 4):
        matrix_a = matrix_a.T
    if scenario_num == 5:
        matrix_b = matrix_b.T

    Path("input").mkdir(exist_ok=True)
    Path("output").mkdir(exist_ok=True)
    matrix_a.tofile("input/x1_gm.bin")
    matrix_b.tofile("input/x2_gm.bin")
    golden.tofile("output/golden.bin")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("-scenarioNum", dest="scenario_num", type=int, default=4, choices=range(1, 6))
    args = parser.parse_args()
    gen_golden_data(args.scenario_num)
