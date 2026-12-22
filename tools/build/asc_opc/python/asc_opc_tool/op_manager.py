#!/usr/bin/env python
# -*- coding: UTF-8 -*-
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
op manager
"""

import importlib
from importlib import util
import copy
import os
import sys
from pathlib import Path
import asc_op_compile_base.common.register as tbe_register
from asc_op_compile_base.common.utils import log as logger
from asc_opc_tool.constant import OpcOptions
from asc_opc_tool.opc_common import normalize_func_name, LogLevel, opc_log_full
from asc_opc_tool.op_info_store import SubOpInfoStore, OpPathParse

MIDDLE_PATH_LIST = ("op_impl/ai_core/tbe", "op_impl/vector_core/tbe")


def get_builtin_impl_module(op_py_prefix, impl_type):
    if not op_py_prefix:
        return impl_type
    if impl_type == "impl.dynamic":
        return "impl.{}.dynamic".format(op_py_prefix)
    return "{}.{}".format(impl_type, op_py_prefix)


def op_register_get_func(sub_op_info_store, op_type, impl_type):
    """Import the implementation declared by the selected operator definition."""
    if not sub_op_info_store.construct_op_kernel_info(op_type):
        logger.debug("[Graph] Unable to parse the operator information")
        return None
    op_kernel_info = sub_op_info_store.op_kernel_info_dict[op_type]
    op_file_name = op_kernel_info.op_info.get("opFileName") or normalize_func_name(op_type)
    op_func_name = op_kernel_info.op_info.get("opFuncName") or normalize_func_name(op_type)
    impl_module = get_builtin_impl_module(op_kernel_info.op_py_prefix, impl_type)
    opm = importlib.import_module("{}.{}".format(impl_module, op_file_name))
    return getattr(opm, op_func_name)


def get_inout_info_from_opstore(op_type):
    """
    get_inout_info_from_opstore
    """
    result = SubOpInfoStore().construct_op_kernel_info(op_type)
    if not result:
        logger.warn("Op {} is not found in opstore.".format(op_type))
        return None, None
    op_kernel_info = SubOpInfoStore().op_kernel_info_dict.get(op_type)
    if op_kernel_info is None:
        logger.warn("Op {} kernel_info is None.".format(op_type))
        return None, None
    return op_kernel_info.input_infos_, op_kernel_info.output_infos_


def get_attr_info_from_opstore(op_type):
    """
    get_attr_info_from_opstore
    """
    result = SubOpInfoStore().construct_op_kernel_info(op_type)
    if not result:
        logger.warn("Op {} is not found in opstore.".format(op_type))
        return None
    op_kernel_info = SubOpInfoStore().op_kernel_info_dict.get(op_type)
    if op_kernel_info is None:
        logger.warn("Op {} kernel_info is None.".format(op_type))
        return None
    return op_kernel_info.attr_infos_


def get_op_impl_switch_from_opstore(op_type):
    """
    get_op_impl_switch_from_opstore
    """
    result = SubOpInfoStore().construct_op_kernel_info(op_type)
    if not result:
        logger.warn("Op {} is not found in opstore.".format(op_type))
        return None
    op_kernel_info = SubOpInfoStore().op_kernel_info_dict.get(op_type)
    if op_kernel_info is None:
        logger.warn("Op {} kernel_info is None.".format(op_type))
        return None
    return op_kernel_info.op_info.get("opImplSwitch", None)


def get_enable_vector_core_from_opstore(op_type):
    """
    get_enable_vector_core_from_opstore
    """
    result = SubOpInfoStore().construct_op_kernel_info(op_type)
    if not result:
        logger.warn("Op {} is not found in opstore.".format(op_type))
        return None
    op_kernel_info = SubOpInfoStore().op_kernel_info_dict.get(op_type)
    if op_kernel_info is None:
        logger.warn("Op {} kernel_info is None.".format(op_type))
        return None
    return op_kernel_info.enable_vector_core


def get_dynamic_compile_static_from_opstore(op_type):
    """
    get_dynamic_compile_static_from_opstore
    """
    result = SubOpInfoStore().construct_op_kernel_info(op_type)
    if not result:
        logger.warn("Op {} is not found in opstore.".format(op_type))
        return None
    op_kernel_info = SubOpInfoStore().op_kernel_info_dict.get(op_type)
    if op_kernel_info is None:
        logger.warn("Op {} kernel_info is None.".format(op_type))
        return None
    return op_kernel_info.dynamic_compile_static


def get_dynamic_compile_static(op_type, op_info):
    """
    get_dynamic_compile_static
    """
    dynamic_compile_static = get_dynamic_compile_static_from_opstore(op_type)
    logger.debug("Op {} dynamic_compile_static is {}.".format(op_type, dynamic_compile_static))

    if dynamic_compile_static == "tune":
        dynamic_compile_static_update, _ = get_dynamic_compile_static_from_kb(op_type, op_info)
        if dynamic_compile_static_update not in {"true", "false", None}:
            logger.error("Op {} dynamic_compile_static {} invalid.".format(op_type, dynamic_compile_static_update))
            return None
        elif dynamic_compile_static_update is None:
            return dynamic_compile_static
        else:
            logger.debug("{}'s dynamic_compile_static update to {}.".format(op_type, dynamic_compile_static_update))
            return dynamic_compile_static_update
    else:
        return dynamic_compile_static


def get_op_impl_switch(op_type, op_info):
    """
    get_op_impl_switch
    """
    op_impl_switch = get_op_impl_switch_from_opstore(op_type)
    if op_impl_switch:
        lst = op_impl_switch.split(",")
        if len(lst) > 1:
            _, op_impl_switch = get_dynamic_compile_static_from_kb(op_type, op_info)
            return op_impl_switch

    logger.debug("{}'s op_impl_switch is {}.".format(op_type, op_impl_switch))
    return op_impl_switch


def get_mode_name_from_vendors_path(vendor_path):
    """
    get_mode_name_from_vendors_path
    """
    index = vendor_path.find("vendors/") + len("vendors/")
    op_mode_name = vendor_path[index:]
    op_mode_name = op_mode_name + "_impl"
    logger.info("vendor_path is {}, op_mode_name is {}.".format(vendor_path, op_mode_name))
    return op_mode_name


def find_op_module_file(opp_path, module_name, op_file_name):
    """Find a static or dynamic entry beneath one vendor implementation package."""
    for middle_path in MIDDLE_PATH_LIST:
        module_root = Path(opp_path) / middle_path
        for suffix in ("", "/dynamic"):
            op_py_file = module_root / (module_name + suffix) / (op_file_name + ".py")
            if op_py_file.is_file():
                if str(module_root) not in sys.path:
                    sys.path.append(str(module_root))
                return module_name + suffix.replace("/", "."), str(op_py_file)
    return None, None


def find_mode_file_from_custom(op_type, custom_opp_path_list, op_file_name=None):
    op_file_name = op_file_name or normalize_func_name(op_type)
    for opp_path in custom_opp_path_list:
        package = Path(opp_path).name
        for module_name in (package, package + "_impl"):
            module, path = find_op_module_file(opp_path, module_name, op_file_name)
            if path is not None:
                return module, path
    return None, None


def find_mode_file_from_vendors(op_type, vendors_opp_path_list, op_file_name=None):
    op_file_name = op_file_name or normalize_func_name(op_type)
    for opp_path in vendors_opp_path_list:
        module_name = get_mode_name_from_vendors_path(opp_path)
        module, path = find_op_module_file(opp_path, module_name, op_file_name)
        if path is not None:
            return module, path
    return None, None


def get_dynamic_compile_static_from_kb(op_type, op_info):
    """
    get_dynamic_compile_static_from_cann
    """
    return None, None


def get_built_in_op_operator(op_type, dynamic_compile_static, is_dynamic):
    """
    get_built_in_op_operator
    """
    if dynamic_compile_static == "true" or is_dynamic:
        store = SubOpInfoStore()
        # 旧包允许仅通过 impl.dynamic 注册算子，缺少定义表时仍需查询注册中心。
        prefix = ""
        if store.construct_op_kernel_info(op_type):
            prefix = store.op_kernel_info_dict[op_type].op_py_prefix
        importlib.import_module(get_builtin_impl_module(prefix, "impl.dynamic"))
        op_operator = tbe_register.get_operator(op_type)
        if op_operator is not None:
            logger.debug("{}'s op_operator is not null.".format(op_type))
            return op_operator.get_func()
        else:
            logger.debug("{}'s op_compute is None, this is an unregistered operator.".format(op_type))
            return op_register_get_func(SubOpInfoStore(), op_type, "impl.dynamic")
    elif dynamic_compile_static == "false":
        return op_register_get_func(SubOpInfoStore(), op_type, "impl")
    else:
        logger.warn("{} dynamic_compile_static is None.".format(op_type))
        return None


def get_single_op_operator(op_type, dynamic_compile_static, is_dynamic):
    """
    get_single_op_operator
    """
    op_type_name = normalize_func_name(op_type)
    store = SubOpInfoStore()
    for paths, definitions, find_module in (
        (OpPathParse().get_custom_opp_path_list(), store.op_custom_info_list, find_mode_file_from_custom),
        (OpPathParse().get_vendors_opp_path_list(), store.op_vendor_info_list, find_mode_file_from_vendors),
    ):
        for index, opp_path in enumerate(paths):
            candidates = []
            table = definitions[index] if index < len(definitions) else None
            content = table.get(op_type) if isinstance(table, dict) else None
            if content is not None:
                filename = content.get("opFile", {}).get("value") or op_type_name
                function = content.get("opInterface", {}).get("value") or op_type_name
                candidates.append((filename, function))
            if (op_type_name, op_type_name) not in candidates:
                candidates.append((op_type_name, op_type_name))
            for filename, function in candidates:
                module, path = find_module(op_type, [opp_path], filename)
                if path is not None:
                    return getattr(importlib.import_module("{}.{}".format(module, filename)), function)

    return get_built_in_op_operator(op_type, dynamic_compile_static, is_dynamic)


def get_core_type_from_op_content(op_type):
    """
    get core_type from op content
    """
    op_content = SubOpInfoStore().op_builtin_info_dict.get(op_type)
    if op_content is None:
        logger.debug("op_content %s is not exist.", op_type)
        return None
    else:
        core_type_dict = op_content.get("coreType")
        if core_type_dict is None:
            logger.debug("%s coreType is not exist.", op_type)
            return None
        else:
            core_type = core_type_dict["value"]
            return core_type


def is_valid_module_path(module_path):
    if not os.path.isabs(module_path):
        logger.info("path is not abs path.")
        return None
    module_dir, module_name = os.path.split(module_path)
    module_name = os.path.splitext(module_name)[0]
    try:
        spec = util.spec_from_file_location(module_name, module_path)
        opm = util.module_from_spec(spec)
        spec.loader.exec_module(opm)
        return opm
    except ImportError as e:
        logger.debug("Import op_path {} did not succeed".format(module_path))
        return None
