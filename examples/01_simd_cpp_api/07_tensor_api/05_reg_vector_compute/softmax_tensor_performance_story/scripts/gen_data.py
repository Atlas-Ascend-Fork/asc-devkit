# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Generate identical FP32 inputs and a float64 Softmax reference for all scenarios."""

import numpy as np

from scenarios import SEED, SHAPE, parse_arguments


def main():
    args = parse_arguments()
    root = args.directory
    (root / "input").mkdir(parents=True, exist_ok=True)
    (root / "output").mkdir(parents=True, exist_ok=True)
    (root / "output/output.bin").unlink(missing_ok=True)
    x = np.random.RandomState(SEED).uniform(-3, 3, SHAPE).astype("<f4")
    x.tofile(root / "input/input.bin")
    values = x.astype(np.float64)
    exp = np.exp(values - values.max(axis=-1, keepdims=True))
    golden = exp / exp.sum(axis=-1, keepdims=True)
    golden.astype("<f4").tofile(root / "output/golden.bin")
    (root / "metadata.txt").write_text(f"{args.scenario}\n", encoding="utf-8")
    print(f"Scenario {args.scenario}, shape={SHAPE}, seed={SEED}")


if __name__ == "__main__":
    main()
