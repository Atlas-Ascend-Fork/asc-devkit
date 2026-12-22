# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
"""JIT 静态桩的 tiling 复用、物理入口和编译选项。"""

import copy
import os
import re
from contextlib import contextmanager
from typing import NamedTuple, Optional

from asc_op_compile_base.common.buildcfg import get_current_build_config
from asc_op_compile_base.common.context import get_context
from .ascendc_common_utility import CommonUtility
from .ascendc_compile_base import get_compile_core_types
from .ascendc_compile_dfx import DFXSectionGenerator
from .ascendc_compile_gen_code import finalize_kernel_source, uses_workspace_offset
from .ascendc_compile_v220 import get_ktype_section_variable, get_v220_kernel_type_mix_flag
from .ascendc_constants import ASCENDC_OOM, CORE_TYPE_CUBE, CORE_TYPE_VEC
from .get_op_tiling import (
    TilingInfo,
    get_master_tiling_key_from_group,
    is_static_shape,
    static_post_process_of_workspace,
)
from .global_storage import global_var_storage
from .static_kernel_metadata import StaticKernelMetadata, prepare_static_kernel_metadata
from .static_kernel_platform import get_super_kernel_unsupported_reason
from .super_kernel_option_parse import parse_super_kernel_options


class StaticKernelStub(NamedTuple):
    path: str
    symbols: tuple
    dfx_layout: tuple
    oom_parameter_count: Optional[int]
    compile_options: tuple
    remove_compile_options: tuple = ()
    super_kernel_path: Optional[str] = None
    super_kernel_compile_options: tuple = ()
    metadata: Optional[StaticKernelMetadata] = None


class _StaticKernelEntry(NamedTuple):
    symbol: str
    core_guard: str
    code_channel: int


def write_static_kernel_stub(
    compile_info, op_info, options, tiling, directory, entry, *, generate_wrapper, enable_jit_sk_wrapper=False
):
    """按本次资源入口生成普通静态桩、可选的 SK 桩及配套元数据。"""
    is_c310 = CommonUtility.is_c310()
    _validate_static_stub_request(tiling, entry, is_c310)
    compile_tiling_key = _resolve_stub_compile_key(compile_info, tiling, enable_jit_sk_wrapper)
    entries = _resolve_static_kernel_entries(compile_info, tiling, entry, is_c310)
    symbols = tuple(target.symbol for target in entries)
    compile_info.src_file = os.path.basename(compile_info.src_file)

    # SK 使用独立的编译状态。恢复普通模式后再生成主入口，保留其 DFX 和选项变更。
    sk_path, sk_options = None, ()
    if enable_jit_sk_wrapper:
        sk_path, sk_options = _write_specialization_sk_stub(
            compile_info, op_info, options, tiling, directory, entries, generate_wrapper
        )
    option_changes = []
    workspace_idx = generate_wrapper(
        compile_info,
        op_info,
        options,
        tiling,
        "_static_stub",
        directory,
        jit_static_entries=tuple((target.symbol, target.core_guard) for target in entries),
        jit_compile_option_changes=option_changes,
    )
    dfx = DFXSectionGenerator()
    sections = _generate_static_entry_sections(compile_info, op_info, tiling, entries, compile_tiling_key, dfx)
    oom_enabled = "oom" in get_current_build_config("tir.op_debug_config")
    extra_options = _build_static_stub_options(option_changes, len(entries), workspace_idx, oom_enabled, is_c310)
    stub_path = _write_static_stub_include(compile_info.gen_kernel_func_file, directory, sections)

    dfx_layout = tuple((param.param_type.value, param.point_type.value) for param in dfx.params_base)
    metadata = prepare_static_kernel_metadata(
        compile_info, op_info, tiling, entry, symbols, dfx_layout, enable_jit_sk_wrapper=enable_jit_sk_wrapper
    )
    return StaticKernelStub(
        path=stub_path,
        symbols=symbols,
        dfx_layout=dfx_layout,
        oom_parameter_count=dfx.param_placeholder_num if oom_enabled else None,
        compile_options=extra_options,
        remove_compile_options=tuple(option for change in option_changes for option in change.removed),
        super_kernel_path=sk_path,
        super_kernel_compile_options=sk_options,
        metadata=metadata,
    )


def _validate_static_stub_request(tiling, entry, is_c310):
    if not (CommonUtility.is_v220() or is_c310):
        raise ValueError("static stub requires v220 or c310")
    # 全局 SK 模式会让普通入口也带上 __sk__，只能在生成 SK wrapper 时临时开启。
    if not tiling.static_shape_flag or global_var_storage.get_variable("ascendc_enable_super_kernel"):
        raise ValueError("static stub requires ordinary static compilation")
    if not DFXSectionGenerator().is_support:
        raise ValueError("static stub requires DFX metadata")
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", entry):
        raise ValueError("invalid resource entry")


