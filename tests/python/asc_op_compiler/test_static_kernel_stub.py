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
import importlib
from contextlib import contextmanager
import tempfile
import unittest
from itertools import product
from pathlib import Path
from unittest import mock

from asc_op_compile_base.asc_op_compiler import build_oom_metadata, OpInfo
from asc_op_compile_base.asc_op_compiler.ascendc_common_utility import CompileInfo
from asc_op_compile_base.asc_op_compiler.ascendc_compile_dfx import DFXSectionGenerator
from asc_op_compile_base.asc_op_compiler.ascendc_constants import (
    CORE_TYPE_VEC,
    CompileOptionTuple,
    InferChannelParamsFromIFile,
    KernelMetaType,
)
from asc_op_compile_base.asc_op_compiler.ascendc_common_utility import CommonUtility
from asc_op_compile_base.asc_op_compiler.get_op_tiling import TilingInfo
from asc_op_compile_base.asc_op_compiler.global_storage import global_var_storage
from asc_op_compile_base.asc_op_compiler.static_kernel_stub import write_static_kernel_stub
from asc_op_compile_base.common.buildcfg import build_config
from asc_op_compile_base.common.context.op_context import OpContext, get_context
from asc_op_compile_base.common.platform import set_current_compile_soc_info


compile_op_module = importlib.import_module("asc_op_compile_base.asc_op_compiler.compile_op")


PLATFORMS = {"Ascend910B4": "Ascend910B", "Ascend950PR_9599": "Ascend950"}
CORE_CASES = (
    (KernelMetaType.KERNEL_TYPE_AIV_ONLY, "VectorCore", None),
    (KernelMetaType.KERNEL_TYPE_AIC_ONLY, "AiCore", None),
    (KernelMetaType.KERNEL_TYPE_MIX_AIV_1_0, "MIX", "0:1"),
    (KernelMetaType.KERNEL_TYPE_MIX_AIC_1_0, "MIX", "1:0"),
    (KernelMetaType.KERNEL_TYPE_MIX_AIC_1_1, "MIX", "1:1"),
    (KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, "MIX", "1:2"),
)
SK_CASES = tuple(
    product(PLATFORMS, (KernelMetaType.KERNEL_TYPE_AIV_ONLY, KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2), ("", "oom"))
)


def make_op_info(*, tensor_group=False, optional_input=True, optional_output=False, mc2_ctx=(), output_shape=()):
    x = {"param_name": "x_in__", "shape": [8], "dtype": "float32", "format": "ND"}
    y = dict(x, param_name="y_out_")
    inputs = [x, None] if optional_input else [x]
    outputs = [y, None] if optional_output else [y]
    kinds = ["dynamic" if tensor_group else "required"]
    if optional_input:
        kinds.append("optional")
    kinds.append("required")
    if optional_output:
        kinds.append("optional")
    return OpInfo(
        kernel_name="static_test",
        op_type="StaticTest",
        inputs=inputs,
        outputs=outputs,
        origin_inputs=[[x, x] if tensor_group else x, *inputs[1:]],
        origin_outputs=outputs.copy(),
        param_type_list=kinds,
        param_type_dynamic=tensor_group,
        mc2_ctx=list(mc2_ctx),
        output_shape_depend_on_compute=list(output_shape),
    )


@contextmanager
def static_build(debug=""):
    with tempfile.TemporaryDirectory() as directory, OpContext("static"), build_config(op_debug_config=debug):
        yield directory


def enable_aclgraph_sk():
    context = get_context()
    context.add_addition("super_kernel_sub_combine", True)
    context.add_addition(
        "super_kernel_sub_info",
        {"enable_super_kernel": True, "super_kernel_sub_loc": "middle", "super_kernel_options": ""},
    )


