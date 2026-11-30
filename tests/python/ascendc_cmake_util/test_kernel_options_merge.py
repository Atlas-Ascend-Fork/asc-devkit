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

import ast
import json
import os
import re
import shutil
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

REPO_ROOT = Path(__file__).resolve().parents[3]
UTIL_DIR = REPO_ROOT / "cmake/asc/fwk_modules/util"
sys.path.insert(0, str(UTIL_DIR))

import ascendc_impl_build
import opdesc_parser


def _parse(tmp_path, lines, op_type="AddCustom"):
    (tmp_path / "custom_compile_options.ini").write_text("".join(f"{line}\n" for line in lines))
    op = SimpleNamespace(
        op_type=op_type,
        custom_compile_options={},
        custom_all_compile_options={},
        custom_impl_modes={},
        custom_all_impl_modes={},
    )
    opdesc_parser._get_op_custom_options([op], str(tmp_path))
    return op


def test_repeated_all_options_accumulate(tmp_path):
    op = _parse(tmp_path, ["ALL,,-DA", "ALL,,-DB"])

    assert op.custom_all_compile_options == {opdesc_parser.SOC_ALL: ["-DA", "-DB"]}


def test_repeated_op_options_accumulate(tmp_path):
    op = _parse(tmp_path, ["AddCustom,,-DA;-g", "AddCustom,,-DB"])

    assert op.custom_compile_options == {opdesc_parser.SOC_ALL: ["-DA", "-g", "-DB"]}


def test_options_of_different_soc_keys_coexist(tmp_path):
    op = _parse(tmp_path, ["AddCustom,,-DA", "AddCustom,ascend910b1,-DB", "AddCustom,,-DC"])

    assert op.custom_compile_options == {opdesc_parser.SOC_ALL: ["-DA", "-DC"], "ascend910b": ["-DB"]}


def test_all_and_op_specific_options_are_independent(tmp_path):
    op = _parse(tmp_path, ["ALL,,-DA", "AddCustom,,-DB"])

    assert op.custom_all_compile_options == {opdesc_parser.SOC_ALL: ["-DA"]}
    assert op.custom_compile_options == {opdesc_parser.SOC_ALL: ["-DB"]}


def test_options_of_other_op_types_are_ignored(tmp_path):
    op = _parse(tmp_path, ["OtherOp,,-DA", "AddCustom,,-DB"])

    assert op.custom_compile_options == {opdesc_parser.SOC_ALL: ["-DB"]}


def test_impl_mode_is_kept_by_later_calls_without_impl_mode(tmp_path):
    op = _parse(tmp_path, ["AddCustom,,-DA;--impl-mode=high_performance", "AddCustom,ascend910b1,-DB"])

    assert op.custom_impl_modes == {opdesc_parser.SOC_ALL: "high_performance"}
    assert op.custom_compile_options == {opdesc_parser.SOC_ALL: ["-DA"], "ascend910b": ["-DB"]}


def test_last_explicit_impl_mode_wins(tmp_path):
    op = _parse(tmp_path, ["AddCustom,,--impl-mode=high_performance", "AddCustom,,--impl-mode=high_precision"])

    assert op.custom_impl_modes == {opdesc_parser.SOC_ALL: "high_precision"}


def test_impl_modes_are_isolated_by_soc_and_operator_scope(tmp_path):
    op = _parse(
        tmp_path,
        [
            "ALL,,--impl-mode=high_performance",
            "AddCustom,Ascend910B1,--impl-mode=high_precision",
            "AddCustom,Ascend310P1,-DOTHER",
        ],
    )

    assert op.custom_all_impl_modes == {opdesc_parser.SOC_ALL: "high_performance"}
    assert op.custom_impl_modes == {"ascend910b": "high_precision"}


def test_impl_mode_without_all_fallback_is_empty_for_unconfigured_soc(tmp_path):
    op = _parse(tmp_path, ["AddCustom,Ascend910B1,--impl-mode=high_precision"])
    assert op.custom_impl_modes == {"ascend910b": "high_precision"}
    assert op.custom_all_impl_modes == {}


@pytest.mark.parametrize(
    "soc, expected", [("ascend910b", "high_precision"), ("ascend310p", "high_performance"), ("ascend950", "")]
)
@pytest.mark.parametrize("explicit", [None, "high_performance", ""])
@pytest.mark.parametrize("fallback", [False, True])
def test_generated_operator_uses_runtime_soc(tmp_path, monkeypatch, soc, expected, explicit, fallback):
    monkeypatch.setenv("BUILD_BUILTIN_OPP", "0")
    config = tmp_path / "ops.ini"
    config.write_text(
        "[AddCustom]\nopInterface.value=add_custom\nopFile.value=add_custom\n"
        "input0.name=x\ninput0.paramType=required\ninput0.dtype=float16\ninput0.format=ND\n"
    )
    (tmp_path / "add_custom.cpp").touch()
    (tmp_path / "custom_compile_options.ini").write_text(
        ("ALL,,--impl-mode=high_performance\n" if fallback else "")
        + "AddCustom,Ascend910B1,--impl-mode=high_precision\n"
        "AddCustom,Ascend310P1,--impl-mode=high_performance\n"
        "AddCustom,Ascend310P1,-DOTHER\n"
    )
    builder = opdesc_parser.get_op_desc(str(config), [], [], ascendc_impl_build.AdpBuilder, None, str(tmp_path))[0]
    override = None if explicit is None else {"AddCustom": json.dumps({"impl_mode": explicit})}
    builder.write_adapt(str(tmp_path), str(tmp_path / "generated"), override)
    tree = ast.parse((tmp_path / "generated/add_custom.py").read_text())
    functions = [node for node in tree.body if isinstance(node, ast.FunctionDef)]
    for node in functions:
        node.decorator_list = []
    captured = []
    namespace = {
        "os": os,
        "re": re,
        "shutil": shutil,
        "PYF_PATH": str(tmp_path),
        "DTYPE_MAP": {"float16": ["DT_FLOAT16", "half"]},
        "CommonUtility": SimpleNamespace(print_compile_log=lambda *args: None),
        "AscendCLogLevel": SimpleNamespace(LOG_INFO=0),
        "get_soc_spec": lambda key: soc,
        "get_current_build_config": lambda key: False,
        "OpInfo": lambda **kwargs: SimpleNamespace(**{**{"impl_mode": ""}, **kwargs}),
        "get_code_channel": lambda *args: "aiv",
        "compile_op": lambda *args: captured.append(args),
    }
    exec(compile(ast.Module(body=functions, type_ignores=[]), "adapter.py", "exec"), namespace)
    namespace["add_custom"]({"dtype": "float16", "format": "ND"})
    actual_expected = (expected or ("high_performance" if fallback else "")) if explicit is None else explicit
    info = captured[0][2]
    assert info.impl_mode == actual_expected
    options = captured[0][3]
    assert ("-DHIGH_PRECISION=1" in options) == (actual_expected == "high_precision")
    assert ("-DHIGH_PERFORMANCE=1" in options) == (actual_expected == "high_performance")