def _resolve_stub_compile_key(compile_info, tiling, enable_jit_sk_wrapper):
    key = str(tiling.tiling_key)
    master_key, grouped = get_master_tiling_key_from_group(key, compile_info.tiling_key_group_map)
    if enable_jit_sk_wrapper and grouped and key != master_key:
        # 分组 slave 的 SK 符号重命名仍依赖资源中原有的 wrapper。
        raise ValueError("static SK stub with grouped slave tiling key requires OPC")
    # 入口符号按逻辑 key 生成，资源预处理命令使用 master key。
    return master_key if grouped else key


def _resolve_static_kernel_entries(compile_info, tiling, entry, is_c310):
    cores = get_compile_core_types(compile_info, str(tiling.tiling_key))
    mix, hard_sync = get_v220_kernel_type_mix_flag(compile_info, tiling)
    targets = {"cube": (CORE_TYPE_CUBE, "_mix_aic"), "vec": (CORE_TYPE_VEC, "_mix_aiv")}
    arch = 3510 if is_c310 else 2201
    entries = []
    for core in cores:
        channel, suffix = targets[core]
        symbol = entry + suffix if mix or hard_sync else entry
        guard = f"defined(__DAV_{core.upper()}__) && __NPU_ARCH__ == {arch}"
        entries.append(_StaticKernelEntry(symbol, guard, channel))
    if not (mix or hard_sync):
        compile_info.code_channel = entries[0].code_channel
    return entries


def _write_specialization_sk_stub(compile_info, op_info, options, tiling, directory, entries, generate_wrapper):
    """Generate the ACLGraph wrapper consumed after the resource's constant headers."""
    # 显式 SK 编译与 OPC 一致跳过 SIMT 探测，仍检查平台算子限制和 local memory。
    restriction = get_super_kernel_unsupported_reason(op_info.op_type, tiling.local_memory_size, lambda: False)
    if restriction is not None:
        raise ValueError(restriction.value + "; requires OPC")
    context = get_context()
    sk_settings = context.get_addition("super_kernel_sub_info") or {}
    if (
        context.get_addition("super_kernel_sub_combine") is not True
        or sk_settings.get("enable_super_kernel") is not True
        or sk_settings.get("super_kernel_sub_loc") != "middle"
    ):
        raise ValueError("static SK stub requires ACLGraph combine mode")
    sk_info = copy.deepcopy(compile_info)
    sk_info.super_kernel_info["sp_options"] = parse_super_kernel_options(sk_settings.get("super_kernel_options", ""))
    # SK 编译命令负责将该宏替换为物理入口名，SK_BIND 不定义该宏。
    symbol_macro = f"auto_gen_{sk_info.origin_func_name}_kernel"
    sk_entries = tuple((symbol_macro, target.core_guard) for target in entries)
    with _jit_sk_wrapper_context(op_info):
        generate_wrapper(
            sk_info,
            op_info,
            copy.deepcopy(options),
            tiling,
            "_static_sk_stub",
            directory,
            jit_static_entries=sk_entries,
            jit_sk_source_guard=f"defined({symbol_macro})",
        )
    sk_options = []
    oom_enabled = "oom" in get_current_build_config("tir.op_debug_config")
    _append_stub_debug_options(sk_options, oom_enabled, CommonUtility.is_c310())
    return sk_info.gen_kernel_func_file, tuple(sk_options)


@contextmanager
def _jit_sk_wrapper_context(op_info):
    """SK 生成器会修改全局模式和元数据，退出后普通入口必须重新收集 DFX。"""
    saved = {
        name: global_var_storage.get_variable(name)
        for name in ("ascendc_enable_super_kernel", "ascendc_sub_super_kernel_params", "ascendc_meta_info")
    }
    try:
        global_var_storage.set_variable("ascendc_enable_super_kernel", True)
        DFXSectionGenerator().dfx_info_reset(op_info)
        yield
    finally:
        for name, value in saved.items():
            global_var_storage.set_variable(name, value)
        DFXSectionGenerator().dfx_info_reset(op_info)


def _generate_static_entry_sections(compile_info, op_info, tiling, entries, compile_tiling_key, dfx):
    key = str(tiling.tiling_key)
    dfx.generate_dfx_binary(compile_info, op_info, tiling)
    # 显式核型与入口均按当前 key 生成，不能让整份源码的 hard_sync 覆盖纯核声明。
    use_explicit_kernel_type = not compile_info.no_set_kernel_type
    sections = []
    for target in entries:
        symbol = target.symbol
        compile_info.sub_core_type = target.code_channel
        if use_explicit_kernel_type:
            kernel_type = compile_info.tiling_key_kernel_type[key]
            sections.append(get_ktype_section_variable(symbol + "_kernel_type_section", symbol, kernel_type))
        sections.append(
            dfx.generate_dfx_section(
                key,
                tiling,
                symbol,
                compile_info,
                not use_explicit_kernel_type,
                compile_tiling_key=compile_tiling_key,
                jit_static_entry=True,
            )
        )
    return sections


