#! /usr/bin/env python3
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Exercise OPC parsing and matching without invoking the device compiler."""

import copy
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from asc_opc_tool import opc_api
from asc_opc_tool.constant import OpcCompileMode, OpcOptions
from asc_opc_tool.op_info_parser import OpInfoParser
from asc_opc_tool.op_info_store import SubOpInfoStore
from asc_opc_tool.single_op_compile import SingleOpCompile
from asc_opc_tool.single_op_post_compile import SingleOpPostCompile


class TestStaticKernelPreparation(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="static_preparation_")
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.implementation = self.root / "preparation_probe.py"
        self.implementation.write_text(
            'def preparation_probe(x, optional, y, k, axis=-1, kernel_name="probe", impl_mode=""):\n'
            '    raise AssertionError("ordinary JIT must not execute the Python compilation entry")\n',
            encoding="utf-8",
        )
        self.options = {
            "soc_version": "Ascend910B4",
            "op_mode": "static",
            "deterministic": "false",
            "output": str(self.root / "output"),
            "debug_dir": str(self.root / "debug"),
            "op_path": str(self.implementation),
            "main_func": "preparation_probe",
        }
        self.op = {
            "inputs": [self.tensor([]), None],
            "outputs": [self.tensor([])],
            "attrs": [{"name": "k", "dtype": "int", "value": 2}],
            "bin_filename": "probe",
        }
        self.document = {"op_type": "PreparationProbe", "op_list": [self.op]}
        schema = {
            "dynamicCompileStatic": {"value": "true"},
            "input0": {"name": "x", "paramType": "required"},
            "input1": {"name": "optional", "paramType": "optional"},
            "output0": {"name": "y", "paramType": "required"},
            "attr": {"list": "k,axis"},
            "attr_k": {"paramType": "required", "type": "int"},
            "attr_axis": {"paramType": "optional", "type": "int", "defaultValue": "-1"},
        }
        store = SubOpInfoStore()
        for field in ("op_builtin_info_dict", "op_custom_info_list", "op_vendor_info_list", "op_kernel_info_dict"):
            original = copy.deepcopy(getattr(store, field))
            self.addCleanup(setattr, store, field, original)

        def load_store(_soc):
            store.set_op_content({"PreparationProbe": schema})
            store.set_op_custom([])
            store.set_op_vendors([])

        loader = patch("asc_opc_tool.op_info_store.load_op_info_store", side_effect=load_store)
        loader.start()
        self.addCleanup(loader.stop)

    @staticmethod
    def tensor(shape):
        return {"shape": shape, "dtype": "float32", "format": "ND"}

    def prepare(self, **options):
        with patch.object(SingleOpCompile, "op_compile", side_effect=AssertionError("must not compile")):
            return opc_api.prepare_static_kernel(self.document, dict(self.options, **options))

    def opc_support_info(self, op=None, **options):
        """Use the ordinary OPC parser and post-compilation writer as the oracle."""
        op = copy.deepcopy(self.op if op is None else op)
        args = dict(self.options, **options)
        args[OpcOptions.OP_COMPILE_MODE] = OpcCompileMode.SINGLE_OP_CONFIG_FILE_MODE
        info = {"op_type": "PreparationProbe", "status_check": "true", "int64_mode": False}
        OpInfoParser(op, info, args).get_op_info("PreparationProbe")
        artifact = self.root / "compiled.json"
        artifact.write_text("{}", encoding="utf-8")
        SingleOpPostCompile(args, False, False, "0").update_info_to_json_file(op, info, str(artifact))
        return json.loads(artifact.read_text())["supportInfo"]

    def test_scalar_and_default_attributes_match_opc(self):
        prepared = self.prepare()
        expected = self.opc_support_info()
        self.assertIsNone(prepared.stub)
        self.assertEqual(prepared.support_info["staticKey"], expected["staticKey"])
        self.assertEqual(prepared.support_info["inputs"][0]["shape"], [])
        self.assertEqual(prepared.support_info["attrs"], self.op["attrs"])

    def test_attribute_order_uses_registration_but_publishes_original(self):
        self.op["attrs"] = [{"name": "axis", "dtype": "int", "value": -1}, *self.op["attrs"]]
        prepared = self.prepare()
        self.assertEqual(prepared.support_info["staticKey"], self.opc_support_info()["staticKey"])
        self.assertEqual([attr["name"] for attr in prepared.support_info["attrs"]], ["axis", "k"])

    def test_modes_from_document_backfill_optional_parameter_type(self):
        self.op["inputs"][1] = self.tensor([8])
        self.document["optional_input_mode"] = "gen_placeholder"
        prepared = self.prepare()
        expected_op = copy.deepcopy(self.op)
        expected_op["inputs"][1]["paramType"] = "optional"
        expected = self.opc_support_info(expected_op, optional_input_mode="gen_placeholder")
        self.assertEqual(prepared.support_info["staticKey"], expected["staticKey"])
        self.assertEqual(prepared.support_info["optionalInputMode"], "gen_placeholder")
        self.assertEqual(prepared.support_info["inputs"][1]["paramType"], "optional")
        self.assertNotIn("optionalOutputMode", prepared.support_info)

    def test_document_no_placeholder_overrides_build_options_and_is_not_published(self):
        self.document.update(optional_input_mode="no_placeholder", optional_output_mode="no_placeholder")
        for options in ({}, {"optional_input_mode": "gen_placeholder", "optional_output_mode": "gen_placeholder"}):
            with self.subTest(options=options):
                support = self.prepare(**options).support_info
                self.assertEqual(support["staticKey"], self.opc_support_info()["staticKey"])
                self.assertNotIn("optionalInputMode", support)
                self.assertNotIn("optionalOutputMode", support)

    def test_normalized_optional_impl_mode_produces_both_keys(self):
        self.op["impl_mode"] = " high_performance , optional "
        support = self.prepare().support_info
        keys = support["staticKey"].split(",")
        self.assertEqual(support["implMode"], "high_performance")
        self.assertEqual(len(keys), 2)
        self.assertEqual(keys[1], self.opc_support_info()["staticKey"])

    def test_preparation_does_not_modify_caller_or_return_aliases(self):
        self.op["inputs"][0]["range"] = [[-1, -1]]
        original = copy.deepcopy(self.document)
        first = self.prepare()
        self.assertEqual(self.document, original)
        first.support_info["inputs"][0]["shape"].append(123)
        first.support_info["attrs"][0]["value"] = 99
        second = self.prepare()
        self.assertEqual(self.document, original)
        self.assertEqual(second.support_info["inputs"][0]["shape"], [])
        self.assertEqual(second.support_info["attrs"][0]["value"], 2)

    def test_stub_metadata_receives_the_same_parsed_matching_result(self):
        from asc_op_compile_base.asc_op_compiler.static_kernel_stub import StaticKernelStub
        from asc_op_compile_base.asc_op_compiler.static_kernel_metadata import StaticKernelMetadata

        stub = StaticKernelStub(
            "static_kernel_stub.inc",
            ("entry",),
            (),
            None,
            (),
            metadata=StaticKernelMetadata({"coreType": "VectorCore"}, 80, 0),
        )
        original = copy.deepcopy(self.document)
        with patch.object(SingleOpCompile, "op_compile", return_value=stub):
            prepared = opc_api.prepare_static_kernel(self.document, self.options, {"tiling_key": 0})
        fields = prepared.stub.metadata.fields
        self.assertEqual(fields["deterministic"], "false")
        self.assertEqual(fields["supportInfo"], dict(prepared.support_info, deterministic="false"))
        fields["supportInfo"]["inputs"][0]["shape"].append(99)
        self.assertEqual(prepared.support_info["inputs"][0]["shape"], [])
        self.assertEqual(self.document, original)

    def test_failed_option_parse_stops_before_operator_lookup(self):
        with patch("asc_opc_tool.opc.OpcOptionParser.parse_build_options", return_value=False):
            with self.assertRaisesRegex(ValueError, "compilation options"):
                self.prepare()


if __name__ == "__main__":
    unittest.main()
