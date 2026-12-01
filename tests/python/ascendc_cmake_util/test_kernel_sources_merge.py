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

import configparser
import os
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

REPO_ROOT = Path(__file__).resolve().parents[3]
UTIL_DIR = REPO_ROOT / "cmake/asc/fwk_modules/util"
sys.path.insert(0, str(UTIL_DIR))

import ascendc_compile_kernel
import ascendc_impl_build

OP_TYPE = "AddCustom"
SPECIFIC_FIRST = [("add_v220.cpp", "Ascend910B1"), ("add_generic.cpp", None)]
GENERIC_FIRST = list(reversed(SPECIFIC_FIRST))


def _expected_source(tmp_path, kernel_file):
    return os.path.realpath(tmp_path / kernel_file)


def _write_source_ini(tmp_path, sections):
    lines = []
    for index, (kernel_file, compute_unit) in enumerate(sections):
        lines.append(f"[{str(index) * 64}_{OP_TYPE}]")
        lines.append(f"kernel_file={kernel_file}")
        if compute_unit is not None:
            lines.append(f"compute_unit={compute_unit}")
        lines.append("")
    (tmp_path / "kernels_custom_source_files.ini").write_text("\n".join(lines))


def _device_source(tmp_path, monkeypatch, soc, op_type=OP_TYPE):
    monkeypatch.chdir(tmp_path)
    args = SimpleNamespace(
        op_type=op_type,
        compute_unit=soc,
        src_file=_expected_source(tmp_path, "from_cmdline.cpp"),
        compile_options="",
        debug_config="",
        config_ini=str(tmp_path / "ops.ini"),
        tiling_lib=str(tmp_path / "tiling.so"),
        output_path=str(tmp_path / "output"),
        target_name="kernels",
        auto_gen_path=str(tmp_path),
        dynamic_dir=None,
        json_file=None,
    )
    return ascendc_compile_kernel.CompileKernel(args).op_cpp_file


def _host_sources(tmp_path):
    src_ini_config = configparser.ConfigParser()
    src_ini_config.read(tmp_path / "kernels_custom_source_files.ini")
    return ascendc_impl_build.AdpBuilder(OP_TYPE)._write_src_file_dict_impl(src_ini_config)


@pytest.mark.parametrize("sections", [SPECIFIC_FIRST, GENERIC_FIRST], ids=["specific_first", "generic_first"])
def test_target_specific_source_wins_whatever_the_call_order(tmp_path, monkeypatch, sections):
    _write_source_ini(tmp_path, sections)

    assert _device_source(tmp_path, monkeypatch, "ascend910b") == _expected_source(tmp_path, "add_v220.cpp")


@pytest.mark.parametrize("sections", [SPECIFIC_FIRST, GENERIC_FIRST], ids=["specific_first", "generic_first"])
def test_target_independent_source_is_the_fallback(tmp_path, monkeypatch, sections):
    _write_source_ini(tmp_path, sections)

    assert _device_source(tmp_path, monkeypatch, "ascend310p") == _expected_source(tmp_path, "add_generic.cpp")


@pytest.mark.parametrize("sections", [SPECIFIC_FIRST, GENERIC_FIRST], ids=["specific_first", "generic_first"])
def test_device_and_host_pick_the_same_source(tmp_path, monkeypatch, sections):
    _write_source_ini(tmp_path, sections)
    host_sources = _host_sources(tmp_path)

    for soc, expected_key in (("ascend910b", "ascend910b"), ("ascend310p", "__ALLSOC__")):
        device_source = _device_source(tmp_path, monkeypatch, soc)
        assert device_source == _expected_source(tmp_path, host_sources[expected_key])


def test_repeated_section_of_one_target_resolves_to_the_last_one(tmp_path, monkeypatch):
    _write_source_ini(tmp_path, [("first.cpp", "Ascend910B1"), ("second.cpp", "Ascend910B1")])

    assert _device_source(tmp_path, monkeypatch, "ascend910b") == _expected_source(tmp_path, "second.cpp")
    assert _host_sources(tmp_path) == {"ascend910b": "second.cpp"}


def test_missing_implementation_of_the_target_is_reported(tmp_path, monkeypatch):
    _write_source_ini(tmp_path, [("add_v220.cpp", "Ascend910B1")])

    with pytest.raises(ValueError, match="Miss kernel implementation"):
        _device_source(tmp_path, monkeypatch, "ascend310p")


def test_source_of_the_command_line_is_kept_for_unlisted_op_types(tmp_path, monkeypatch):
    _write_source_ini(tmp_path, SPECIFIC_FIRST)

    source = _device_source(tmp_path, monkeypatch, "ascend910b", op_type="OtherOp")

    assert source == _expected_source(tmp_path, "from_cmdline.cpp")


@pytest.mark.parametrize("scope", ["COMPUTE_UNIT Ascend910B1", "SOC_SERIES ascend910b", ""])
def test_source_writer_keeps_last_same_scope_call(tmp_path, monkeypatch, scope):
    for name in ("first.cpp", "second.cpp"):
        (tmp_path / name).write_text("", encoding="utf-8")
    calls = "\n".join(
        f"npu_op_kernel_sources(kernels OP_TYPE AddCustom KERNEL_FILE {name} {scope})"
        for name in ("first.cpp", "second.cpp", "first.cpp")
    )
    (tmp_path / "CMakeLists.txt").write_text(
        f'''cmake_minimum_required(VERSION 3.16)
project(repeated_sources NONE)
set(ASC_VALID_SOC_LIST ascend910b ascend310p)
set(ASCENDC_CMAKE_SCRIPTS_PATH "{UTIL_DIR.parent}")
set(ASCEND_PYTHON_EXECUTABLE "{sys.executable}")
set_property(GLOBAL PROPERTY ASCENDC_AUTO_GEN_PATH "${{CMAKE_CURRENT_SOURCE_DIR}}")
include("{UTIL_DIR.parent / "func.cmake"}")
npu_op_kernel_sources(kernels OP_TYPE OtherOp KERNEL_FILE other.cpp COMPUTE_UNIT Ascend310P1)
{calls}
'''
    )
    result = subprocess.run(
        ["cmake", "-S", str(tmp_path), "-B", str(tmp_path / "build")], capture_output=True, text=True
    )
    assert result.returncode == 0, result.stdout + result.stderr

    assert _device_source(tmp_path, monkeypatch, "ascend910b") == _expected_source(tmp_path, "first.cpp")
    expected_key = "ascend910b" if scope else "__ALLSOC__"
    assert _host_sources(tmp_path) == {expected_key: "first.cpp"}
    config = configparser.ConfigParser()
    config.read(tmp_path / "kernels_custom_source_files.ini")
    assert len(config.sections()) == 2
    assert any(section.endswith("_OtherOp") for section in config.sections())
