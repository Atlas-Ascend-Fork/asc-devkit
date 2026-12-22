# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
"""Static JSON fields determined by the current compiler preparation."""

import copy
import json
from typing import NamedTuple, Optional

from asc_op_compile_base.common.buildcfg import get_current_build_config
from asc_op_compile_base.common.context import get_context
from asc_op_compile_base.common.deterministic import parse_levels
from .ascendc_common_utility import CommonUtility
from .ascendc_constants import CORE_TYPE_CUBE
from .global_storage import global_var_storage
from .cce_runtime import build_elf_platform_metadata
from .super_kernel_sub_op_compile import build_aclgraph_static_sk_options, build_sub_kernel_fields


class StaticKernelMetadata(NamedTuple):
    fields: dict
    tiling_data_size: Optional[int]
    mc2_context_count: int


def prepare_static_kernel_metadata(
    compile_info, op_info, tiling_info, entry, symbols, dfx_layout, *, enable_jit_sk_wrapper
):
    """Snapshot generation state before the compiler context is released."""
    context = get_context()
    core_type, ratio = _static_core_type(compile_info, tiling_info, entry, symbols)
    fields = build_elf_platform_metadata(core_type, ratio, any(kind == 11 for kind, _ in dfx_layout))
    fields.update(
        kernelName=entry,
        binFileName=compile_info.kernel_name,
        binFileSuffix=".o",
        blockDim=tiling_info.block_num,
        parameters=build_parameter_initialization(op_info, tiling_info.clear_atomic),
        tiling_data=tiling_info.tiling_data.hex(),
        memoryStamping=[],
        supportSuperKernel=int(enable_jit_sk_wrapper),
    )
    workspaces = context.get_workspaces()
    if workspaces:
        fields["workspace"] = {
            "num": len(workspaces),
            "size": [size for _, size, _ in workspaces],
            "type": [kind for _, _, kind in workspaces],
        }
    fields.update(build_context_metadata(context, merge_platform_fields=True))
    if tiling_info.static_shape_flag and op_info.mc2_ctx:
        fields["runInfo"] = _prepare_jit_mc2_run_info(context, tiling_info)
    fields.update(build_tiling_metadata(op_info, tiling_info))
    for key, option, parameters in (
        ("optionalInputMode", "optional_input_mode", op_info.inputs),
        ("optionalOutputMode", "optional_output_mode", op_info.outputs),
    ):
        if parameters and context.get_addition(option) == "gen_placeholder":
            fields[key] = "gen_placeholder"
    if enable_jit_sk_wrapper:
        fields.update(_static_super_kernel_metadata(compile_info, tiling_info, core_type, ratio, symbols))
    # Explicit and unregistered tiling declarations obtain sizeof from the final device object.
    size = tiling_info.tiling_data_size
    if compile_info.tiling_key_struct_map or global_var_storage.get_variable("ascendc_tiling_no_register"):
        size = None
    return StaticKernelMetadata(fields, size, len(op_info.mc2_ctx or ()))


def _static_core_type(compile_info, tiling_info, entry, symbols):
    if symbols == (entry,):
        return ("AiCore" if compile_info.code_channel == CORE_TYPE_CUBE else "VectorCore"), None
    if not compile_info.no_set_kernel_type:
        from .ascendc_compile_gen_json import _get_kernel_type_dict

        return "MIX", _get_kernel_type_dict(compile_info, str(tiling_info.tiling_key))["taskRation"]
    if len(symbols) == 1:
        return "MIX", "1:0" if compile_info.code_channel == CORE_TYPE_CUBE else "0:1"
    return "MIX", "1:" + str(tiling_info.task_ration)


def _static_super_kernel_metadata(compile_info, tiling_info, core_type, ratio, symbols):
    settings = get_context().get_addition("super_kernel_sub_info")
    _, flags = build_aclgraph_static_sk_options(settings, tiling_info.block_num, compile_info.op_type)
    if core_type == "MIX":
        prefix = "dav-" + CommonUtility.get_chip_version() + "-"
        cores = {"0:1": ("vec",), "1:0": ("cube",), "1:1": ("cube", "vec"), "1:2": ("cube", "vec")}[ratio]
        arches = tuple(prefix + core for core in cores)
        kernel_type = {
            "0:1": "KERNEL_TYPE_MIX_AIV_1_0",
            "1:0": "KERNEL_TYPE_MIX_AIC_1_0",
            "1:1": "KERNEL_TYPE_MIX_AIC_1_1",
            "1:2": "KERNEL_TYPE_MIX_AIC_1_2",
        }[ratio]
    else:
        arches = ("AiCore",)
        kernel_type = "KERNEL_TYPE_AIC_ONLY" if core_type == "AiCore" else "KERNEL_TYPE_AIV_ONLY"
    names = {
        arch: {"func_name": symbol + "_static_sk", "obj_files": compile_info.kernel_name + ".o"}
        for arch, symbol in zip(arches, symbols)
    }
    return {
        "sub_operator_op_type": compile_info.op_type,
        **build_sub_kernel_fields(kernel_type, names, dict(flags)),
        "split_mode": 4,
    }


