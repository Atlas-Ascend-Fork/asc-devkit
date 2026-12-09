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
import subprocess
import sys
import tempfile
from pathlib import Path


def run_case(demo, scripts, directory, r, pattern, epsilon):
    print(f"Testing R={r}, pattern={pattern}, epsilon={epsilon}", flush=True)
    subprocess.run(
        [
            sys.executable,
            str(scripts / "gen_data.py"),
            "--x-shape",
            f"13,{r}",
            "--gamma-shape",
            str(r),
            "--pattern",
            pattern,
            "--epsilon",
            str(epsilon),
            "--directory",
            str(directory),
        ],
        check=True,
        timeout=120,
    )
    subprocess.run(
        [str(demo), f"13,{r}", str(r), str(directory / "input"), str(directory / "output"), "1", str(epsilon)],
        check=True,
        timeout=120,
    )
    subprocess.run([sys.executable, str(scripts / "verify_result.py"), str(directory)], check=True, timeout=120)


def main():
    parser = argparse.ArgumentParser(description="Device regression for RMSNorm INT8 conversion boundaries")
    parser.add_argument("demo", type=Path, help="Path to the compiled rms_norm_quant demo")
    args = parser.parse_args()
    demo = args.demo.resolve(strict=True)
    scripts = Path(__file__).resolve().parents[1] / "scripts"
    with tempfile.TemporaryDirectory(prefix="rms_norm_quant_test_") as temporary:
        directory = Path(temporary)
        # Exercise all four reduction branches, nonaligned tails and maximum R.
        # Directed patterns require exact matches, with no boundary allowance.
        for r in (1, 65, 129, 16384):
            for pattern in ("rounding", "overflow", "special", "x_special"):
                run_case(demo, scripts, directory, r, pattern, 0.0)
        run_case(demo, scripts, directory, 8192, "random", 1.0e-6)
    print("PASS: 17 quantization cases")


if __name__ == "__main__":
    main()
