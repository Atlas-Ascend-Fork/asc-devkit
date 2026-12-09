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
import json
from pathlib import Path

import numpy as np


def verify(data_dir):
    data_dir = Path(data_dir)
    metadata = json.loads((data_dir / "metadata.json").read_text())
    for name, count in (("y", metadata["a"] * metadata["r"]), ("mean", metadata["a"]), ("rstd", metadata["a"])):
        actual = np.fromfile(data_dir / "output" / f"{name}.bin", dtype="<f4")
        golden = np.fromfile(data_dir / "output" / f"golden_{name}.bin", dtype="<f4")
        if actual.size != count or golden.size != count:
            raise AssertionError(f"{name}: wrong output size")
        if not np.isfinite(actual).all() or not np.isfinite(golden).all():
            raise AssertionError(f"{name}: non-finite values")
        atol, rtol = (2e-5, 2e-5) if name == "mean" else (1e-4, 1e-4)
        difference = np.abs(actual.astype(np.float64) - golden.astype(np.float64))
        tolerance = atol + rtol * np.abs(golden.astype(np.float64))
        if name == "y":
            mean = np.fromfile(data_dir / "output/golden_mean.bin", dtype="<f4")
            rstd = np.fromfile(data_dir / "output/golden_rstd.bin", dtype="<f4")
            gamma = np.fromfile(data_dir / "input/gamma.bin", dtype="<f4")
            if mean.size != metadata["a"] or rstd.size != metadata["a"] or gamma.size != metadata["r"]:
                raise AssertionError("Wrong reference statistics or gamma size")
            mean_ulp = np.abs(np.spacing(np.abs(mean))).astype(np.float64)
            conditioning = (
                2
                * mean_ulp[:, None]
                * np.abs(rstd.astype(np.float64))[:, None]
                * np.abs(gamma.astype(np.float64))[None, :]
            )
            tolerance += conditioning.reshape(-1)
        accepted = difference <= tolerance
        if not accepted.all():
            index = int(np.flatnonzero(~accepted)[0])
            raise AssertionError(
                f"{name}[{index}] actual={actual[index]} golden={golden[index]} error={difference[index]}"
            )
        print(f"{name}: count={count} max_abs_error={difference.max():.8g} [PASS]")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("data_dir", type=Path, nargs="?", default=Path("data"))
    verify(parser.parse_args().data_dir)
