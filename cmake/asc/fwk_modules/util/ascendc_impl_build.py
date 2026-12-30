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


import argparse
import glob
import json
import os
import sys
from typing import List

from ascendc_impl_adapter import AdpBuilder, optype_snake, optype_snake_ex, write_scripts
from ascendc_impl_arguments import ATTR_DEFAULT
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


PYF_PATH = os.path.dirname(os.path.realpath(__file__))


class OpFileNotExistsError(Exception):
    """File does not exist error."""

    def __str__(self) -> str:
        return f"File aic-*-ops-info.ini does not exist in directory {super().__str__()}"


def get_ops_info_files(opsinfo_dir: List[str]) -> List[str]:
    """Get all ops info files."""
    ops_info_files = []
    for _dir in opsinfo_dir:
        ops_info_files.extend(glob.glob(f"{_dir}/aic-*-ops-info.ini"))
    return sorted(ops_info_files)


def get_ops(ops_file: str) -> List[str]:
    """Get ops list."""
    ops = None
    if isinstance(ops_file, str) and os.path.exists(ops_file):
        with open(ops_file, "r", encoding="utf-8") as fh:
            ops = [line.strip() for line in fh if line.strip()]
    return ops


def get_op_compile_option(option_file: str) -> dict:
    op_compile_option = None
    if isinstance(option_file, str) and os.path.exists(option_file):
        with open(option_file, "r", encoding="utf-8") as fh:
            op_compile_option = json.load(fh)
    return op_compile_option


def parse_args(argv):
    """Command line parameter parsing"""
    parser = argparse.ArgumentParser()
    parser.add_argument("argv", nargs="+")
    parser.add_argument("--opsinfo-dir", nargs="*", default=None)
    parser.add_argument("--ops", nargs="?", default=None)
    parser.add_argument("--op_compile_option", nargs="?", default=None)
    parser.add_argument("--kernel_source_ini", nargs="?", default=None)
    return parser.parse_args(argv)


def main():
    args = parse_args(sys.argv)

    if len(args.argv) <= 6:
        raise RuntimeError("arguments must greater equal than 6")

    rep_cfg = {}
    rep_cfg[const_var.REPLAY_BATCH] = args.argv[2]
    rep_cfg[const_var.REPLAY_ITERATE] = args.argv[3]

    cfg_dir = {}
    cfg_dir[const_var.CFG_IMPL_DIR] = args.argv[4]
    cfg_dir[const_var.CFG_OUT_DIR] = args.argv[5]
    cfg_dir[const_var.AUTO_GEN_DIR] = args.argv[6]

    ops_infos = []
    if args.opsinfo_dir:
        ops_infos.extend(get_ops_info_files(args.opsinfo_dir))
        if not ops_infos:
            raise OpFileNotExistsError(args.opsinfo_dir)
    else:
        ops_infos.append(args.argv[1])

    ops = get_ops(args.ops)
    op_compile_option = get_op_compile_option(args.op_compile_option)
    kernel_source_ini_file = args.kernel_source_ini

    for ops_info in ops_infos:
        write_scripts(
            cfgfile=ops_info,
            cfgs=rep_cfg,
            dirs=cfg_dir,
            ops=ops,
            op_compile_option=op_compile_option,
            kernel_source_ini_file=kernel_source_ini_file,
        )


if __name__ == "__main__":
    main()
