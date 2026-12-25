#!/usr/bin/python
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""
super kernel sub op compile
"""

import os
import subprocess
from threading import RLock
from types import SimpleNamespace
from asc_op_compile_base.common.context import get_context
from asc_op_compile_base.common.context.op_context import OpContext
from asc_op_compile_base.common.error_mgr import raise_tbe_python_err, TBE_DEFAULT_PYTHON_ERROR_CODE
from .global_storage import global_var_storage
from .ascendc_common_utility import CommonUtility
from asc_op_compile_base.common.utils.log_utils import CompileStage, AscendCLogLevel
from .ascendc_constants import KernelMetaType, STR_TO_KERNEL_TYPE_V220
from .super_kernel_utility import run_local_cmd
from .super_kernel_constants import (
    FUNC_STR,
    OBJ_FILES_STR,
    AI_CORE_STR,
    SuperKernelStreamFusionMode,
    SuperKernelEarlyStartMode,
    SuperKernelFeedSyncAllMode,
)


_ACLGRAPH_STATIC_SK_FLAGS = {
    "sub_operator_early_start_set_flag": "ascendc_sub_super_kernel_early_start_set_flag",
    "sub_operator_early_start_wait_flag": "ascendc_sub_super_kernel_early_start_wait_flag",
    "sub_operator_call_dcci_before_kernel_start": "ascendc_sub_super_kernel_call_dcci_before_kernel_start",
    "sub_operator_call_dcci_after_kernel_end": "ascendc_sub_super_kernel_call_dcci_after_kernel_end",
    "sub_operator_call_dcci_disable_on_kernel": "ascendc_sub_super_kernel_call_dcci_disable_on_kernel",
}
_ACLGRAPH_STATIC_SK_LOCK = RLock()


def match_kernel_name_patern(op_type, op_list, use_regex=False):
    """Match op_type against op_list. If use_regex is True, treat list items as regex patterns."""
    if use_regex:
        # Import lazily because compile_op imports this module.
        from .compile_op import _match_regex

        return any(_match_regex(pattern, op_type) for pattern in op_list)
    return op_type in op_list


def _get_dcci_option_lists(compile_info):
    sp_options = compile_info.super_kernel_info["sp_options"]
    return {
        "before": [
            value.strip() for value in sp_options.get("dcci-before-kernel-start", "").split(",") if value.strip()
        ],
        "after": [value.strip() for value in sp_options.get("dcci-after-kernel-end", "").split(",") if value.strip()],
        "disable": [
            value.strip() for value in sp_options.get("dcci-disable-on-kernel", "").split(",") if value.strip()
        ],
    }


def _set_dcci_option_flags(match_key, option_lists, use_regex):
    option_flags = (
        ("before", "ascendc_sub_super_kernel_call_dcci_before_kernel_start"),
        ("after", "ascendc_sub_super_kernel_call_dcci_after_kernel_end"),
        ("disable", "ascendc_sub_super_kernel_call_dcci_disable_on_kernel"),
    )
    for option_name, variable_name in option_flags:
        if match_kernel_name_patern(match_key, option_lists[option_name], use_regex):
            global_var_storage.set_variable(variable_name, True)


def _set_dynamic_dcci_option_flags():
    global_var_storage.set_variable("ascendc_sub_super_kernel_call_dcci_before_kernel_start", True)
    global_var_storage.set_variable("ascendc_sub_super_kernel_call_dcci_after_kernel_end", True)
    global_var_storage.set_variable("ascendc_sub_super_kernel_call_dcci_disable_on_kernel", False)


def _should_skip_gm_dcci(compile_info, option_lists, is_sub_combine):
    if is_sub_combine:
        return match_kernel_name_patern(
            compile_info.kernel_name, option_lists["before"], use_regex=True
        ) or match_kernel_name_patern(compile_info.kernel_name, option_lists["after"], use_regex=True)
    return compile_info.op_type in (option_lists["disable"] + option_lists["before"] + option_lists["after"])


def gen_gm_get_set_value_dcci_compile_options(compile_option_tuple, compile_info, is_static_shape):
    if not is_static_shape:
        # Dynamic ops use dcci before and after the kernel by default.
        _set_dynamic_dcci_option_flags()
        return

    option_lists = _get_dcci_option_lists(compile_info)
    is_sub_combine = get_context().get_addition("super_kernel_sub_combine") is True
    match_key = compile_info.kernel_name if is_sub_combine else compile_info.op_type
    _set_dcci_option_flags(match_key, option_lists, use_regex=is_sub_combine)
    if _should_skip_gm_dcci(compile_info, option_lists, is_sub_combine):
        return
    if is_sub_combine and compile_info.super_kernel_info["sp_options"].get("dcci-disable-on-kernel", "") == "":
        return
    compile_option_tuple.compile_options.append("-D__ASCENDC_SUPER_KERNEL_ENABLE_GM_GET_SET_VALUE_DCCI__")


def add_auto_early_start_options(compile_option_tuple, compile_info):
    # Preserve native synchronization points and advertise only missing directions via the wrapper.
    if not compile_info.super_kernel_early_start_wait_flag:
        compile_option_tuple.compile_options.append("-D__ASCENDC_AUTO_INSERT_WAIT_PRE_TASK_END")
        compile_info.super_kernel_early_start_wait_flag = True
    if not compile_info.super_kernel_early_start_set_flag:
        compile_option_tuple.compile_options.append("-D__ASCENDC_AUTO_INSERT_SET_NEXT_TASK_START")
        compile_info.super_kernel_early_start_set_flag = True


def gen_sub_super_kernel_early_start_compile_options(compile_option_tuple, compile_info):
    if get_context().get_addition("super_kernel_sub_combine") is True:
        sp_options = compile_info.super_kernel_info.get("sp_options", {})
        if sp_options.get("early-start", "0") == "1" and sp_options.get("debug-sync-all", "0") != "1":
            add_auto_early_start_options(compile_option_tuple, compile_info)
            if compile_info.super_kernel_early_start_set_flag or compile_info.super_kernel_early_start_wait_flag:
                compile_option_tuple.compile_options.append("-D__ASCENDC_SUPERKERNEL_EARLY_START_V3")
            if compile_info.super_kernel_early_start_set_flag:
                compile_option_tuple.compile_options.append("-D__ASCENDC_ENABLE_SET_NEXT_TASK_START")
                global_var_storage.set_variable("ascendc_sub_super_kernel_early_start_set_flag", True)
            if compile_info.super_kernel_early_start_wait_flag:
                compile_option_tuple.compile_options.append("-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END")
                global_var_storage.set_variable("ascendc_sub_super_kernel_early_start_wait_flag", True)
        return
    early_start_mode = compile_info.super_kernel_info["sp_options"].get(
        "early-start", SuperKernelEarlyStartMode.EarlyStartEnableV2
    )
    if (
        early_start_mode.value == SuperKernelEarlyStartMode.EarlyStartDisable.value
        or early_start_mode.value == SuperKernelEarlyStartMode.EarlyStartV2DisableSubKernel.value
    ):
        return
    sp_info = get_context().get_addition("super_kernel_sub_info")
    if len(sp_info) != 0 and "super_kernel_sub_loc" in sp_info:
        super_kernel_sub_loc = sp_info["super_kernel_sub_loc"]
        if early_start_mode.value == SuperKernelEarlyStartMode.EarlyStartEnableV1.value:
            compile_option_tuple.compile_options.append("-D__ASCENDC_SUPERKERNEL_EARLY_START_V1")
        elif early_start_mode.value == SuperKernelEarlyStartMode.EarlyStartEnableV2.value:
            compile_option_tuple.compile_options.append("-D__ASCENDC_SUPERKERNEL_EARLY_START_V2")

        if compile_info.super_kernel_early_start_set_flag and (super_kernel_sub_loc != "end"):
            compile_option_tuple.compile_options.append("-D__ASCENDC_ENABLE_SET_NEXT_TASK_START")
            global_var_storage.set_variable("ascendc_sub_super_kernel_early_start_set_flag", True)
        if compile_info.super_kernel_early_start_wait_flag and (super_kernel_sub_loc != "start"):
            compile_option_tuple.compile_options.append("-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END")
            global_var_storage.set_variable("ascendc_sub_super_kernel_early_start_wait_flag", True)
    else:
        raise_tbe_python_err(
            TBE_DEFAULT_PYTHON_ERROR_CODE, ("sub super kernel compile must provide super_kernel_sub_info")
        )


def sp_add_sub_op_block_num_macro(compile_option_tuple, tiling_info):
    if tiling_info.block_num != -1:
        # static cases
        compile_option_tuple.compile_options.append(f"-D__SUPER_KERNEL_STATIC_BLOCK_NUM__={tiling_info.block_num}")
    else:
        # dynamic cases
        compile_option_tuple.compile_options.append("-D__SUPER_KERNEL_DYNAMIC_BLOCK_NUM__")


def sp_add_sub_op_feed_sync_all_macro(compile_info, compile_option_tuple):
    feed_sync_all_mode = compile_info.super_kernel_info["sp_options"].get(
        "feed-sync-all", SuperKernelFeedSyncAllMode.FeedSyncAllDisable
    )
    if feed_sync_all_mode.value == SuperKernelFeedSyncAllMode.FeedSyncAllEnable.value:
        compile_option_tuple.compile_options.append("-D__ASCENDC_SUPERKERNEL_AUTO_SYNC_ALL__")


def gen_sub_super_kernel_compile_options(compile_option_tuple, tiling_info, compile_info):
    compile_option_tuple.compile_options.append("-D__ASCENDC_ENABLE_SUPER_KERNEL__")
    sp_add_sub_op_block_num_macro(compile_option_tuple, tiling_info)
    sp_add_sub_op_feed_sync_all_macro(compile_info, compile_option_tuple)
    if (
        get_context().get_addition("super_kernel_sub_combine") is True
        and compile_info.super_kernel_info["sp_options"].get("debug-per-op-max-core-num", "0") == "1"
    ):
        compile_option_tuple.compile_options.append("-D__ASCENDC_SUPER_KERNEL_DEBUG__")
    stream_fusion_mode = compile_info.super_kernel_info["sp_options"].get(
        "stream-fusion", SuperKernelStreamFusionMode.StreamFusionDisable
    )

    # dynamic can not open early start, because do not now id in graph
    if (
        stream_fusion_mode.value != SuperKernelStreamFusionMode.StreamFusionEnable.value
        and tiling_info.static_shape_flag
    ):
        gen_sub_super_kernel_early_start_compile_options(compile_option_tuple, compile_info)

    gen_gm_get_set_value_dcci_compile_options(compile_option_tuple, compile_info, tiling_info.static_shape_flag)
    return


def build_aclgraph_static_sk_options(sk_info, block_dim, op_type):
    """Build argv and JSON flags for ACLGraph static kernel specialization.

    Match DCCI options against the operator type without changing the kernel's
    actual symbol name. Requests that need early-start source analysis must use OPC.
    """
    from .super_kernel_option_parse import parse_super_kernel_options

    if not isinstance(op_type, str) or not op_type:
        raise ValueError("SK options require the current task operator type")
    text = sk_info.get("super_kernel_options") or ""
    if not isinstance(text, str):
        raise ValueError("super_kernel_options must be a string")

    with _ACLGRAPH_STATIC_SK_LOCK, OpContext("static") as context:
        context.add_addition("super_kernel_sub_combine", True)
        context.add_addition("super_kernel_sub_info", sk_info)
        options = parse_super_kernel_options(text)
        if options.get("early-start") == "1" and options.get("debug-sync-all") != "1":
            raise ValueError("early-start requires source capability analysis; use OPC")
        info = SimpleNamespace(
            kernel_name=op_type,
            op_type=op_type,
            super_kernel_info={"sp_options": options},
            super_kernel_early_start_set_flag=False,
            super_kernel_early_start_wait_flag=False,
        )
        compile_options = SimpleNamespace(compile_options=[])
        static_tiling = SimpleNamespace(block_num=block_dim, static_shape_flag=True)
        storage = global_var_storage
        saved = {key: storage.get_variable(key) for key in _ACLGRAPH_STATIC_SK_FLAGS.values()}
        try:
            for key in saved:
                storage.set_variable(key, False)
            gen_sub_super_kernel_compile_options(compile_options, static_tiling, info)
            flags = tuple((field, storage.get_variable(key)) for field, key in _ACLGRAPH_STATIC_SK_FLAGS.items())
        finally:
            for key, value in saved.items():
                storage.set_variable(key, value)

    return ("--enable-super-kernel", *compile_options.compile_options), flags


def split_kernel(sub_kernels_dict, func_name, obj_path, split_mode, compile_log_path):
    kernel_meta_dir = CommonUtility.get_kernel_meta_dir()
    for i in range(1, split_mode):
        filename = os.path.basename(obj_path)
        new_bin_path = os.path.join(kernel_meta_dir, filename[:-2] + f"_split{i}.o")
        if os.path.exists(new_bin_path):
            str_lst = f"ERROR: ALLREADY EXISTS split .o path: {new_bin_path}"
            CommonUtility.dump_compile_log([str_lst], CompileStage.SPLIT_SUB_OBJS, compile_log_path)
        cmds = ["cp"] + ["-rfL"] + [f"{obj_path}"] + [f"{new_bin_path}"]
        run_local_cmd(cmds, compile_log_path)
        new_kernel_name = f"{func_name}_split{i}"
        cmds = ["llvm-objcopy", f"--redefine-sym={func_name}={new_kernel_name}", f"{new_bin_path}"]
        run_local_cmd(cmds, compile_log_path)
        sub_kernels_dict[f"{OBJ_FILES_STR}_split{i}"] = new_bin_path


def split_kernel_arch_str(sub_operator_kernel_name, arch_str, split_mode, compile_log_path):
    if arch_str in sub_operator_kernel_name:
        func_name = sub_operator_kernel_name[arch_str][FUNC_STR]
        obj_path = sub_operator_kernel_name[arch_str][OBJ_FILES_STR]
        split_kernel(sub_operator_kernel_name[arch_str], func_name, obj_path, split_mode, compile_log_path)


def split_sub_kernel_objs(dst_file: str, tiling_info, compile_info):
    if global_var_storage.get_variable("ascendc_enable_super_kernel") is True and tiling_info.static_shape_flag:
        compile_log_path = compile_info.compile_log_path
        chip_version = CommonUtility.get_chip_version()
        tmp_kernel_info_list = global_var_storage.get_variable("ascendc_sub_super_kernel_fun_names")
        kernel_type_str = global_var_storage.get_variable("ascendc_sub_super_kernel_type")
        split_mode = compile_info.super_kernel_info["sp_options"].get("split-mode", 4)
        CommonUtility.print_compile_log("", f"SuperKernel split mode is {split_mode}", AscendCLogLevel.LOG_DEBUG)
        if split_mode is not None and split_mode > 1:
            sub_operator_kernel_type = STR_TO_KERNEL_TYPE_V220[kernel_type_str]
            if sub_operator_kernel_type in [KernelMetaType.KERNEL_TYPE_AIV_ONLY, KernelMetaType.KERNEL_TYPE_AIC_ONLY]:
                split_kernel_arch_str(tmp_kernel_info_list, AI_CORE_STR, split_mode, compile_log_path)
            else:
                split_kernel_arch_str(tmp_kernel_info_list, f"dav-{chip_version}-cube", split_mode, compile_log_path)
                split_kernel_arch_str(tmp_kernel_info_list, f"dav-{chip_version}-vec", split_mode, compile_log_path)
            # to edit json
            global_var_storage.set_variable("ascendc_sub_super_kernel_fun_names", tmp_kernel_info_list)
        tmp_obj_files = []
        temp_target_o = dst_file[:-2] + "_target.o"
        for arch in tmp_kernel_info_list:
            origin_o = tmp_kernel_info_list[arch][OBJ_FILES_STR]
            tmp_obj_files.append(origin_o)
            if split_mode is not None and split_mode > 1:
                for i in range(1, split_mode):
                    tmp_obj_files.append(tmp_kernel_info_list[arch][f"{OBJ_FILES_STR}_split{i}"])
        try:
            CommonUtility.dump_compile_log(
                ["ar", "rcs", temp_target_o] + tmp_obj_files, CompileStage.PACK, compile_log_path
            )
            subprocess.run(["ar", "rcs", temp_target_o] + tmp_obj_files)
            CommonUtility.dump_compile_log(["mv", temp_target_o, dst_file], CompileStage.PACK, compile_log_path)
            subprocess.run(["mv", temp_target_o, dst_file])
        except Exception as err:
            raise_tbe_python_err(TBE_DEFAULT_PYTHON_ERROR_CODE, ("ar sub super kernel op files failed", err))
        return


def build_sub_kernel_fields(kernel_type, kernel_names, flags):
    return {
        "sub_operator_kernel_type": kernel_type,
        "sub_operator_kernel_name": kernel_names,
        **{field: flags[field] for field in _ACLGRAPH_STATIC_SK_FLAGS},
    }


def add_sub_super_kernel_info(js, static_shape_flag, compile_info):
    if global_var_storage.get_variable("ascendc_enable_super_kernel") is True:
        js["sub_operator_op_type"] = compile_info.op_type
        js["sub_operator_params"] = global_var_storage.get_variable("ascendc_sub_super_kernel_params")
        flags = {field: global_var_storage.get_variable(key) for field, key in _ACLGRAPH_STATIC_SK_FLAGS.items()}
        js.update(
            build_sub_kernel_fields(
                global_var_storage.get_variable("ascendc_sub_super_kernel_type"),
                global_var_storage.get_variable("ascendc_sub_super_kernel_fun_names"),
                flags,
            )
        )
        js["sub_op_with_sync_all"] = global_var_storage.get_variable("ascendc_op_with_syncall")
        if static_shape_flag:
            split_mode = compile_info.super_kernel_info["sp_options"].get("split-mode", 4)
            if split_mode is not None:
                js["split_mode"] = split_mode
    return js


def save_kernel_type(kernel_type: str):
    if global_var_storage.get_variable("ascendc_enable_super_kernel") is True:
        global_var_storage.set_variable("ascendc_sub_super_kernel_type", kernel_type)


def gen_sub_kernel_name(current_kernel_name: str, arch: str, kernel_type: str, obj_files: str):
    if global_var_storage.get_variable("ascendc_enable_super_kernel") is True:
        sp_info = get_context().get_addition("super_kernel_sub_info")
        save_kernel_type(kernel_type)
        if len(sp_info) != 0 and "super_kernel_sub_loc" in sp_info:
            super_kernel_sub_loc = sp_info["super_kernel_sub_loc"]
            new_kernel_name = current_kernel_name + "_" + str(super_kernel_sub_loc)
            tmp_kernel_info_list = global_var_storage.get_variable("ascendc_sub_super_kernel_fun_names")
            tmp_kernel_info_list[arch] = {"func_name": new_kernel_name, "obj_files": obj_files}
            global_var_storage.set_variable("ascendc_sub_super_kernel_fun_names", tmp_kernel_info_list)
            return new_kernel_name
        else:
            raise_tbe_python_err(
                TBE_DEFAULT_PYTHON_ERROR_CODE, ("sub super kernel compile must provide super_kernel_sub_info")
            )
    return current_kernel_name
