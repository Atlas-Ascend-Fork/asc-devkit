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
"""Generated static metadata and ordinary OPC use the same field rules."""

from collections import namedtuple
import copy
import importlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from asc_op_compile_base.asc_op_compiler import OpInfo
from asc_op_compile_base.asc_op_compiler.ascendc_common_utility import CommonUtility, CompileInfo
from asc_op_compile_base.asc_op_compiler.ascendc_constants import CORE_TYPE_VEC
from asc_op_compile_base.asc_op_compiler.get_op_tiling import TilingInfo
from asc_op_compile_base.asc_op_compiler.global_storage import global_var_storage
from asc_op_compile_base.asc_op_compiler.static_kernel_metadata import (
    prepare_static_kernel_metadata,
    build_parameter_initialization,
    build_tiling_metadata,
)
from asc_op_compile_base.common.buildcfg import build_config
from asc_op_compile_base.common.context.op_context import OpContext
from asc_op_compile_base.common.error_mgr.tbe_python_error_mgr import TBEPythonError
from asc_op_compile_base.common.platform import set_current_compile_soc_info


gen_json = importlib.import_module("asc_op_compile_base.asc_op_compiler.ascendc_compile_gen_json")


class StaticKernelMetadataTests(unittest.TestCase):
    def setUp(self):
        set_current_compile_soc_info("Ascend910B4")
        global_var_storage.global_storage_reset()
        tensor = {"dtype": "float16", "shape": [8], "format": "ND"}
        self.op = OpInfo(
            op_type="Example",
            inputs=[tensor, None],
            outputs=[tensor],
            init_value_list=["0"],
            mc2_ctx=[],
            param_type_dynamic=False,
        )
        self.info = CompileInfo()
        self.info.kernel_name = "static_test"
        self.info.op_type = self.op.op_type
        self.info.code_channel = CORE_TYPE_VEC
        self.tiling = TilingInfo()
        self.tiling.block_num = 11
        self.tiling.tiling_data = bytes(80)
        self.tiling.tiling_data_size = 80
        self.tiling.local_memory_size = 0
        self.tiling.schedule_mode = 1
        self.tiling.raw_run_info = {
            "tiling_data": bytes(80).hex(),
            "tiling_key": 0,
            "block_dim": 11,
            "workspaces": [32],
            "clear_atomic": True,
            "schedule_mode": 1,
            "local_memory_size": 0,
            "aicpu_block_dim": 0,
            "tiling_cond": -1,
        }

    def prepare(self):
        return prepare_static_kernel_metadata(
            self.info, self.op, self.tiling, "entry", ("entry",), ((2, 1), (3, 1), (4, 1)), enable_jit_sk_wrapper=False
        )

    def test_initializer_is_shared_with_opc_in_logical_order(self):
        self.op = self.op._replace(
            outputs=[self.op.outputs[0], self.op.outputs[0]],
            init_value_list=["0", json.dumps({"is_list": True, "float16": {"type": "float32", "value": -1.5}})],
        )
        expected = [None, None, {"dtype": "float16", "init_value": 0}, {"dtype": "float32", "init_value": -1.5}, None]
        result = {}
        gen_json._init_param_value(self.op, self.tiling, result)
        self.assertEqual(result["parameters"], expected)
        self.assertEqual(build_parameter_initialization(self.op, True), expected)
        self.assertEqual(build_parameter_initialization(self.op, False), [None] * 5)

    def test_only_jit_rejects_atomic_output_groups(self):
        scalar = json.dumps({"is_list": False, "type": "float32", "value": 1})
        self.op = self.op._replace(outputs=[self.op.outputs], init_value_list=[scalar])
        result = {}
        gen_json._init_param_value(self.op, self.tiling, result)
        self.assertEqual(result["parameters"], [None, None, {"dtype": "float32", "init_value": 1}, None])
        with OpContext("static"), self.assertRaisesRegex(ValueError, "dynamic output groups"):
            self.prepare()

    def test_short_initializers_preserve_opc_zip_and_jit_slots(self):
        self.op = self.op._replace(outputs=self.op.outputs * 2, init_value_list=[None])
        result = {}
        gen_json._init_param_value(self.op, self.tiling, result)
        self.assertEqual(result["parameters"], [None] * 4)
        self.assertEqual(build_parameter_initialization(self.op, True), [None] * 5)

    def test_opc_invalid_initializer_keeps_tbe_error(self):
        with self.assertRaisesRegex(TBEPythonError, "EB0500"):
            gen_json._init_param_value(self.op._replace(init_value_list=["bad"]), self.tiling, {})

    def test_legacy_op_info_without_dynamic_mode(self):
        legacy_op = namedtuple("LegacyOpInfo", "mc2_ctx")([])
        self.assertNotIn("dynamicParamMode", build_tiling_metadata(legacy_op, self.tiling))

    def test_opc_preserves_raw_mc2_and_legacy_platform_fields(self):
        self.op = self.op._replace(mc2_ctx=["ctx0"])
        self.tiling.raw_run_info = {"clear_atomic": True}
        with tempfile.TemporaryDirectory() as directory, OpContext("static") as context, build_config(
            deterministic_level=2, op_debug_config=""
        ):
            context.add_addition("pcie_through_flag", False)
            context.add_addition("static_stub_run_info", {})
            path = Path(directory) / "static_test.json"
            path.write_text("{}")
            path.with_suffix(".o").write_bytes(b"kernel")
            with patch.object(CommonUtility, "get_kernel_meta_dir", return_value=directory):
                gen_json._json_post_process(self.info, self.op, self.tiling, False, False, None)
            result = json.loads(path.read_text())
        self.assertEqual(result["platformInfo"], {"pcie_through_flag": False})
        self.assertEqual(result["runInfo"], {"clear_atomic": True})
        self.assertIs(result["runInfo"]["clear_atomic"], True)

    def test_ordinary_opc_preserves_its_folded_output_initialization(self):
        self.op = self.op._replace(origin_outputs=[[self.op.outputs[0], self.op.outputs[0]]], param_type_dynamic=True)
        result = {}
        gen_json._init_param_value(self.op, self.tiling, result)
        self.assertEqual(result["parameters"], [None, None, {"dtype": "float16", "init_value": 0}, None])

    def test_opc_postprocessing_and_preparation_agree_on_context_and_runtime_fields(self):
        self.op = self.op._replace(mc2_ctx=["ctx0"], param_type_dynamic=True)
        with tempfile.TemporaryDirectory() as directory, OpContext("static") as context, build_config(
            deterministic_level=2, op_debug_config=""
        ):
            context.add_workspace("total_workspace", size=32)
            context.add_addition("_op_aicore_num", 20)
            context.add_addition("_op_vectorcore_num", 40)
            context.add_addition("pcie_through_flag", True)
            prepared = self.prepare()
            json_path = Path(directory) / "static_test.json"
            json_path.write_text("{}")
            (Path(directory) / "static_test.o").write_bytes(b"final object for hashing")
            with patch.object(CommonUtility, "get_kernel_meta_dir", return_value=directory):
                gen_json._json_post_process(self.info, self.op, self.tiling, False, False, None)
            actual = json.loads(json_path.read_text())
        for key in ("platformInfo", "runInfo", "parameters", "schedule_mode", "localMemorySize", "dynamicParamMode"):
            self.assertEqual(prepared.fields[key], actual[key], key)
        self.assertEqual(
            actual["platformInfo"],
            {"cubeCoreCnt": 20, "vectorCoreCnt": 40, "deterministicLevel": 2, "pcie_through_flag": True},
        )
        self.assertEqual(actual["opParaSize"], 88)
        self.assertIs(actual["runInfo"]["clear_atomic"], True)

    def test_mc2_preparation_rejects_missing_collected_fields(self):
        self.op = self.op._replace(mc2_ctx=["ctx0"])
        run_info = self.tiling.raw_run_info
        for missing in ("aicpu_block_dim", "tiling_cond"):
            with self.subTest(missing=missing), OpContext("static") as context:
                context.add_addition("static_stub_run_info", {})
                self.tiling.raw_run_info = run_info.copy()
                del self.tiling.raw_run_info[missing]
                with self.assertRaisesRegex(ValueError, missing):
                    self.prepare()

    def test_mc2_preparation_owns_only_serializable_runtime_fields(self):
        self.op = self.op._replace(mc2_ctx=["ctx0"])
        original = copy.deepcopy(self.tiling.raw_run_info)
        self.tiling.raw_run_info.update(kernel_name="selected_resource_entry", enable_jit_sk_wrapper=True)
        with OpContext("static") as context:
            context.add_addition("static_stub_run_info", {})
            metadata = self.prepare()
        self.assertEqual(metadata.mc2_context_count, 1)
        self.assertEqual(metadata.fields["runInfo"], dict(original, clear_atomic=1))
        self.assertEqual(type(metadata.fields["runInfo"]["clear_atomic"]), int)
        self.tiling.raw_run_info["workspaces"].append(99)
        self.assertEqual(metadata.fields["runInfo"]["workspaces"], [32])
        json.dumps(metadata.fields)

    def test_tiling_size_is_deferred_to_final_object(self):
        for no_register, size in ((False, 80), (True, 0), (True, 80)):
            with self.subTest(no_register=no_register, size=size), OpContext("static"), build_config(
                op_debug_config=""
            ):
                global_var_storage.set_variable("ascendc_tiling_no_register", no_register)
                self.info.tiling_key_struct_map = {} if no_register else {"0": "Tiling"}
                self.tiling.tiling_data_size = size
                result = self.prepare()
                self.assertIsNone(result.tiling_data_size)
                self.assertNotIn("opParaSize", result.fields)
                self.assertEqual(result.fields["tiling_data"], bytes(80).hex())

    def test_c310_empty_workspace_follows_compiler_context(self):
        set_current_compile_soc_info("Ascend950PR_9599")
        with OpContext("static"), build_config(op_debug_config=""):
            result = self.prepare()
        self.assertNotIn("workspace", result.fields)
        self.assertEqual(result.fields["core_type"], "AIV")

    def test_pcie_does_not_discard_the_deterministic_level_without_core_counts(self):
        with OpContext("static") as context, build_config(deterministic_level=2, op_debug_config=""):
            context.add_addition("pcie_through_flag", False)
            result = self.prepare()
        self.assertEqual(result.fields["platformInfo"], {"deterministicLevel": 2, "pcie_through_flag": False})


if __name__ == "__main__":
    unittest.main()
