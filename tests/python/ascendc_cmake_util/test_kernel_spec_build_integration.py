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

"""Real CMake build/install checks using simulated producer and exporter executables."""

import os
import shutil
import subprocess
from pathlib import Path

import pytest

FWK_MODULES_DIR = Path(__file__).resolve().parents[3] / "cmake/asc/fwk_modules"


@pytest.mark.parametrize("script", ["install.sh", "upgrade.sh"])
def test_run_scripts_deliver_and_remove_stale_resource_so(tmp_path, script):
    for name in ("install.sh", "upgrade.sh", "uninstall.sh"):
        shutil.copy2(FWK_MODULES_DIR / "scripts" / name, tmp_path / name)
    target = tmp_path / "installed"
    vendor = Path("vendors/customize")
    (target / vendor).mkdir(parents=True)
    (target / "vendors/config.ini").write_text("load_priority=customize\n")
    payload = tmp_path / "packages" / vendor
    resource = payload / "op_impl/ai_core/tbe/op_jit/libcust_opjit.so"
    resource.parent.mkdir(parents=True)
    (payload / "version.info").write_text("version=1\n")
    command = ["bash", str(tmp_path / script)]
    if script == "install.sh":
        # This fixture tests directory delivery and carries no host library/version metadata.
        command.extend(["--quiet", "--force", "--install-path=" + str(target)])
    for content in (b"first resource", None, b"new resource"):
        if content is None:
            resource.unlink()
        else:
            resource.write_bytes(content)
        result = subprocess.run(
            command,
            cwd=tmp_path,
            env={**os.environ, "ASCEND_OPP_PATH": str(target)},
            input="o\n" * 20,
            text=True,
            capture_output=True,
            timeout=30,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        installed = target / vendor / "op_impl/ai_core/tbe/op_jit/libcust_opjit.so"
        assert installed.exists() == (content is not None)
        if content is not None:
            assert installed.read_bytes() == content


def test_package_none_removes_stale_delivery(tmp_path):
    build = tmp_path / "build"
    stage = tmp_path / "stage"
    installed = stage / "prefix/packages/vendors/demo/op_impl/ai_core/tbe/op_jit/libcust_opjit.so"
    (tmp_path / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.16)
project(switch_mode NONE)
include("{FWK_MODULES_DIR}/func.cmake")
npu_op_package(demo TYPE RUN CONFIG KERNEL_SPEC_MODE ${{SPEC_MODE}})
file(MAKE_DIRECTORY "${{CMAKE_BINARY_DIR}}/scripts")
file(WRITE "${{CMAKE_BINARY_DIR}}/version.info" "version=1")
if(SPEC_MODE STREQUAL "SK")
  file(WRITE "${{CMAKE_BINARY_DIR}}/libcust_opjit.so" "resource")
  install(FILES "${{CMAKE_BINARY_DIR}}/libcust_opjit.so" DESTINATION packages/vendors/demo/op_impl/ai_core/tbe/op_jit)
endif()
''')
    for mode in ("SK", "None"):
        subprocess.run(["cmake", "-S", tmp_path, "-B", build, f"-DSPEC_MODE={mode}"], check=True)
        subprocess.run(
            ["cmake", "--install", build, "--prefix", "/prefix"], env={**os.environ, "DESTDIR": str(stage)}, check=True
        )
        assert installed.exists() == (mode == "SK")
