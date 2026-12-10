#!/usr/bin/env python
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software: you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Validate the deterministic level option in CMake binary JSON files."""

DOC_REF = (
    "See the usage restrictions of ASCENDC_TPL_DETERMINISTIC_LEVEL_SEL in "
    "docs/zh/api/Utils-API/Tiling_template_programming/template_params_definition.md."
)


def check_enable_level_auto_fill(binary_json, ori_json):
    """Validate the enable_level_auto_fill entries of a user binary.json.

    Reject invalid configuration before invoking the compiler.
    """
    if not isinstance(binary_json, dict):
        return
    op_list = binary_json.get("op_list")
    if not isinstance(op_list, list):
        return
    for index, op in enumerate(op_list):
        if not isinstance(op, dict) or "enable_level_auto_fill" not in op:
            continue
        value = op["enable_level_auto_fill"]
        is_valid = str(value).strip().lower() in {"true", "false", "1", "0"}
        op_path = f"op_list[{index}].enable_level_auto_fill"
        if not is_valid:
            raise ValueError(
                f"{ori_json}: {op_path}: invalid value {value!r}; only true/false/1/0 are accepted, anything else is "
                f"silently treated as disabled by the compiler pipeline. {DOC_REF}"
            )