def build_parameter_initialization(op_info, clear_atomic):
    """JIT 始终保留全部逻辑输出槽和末尾的 workspace 槽。"""
    parameters = [None] * (len(op_info.inputs) + len(op_info.outputs) + 1)
    if clear_atomic and op_info.init_value_list is not None:
        for index, (output, value) in enumerate(zip(op_info.outputs, op_info.init_value_list)):
            if value is None:
                continue
            # Python 入口可能已把动态输出组折叠为首个描述，JIT 还需检查原始输出。
            original = op_info.origin_outputs
            if isinstance(output, list) or (
                original is not None and index < len(original) and isinstance(original[index], list)
            ):
                raise ValueError("atomic initialization for dynamic output groups requires OPC")
            if value.isdigit():
                initializer = {"dtype": output["dtype"], "init_value": int(value)}
            else:
                initializer = parse_scalar_initializer(output, value)
            parameters[len(op_info.inputs) + index] = initializer
    return parameters


def parse_scalar_initializer(output, value):
    """解析 ScalarVar 或按输出 dtype 选择对应的 ScalarVar。"""
    parsed = json.loads(value)
    if parsed["is_list"]:
        parsed = parsed[output["dtype"]]
    return {"dtype": parsed["type"], "init_value": parsed["value"]}


def build_context_metadata(context, *, merge_platform_fields=False):
    result = {}
    aicore_num = context.get_addition("_op_aicore_num")
    vectorcore_num = context.get_addition("_op_vectorcore_num")
    has_core_counts = aicore_num is not None and vectorcore_num is not None
    if has_core_counts:
        result["platformInfo"] = {"cubeCoreCnt": int(aicore_num), "vectorCoreCnt": int(vectorcore_num)}
    levels = parse_levels(context.get_addition("deterministic_level_filter"))
    if levels is not None:
        result["deterministicLevels"] = list(levels)
    level = get_current_build_config("deterministic_level")
    if level is not None:
        try:
            level = int(str(level).strip())
        except (ValueError, TypeError):
            level = -1
        if level != -1:
            result.setdefault("platformInfo", {})["deterministicLevel"] = level
    pcie_through = context.get_addition("pcie_through_flag")
    if pcie_through is not None:
        # OPC 未同时指定两种核数时会重建 platformInfo，JIT 保留已写入的确定性等级。
        if not has_core_counts and not merge_platform_fields:
            result["platformInfo"] = {}
        result.setdefault("platformInfo", {})["pcie_through_flag"] = pcie_through
    return result


def _prepare_jit_mc2_run_info(context, tiling_info):
    run_info = copy.deepcopy(tiling_info.raw_run_info)
    if context.get_addition("static_stub_run_info") is None:
        return run_info
    for key in ("aicpu_block_dim", "tiling_cond"):
        if run_info.get(key) is None:
            raise ValueError("MC2 runInfo requires " + key)
    if tiling_info.local_memory_size == -1:
        raise ValueError("MC2 runInfo requires a known local_memory_size")
    run_info = {
        key: run_info[key]
        for key in (
            "aicpu_block_dim",
            "block_dim",
            "clear_atomic",
            "local_memory_size",
            "schedule_mode",
            "tiling_cond",
            "tiling_data",
            "tiling_key",
            "workspaces",
        )
    }
    # Collected bools must match the static MC2 loader's uint32_t field.
    run_info["clear_atomic"] = int(run_info["clear_atomic"])
    return run_info


def build_tiling_metadata(op_info, tiling_info):
    result = {}
    if tiling_info.static_shape_flag and tiling_info.schedule_mode != 0:
        result["schedule_mode"] = tiling_info.schedule_mode
    if tiling_info.local_memory_size != -1:
        result["localMemorySize"] = tiling_info.local_memory_size
    if getattr(op_info, "param_type_dynamic", False):
        result["dynamicParamMode"] = "folded_with_desc"
    return result


def build_parameter_size_metadata(tiling_structure_size, oom_parameter_count):
    if oom_parameter_count is None:
        return {"opParaSize": int(tiling_structure_size + 8)}
    from .ascendc_compile_gen_json import build_oom_metadata

    return build_oom_metadata(tiling_structure_size, oom_parameter_count)