class TestStaticStubTiling(unittest.TestCase):
    def setUp(self):
        set_current_compile_soc_info("Ascend910B4")
        global_var_storage.global_storage_reset()
        self.op = make_op_info()
        self.inferred = InferChannelParamsFromIFile(
            tiling_key_list=["0"],
            code_channel=-1,
            hard_sync=False,
            no_kfc_server_flag=True,
            enable_deterministic=False,
            tiling_key_kernel_type={"0": KernelMetaType.KERNEL_TYPE_AIV_ONLY},
            no_set_kernel_type=False,
            default_kernel_type=KernelMetaType.KERNEL_TYPE_AIV_ONLY,
            dump_info={},
            template_tiling_info={},
            default_tiling_struct="",
            tiling_struct_expr_map={},
            tiling_key_struct_map={},
            register_tiling_struct=set(),
            tpl_tiling_struct=set(),
            super_kernel_early_start_set_flag=False,
            super_kernel_early_start_wait_flag=False,
            tiling_key_deterministic={},
            tiling_key_group_map={},
        )
        self.run_info = {
            "kernel_name": "resource_entry",
            "tiling_key": 0,
            "tiling_data": bytes(80),
            "block_dim": 1,
            "workspaces": [32],
            "clear_atomic": False,
            "schedule_mode": 0,
            "local_memory_size": 0,
        }

    def _compile(self, directory, stub=True):
        context = get_context()
        if stub:
            context.add_addition("static_stub_run_info", self.run_info)
        DFXSectionGenerator().dfx_info_reset(self.op)
        with mock.patch.object(CommonUtility, "get_kernel_meta_dir", return_value=directory):
            compile_op_module.compile_op_common_part(
                "original.cpp",
                "original",
                self.op,
                CompileOptionTuple(["-DORIG_DTYPE_X=DT_FLOAT"], []),
                self.inferred,
                {},
            )
        return context.get_build_res("static_kernel_stub")

    def _compile_without_tiling_lookup_or_probe(self, directory):
        with mock.patch.object(
            compile_op_module,
            "get_tiling_info_by_tiling",
            side_effect=AssertionError("unnecessary registered tiling lookup"),
        ), mock.patch.object(
            TilingInfo, "save_file", side_effect=AssertionError("unnecessary tiling header")
        ), mock.patch.object(
            compile_op_module,
            "get_code_channel_v220_by_first_tiling_key",
            side_effect=AssertionError("unnecessary kernel type probe"),
        ):
            return self._compile(directory)

    def test_explicit_static_stub_skips_registered_tiling_and_header(self):
        with static_build() as directory:
            result = self._compile_without_tiling_lookup_or_probe(directory)
            source = Path(result.path).read_text()
            self.assertEqual(result.symbols, ("resource_entry",))
            self.assertEqual(result.dfx_layout, ((2, 1), (3, 1), (4, 1)))
            self.assertEqual(result.metadata.fields["coreType"], "VectorCore")
            self.assertEqual(result.metadata.fields["kernelName"], "resource_entry")
            self.assertEqual(result.metadata.fields["parameters"], [None, None, None, None])
            self.assertEqual(result.metadata.fields["blockDim"], 1)
            self.assertEqual(result.metadata.fields["workspace"], {"num": 1, "size": [32], "type": [0]})
            self.assertEqual(result.metadata.tiling_data_size, 80)
            self.assertEqual(result.metadata.mc2_context_count, 0)
            self.assertIn("original(x_in__, nullptr, y_out_, usrWorkspace, nullptr)", " ".join(source.split()))
            self.assertEqual(get_context().get_workspaces(), [("total_workspace", 32, 0)])
            self.assertFalse(list(Path(directory).glob("*_tiling_data.h")))
            self.assertIsInstance(self.run_info["tiling_data"], bytes)

    def test_collected_zero_workspace_keeps_workspace_context(self):
        self.run_info["workspaces"] = [0]
        with static_build() as directory:
            self._compile_without_tiling_lookup_or_probe(directory)
            self.assertEqual(get_context().get_workspaces(), [("total_workspace", 0, 0)])

    def _set_dynamic_output(self, initializer):
        output = self.op.outputs[0]
        self.op = self.op._replace(
            origin_outputs=[[output, dict(output)]],
            param_type_dynamic=True,
            param_type_list=["required", "optional", "dynamic"],
            init_value_list=[initializer],
        )
        self.run_info["clear_atomic"] = True

    def test_folded_dynamic_output_with_atomic_initialization_requires_opc(self):
        self._set_dynamic_output("0")
        with static_build() as directory:
            with self.assertRaisesRegex(ValueError, "atomic initialization for dynamic output groups"):
                self._compile(directory)

    def test_folded_dynamic_output_without_initializer_keeps_descriptor(self):
        self._set_dynamic_output(None)
        with static_build() as directory:
            result = self._compile(directory)
        self.assertEqual(result.metadata.fields["dynamicParamMode"], "folded_with_desc")
        self.assertEqual(result.metadata.fields["parameters"], [None, None, None, None])
        self.assertIn((3, 3), result.dfx_layout)

    def test_c310_sk_omits_only_its_empty_workspace_and_keeps_basic_dfx(self):
        set_current_compile_soc_info("Ascend950PR_9599")
        global_var_storage.global_storage_reset()
        self.run_info.update(workspaces=[0], enable_jit_sk_wrapper=True)
        with static_build() as directory:
            enable_aclgraph_sk()
            result = self._compile(directory)
            sk_source = Path(result.super_kernel_path).read_text()
            self.assertEqual(sk_source.count("(GM_ADDR)param[__asc_index++];"), 2)
            self.assertIn("0xFFFFFFFFFFFFFFFFULL", sk_source)
            self.assertIn("GM_ADDR workspace)", Path(result.path).read_text())
            self.assertEqual(result.dfx_layout, ((2, 1), (3, 1), (4, 1)))

    def test_known_sk_restrictions_reject_before_stub_source_generation(self):
        cases = (
            ("Ascend950PR_9599", "StaticTest", 1024, "local memory"),
            ("Ascend910B4", "MoeInitRoutingV2", 0, "blocked"),
            ("Ascend910B4", "MoeInitRoutingV3", 0, "blocked"),
            ("Ascend910B4", "MoeInitRoutingQuant", 0, "blocked"),
        )
        for soc, op_type, local_memory, reason in cases:
            for enable_sk in (False, True):
                with self.subTest(soc=soc, op_type=op_type, enable_sk=enable_sk), static_build() as directory:
                    set_current_compile_soc_info(soc)
                    global_var_storage.global_storage_reset()
                    self.op = self.op._replace(op_type=op_type)
                    self.run_info.update(local_memory_size=local_memory, enable_jit_sk_wrapper=enable_sk)
                    if enable_sk:
                        enable_aclgraph_sk()
                        with self.assertRaisesRegex(ValueError, reason + ".*; requires OPC"):
                            self._compile(directory)
                        self.assertFalse(list(Path(directory).iterdir()))
                    else:
                        result = self._compile(directory)
                        self.assertTrue(Path(result.path).is_file())
                        self.assertIsNone(result.super_kernel_path)
                        self.assertEqual(result.metadata.fields["supportSuperKernel"], 0)

    def test_collected_tiling_keeps_static_shape_validation(self):
        self.op.origin_inputs[0]["shape"] = [-1]
        tiling = TilingInfo()
        tiling.static_shape_flag = False
        with static_build() as directory:
            with mock.patch.object(compile_op_module, "get_tiling_info_by_tiling", return_value=tiling) as lookup:
                with self.assertRaisesRegex(ValueError, "static stub requires static shape"):
                    self._compile(directory)
            lookup.assert_called_once()

    def test_c310_collected_tiling_preserves_workspace_and_static_abi(self):
        cases = ((32, ()), (0, ()), (0, (0,)))
        for workspace, output_shape in cases:
            with self.subTest(workspace=workspace, output_shape=output_shape), static_build() as directory:
                set_current_compile_soc_info("Ascend950PR_9599")
                global_var_storage.global_storage_reset()
                self.run_info["workspaces"] = [workspace]
                self.op = self.op._replace(output_shape_depend_on_compute=list(output_shape))
                result = self._compile_without_tiling_lookup_or_probe(directory)
                source = Path(result.path).read_text()
                expected_workspaces = [("total_workspace", workspace, 0)] if workspace or output_shape else []
                self.assertEqual(get_context().get_workspaces(), expected_workspaces)
                self.assertEqual(result.symbols, ("resource_entry",))
                self.assertIsNone(result.oom_parameter_count)
                self.assertIn("__NPU_ARCH__ == 3510", source)
                self.assertNotIn("ffts_addr", source)
                self.assertFalse(list(Path(directory).glob("*_tiling_data.h")))
                if output_shape:
                    self.assertEqual(result.dfx_layout, ((2, 1), (3, 4), (12, 1), (4, 1)))
                    self.assertIn(
                        "original(x_in__, nullptr, y_out_, __ascendc_output_shape, usrWorkspace, nullptr)",
                        " ".join(source.split()),
                    )
                else:
                    self.assertEqual(result.dfx_layout, ((2, 1), (3, 1), (4, 1)))

    def test_collected_tiling_preserves_platform_value_depend_rules(self):
        for soc in PLATFORMS:
            with self.subTest(soc=soc), OpContext("static"), build_config(op_debug_config=""):
                set_current_compile_soc_info(soc)
                global_var_storage.global_storage_reset()
                tiling = compile_op_module.try_reuse_collected_tiling(
                    self.op, self.inferred, self.run_info, {0: "optional"}
                )
                if soc == "Ascend950PR_9599":
                    self.assertIsNone(tiling)
                    self.op.origin_inputs[0]["const_value"] = [1] * 8
                    tiling = compile_op_module.try_reuse_collected_tiling(
                        self.op, self.inferred, self.run_info, {0: "optional"}
                    )
                self.assertIsNotNone(tiling)

    def test_tiling_dependencies_keep_complete_lookup_and_header(self):
        cases = product(PLATFORMS, ("oom", "group", "probe", "missing_key"))
        inferred = self.inferred
        for soc, case in cases:
            with self.subTest(soc=soc, case=case), static_build("oom" if case == "oom" else "") as directory:
                set_current_compile_soc_info(soc)
                global_var_storage.global_storage_reset()
                self.inferred = inferred
                if case == "group":
                    self.inferred = self.inferred._replace(
                        tiling_key_group_map={"0": ["1"]},
                        tiling_key_kernel_type={
                            "0": KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2,
                            "1": KernelMetaType.KERNEL_TYPE_MIX_AIC_1_1,
                        },
                    )
                elif case == "probe":
                    self.inferred = self.inferred._replace(no_set_kernel_type=True, tiling_key_kernel_type={})
                elif case == "missing_key":
                    self.inferred = self.inferred._replace(default_tiling_struct="TestTiling")
                tiling = TilingInfo()
                tiling.tiling_key = 0
                tiling.tiling_key_list = ["0"]
                tiling.static_workspace_size = 32
                tiling.tiling_data_size = 80
                tiling.file_content = "registered tiling header\n"
                with mock.patch.object(
                    compile_op_module, "get_tiling_info_by_tiling", return_value=tiling
                ) as lookup, mock.patch.object(
                    compile_op_module, "get_code_channel_v220_by_first_tiling_key", return_value=(CORE_TYPE_VEC, False)
                ) as probe:
                    result = self._compile(directory)
                lookup.assert_called_once()
                self.assertEqual(len(list(Path(directory).glob("*_tiling_data.h"))), 1)
                self.assertEqual(probe.call_count, int(case == "probe"))
                if case == "oom":
                    self.assertNotIn("tmpTilingSizeForOOM", Path(result.path).read_text())
                    self.assertIn("OOMCheckAddrRange(workspace, 32)", Path(result.path).read_text())

    def test_v2_collected_tiling_matches_complete_lookup(self):
        inferred = self.inferred
        cases = product((False, True), ("", "oom"), ([0], [32]))
        for no_register, debug, workspaces in cases:
            self.inferred = inferred._replace(
                default_tiling_struct="" if no_register else "TestData",
                tiling_key_struct_map={} if no_register else {"0": "TestData"},
                no_set_kernel_type=True,
                code_channel=compile_op_module.CORE_TYPE_MIX,
                default_kernel_type=KernelMetaType.KERNEL_TYPE_MAX,
                tiling_key_kernel_type={},
            )
            self.run_info["workspaces"] = workspaces
            with self.subTest(no_register=no_register, debug=debug, workspaces=workspaces):
                results = []
                for full in (True, False):
                    global_var_storage.global_storage_reset()
                    global_var_storage.set_variable("ascendc_tiling_no_register", no_register)
                    with static_build(debug) as directory:
                        if full:
                            with mock.patch.object(compile_op_module, "try_reuse_collected_tiling", return_value=None):
                                result = self._compile(directory)
                        else:
                            result = self._compile(directory)
                        self.assertEqual(bool(list(Path(directory).glob("*_tiling_data.h"))), full)
                        self.assertIsNone(result.metadata.tiling_data_size)
                        results.append((Path(result.path).read_text(), result._replace(path="")))
                self.assertEqual(*results)

    def test_normal_opc_keeps_complete_tiling_before_compilation(self):
        tiling = TilingInfo()
        tiling.file_content = "ordinary OPC tiling header\n"
        for soc in PLATFORMS:
            with self.subTest(soc=soc), static_build() as directory:
                set_current_compile_soc_info(soc)
                global_var_storage.global_storage_reset()
                with mock.patch.object(
                    compile_op_module, "get_tiling_info_by_tiling", return_value=tiling
                ) as lookup, mock.patch.object(
                    compile_op_module.KernelSpecCompilation,
                    "create",
                    side_effect=RuntimeError("ordinary OPC compilation reached"),
                ):
                    with self.assertRaisesRegex(RuntimeError, "ordinary OPC compilation reached"):
                        self._compile(directory, stub=False)
                lookup.assert_called_once()
                self.assertEqual(len(list(Path(directory).glob("*_tiling_data.h"))), 1)

    def test_c310_collected_tiling_matches_complete_tiling_stub(self):
        for kernel_type in (
            KernelMetaType.KERNEL_TYPE_AIV_ONLY,
            KernelMetaType.KERNEL_TYPE_MIX_AIC_1_1,
            KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2,
        ):
            results = []
            self.inferred = self.inferred._replace(tiling_key_kernel_type={"0": kernel_type})
            for complete_tiling in (True, False):
                with self.subTest(
                    kernel_type=kernel_type, complete_tiling=complete_tiling
                ), static_build() as directory:
                    set_current_compile_soc_info("Ascend950PR_9599")
                    global_var_storage.global_storage_reset()
                    if complete_tiling:
                        tiling = TilingInfo()
                        tiling.tiling_key = self.run_info["tiling_key"]
                        tiling.static_workspace_size = 32
                        tiling.tiling_data_size = 80
                        tiling.tiling_data = self.run_info["tiling_data"]
                        tiling.block_num = self.run_info["block_dim"]
                        tiling.clear_atomic = self.run_info["clear_atomic"]
                        tiling.local_memory_size = self.run_info["local_memory_size"]
                        tiling.raw_run_info = dict(self.run_info, tiling_data=tiling.tiling_data.hex())
                        get_context().add_workspace("total_workspace", size=32)
                        with mock.patch.object(
                            compile_op_module, "try_reuse_collected_tiling", return_value=None
                        ), mock.patch.object(compile_op_module, "get_tiling_info_by_tiling", return_value=tiling):
                            result = self._compile(directory)
                    else:
                        result = self._compile_without_tiling_lookup_or_probe(directory)
                    results.append((Path(result.path).read_bytes(), result._replace(path="")))
            self.assertEqual(*results)


