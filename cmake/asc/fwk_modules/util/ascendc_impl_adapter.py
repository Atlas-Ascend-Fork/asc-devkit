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


import configparser
import datetime
import json
import os
import re

from ascendc_impl_arguments import AdapterArgumentMixin
from ascendc_impl_templates import (
    CAP_API,
    COMPILE_OP_API,
    COMPILE_OP_API_BUILT_IN,
    GLZ_API,
    IMPL_API,
    IMPL_HEAD,
    OPERATOR_METADATA_API,
    SUP_API,
)
import const_var
import opdesc_parser
from opdesc_parser import _trans_soc_ver_to_short


def optype_snake(origin_str):
    temp_str = origin_str[0].lower() + origin_str[1:]
    new_str = re.sub(r"([A-Z])", r"_\1", temp_str).lower()
    return new_str


def optype_snake_ex(s):
    snake_case = ""
    for i, c in enumerate(s):
        if i == 0:
            snake_case += c.lower()
        elif c.isupper():
            if s[i - 1] != "_":
                if not s[i - 1].isupper():
                    snake_case += "_"
                elif s[i - 1].isupper() and (i + 1) < len(s) and s[i + 1].islower():
                    snake_case += "_"
            snake_case += c.lower()
        else:
            snake_case += c
    return snake_case


