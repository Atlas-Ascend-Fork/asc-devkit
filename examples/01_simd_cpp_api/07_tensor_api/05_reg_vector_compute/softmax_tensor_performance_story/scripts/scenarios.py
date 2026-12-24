# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Shared FP32 input and output format for the seven optimization scenarios."""

import argparse
import os
from pathlib import Path

SHAPE = (256, 2048)
SEED = 42


def parse_arguments():
    parser = argparse.ArgumentParser()
    parser.add_argument("--scenario", type=int, choices=range(1, 8), default=os.environ.get("SCENARIO_NUM", "1"))
    parser.add_argument("--directory", type=Path, default=Path("."))
    args = parser.parse_args()
    if args.scenario not in range(1, 8):
        parser.error("SCENARIO_NUM must be in [1, 7]")
    return args
