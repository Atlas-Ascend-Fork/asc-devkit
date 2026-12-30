#!/usr/bin/env python3
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Run each kernel and its independent reference in an isolated working directory."""

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

SMALL = (("ties", 1, 1), ("bias", 1, 1), ("random", 17, 1), ("random", 13, 3))
LARGE = tuple(("random", n, None) for n in (2048, 4096, 8192))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("demo", type=Path)
    parser.add_argument("--quick", action="store_true", help="Skip large device cases for simulation")
    args = parser.parse_args()
    demo = args.demo.resolve(strict=True)
    scripts = Path(__file__).resolve().parents[1] / "scripts"
    cases = SMALL if args.quick else SMALL + LARGE
    for pattern, tokens, cores in cases:
        print(f"Testing {pattern} tokens={tokens} cores={cores or 'auto'}", flush=True)
        with tempfile.TemporaryDirectory(prefix="moe_route_", dir="/tmp") as work:
            size = str(tokens)
            generate = [
                sys.executable,
                scripts / "gen_data.py",
                "--directory",
                work,
                "--tokens",
                size,
                "--pattern",
                pattern,
            ]
            run = [demo, "--files", size, work] + ([str(cores)] if cores else [])
            verify = [sys.executable, scripts / "verify_result.py", work, "--tokens", size]
            for command in (generate, run, verify):
                subprocess.run(command, cwd=work, check=True, timeout=1200)
    print(f"PASS: {len(cases)} MoE routing cases")


if __name__ == "__main__":
    main()
