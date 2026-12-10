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


"""RegBase Add verifies complete tensors before numerical comparison."""

from pathlib import Path
import struct
import subprocess
import sys

import pytest


SCRIPT = Path(__file__).with_name("verify_result.py")
ELEMENT = struct.pack("=f", 2.0)
COMPLETE = ELEMENT * (256 * 256)


@pytest.mark.parametrize(
    "output,golden,expected",
    [
        pytest.param(COMPLETE, COMPLETE, 0, id="complete"),
        pytest.param(ELEMENT, COMPLETE, 1, id="broadcast-truncated-output"),
        pytest.param(COMPLETE, ELEMENT, 1, id="broadcast-truncated-golden"),
        pytest.param(ELEMENT, ELEMENT, 1, id="both-truncated"),
        pytest.param(b"", COMPLETE, 1, id="empty-output"),
        pytest.param(b"", b"", 1, id="both-empty"),
        pytest.param(COMPLETE + b"x", COMPLETE, 1, id="trailing-byte"),
        pytest.param(COMPLETE + ELEMENT, COMPLETE, 1, id="extra-element"),
        pytest.param(COMPLETE + b"x", COMPLETE + b"x", 1, id="both-misaligned"),
        pytest.param(struct.pack("=f", 3.0) * (256 * 256), COMPLETE, 1, id="wrong-values"),
    ],
)
def test_verifier_exit_status(tmp_path, output, golden, expected):
    output_path = tmp_path / "output.bin"
    golden_path = tmp_path / "golden.bin"
    output_path.write_bytes(output)
    golden_path.write_bytes(golden)

    result = subprocess.run(
        args=[sys.executable, str(SCRIPT), str(output_path), str(golden_path)],
        capture_output=True,
        text=True,
        check=False,
    )

    assert result.returncode == expected, result.stdout + result.stderr
    assert ("test pass!" in result.stdout) == (expected == 0)
