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


ATTR_DEFAULT = {
    "bool": "False",
    "int": "0",
    "float": "0.0",
    "list_int": "[]",
    "list_float": "[]",
    "list_bool": "[]",
    "list_list_int": "[[]]",
    "str": "",
}


class AdapterArgumentMixin:
    def _ip_argpack(self: any, default: bool = True) -> list:
        args = []
        input_name_len = len(self.input_name)
        for i in range(input_name_len):
            arg = self.input_name[i]
            if default and self.argsdefv[i] is not None:
                arg += "=" + self.argsdefv[i]
            args.append(arg)
        return args

    def _op_argpack(self: any, default: bool = True) -> list:
        args = []
        argidx = len(self.input_name)
        output_name_len = len(self.output_name)
        for i in range(output_name_len):
            arg = self.output_name[i]
            if default and self.argsdefv[i + argidx] is not None:
                arg += "=" + self.argsdefv[i + argidx]
            args.append(arg)
        return args

    def _attr_argpack(self: any, default: bool = True) -> list:
        args = []
        argidx = len(self.input_name) + len(self.output_name)
        attr_list_len = len(self.attr_list)
        for i in range(attr_list_len):
            att = self.attr_list[i]
            arg = att
            if default and self.argsdefv[i + argidx] is not None:
                if self.attr_val.get(att).get("type") == "str":
                    arg += '="' + self.argsdefv[i + argidx] + '"'
                elif self.attr_val.get(att).get("type") == "bool":
                    arg += "=" + self.argsdefv[i + argidx].capitalize()
                elif self.attr_val.get(att).get("type") == "list_bool":
                    arg += (
                        "="
                        + "["
                        + ", ".join(
                            word.strip().capitalize() for word in self.argsdefv[i + argidx].strip("[]").split(",")
                        )
                        + "]"
                    )
                else:
                    arg += "=" + self.argsdefv[i + argidx]
            args.append(arg)
        return args

    def _build_paralist(self: any, default: bool = True) -> str:
        args = []
        args.extend(self._ip_argpack(default))
        args.extend(self._op_argpack(default))
        args.extend(self._attr_argpack(default))
        return ", ".join(args)

    def _io_parachk(self: any, types: list, type_name: str) -> list:
        chk = []
        for iot in types:
            if iot == "optional":
                ptype = "OPTION"
            else:
                ptype = iot.upper()
            chk.append("para_check.{}_{}".format(ptype, type_name))
        return chk

    def _attr_parachk(self: any) -> list:
        chk = []
        for att in self.attr_list:
            att_type = self.attr_val.get(att).get("type").upper()
            chk.append("para_check.{}_ATTR_{}".format("OPTION", att_type))
        return chk

    def _build_parachk(self: any) -> str:
        chk = []
        chk.extend(self._io_parachk(self.input_type, "INPUT"))
        chk.extend(self._io_parachk(self.output_type, "OUTPUT"))
        chk.extend(self._attr_parachk())
        chk.append("para_check.KERNEL_NAME")
        return ", ".join(chk)

    def _build_virtual(self: any) -> str:
        virt_exp = []
        input_name_len = len(self.input_name)
        for index in range(input_name_len):
            if self.input_virt.get(index) is None:
                continue
            val = []
            val.append('"param_name":"{}"'.format(self.input_name[index]))
            val.append('"index":{}'.format(index))
            val.append('"dtype":"{}"'.format(self.input_dtype[index].split(",")[0]))
            val.append('"format":"{}"'.format(self.input_fmt[index].split(",")[0]))
            val.append('"ori_format":"{}"'.format(self.input_fmt[index].split(",")[0]))
            val.append('"paramType":"optional"')
            val.append('"shape":[1]')
            val.append('"ori_shape":[1]')
            virt_exp.append("    " + self.input_name[index] + " = {" + ",".join(val) + "}")
        if len(virt_exp) > 0:
            return "\n".join(virt_exp)
        else:
            return "    # do ascendc build step"

    def _build_mc2_ctx(self: any):
        if len(self.mc2_ctx) != 0:
            return '["' + '", "'.join(self.mc2_ctx) + '"]'
        return "[]"

    def _build_paradefault(self: any):
        optional = False
        argtypes = []
        argtypes.extend(self.input_type)
        argtypes.extend(self.output_type)
        in_idx = 0
        for atype in argtypes:
            if atype == "optional":
                optional = True
            if optional:
                self.argsdefv.append("None")
            else:
                self.argsdefv.append(None)
            in_idx += 1
        for attr in self.attr_list:
            atype = self.attr_val.get(attr).get("paramType")
            if atype == "optional":
                optional = True
            attrval = self.attr_val.get(attr).get("defaultValue")
            if attrval is not None:
                optional = True
                self.argsdefv.append(attrval)
                continue
            if optional:
                self.argsdefv.append(ATTR_DEFAULT.get(self.attr_val.get(attr).get("type")))
            else:
                self.argsdefv.append(None)

    def _write_argparse(self: any, fd: object):
        args = self._build_paralist(False)
        fd.write("def _build_args({}):\n".format(args))
        fd.write("    __inputs__ = []\n")
        fd.write("    for arg in [{}]:\n".format(", ".join(self.input_name)))
        fd.write("        if arg != None:\n")
        fd.write("            if isinstance(arg, (list, tuple)):\n")
        fd.write("                if len(arg) == 0:\n")
        fd.write("                    continue\n")
        fd.write("                __inputs__.append(arg[0])\n")
        fd.write("            else:\n")
        fd.write("                __inputs__.append(arg)\n")
        fd.write("        else:\n")
        fd.write("            __inputs__.append(arg)\n")
        fd.write("    __outputs__ = []\n")
        fd.write("    for arg in [{}]:\n".format(", ".join(self.output_name)))
        fd.write("        if arg != None:\n")
        fd.write("            if isinstance(arg, (list, tuple)):\n")
        fd.write("                if len(arg) == 0:\n")
        fd.write("                    continue\n")
        fd.write("                __outputs__.append(arg[0])\n")
        fd.write("            else:\n")
        fd.write("                __outputs__.append(arg)\n")
        fd.write("        else:\n")
        fd.write("            __outputs__.append(arg)\n")
        fd.write("    __attrs__ = []\n")
        for attr in self.attr_list:
            fd.write("    if {} != None:\n".format(attr))
            fd.write("        attr = {}\n")
            fd.write('        attr["name"] = "{}"\n'.format(attr))
            fd.write('        attr["dtype"] = "{}"\n'.format(self.attr_val.get(attr).get("type")))
            fd.write('        attr["value"] = {}\n'.format(attr))
            fd.write("        __attrs__.append(attr)\n")
        fd.write("    return __inputs__, __outputs__, __attrs__\n")
