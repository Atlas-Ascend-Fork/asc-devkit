# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Check every probability and the normalization of each row."""

import math

import numpy as np

from scenarios import SHAPE, parse_arguments


def read_tensor(path):
    if path.stat().st_size != math.prod(SHAPE) * 4:
        raise ValueError(f"Unexpected FP32 file size: {path}")
    return np.fromfile(path, dtype="<f4").reshape(SHAPE)


def main():
    args = parse_arguments()
    root = args.directory
    if int((root / "metadata.txt").read_text(encoding="utf-8")) != args.scenario:
        raise ValueError("Generated data belongs to a different scenario")
    golden = read_tensor(root / "output/golden.bin")
    result = read_tensor(root / "output/output.bin")
    if not np.isfinite(result).all() or (result < 0).any():
        raise ValueError("Invalid probability")
    np.testing.assert_allclose(result, golden, rtol=1e-5, atol=1e-10, equal_nan=False)
    sums = result.sum(axis=-1, dtype=np.float64)
    np.testing.assert_allclose(sums, 1.0, rtol=0, atol=1e-5)
    print(
        f"Scenario {args.scenario} PASS, max_abs={np.max(np.abs(result - golden)):.3g}, "
        f"max_row_error={np.max(np.abs(sums - 1)):.3g}"
    )


if __name__ == "__main__":
    main()
