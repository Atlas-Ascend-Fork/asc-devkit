#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import subprocess
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
LEGACY_FUNCTION_CMAKE = REPO_ROOT / "cmake/asc/legacy_modules/function.cmake"


def test_repeated_calls_accumulate_kernel_and_host_options(tmp_path):
    (tmp_path / "CMakeLists.txt").write_text(
        f'''cmake_minimum_required(VERSION 3.16)
project(legacy_compile_options NONE)
include("{LEGACY_FUNCTION_CMAKE}")
add_library(host_intf_pub INTERFACE)
add_custom_target(my_kernels_interface)
ascendc_compile_options(my_kernels PRIVATE -O2 -forward-options-to-host-compiler -DHOST_FLAG=1)
ascendc_compile_options(my_kernels PRIVATE -g)
ascendc_compile_options(my_kernels PRIVATE -forward-options-to-host-compiler -DHOST_FLAG2=1)
get_target_property(kernel_options my_kernels_interface OPTIONS)
get_target_property(host_options my_kernels_interface HOST_COMPILE_OPTIONS)
file(WRITE "${{CMAKE_BINARY_DIR}}/options.txt" "${{kernel_options}}\\n${{host_options}}\\n")
'''
    )
    build = tmp_path / "build"
    result = subprocess.run(["cmake", "-S", str(tmp_path), "-B", str(build)], text=True, capture_output=True)

    assert result.returncode == 0, result.stdout + result.stderr
    kernel_options, host_options = (build / "options.txt").read_text().splitlines()[:2]
    assert kernel_options == "-O2;-g"
    assert host_options == "-DHOST_FLAG=1;-DHOST_FLAG2=1"
