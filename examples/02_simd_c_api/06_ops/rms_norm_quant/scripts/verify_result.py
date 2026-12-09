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

from gen_data import float_to_half_odd


def verify(directory):
    directory = Path(directory)
    metadata = json.loads((directory / "case.json").read_text(encoding="utf-8"))
    count = metadata["a"] * metadata["r"]
    output_dir = directory / "output"
    for name, size in (("y.bin", count), ("golden.bin", count), ("precast.bin", count * 4)):
        if (output_dir / name).stat().st_size != size:
            raise AssertionError(f"Wrong file length: {name}")
    actual = np.fromfile(output_dir / "y.bin", dtype=np.int8)
    golden = np.fromfile(output_dir / "golden.bin", dtype=np.int8)
    precast = np.fromfile(output_dir / "precast.bin", dtype=np.float32)
    mismatch = actual != golden
    allowed = np.zeros(count, dtype=bool)
    if metadata["pattern"] == "random" and np.any(mismatch):
        selected = precast[mismatch]
        radius = np.maximum(np.abs(selected), 1.0) * np.float32(2.0e-6)
        low = np.clip(np.rint(float_to_half_odd(selected - radius).astype(np.float32)), -128, 127)
        high = np.clip(np.rint(float_to_half_odd(selected + radius).astype(np.float32)), -128, 127)
        allowed[mismatch] = (actual[mismatch] >= low) & (actual[mismatch] <= high)
    bad = mismatch & ~allowed
    if np.any(bad):
        indices = np.flatnonzero(bad)[:10]
        raise AssertionError(
            f"INT8 mismatch: count={np.count_nonzero(bad)}, indices={indices.tolist()}, "
            f"actual={actual[indices].tolist()}, expected={golden[indices].tolist()}, "
            f"precast={precast[indices].tolist()}"
        )
    boundary_count = int(np.count_nonzero(allowed))
    if boundary_count > max(1, count // 10000):
        raise AssertionError(f"Too many rounding-boundary differences: {boundary_count}/{count}")
    print(
        f"PASS: {count} INT8 outputs; exact={count - boundary_count}, "
        f"bounded reduction-boundary differences={boundary_count}"
    )
    return boundary_count


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", nargs="?", default=".")
    verify(parser.parse_args().directory)
