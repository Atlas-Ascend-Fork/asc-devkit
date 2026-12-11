#!/usr/bin/env python3
# -*- coding: UTF-8 -*-

import sys
from pathlib import Path

import pytest


REPO_ROOT = Path(__file__).resolve().parents[3]
ASC_OPC_ROOT = REPO_ROOT / "tools/build/asc_opc/python"
sys.path.insert(0, str(REPO_ROOT / "tools/build"))
sys.path.insert(0, str(ASC_OPC_ROOT))

from asc_opc_tool import op_info_parser
from asc_opc_tool.constant import CompileParam, OpFormatType, OpParamType
from asc_opc_tool.op_info_parser import OpInfoParser
from asc_opc_tool.op_info_store import OpKernelInfo, OpPathParse
from asc_opc_tool.simplified_key_utils import get_format_value


def test_inout_flags_ignore_memory_continuity_metadata():
    input_list = []
    output_list = []

    OpKernelInfo.get_inout_flags(
        {"input0": {}, "Input1": {}, "output0": {}, "Output1": {}, "inputMemContinues": {},
         "outputMemContinues": {}},
        input_list,
        output_list,
    )

    assert input_list == ["input0", "Input1"]
    assert output_list == ["output0", "Output1"]


def test_empty_attrs_are_completed_from_op_info_store(monkeypatch):
    attr_info = type("AttrInfo", (), {
        "name": "axis",
        "type": "int",
        "param_type": OpParamType.OPT,
        "default_value": 1,
    })()
    monkeypatch.setattr(op_info_parser, "get_attr_info_from_opstore", lambda _: [attr_info])
    parser = OpInfoParser({"attrs": []}, {}, {})

    attrs = parser._OpInfoParser__get_attr_based_on_op_info("test_op")

    assert attrs == [{CompileParam.NAME: "axis", CompileParam.DTYPE: "int", CompileParam.VALUE: 1}]


def test_op_path_parse_replaces_stale_custom_and_vendor_paths(tmp_path, monkeypatch):
    custom_path = tmp_path / "custom"
    vendor_root = tmp_path / "opp"
    (vendor_root / "vendors").mkdir(parents=True)
    (vendor_root / "vendors/config.ini").write_text("load_priority = vendor_a\n", encoding="utf-8")
    monkeypatch.setattr(OpPathParse, "custom_opp_path_list", [])
    monkeypatch.setattr(OpPathParse, "vendors_opp_path_list", [])
    monkeypatch.setenv("ASCEND_CUSTOM_OPP_PATH", str(custom_path))
    monkeypatch.setenv("ASCEND_OPP_PATH", str(vendor_root))
    parser = OpPathParse()

    parser.start_parse()
    assert parser.get_custom_opp_path_list() == [str(custom_path)]
    assert parser.get_vendors_opp_path_list() == [str(vendor_root / "vendors/vendor_a")]

    (vendor_root / "vendors/config.ini").write_text("load_priority = vendor_b\n", encoding="utf-8")
    monkeypatch.delenv("ASCEND_CUSTOM_OPP_PATH")
    parser.start_parse()
    assert parser.get_custom_opp_path_list() == []
    assert parser.get_vendors_opp_path_list() == [str(vendor_root / "vendors/vendor_b")]


def test_dhwnc_format_value_is_string_key():
    assert OpFormatType.FORMAT_DHWNC == "DHWNC"
    assert get_format_value({"format": "DHWNC"}, 0) == 36
