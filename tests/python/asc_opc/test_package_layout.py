#!/usr/bin/env python3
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
"""Load real definition files and Python modules from supported OPP layouts."""

import importlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

from asc_opc_tool.op_info_store import OpPathParse, SubOpInfoStore, load_op_info_store
from asc_opc_tool.op_manager import get_single_op_operator


class TestPackageLayout(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="opc_layout_")
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.tbe = self.root / "built-in/op_impl/ai_core/tbe"
        self.config = self.tbe / "config/ascend910b"
        self.vendor = self.root / "vendors/layout_vendor"
        self.vendor_tbe = self.vendor / "op_impl/ai_core/tbe"
        self.vendor_table = self.vendor_tbe / "config/ascend910b/aic-ascend910b-ops-info.json"
        self.store = SubOpInfoStore()
        for target, fields in (
            (
                self.store,
                dict(op_builtin_info_dict={}, op_custom_info_list=[], op_vendor_info_list=[], op_kernel_info_dict={}),
            ),
            (OpPathParse(), dict(custom_opp_path_list=[], vendors_opp_path_list=[])),
        ):
            context = patch.multiple(target, **fields)
            context.start()
            self.addCleanup(context.stop)
        environment = patch.dict(
            "os.environ", ASCEND_OPP_PATH=str(self.root), ASCEND_CUSTOM_OPP_PATH="", ASCEND_OPP_INFO_DIR=""
        )
        environment.start()
        self.addCleanup(environment.stop)
        for method, value in (("set_current_compile_soc_info", None), ("get_soc_spec", "Ascend910B")):
            context = patch("asc_opc_tool.op_info_store.platform_info." + method, return_value=value)
            context.start()
            self.addCleanup(context.stop)
        self.saved_modules = {
            name: module
            for name, module in sys.modules.items()
            if name == "impl" or name.startswith("impl.") or name.startswith("layout_vendor")
        }
        for name in self.saved_modules:
            del sys.modules[name]
        original_path = sys.path[:]
        sys.path.insert(0, str(self.tbe))
        self.addCleanup(self.restore_imports, original_path)

    def restore_imports(self, original_path):
        for name in list(sys.modules):
            if name == "impl" or name.startswith("impl.") or name.startswith("layout_vendor"):
                del sys.modules[name]
        sys.modules.update(self.saved_modules)
        sys.path[:] = original_path
        importlib.invalidate_caches()

    @staticmethod
    def definition(filename="layout_probe", function="layout_probe", dynamic="true"):
        return {
            "opFile": {"value": filename},
            "opInterface": {"value": function},
            "dynamicCompileStatic": {"value": dynamic},
        }

    @staticmethod
    def write_json(path, value):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(value), encoding="utf-8")

    def table(self, suffix, definitions):
        self.write_json(self.config / ("aic-ascend910b-ops-info" + suffix + ".json"), definitions)

    def module(self, package, value, filename="layout_probe", function="layout_probe", tbe=None):
        root = self.tbe if tbe is None else tbe
        directory = root
        for component in package.split("."):
            directory = directory / component
            directory.mkdir(parents=True, exist_ok=True)
            (directory / "__init__.py").write_text("", encoding="utf-8")
        path = directory / (filename + ".py")
        path.write_text("def " + function + "():\n    return " + repr(value) + "\n", encoding="utf-8")
        importlib.invalidate_caches()
        return path

    def resolve(self, op_type="LayoutProbe", dynamic="true", is_dynamic=False):
        load_op_info_store("Ascend910B4")
        return get_single_op_operator(op_type, dynamic, is_dynamic)

    def test_registered_dynamic_operator_without_definition(self):
        module = self.module("impl.dynamic", "registered")
        (module.parent / "__init__.py").write_text(
            "from asc_op_compile_base.common.register import register_operator\n"
            "from .layout_probe import layout_probe\n"
            "register_operator('LayoutRegisteredOnly')(layout_probe)\n",
            encoding="utf-8",
        )
        self.assertEqual(self.resolve("LayoutRegisteredOnly")(), "registered")

    def test_split_builtin_tables_resolve_dynamic_modules(self):
        for suffix in ("nn", "transformer"):
            op_type = "Layout" + suffix.title()
            self.table("-" + suffix, {op_type: self.definition()})
            self.module("impl.ops_" + suffix + ".dynamic", suffix)
        for suffix in ("nn", "transformer"):
            with self.subTest(suffix=suffix):
                function = self.resolve("Layout" + suffix.title())
                self.assertIsNotNone(function)
                self.assertEqual(function(), suffix)

    def test_split_builtin_static_module_honors_declared_file_and_function(self):
        self.table("-math", {"LayoutProbe": self.definition("different_file", "different_function", "false")})
        self.module("impl.ops_math", "math", "different_file", "different_function")
        function = self.resolve(dynamic="false")
        self.assertIsNotNone(function)
        self.assertEqual(function(), "math")

    def test_old_unsuffixed_table_and_impl_dynamic_remain_supported(self):
        self.table("", {"LayoutProbe": self.definition()})
        self.module("impl.dynamic", "old")
        self.assertEqual(self.resolve()(), "old")

    def test_builtin_table_priority(self):
        self.table("-legacy", {"PartitionProbe": self.definition()})
        self.table("-nn", {"PartitionProbe": self.definition(), "LayoutProbe": self.definition()})
        self.table("", {"LayoutProbe": self.definition()})
        self.module("impl.ops_legacy.dynamic", "legacy")
        self.module("impl.ops_nn.dynamic", "nn")
        self.module("impl.dynamic", "old")
        self.assertEqual(self.resolve("PartitionProbe")(), "nn")
        self.assertEqual(self.resolve()(), "old")

    def test_info_directory_fallback_supports_split_tables(self):
        self.config = self.root / "fallback"
        self.table("-nn", {"LayoutProbe": self.definition()})
        self.module("impl.ops_nn.dynamic", "fallback")
        with patch.dict("os.environ", ASCEND_OPP_INFO_DIR=str(self.config)):
            function = self.resolve()
        self.assertIsNotNone(function)
        self.assertEqual(function(), "fallback")

    def test_unrelated_json_and_other_soc_definitions_are_not_loaded(self):
        self.table("-nn", {"LayoutProbe": self.definition()})
        self.write_json(self.config / "unrelated.json", {"Wrong": self.definition()})
        self.write_json(self.config / "aic-ascend950-ops-info-nn.json", {"OtherSoc": self.definition()})
        self.module("impl.ops_nn.dynamic", "nn")
        self.assertIsNotNone(self.resolve())
        self.assertNotIn("Wrong", self.store.op_builtin_info_dict)
        self.assertNotIn("OtherSoc", self.store.op_builtin_info_dict)

    def enable_vendor(self):
        (self.root / "vendors/config.ini").write_text("load_priority=layout_vendor\n", encoding="utf-8")

    def test_vendor_definition_and_python_keep_priority_over_split_builtin(self):
        self.table("-nn", {"LayoutProbe": self.definition()})
        self.module("impl.ops_nn.dynamic", "nn")
        self.write_json(self.vendor_table, {"LayoutProbe": self.definition()})
        self.module("layout_vendor_impl.dynamic", "vendor", tbe=self.vendor_tbe)
        self.enable_vendor()
        self.assertEqual(self.resolve()(), "vendor")

    def test_custom_definition_keeps_priority_over_vendor_and_builtin(self):
        self.table("-nn", {"LayoutProbe": self.definition("builtin")})
        custom = self.root / "custom"
        for root, filename in ((self.vendor, "vendor"), (custom, "custom")):
            self.write_json(
                root / "op_impl/ai_core/tbe/config/ascend910b/aic-ascend910b-ops-info.json",
                {"LayoutProbe": self.definition(filename)},
            )
        self.enable_vendor()
        with patch.dict("os.environ", ASCEND_CUSTOM_OPP_PATH=str(custom)):
            load_op_info_store("Ascend910B4")
        self.assertTrue(self.store.construct_op_kernel_info("LayoutProbe"))
        self.assertEqual(self.store.op_kernel_info_dict["LayoutProbe"].op_info["opFileName"], "custom")

    def test_custom_impl_dynamic_uses_declared_file_and_interface(self):
        self.write_json(self.vendor_table, {"LayoutProbe": self.definition("actual_file", "actual_entry")})
        self.module("layout_vendor_impl.dynamic", "custom", "actual_file", "actual_entry", tbe=self.vendor_tbe)
        with patch.dict("os.environ", ASCEND_CUSTOM_OPP_PATH=str(self.vendor)):
            function = self.resolve()
        self.assertIsNotNone(function)
        self.assertEqual(function(), "custom")

    def test_custom_legacy_package_without_impl_suffix_is_preserved(self):
        self.write_json(self.vendor_table, {"LayoutProbe": self.definition()})
        self.module("layout_vendor", "old_custom", tbe=self.vendor_tbe)
        with patch.dict("os.environ", ASCEND_CUSTOM_OPP_PATH=str(self.vendor)):
            self.assertEqual(self.resolve()(), "old_custom")

    def test_higher_priority_package_fallback_precedes_lower_package_declared_filename(self):
        high, low = [self.root / "vendors" / name for name in ("layout_vendor_high", "layout_vendor_low")]
        for root in (high, low):
            self.write_json(
                root / "op_impl/ai_core/tbe/config/ascend910b/aic-ascend910b-ops-info.json",
                {"LayoutProbe": self.definition("alias", "alias")},
            )
        self.module("layout_vendor_high_impl.dynamic", "high", tbe=high / "op_impl/ai_core/tbe")
        self.module("layout_vendor_low_impl.dynamic", "low", "alias", "alias", tbe=low / "op_impl/ai_core/tbe")
        with patch.dict("os.environ", ASCEND_CUSTOM_OPP_PATH=str(high) + ":" + str(low)):
            self.assertEqual(self.resolve()(), "high")

    def test_builtin_alias_does_not_select_another_operator_from_custom_package(self):
        self.table("-nn", {"LayoutProbe": self.definition("shared_file", "shared_entry")})
        self.module("impl.ops_nn.dynamic", "builtin", "shared_file", "shared_entry")
        self.write_json(self.vendor_table, {"OtherProbe": self.definition("shared_file", "shared_entry")})
        self.module("layout_vendor_impl.dynamic", "other", "shared_file", "shared_entry", tbe=self.vendor_tbe)
        with patch.dict("os.environ", ASCEND_CUSTOM_OPP_PATH=str(self.vendor)):
            self.assertEqual(self.resolve()(), "builtin")


if __name__ == "__main__":
    unittest.main()
