#!/usr/bin/env python3
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Verify OPC initializes both real platform contexts before compilation."""

import multiprocessing
import sys
import unittest
from importlib.util import find_spec
from pathlib import Path
from unittest.mock import patch

from asc_op_compile_base.common.platform import platform_info as asc_platform
from asc_opc_tool.op_compilation import OpCompilation


class TestOptionalTbePlatform(unittest.TestCase):
    def test_missing_tbe_still_initializes_asc_platform(self):
        compilation = OpCompilation({"soc_version": "Ascend910B4", "core_type": "AiCore", "aicore_num": 8})
        with patch("builtins.__import__", side_effect=ModuleNotFoundError(name="tbe")), patch.object(
            asc_platform, "set_current_compile_soc_info"
        ) as asc_set:
            compilation.set_current_compile_soc_info_before_compile()
        asc_set.assert_called_once_with("Ascend910B4", "AiCore", 8)

    def test_missing_dependency_inside_tbe_is_not_ignored(self):
        compilation = OpCompilation({"soc_version": "Ascend910B4"})
        with patch("builtins.__import__", side_effect=ModuleNotFoundError(name="tbe.common")), self.assertRaises(
            ModuleNotFoundError
        ) as error:
            compilation.set_current_compile_soc_info_before_compile()
        self.assertEqual(error.exception.name, "tbe.common")

    @unittest.skipIf(find_spec("tbe") is None, "TBE is not installed")
    def test_sync_replaces_stale_tbe_soc(self):
        # 平台库会缓存显式核数，恢复可见的 SoC 和核型仍可能影响其他用例的默认核数。
        process = multiprocessing.get_context("spawn").Process(target=check_platform_sync)
        process.start()
        process.join()
        self.assertEqual(process.exitcode, 0)


def check_platform_sync():
    # spawn 会继承其他 UT 加入的 stub 路径，平台同步需要加载真实 TBE。
    stub_dir = Path(__file__).resolve().parent / "stub"
    sys.path[:] = [path for path in sys.path if Path(path).resolve() != stub_dir]
    from tbe.common.platform import platform_info as tbe_platform

    cases = (
        ({}, "AiCore", 20),
        ({"core_type": "AiCore", "aicore_num": 8}, "AiCore", 8),
        ({"core_type": "VectorCore", "aicore_num": 40}, "VectorCore", 40),
    )
    for options, core_type, cores in cases:
        tbe_platform.set_current_compile_soc_info("Ascend310B1")
        OpCompilation({"soc_version": "Ascend910B4", **options}).set_current_compile_soc_info_before_compile()
        for platform in (asc_platform, tbe_platform):
            actual = tuple(platform.get_soc_spec(key) for key in ("FULL_SOC_VERSION", "AICORE_TYPE", "CORE_NUM"))
            expected = ("Ascend910B4", core_type, cores)
            if actual != expected:
                raise AssertionError(f"{platform.__name__}: {actual} != {expected}")


if __name__ == "__main__":
    unittest.main()