class AdpBuilder(AdapterArgumentMixin, opdesc_parser.OpDesc):
    def __init__(self: any, op_type: str):
        self.argsdefv = []
        self.op_compile_option: str = "{}"
        self.kernel_spec_source_dir = None
        super().__init__(op_type)

    def write_adapt(self: any, impl_path, path: str, op_compile_option_all: list = None, src_ini_config=None):
        self._build_paradefault()
        src_file_path = None
        if src_ini_config is not None:
            for sub_sections in src_ini_config.sections():
                if sub_sections[65:] == self.op_type:
                    if src_ini_config.has_option(sub_sections, "kernel_dir"):
                        src_file_path = os.path.join(
                            impl_path,
                            src_ini_config.get(sub_sections, "kernel_dir"),
                            src_ini_config.get(sub_sections, "kernel_file"),
                        )
                    else:
                        src_file_path = os.path.join(impl_path, src_ini_config.get(sub_sections, "kernel_file"))
                    break
        if os.environ.get("BUILD_BUILTIN_OPP") != "1" and impl_path != "":
            if src_file_path is not None:
                src_file = src_file_path
            else:
                src_file = os.path.join(impl_path, self.op_file + ".cpp")
            if not os.path.exists(src_file):
                src_file = os.path.join(impl_path, optype_snake(self.op_type), self.op_file + ".cpp")
                if not os.path.exists(src_file):
                    raise FileNotFoundError(
                        f"operator: {src_file} source file does not found, "
                        f"which should correctly set in {os.path.join(impl_path, 'CMakeLists.txt')}, please check."
                    )

        out_path = os.path.abspath(path)
        if self.dynamic_shape and not out_path.endswith("dynamic"):
            out_path = os.path.join(path, "dynamic")
            os.makedirs(out_path, exist_ok=True)
        if os.path.dirname(self.op_file) != "":
            adpfile = os.path.join(out_path, os.path.basename(self.op_file) + ".py")
        else:
            adpfile = os.path.join(out_path, self.op_file + ".py")
        os.makedirs(os.path.dirname(adpfile), exist_ok=True)
        self._gen_op_compile_option(op_compile_option_all)
        with os.fdopen(os.open(adpfile, const_var.WFLAGS, const_var.WMODES), "w") as fd:
            self._write_head(fd, src_ini_config)
            self._write_argparse(fd)
            self._get_impl_mode()
            fd.write(
                OPERATOR_METADATA_API.format(
                    self.output_init_value, self._build_mc2_ctx(), self.output_shape_depend_on_compute
                )
            )
            self._write_impl(fd, impl_path, src_ini_config)
            if self.op_chk_support:
                self._write_cap("check_supported", fd)
                self._write_cap("get_op_support_info", fd)
            if self.op_fmt_sel:
                self._write_cap("op_select_format", fd)
                self._write_cap("get_op_specific_info", fd)
            if self.op_range_limit == "limited" or self.op_range_limit == "dynamic":
                self._write_glz(fd)

    def _gen_op_compile_option(self: any, op_compile_option_all: list = None):
        if op_compile_option_all is not None:
            if self.op_type in op_compile_option_all:
                self.op_compile_option = op_compile_option_all[self.op_type]
            elif "__all__" in op_compile_option_all:
                self.op_compile_option = op_compile_option_all["__all__"]

    def _write_head(self: any, fd: object, src_ini_config=None):
        now = datetime.datetime.now()
        curr_year = now.year
        former_year = curr_year - 1

        impl_head = IMPL_HEAD
        if src_ini_config is not None:
            for sub_sections in src_ini_config.sections():
                if sub_sections[65:] == "IMPL_HEAD":
                    impl_head_file = src_ini_config.get(sub_sections, "impl_head")
                    if os.path.exists(impl_head_file):
                        with open(impl_head_file, "r", newline="") as fh:
                            impl_head = fh.read()
        fd.write(impl_head.format(former_year, curr_year, self.input_ori_name, self.output_ori_name))

    def _get_kernel_source(self: any, kernel_src_dir, src_file, dir_snake, dir_ex):
        src_ex = os.path.join(kernel_src_dir, dir_ex, src_file)
        if os.path.exists(src_ex):
            return src_ex
        src = os.environ.get("BUILD_KERNEL_SRC")
        if src and os.path.exists(src):
            return src
        src = os.path.join(kernel_src_dir, dir_snake, src_file)
        if os.path.exists(src):
            return src
        src = os.path.join(kernel_src_dir, src_file)
        if os.path.exists(src):
            return src
        src = os.path.join(kernel_src_dir, dir_snake, dir_snake + ".cpp")
        if os.path.exists(src):
            return src
        src = os.path.join(kernel_src_dir, dir_ex, dir_ex + ".cpp")
        if os.path.exists(src):
            return src
        src = os.path.join(kernel_src_dir, os.path.splitext(src_file)[0], src_file)
        if os.path.exists(src):
            return src
        return src_ex

    def _get_impl_mode(self: any):
        op_compile_options = json.loads(self.op_compile_option)
        if "impl_mode" in op_compile_options:
            if op_compile_options["impl_mode"] == "":
                self.impl_mode = ""
                self.impl_mode_op_info = ""
                del op_compile_options["impl_mode"]
                self.op_compile_option = json.dumps(op_compile_options)
            else:
                self.impl_mode = ", impl_mode ='" + op_compile_options["impl_mode"] + "'"
                self.impl_mode_op_info = ", impl_mode ='" + op_compile_options["impl_mode"] + "'"
            self.impl_mode_runtime = ""
        else:
            self.impl_mode_op_info = ", impl_mode = impl_mode"
            self.impl_mode_runtime = ""
            if self.custom_impl_modes or self.custom_all_impl_modes:
                self.impl_mode = ", impl_mode = None"
                self.impl_mode_runtime = (
                    "    if impl_mode is None:\n"
                    f"        impl_mode = get_shortsoc_impl_mode({self.custom_impl_modes!r}, "
                    f"{self.custom_all_impl_modes!r}, soc_short)"
                )
            else:
                self.impl_mode = ', impl_mode = ""'

    def _write_src_file_dict_impl(self: any, src_ini_config=None):
        src_file_dict = {}
        if src_ini_config is not None:
            for sub_sections in src_ini_config.sections():
                if sub_sections[65:] == self.op_type:
                    src_compute_units_low = []
                    if src_ini_config.has_option(sub_sections, "compute_unit"):
                        src_compute_units = src_ini_config.get(sub_sections, "compute_unit").split(",")
                        for sub_unit in src_compute_units:
                            src_compute_units_low.append(_trans_soc_ver_to_short(sub_unit))
                    if len(src_compute_units_low) == 0:
                        if src_ini_config.has_option(sub_sections, "kernel_dir"):
                            src_file_dict["__ALLSOC__"] = (
                                src_ini_config.get(sub_sections, "kernel_dir")
                                + "/"
                                + src_ini_config.get(sub_sections, "kernel_file")
                            )
                        else:
                            src_file_dict["__ALLSOC__"] = src_ini_config.get(sub_sections, "kernel_file")
                    else:
                        for op_compute_unit in src_compute_units_low:
                            if src_ini_config.has_option(sub_sections, "kernel_dir"):
                                src_file_dict[str(op_compute_unit)] = (
                                    src_ini_config.get(sub_sections, "kernel_dir")
                                    + "/"
                                    + src_ini_config.get(sub_sections, "kernel_file")
                                )
                            else:
                                src_file_dict[str(op_compute_unit)] = src_ini_config.get(sub_sections, "kernel_file")
        return src_file_dict

    def _write_impl(self: any, fd: object, impl_path: str = "", src_ini_config=None):
        argsdef = self._build_paralist()
        argsval = self._build_paralist(False)
        pchk = self._build_parachk()
        if len(self.kern_name) > 0:
            kern_name = self.kern_name
        else:
            kern_name = self.op_intf

        src_file_dict = self._write_src_file_dict_impl(src_ini_config)
        src = self.op_file + ".cpp"
        virt_exprs = self._build_virtual()

        impl_api = IMPL_API
        if src_ini_config is not None:
            for sub_sections in src_ini_config.sections():
                if sub_sections[65:] == "IMPL_API":
                    impl_api_file = src_ini_config.get(sub_sections, "impl_api")
                    if os.path.exists(impl_api_file):
                        with open(impl_api_file, "r", newline="") as fh:
                            impl_api = fh.read()

        fd.write(
            impl_api.format(
                self.op_type,
                pchk,
                self.op_intf,
                argsdef,
                kern_name,
                self.impl_mode,
                virt_exprs,
                argsval,
                self.custom_compile_options,
                self.custom_all_compile_options,
                self.op_intf,
                optype_snake_ex(self.op_type),
                optype_snake(self.op_type),
                src_file_dict,
                src,
                impl_mode_runtime=self.impl_mode_runtime,
            )
        )

        value_depend_obj = {key: value for key, value in self.input_value_depend.items()}
        extend_opt = {"valueDepend": value_depend_obj}
        if os.environ.get("BUILD_BUILTIN_OPP") == "1":
            relative_kernel_src_path = os.path.realpath(
                self._get_kernel_source(impl_path, src, optype_snake(self.op_type), optype_snake_ex(self.op_type))
            )
            # to match src path in .dat file system, turn relative path into absolute path
            abs_rel_kernel_src_path = os.path.join("/", os.path.relpath(relative_kernel_src_path, impl_path))

            # compiling hidden src file requires src path before packaging .dat file,
            # hard code such src path to <op_type>.py
            fd.write(
                COMPILE_OP_API_BUILT_IN.format(
                    self.op_type,
                    self.op_type,
                    self.impl_mode_op_info,
                    ", ".join(self.input_name),
                    ", ".join(self.output_name),
                    self.param_type_dynamic,
                    self.input_type + self.output_type,
                    self.op_compile_option,
                    abs_rel_kernel_src_path,
                    repr(extend_opt),
                )
            )
        else:
            options = repr(extend_opt)
            if self.kernel_spec_source_dir:
                # The adapter is also installed. Resolve the build directory only when it runs.
                options = f"dict({options}, source_maps={{os.path.dirname(src): {self.kernel_spec_source_dir!r}}})"
            fd.write(
                COMPILE_OP_API.format(
                    self.op_type,
                    self.op_type,
                    self.impl_mode_op_info,
                    ", ".join(self.input_name),
                    ", ".join(self.output_name),
                    self.param_type_dynamic,
                    self.input_type + self.output_type,
                    self.op_compile_option,
                    options,
                )
            )

    def _write_cap(self: any, cap_name: str, fd: object):
        argsdef = self._build_paralist()
        argsval = self._build_paralist(False)
        if cap_name == "check_supported":
            fd.write(SUP_API.format(cap_name, argsdef, self.impl_mode, argsval, cap_name, self.op_type))
        else:
            fd.write(CAP_API.format(cap_name, argsdef, self.impl_mode, argsval, cap_name, self.op_type))

    def _write_glz(self: any, fd: object):
        argsdef = self._build_paralist()
        argsval = self._build_paralist(False)
        fd.write(GLZ_API.format(self.op_type, self.op_intf, argsdef, argsval, self.op_type))


def write_scripts(
    cfgfile: str,
    cfgs: dict,
    dirs: dict,
    ops: list = None,
    op_compile_option: list = None,
    kernel_source_ini_file: str = None,
):
    batch_lists = cfgs.get(const_var.REPLAY_BATCH).split(";")
    iterator_lists = cfgs.get(const_var.REPLAY_ITERATE).split(";")
    if isinstance(kernel_source_ini_file, str) and os.path.exists(kernel_source_ini_file):
        src_ini_config = configparser.ConfigParser(interpolation=None)
        src_ini_config.read(kernel_source_ini_file)
    else:
        src_ini_config = None
    file_map = {}
    op_descs = opdesc_parser.get_op_desc(
        cfgfile, batch_lists, iterator_lists, AdpBuilder, ops, dirs.get(const_var.AUTO_GEN_DIR)
    )
    for op_desc in op_descs:
        op_desc.kernel_spec_source_dir = dirs.get("kernel_spec_source_dir")
        op_desc.write_adapt(
            dirs.get(const_var.CFG_IMPL_DIR), dirs.get(const_var.CFG_OUT_DIR), op_compile_option, src_ini_config
        )
        file_map[op_desc.op_type] = op_desc.op_file
    return file_map