def _build_static_stub_options(option_changes, core_count, workspace_idx, oom_enabled, is_c310):
    # 双侧 MIX 已由资源命令指定唯一负责定义系统配置的核。
    extra_options = []
    for changes in option_changes:
        extra_options.extend(changes.added)
    if core_count == 1:
        extra_options.append("-D__ASCENDC_DEFINE_OP_SYSTEM_RUN_CFG__")
    if uses_workspace_offset():
        extra_options += ["-UWORKSPACE_PARAM_OFFSET", f"-DWORKSPACE_PARAM_OFFSET={workspace_idx}"]
    _append_stub_debug_options(extra_options, oom_enabled, is_c310)
    return tuple(extra_options)


def _append_stub_debug_options(extra_options, oom_enabled, is_c310):
    # 两个对象共用 OOM 编译宏，地址范围注册只在普通入口生成。
    if oom_enabled:
        extra_options.append(f"-D{ASCENDC_OOM}=1")
        if is_c310:
            # C310 动态资源命令缺少 OPC 静态 OOM 所用的栈选项。
            extra_options += ["-mllvm", "-cce-block-local-relocate=false"]
    # 调试选项必须排在资源默认优化级别之后。
    CommonUtility.check_debug_options(extra_options)


def _write_static_stub_include(wrapper_path, directory, sections):
    with open(wrapper_path) as source:
        lines = source.readlines()
    path = os.path.join(directory, "static_kernel_stub.inc")
    with open(path, "w") as output:
        # 在 gen_kernel_fun 生成的文件保护宏结束前插入各入口的元数据。
        output.writelines(lines[:-1])
        output.writelines(sections)
        # Prove that aclrtc selected this branch and used the requested OOM macro.
        marker = (
            "\nstatic const unsigned char ascendc_static_stub_mode "
            '__attribute__((used, section(".ascend.static_stub"))) =\n'
            "#if defined(ASCENDC_OOM) && ASCENDC_OOM == 1\n2;\n#else\n1;\n#endif\n"
        )
        output.write(finalize_kernel_source(marker))
    return path


def try_reuse_collected_tiling(op_info, inferred_info, run_info, value_depends):
    """仅在采集结果足以生成静态桩时复用，否则由主流程执行原有 tiling 处理。"""
    if (
        run_info is None
        or not (CommonUtility.is_v220() or CommonUtility.is_c310())
        or (inferred_info.code_channel == -1 and inferred_info.no_set_kernel_type)
        or inferred_info.tiling_key_group_map
        or global_var_storage.get_variable("ascendc_enable_super_kernel")
    ):
        return None

    if global_var_storage.get_variable("ascendc_tiling_no_register"):
        # REGISTER_NONE_TILING 在内核读取时指定结构，无需检查 key 映射。
        uses_v2 = True
    elif inferred_info.default_tiling_struct:
        uses_v2 = True
        if str(run_info["tiling_key"]) not in inferred_info.tiling_key_struct_map:
            return None
    else:
        uses_v2 = False
        # 传统注册方式下，OOM 依赖注册定义中的 tiling 结构大小。
        if "oom" in get_current_build_config("tir.op_debug_config"):
            return None

    if not is_static_shape(
        op_info.origin_inputs,
        op_info.outputs,
        value_depends,
        op_info.param_type_list,
        enable_vd=CommonUtility.is_c310(),
    ):
        return None

    tiling_info = TilingInfo()
    tiling_info.tiling_key = run_info["tiling_key"]
    tiling_info.tiling_key_list = inferred_info.tiling_key_list
    tiling_info.tiling_data = run_info["tiling_data"]
    tiling_info.tiling_data_size = len(tiling_info.tiling_data)
    tiling_info.block_num = run_info["block_dim"]
    tiling_info.clear_atomic = run_info["clear_atomic"]
    tiling_info.schedule_mode = run_info.get("schedule_mode", 0)
    tiling_info.local_memory_size = run_info.get("local_memory_size", -1)
    tiling_info.static_workspace_size = sum(run_info["workspaces"])
    tiling_info.raw_run_info = dict(run_info, tiling_data=tiling_info.tiling_data.hex())
    tiling_info.tiling_info_completed = True
    # 与 get_tiling_info_v2 一致，零大小的 workspace 不写入上下文。
    if not uses_v2 or tiling_info.static_workspace_size > 0:
        static_post_process_of_workspace(
            get_context(), run_info, tiling_info.static_workspace_size, op_info.output_shape_depend_on_compute
        )
    return tiling_info
