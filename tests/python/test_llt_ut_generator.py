# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
import importlib
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / ".agent" / "skills" / "asc-api-ut-gen" / "scripts"
with patch.object(sys, "path", [str(SCRIPTS), *sys.path]):
    generator = importlib.import_module("ut_generator")
    cli = importlib.import_module("ut_generator_cli")


class TestLltUtGenerator(unittest.TestCase):
    def test_registered_directories_and_cli_agree(self):
        for family in generator.API_RESTRICTIONS:
            chips = generator.registered_chips(family)
            self.assertIn("ascend960dt_968b7", chips)
            for chip in chips:
                with self.subTest(family=family, chip=chip):
                    config = cli.parse_config({"api_type": family, "chip": chip, "api_name": "Example"})
                    instance = generator.create_generator(config)
                    directory = Path(instance.get_test_dir())
                    self.assertTrue((ROOT / directory).is_dir(), directory)
                    self.assertEqual(Path(cli.get_output_path(config)), directory / instance.get_test_filename())

    def test_product_names_and_backend(self):
        chip = "ascend960dt_968b7"
        self.assertEqual(generator.CHIP_FACTS[chip]["npu_arch"], "9201")
        self.assertEqual(generator.ut_product("reg", chip), chip)
        self.assertEqual(generator.ut_product("simt", chip), "ascend960dt")
        for family in ("reg", "simt"):
            self.assertIn("mc62cm12aa", generator.registered_chips(family))
            self.assertNotIn("ascend910b1", generator.registered_chips(family))
        for chip, suffix in (
            (chip, "_aiv_basic"),
            ("ascend950pr_9599", "_aiv_basic"),
            ("mc62cm12aa", "_basic"),
            ("ascend910b1", "_aiv"),
        ):
            config = cli.parse_config({"api_type": "aiv", "chip": chip, "api_name": "Add"})
            self.assertTrue(Path(cli.get_output_path(config)).parent.name.endswith(suffix))

    def test_wrong_backend_and_unrelated_simt_target_rejected(self):
        config = {"api_type": "simt", "chip": "ascend960dt_968b7", "api_name": "Example"}
        with tempfile.TemporaryDirectory() as tmp, patch.object(generator, "REPO_ROOT", Path(tmp)):
            registry = Path(tmp) / "tests" / "llt_chip_tasks.tsv"
            registry.parent.mkdir()
            registry.write_text(
                "3510\tascendc_ut_simt_api_ascend960dt\tx\ty\t-\n9201\tascendc_ut_simt_atomic_9201\tx\ty\t-\n"
            )
            self.assertTrue(cli.validate_config(config))
            with self.assertRaisesRegex(ValueError, "No matching"):
                generator.create_generator(cli.parse_config(config))
            registry.write_text("9201\tascendc_ut_simt_api_ascend960dt\tx\ty\t-\n")
            self.assertEqual(cli.validate_config(config), [])

    def test_registration_does_not_enable_placeholder_templates(self):
        for family in ("simt", "reg", "c_api"):
            config = {"api_type": family, "chip": "ascend960dt_968b7", "api_name": "Example"}
            self.assertEqual(cli.validate_config(config), [])
            with self.assertRaisesRegex(ValueError, "disabled"):
                generator.create_generator(cli.parse_config(config)).generate()

    def test_basic_templates_check_the_operation(self):
        for api, family in (("Add", "aiv"), ("Sub", "aiv"), ("Duplicate", "aiv"), ("Mmad", "aic")):
            case = generator.TestCase(name=api, input_count=cli.default_input_count(family, api))
            config = generator.UTConfig(generator.ApiType(family), api, generator.ChipArch.ASCEND960DT_968B7, [case])
            code = generator.create_generator(config).generate()
            self.assertNotIn("TODO", code)
            self.assertNotIn("${", code)
            self.assertLess(code.index("before = llt::instructionCount"), code.index(api + "(dst"))
            self.assertIn("EXPECT_STREQ" if family == "aic" else "EXPECT_GT", code)
            if api == "Duplicate":
                self.assertIn("ASSERT_EQ(byte", code)