def make_compile_info(op, kernel_type, group_key, hard_sync):
    info = CompileInfo()
    info.src_file = "original.cpp"
    info.origin_func_name = "original"
    info.op_type = op.op_type
    info.kernel_name = op.kernel_name
    info.code_channel = CORE_TYPE_VEC
    info.hard_sync = hard_sync
    info.tiling_key_list = ["0"]
    if kernel_type is not None:
        info.no_set_kernel_type = False
        info.tiling_key_kernel_type = {"0": kernel_type}
    if group_key is not None:
        info.tiling_key_group_map = {"0": ["1"]}
        info.tiling_key_kernel_type["0"] = KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2
        info.tiling_key_kernel_type["1"] = KernelMetaType.KERNEL_TYPE_MIX_AIC_1_1
    info.dump_info = {"dump_type": "", "dump_size": 1024}
    return info


def make_tiling_info(key):
    tiling = TilingInfo()
    tiling.tiling_key = key
    tiling.tiling_key_list = [str(tiling.tiling_key)]
    tiling.tiling_data = bytes(80)
    tiling.tiling_data_size = 80
    tiling.block_num = 1
    tiling.clear_atomic = False
    tiling.raw_run_info = {
        "tiling_key": tiling.tiling_key,
        "tiling_data": tiling.tiling_data.hex(),
        "block_dim": 1,
        "clear_atomic": False,
        "workspaces": [],
        "schedule_mode": 0,
        "local_memory_size": -1,
        "aicpu_block_dim": 0,
        "tiling_cond": -1,
    }
    return tiling


class TestStaticKernelStub(unittest.TestCase):
    def _generate_stub(
        self,
        kernel_type=None,
        *,
        op=None,
        group_key=None,
        soc="Ascend910B4",
        debug="oom",
        compile_options=(),
        mllvm_options=(),
        enable_sk=False,
        hard_sync=False,
        no_register=False,
    ):
        set_current_compile_soc_info(soc)
        global_var_storage.global_storage_reset()
        global_var_storage.set_variable("ascendc_short_soc_version", PLATFORMS[soc])
        global_var_storage.set_variable("ascendc_tiling_no_register", no_register)
        if op is None:
            op = make_op_info()
        info = make_compile_info(op, kernel_type, group_key, hard_sync)
        tiling = make_tiling_info(group_key if group_key is not None else 0)
        with static_build(debug) as directory:
            if enable_sk:
                enable_aclgraph_sk()
            DFXSectionGenerator().dfx_info_reset(op)
            options = CompileOptionTuple(["-DDORIG_DTYPE_X=DT_FLOAT", *compile_options], list(mllvm_options))
            result = write_static_kernel_stub(
                info,
                op,
                options,
                tiling,
                directory,
                "resource_entry",
                generate_wrapper=compile_op_module.gen_op_stub_kernel_func,
                enable_jit_sk_wrapper=enable_sk,
            )
            stub = Path(result.path).read_text()
            self.sk_source = Path(result.super_kernel_path).read_text() if enable_sk else None
            self.generated_files = tuple(path.name for path in Path(directory).iterdir())
        return result, stub

    def test_none_tiling_static_entries_have_dfx_without_dynamic_oom_offsets(self):
        cores = [kind for kind, _, _ in CORE_CASES]
        parameters = (
            {},
            {"optional_input": False},
            {"optional_output": True},
            {"tensor_group": True},
            {"mc2_ctx": ("ctx0",)},
            {"output_shape": (0,)},
        )
        for soc, core, sk, debug, params in product(PLATFORMS, cores, (False, True), ("", "oom"), parameters):
            with self.subTest(soc=soc, core=core, sk=sk, debug=debug, params=params):
                result, source = self._generate_stub(
                    core, soc=soc, enable_sk=sk, debug=debug, no_register=True, op=make_op_info(**params)
                )
                self.assertIsNone(result.metadata.tiling_data_size)
                self.assertNotIn((7, 1), result.dfx_layout)
                self.assertIn("struct AscendCInfoMetaDFX {", source)
                for symbol in result.symbols:
                    self.assertIn(f"AscendCInfoMetaDFX {symbol}_dfx_section", source)
                self.assertNotIn("tmpTilingSizeForOOM", source)
                self.assertNotIn(" = g_custom_tiling_size_meta_", source)
                self.assertIn("nullptr", source)
                if debug:
                    self.assertIn("OOMInit()", source)
                    self.assertIn("OOMCheckAddrRange(y_out_, 32)", source)
                    if params.get("tensor_group"):
                        self.assertIn("OOMCheckTensorListRange(x_in__", source)
                    if params.get("output_shape"):
                        self.assertIn("OOMCheckAddrRange(__ascendc_output_shape, 96)", source)
                if sk:
                    self.assertIn("param[__asc_index++]", self.sk_source)
                    self.assertNotIn("GM_ADDR tiling", self.sk_source)
                    self.assertNotIn("OOMInit()", self.sk_source)
                self.assertFalse(any("meta_info" in name for name in self.generated_files))

    def test_none_tiling_ordinary_opc_still_defers_dfx(self):
        set_current_compile_soc_info("Ascend910B4")
        global_var_storage.global_storage_reset()
        global_var_storage.set_variable("ascendc_tiling_no_register", True)
        tensor = {"param_name": "x", "shape": [8], "dtype": "float32"}
        op = OpInfo(inputs=[tensor], outputs=[dict(tensor, param_name="y")], mc2_ctx=[])
        info = CompileInfo()
        info.code_channel = CORE_TYPE_VEC
        info.tiling_key_list = ["0"]
        tiling = TilingInfo()
        tiling.tiling_key = 0
        dfx = DFXSectionGenerator()
        with OpContext("static"), build_config(op_debug_config=""):
            dfx.dfx_info_reset(op)
            dfx.generate_dfx_binary(info, op, tiling)
            early = dfx.generate_dfx_section("0", tiling, "entry", info)
            deferred = dfx.generate_dfx_section_without_tiling_register("0", tiling, {}, "entry")
        self.assertNotIn("AscendCInfoMetaDFX entry_dfx_section", early)
        self.assertIn("AscendCInfoMetaDFX entry_dfx_section", deferred)

    def test_metadata_keeps_selected_core_ratio_and_sk_entries(self):
        for soc, (kind, core, ratio), sk in product(PLATFORMS, CORE_CASES, (False, True)):
            with self.subTest(soc=soc, kind=kind, sk=sk):
                stub, _ = self._generate_stub(kind, soc=soc, enable_sk=sk, debug="")
                fields = stub.metadata.fields
                self.assertEqual(fields["coreType"], core)
                self.assertEqual(fields.get("taskRation"), ratio)
                self.assertEqual(fields["kernelName"], "resource_entry")
                self.assertEqual(fields["supportSuperKernel"], int(sk))
                if sk:
                    self.assertEqual(fields["split_mode"], 4)
                    names = fields["sub_operator_kernel_name"].values()
                    self.assertEqual(
                        tuple(item["func_name"] for item in names),
                        tuple(symbol + "_static_sk" for symbol in stub.symbols),
                    )

    def test_aclgraph_sk_compacts_optional_arguments_and_restores_codegen_state(self):
        for soc in PLATFORMS:
            with self.subTest(soc=soc):
                result, stub = self._generate_stub(soc=soc, debug="", enable_sk=True)
                sk_file = Path(result.super_kernel_path).name
                self.assertEqual(sk_file, "static_test_static_sk_stub_kernel.cpp")
                self.assertEqual([name for name in self.generated_files if "static_sk" in name], [sk_file])
                self.assertNotIn("static_kernel_sk_stub.inc", self.generated_files)
                self.assertIn("GM_ADDR x_in__ = (GM_ADDR)param[__asc_index++];", self.sk_source)
                self.assertIn("GM_ADDR y_out_ = (GM_ADDR)param[__asc_index++];", self.sk_source)
                self.assertIn(
                    "original(x_in__, nullptr, y_out_, usrWorkspace, nullptr)", " ".join(self.sk_source.split())
                )
                self.assertIn("#if defined(auto_gen_original_kernel)", self.sk_source)
                self.assertIn("__sk__ void auto_gen_original_kernel", self.sk_source)
                self.assertNotIn("GM_ADDR tiling", self.sk_source)
                self.assertNotIn(".ascend.static_stub", self.sk_source)
                self.assertEqual(result.dfx_layout, ((2, 1), (3, 1), (4, 1)))
                self.assertIn("[aicore] void resource_entry(", stub)
                self.assertFalse(global_var_storage.get_variable("ascendc_enable_super_kernel"))

    def test_mix_sk_keeps_resource_symbol_macros_and_core_guards(self):
        self._generate_stub(kernel_type=KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, debug="", enable_sk=True)
        self.assertIn("defined(__DAV_CUBE__)", self.sk_source)
        self.assertIn("defined(__DAV_VEC__)", self.sk_source)
        self.assertEqual(self.sk_source.count("__sk__ void auto_gen_original_kernel"), 2)
        self.assertNotIn("uint64_t args_offset", self.sk_source)

    def test_grouped_slave_sk_requires_opc_before_replacing_resource_wrapper(self):
        with self.assertRaisesRegex(ValueError, "grouped slave tiling key requires OPC"):
            self._generate_stub(
                kernel_type=KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, group_key=1, debug="", enable_sk=True
            )

    def test_grouped_master_sk_preserves_resource_macro_entries(self):
        self._generate_stub(kernel_type=KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, group_key=0, debug="", enable_sk=True)
        self.assertEqual(self.sk_source.count("__sk__ void auto_gen_original_kernel"), 2)

    def test_sk_optional_output_and_tensor_list_use_the_compacted_descriptor_layout(self):
        result, _ = self._generate_stub(
            debug="ccec_O0,ccec_g", enable_sk=True, op=make_op_info(tensor_group=True, optional_output=True)
        )
        self.assertEqual(self.sk_source.count("(GM_ADDR)param[__asc_index++];"), 3)
        self.assertIn(
            "original(x_in__, nullptr, y_out_, nullptr, usrWorkspace, nullptr)", " ".join(self.sk_source.split())
        )
        self.assertEqual(result.dfx_layout[0], (2, 3))
        self.assertEqual(result.super_kernel_compile_options, ("-O0", "-g"))

    def test_sk_oom_preserves_opc_wrapper_behavior_and_compile_options(self):
        for soc in PLATFORMS:
            for kernel_type in (None, KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2):
                with self.subTest(soc=soc, kernel_type=kernel_type):
                    result, stub = self._generate_stub(
                        soc=soc, kernel_type=kernel_type, debug="oom,ccec_O0,ccec_g", enable_sk=True
                    )
                    self.assertIn("AscendC::OOMInit();", stub)
                    self.assertIn("OOMCheckAddrRange(x_in__, 32)", stub)
                    self.assertNotIn("OOMInit", self.sk_source)
                    self.assertNotIn("OOMCheckAddrRange", self.sk_source)
                    self.assertIn(
                        "original(x_in__, nullptr, y_out_, usrWorkspace, nullptr)", " ".join(self.sk_source.split())
                    )
                    self.assertIsNotNone(result.oom_parameter_count)
                    self.assertIn("-DASCENDC_OOM=1", result.compile_options)
                    expected_sk_options = ["-DASCENDC_OOM=1"]
                    if soc == "Ascend950PR_9599":
                        expected_sk_options += ["-mllvm", "-cce-block-local-relocate=false"]
                    expected_sk_options += ["-O0", "-g"]
                    self.assertEqual(result.super_kernel_compile_options, tuple(expected_sk_options))
                    self.assertFalse(global_var_storage.get_variable("ascendc_enable_super_kernel"))

    def test_optional_input_and_oom_share_static_layout(self):
        result, stub = self._generate_stub()
        self.assertIn("original(x_in__, nullptr, y_out_", " ".join(stub.split()))
        self.assertIn("OOMCheckAddrRange(x_in__, 32)", stub)
        self.assertIn("OOMCheckAddrRange(y_out_, 32)", stub)
        self.assertIn('section (".ascend.meta.resource_entry")', stub)
        self.assertEqual(3, len(result.dfx_layout))
        self.assertEqual(3, result.oom_parameter_count)
        self.assertEqual(48, build_oom_metadata(9, result.oom_parameter_count)["opParaSize"])

    def test_oom_with_ccec_debug_options_returns_bisheng_flags(self):
        result, _ = self._generate_stub(debug="oom,ccec_O0,ccec_g")
        self.assertEqual(result.compile_options[-3:], ("-DASCENDC_OOM=1", "-O0", "-g"))

    def test_option_conversion_preserves_opc_mutation_and_is_idempotent(self):
        legacy = "-cce-aicore-dcci-before-kernel-end=false"
        other = "-cce-aicore-record-overflow=false"
        options = CompileOptionTuple(["-O3", "-mllvm", legacy], [legacy, "-mllvm", other])
        changes = compile_op_module.check_custom_dcci_end_false(options)
        self.assertEqual(options.compile_options, ["-O3", "--cce-no-dcache-flush"])
        self.assertEqual(options.mllvm_options, ["-mllvm", other])
        self.assertEqual(changes.added, ("--cce-no-dcache-flush",))
        self.assertEqual(changes.removed, (legacy, legacy))
        second = compile_op_module.check_custom_dcci_end_false(options)
        self.assertEqual(second.added, ())
        self.assertEqual(second.removed, ())
        self.assertEqual(options.compile_options, ["-O3", "--cce-no-dcache-flush"])

    def test_c310_wrapper_option_conversion_is_returned_to_jit(self):
        legacy = "-cce-aicore-dcci-before-kernel-end=false"
        other = "-cce-aicore-record-overflow=false"
        for location, debug in product(("compile_options", "mllvm_options"), ("", "oom,ccec_O0,ccec_g")):
            with self.subTest(location=location, debug=debug):
                result, _ = self._generate_stub(
                    soc="Ascend950PR_9599", debug=debug, **{location: ("-mllvm", legacy, "-mllvm", other)}
                )
                self.assertIn("--cce-no-dcache-flush", result.compile_options)
                self.assertIn(legacy, result.remove_compile_options)
                self.assertNotIn(other, result.remove_compile_options)
                self.assertNotIn("-mllvm", result.remove_compile_options)
                self.assertNotIn(legacy, result.compile_options)
                if debug:
                    self.assertIn("-DASCENDC_OOM=1", result.compile_options)
                    self.assertEqual(result.compile_options[-2:], ("-O0", "-g"))

    def test_v220_wrapper_does_not_report_c310_option_conversion(self):
        legacy = "-cce-aicore-dcci-before-kernel-end=false"
        result, _ = self._generate_stub(debug="", compile_options=("-mllvm", legacy))
        self.assertNotIn("--cce-no-dcache-flush", result.compile_options)
        self.assertEqual(result.remove_compile_options, ())

    def test_pure_key_entry_and_kernel_type_ignore_whole_source_hard_sync(self):
        kinds = (
            (KernelMetaType.KERNEL_TYPE_AIC_ONLY, "K_TYPE_AIC"),
            (KernelMetaType.KERNEL_TYPE_AIV_ONLY, "K_TYPE_AIV"),
        )
        for soc, (kind, expected), enable_sk in product(PLATFORMS, kinds, (False, True)):
            with self.subTest(soc=soc, kind=kind, enable_sk=enable_sk):
                result, source = self._generate_stub(kind, soc=soc, debug="", enable_sk=enable_sk, hard_sync=True)
                self.assertEqual(result.symbols, ("resource_entry",))
                self.assertIn(expected + "} };", source)
                self.assertNotIn("K_TYPE_MIX_", source)
                self.assertEqual(source.count("resource_entry_kernel_type_section"), 1)
                self.assertNotIn((11, 1), result.dfx_layout)

    def test_inferred_kernel_type_keeps_hard_sync_entry_and_metadata(self):
        result, source = self._generate_stub(debug="", hard_sync=True)
        self.assertEqual(result.symbols, ("resource_entry_mix_aiv",))
        self.assertIn("K_TYPE_MIX_AIV_MAIN", source)
        self.assertEqual(source.count("resource_entry_mix_aiv_kernel_type_section"), 1)
        self.assertEqual(result.dfx_layout[0], (11, 1))

    def test_mix_entries_have_optional_layout_and_oom(self):
        cases = (
            (KernelMetaType.KERNEL_TYPE_MIX_AIV_1_0, ("resource_entry_mix_aiv",)),
            (KernelMetaType.KERNEL_TYPE_MIX_AIC_1_1, ("resource_entry_mix_aic", "resource_entry_mix_aiv")),
            (KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, ("resource_entry_mix_aic", "resource_entry_mix_aiv")),
        )
        for kind, symbols in cases:
            with self.subTest(kind=kind):
                result, stub = self._generate_stub(kind)
                self.assertEqual(result.symbols, symbols)
                self.assertEqual(result.dfx_layout[0][0], 11)
                self.assertEqual(len(result.dfx_layout), 4)
                self.assertEqual(result.oom_parameter_count, 3)
                self.assertIn("original(x_in__, nullptr, y_out_", " ".join(stub.split()))
                for symbol in symbols:
                    self.assertIn(f"{symbol}_dfx_section", stub)
                    self.assertIn(f"{symbol}_kernel_type_section", stub)
                if len(symbols) == 2:
                    self.assertNotIn("-D__ASCENDC_DEFINE_OP_SYSTEM_RUN_CFG__", result.compile_options)

    def test_mix_tensor_group_keeps_one_descriptor_slot(self):
        result, stub = self._generate_stub(KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, op=make_op_info(tensor_group=True))
        self.assertEqual(result.dfx_layout, ((11, 1), (2, 3), (3, 1), (4, 1)))
        self.assertEqual(result.oom_parameter_count, 3)
        self.assertIn("original(x_in__, nullptr, y_out_", " ".join(stub.split()))
        self.assertIn("OOMCheckTensorListRange(x_in__, 4)", stub)

    def test_mix_mc2_preserves_contexts_before_compacted_tensors(self):
        result, stub = self._generate_stub(
            KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, op=make_op_info(mc2_ctx=("ctx0", "ctx1"))
        )
        self.assertEqual(result.dfx_layout, ((11, 1), (6, 1), (6, 1), (2, 1), (3, 1), (4, 1)))
        self.assertEqual(result.oom_parameter_count, 3)
        self.assertIn("GM_ADDR ffts_addr, GM_ADDR ctx0, GM_ADDR ctx1, GM_ADDR x_in__", stub)
        self.assertIn("AscendC::SetHcclContext<0>(ctx0)", stub)
        self.assertIn("AscendC::SetHcclContext<1>(ctx1)", stub)
        self.assertIn("original(x_in__, nullptr, y_out_", " ".join(stub.split()))

    def test_mc2_sk_preserves_contexts_with_optional_slots_and_platform_prefixes(self):
        for soc, kernel_type, debug in SK_CASES:
            with self.subTest(soc=soc, kernel_type=kernel_type, debug=debug):
                result, stub = self._generate_stub(
                    kernel_type, op=make_op_info(mc2_ctx=("ctx0", "ctx1")), enable_sk=True, soc=soc, debug=debug
                )
                needs_ffts = soc == "Ascend910B4" and kernel_type == KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2
                prefix = ((11, 1),) if needs_ffts else ()
                self.assertEqual(result.dfx_layout, prefix + ((6, 1), (6, 1), (2, 1), (3, 1), (4, 1)))
                for source in (stub, self.sk_source):
                    self.assertIn("AscendC::SetHcclContext<0>(ctx0)", source)
                    self.assertIn("AscendC::SetHcclContext<1>(ctx1)", source)
                    self.assertIn("original(x_in__, nullptr, y_out_, usrWorkspace, nullptr)", " ".join(source.split()))
                self.assertIn("GM_ADDR ctx0 = (GM_ADDR)param[__asc_index++];", self.sk_source)
                self.assertIn("GM_ADDR ctx1 = (GM_ADDR)param[__asc_index++];", self.sk_source)
                self.assertLess(self.sk_source.index("GM_ADDR ctx1 ="), self.sk_source.index("GM_ADDR x_in__ ="))
                self.assertNotIn("GM_ADDR tiling", self.sk_source)
                self.assertFalse(global_var_storage.get_variable("ascendc_enable_super_kernel"))

    def test_computed_output_shape_preserves_hidden_buffer_with_optional_and_oom(self):
        result, stub = self._generate_stub(op=make_op_info(output_shape=(0,)))
        self.assertEqual(result.dfx_layout, ((2, 1), (3, 4), (12, 1), (4, 1)))
        self.assertEqual(result.oom_parameter_count, 4)
        self.assertIn("GM_ADDR y_out_, GM_ADDR __ascendc_output_shape, GM_ADDR workspace)", stub)
        self.assertIn(
            "original(x_in__, nullptr, y_out_, __ascendc_output_shape, usrWorkspace, nullptr)", " ".join(stub.split())
        )
        self.assertIn("OOMCheckAddrRange(__ascendc_output_shape, 96)", stub)

    def test_computed_output_shape_sk_preserves_compacted_buffers_and_call(self):
        for soc, kernel_type, debug in SK_CASES:
            with self.subTest(soc=soc, kernel_type=kernel_type, debug=debug):
                result, stub = self._generate_stub(
                    kernel_type, op=make_op_info(output_shape=(0,)), enable_sk=True, soc=soc, debug=debug
                )
                prefix = (
                    ((11, 1),)
                    if (soc == "Ascend910B4" and kernel_type == KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2)
                    else ()
                )
                self.assertEqual(result.dfx_layout, prefix + ((2, 1), (3, 4), (12, 1), (4, 1)))
                for source in (stub, self.sk_source):
                    self.assertIn(
                        "original(x_in__, nullptr, y_out_, __ascendc_output_shape, usrWorkspace, nullptr)",
                        " ".join(source.split()),
                    )
                unpacked = []
                for line in self.sk_source.splitlines():
                    if "= (GM_ADDR)param[__asc_index++];" in line:
                        unpacked.append(line.strip())
                names = (["ffts_addr"] if prefix else []) + ["x_in__", "y_out_", "__ascendc_output_shape", "workspace"]
                self.assertEqual(unpacked, [f"GM_ADDR {name} = (GM_ADDR)param[__asc_index++];" for name in names])
                self.assertNotIn("GM_ADDR tiling", self.sk_source)
                self.assertNotIn("OOMInit", self.sk_source)
                self.assertNotIn("OOMCheckAddrRange", self.sk_source)
                self.assertEqual(result.oom_parameter_count, 4 if debug else None)

    def test_grouped_static_stub_emits_only_requested_entries_with_dfx(self):
        for key in (0, 1):
            with self.subTest(key=key):
                result, stub = self._generate_stub(KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2, group_key=key)
                self.assertEqual(("resource_entry_mix_aic", "resource_entry_mix_aiv"), result.symbols)
                entry_declarations = [line for line in stub.splitlines() if line.startswith('extern "C"')]
                self.assertEqual(len(result.symbols), len(entry_declarations))
                for symbol, declaration, core in zip(result.symbols, entry_declarations, ("CUBE", "VEC")):
                    self.assertIn(f"void {symbol}(", declaration)
                    self.assertIn(f"g_ascendc_param_metadata_{symbol}[]", stub)
                    guard = f"#if TILING_KEY_VAR == 0UL && (defined(__DAV_{core}__) && __NPU_ARCH__ == 2201)"
                    self.assertIn(f"{guard}\nstatic const struct AscendCInfoMetaDFX {symbol}_dfx_section", stub)
                self.assertNotIn("static_test_1_mix_", stub)

    def test_c310_grouped_mix_uses_static_abi_and_oom_metadata(self):
        result, stub = self._generate_stub(
            KernelMetaType.KERNEL_TYPE_MIX_AIC_1_2,
            op=make_op_info(tensor_group=True, output_shape=(0,)),
            group_key=1,
            soc="Ascend950PR_9599",
        )
        self.assertEqual(result.symbols, ("resource_entry_mix_aic", "resource_entry_mix_aiv"))
        self.assertEqual(result.dfx_layout, ((2, 3), (3, 4), (12, 1), (4, 1)))
        self.assertEqual(result.oom_parameter_count, 4)
        self.assertIn("-DASCENDC_OOM=1", result.compile_options)
        self.assertIn(
            ("-mllvm", "-cce-block-local-relocate=false"), list(zip(result.compile_options, result.compile_options[1:]))
        )
        self.assertIn(
            "original(x_in__, nullptr, y_out_, __ascendc_output_shape, usrWorkspace, nullptr)", " ".join(stub.split())
        )
        self.assertNotIn("ffts_addr", stub)
        self.assertIn("B_TYPE_DEBUG_INFO, 8}, 0, 8", stub)
        self.assertIn("B_TYPE_DYNAMIC_PARAM, 4}, 0, 1", stub)
        self.assertIn("B_TYPE_OPTIONAL_PARAM, 4}, 0, 0", stub)
        for symbol, core in zip(result.symbols, ("CUBE", "VEC")):
            guard = f"defined(__DAV_{core}__) && __NPU_ARCH__ == 3510"
            self.assertIn(f'#if {guard}\nextern "C"', stub)
            self.assertIn(f"void {symbol}(", stub)
            self.assertIn(
                f"#if TILING_KEY_VAR == 0UL && ({guard})\nstatic const struct AscendCInfoMetaDFX {symbol}_dfx_section",
                stub,
            )
            self.assertIn("F_TYPE_FUNCTION_ENTRY_INFO, 12}, 0, 1UL", stub)

    def test_c310_single_core_writes_normal_debug_metadata(self):
        result, stub = self._generate_stub(soc="Ascend950PR_9599", debug="")
        self.assertEqual(result.symbols, ("resource_entry",))
        self.assertEqual(result.dfx_layout, ((2, 1), (3, 1), (4, 1)))
        self.assertIsNone(result.oom_parameter_count)
        self.assertIn("B_TYPE_DEBUG_INFO, 8}, 0, 0", stub)
        self.assertIn('#if defined(__DAV_VEC__) && __NPU_ARCH__ == 3510\nextern "C"', stub)
