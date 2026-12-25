# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
import json
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]


class LltPartsTest(unittest.TestCase):
    def setUp(self):
        workspace = tempfile.TemporaryDirectory()
        self.addCleanup(workspace.cleanup)
        self.root = Path(workspace.name)
        (self.root / "tests").mkdir()
        for filename in ("build.sh", "tests/test_parts.sh", "tests/llt_chip_tasks.tsv"):
            shutil.copyfile(ROOT / filename, self.root / filename)
        (self.root / "set_env.sh").touch()
        cmake = self.root / "cmake"
        cmake.write_text('#!/bin/bash\nprintf "%s\\n" "$@" >> "$ASCEND_HOME_PATH/args"\n')
        cmake.chmod(0o755)

    def arguments(self, *args):
        output = self.root / "args"
        output.write_text("")
        env = dict(os.environ, PATH=f"{self.root}:{os.environ['PATH']}", ASCEND_HOME_PATH=str(self.root))
        subprocess.run(["bash", "build.sh", *args], cwd=self.root, env=env, check=True, capture_output=True)
        return output.read_text().splitlines()

    def test_9201_basic_and_reg_parts(self):
        targets = {
            "basic_test_one": "basic_api_ascend960dt_968b7_AIV_FRAMEWORK",
            "basic_test_two": "basic_api_ascend960dt_968b7_AIC",
            "basic_test_four": "basic_api_ascend960dt_968b7_AIV_BASIC",
            "basic_test_five": "reg_compute_ascend960dt_968b7",
        }
        for part, target in targets.items():
            with self.subTest(part=part):
                args = self.arguments("--" + part)
                actual = [
                    args[i + 1]
                    for i, arg in enumerate(args)
                    if arg == "--target" and "ascend960dt_968b7" in args[i + 1]
                ]
                self.assertEqual(actual, ["ascendc_ut_" + target])

    def test_kirin_product_matrix_in_original_parts(self):
        products = ["kirinx90", "kirin9030", "kirindev0001", "kirindev0002", "kirindev0003"]
        modules = {"adv_test": "adv_api_kernel", "basic_test_two": "basic_api", "basic_test_five": "reg_compute"}
        for part, module in modules.items():
            with self.subTest(part=part):
                args = self.arguments("--" + part)
                actual = [args[i + 1] for i, arg in enumerate(args) if arg == "--target" and "kirin" in args[i + 1]]
                self.assertEqual(actual, [f"ascendc_ut_{module}_{product}" for product in products])

    @unittest.skipUnless(shutil.which("cmake"), "CMake required")
    def test_cached_product_list_survives_exclusion(self):
        source = self.root / "api"
        source.mkdir()
        shutil.copyfile(ROOT / "tests/api/CMakeLists.txt", source / "CMakeLists.txt")
        for module in (
            "adv_api",
            "aicpu_api",
            "basic_api",
            "c_api",
            "tensor_api",
            "reg_compute_api",
            "simt_api",
            "utils",
        ):
            (source / module).mkdir()
            (source / module / "CMakeLists.txt").touch()
        (source / "adv_api/CMakeLists.txt").write_text("""
add_library(tikicpulib::kirinx90 INTERFACE IMPORTED)
add_library(tikicpulib::kirin9050 INTERFACE IMPORTED)
set_property(TARGET tikicpulib::kirin9050 PROPERTY INTERFACE_LINK_LIBRARIES tikicpulib_kirin9050)
set(PRODUCT_TYPE_LIST ascend910B1 kirinx90 kirin9050 CACHE STRING "test products")
filter_unavailable_kirin_products(PRODUCT_TYPE_LIST)
file(WRITE "${CMAKE_BINARY_DIR}/enabled" "${PRODUCT_TYPE_LIST}")
""")
        build = self.root / "build"
        for flag in ("OFF", "ON", "OFF"):
            result = subprocess.run(
                ["cmake", "-S", source, "-B", build, "-DASC_LLT_EXCLUDE_KIRIN=" + flag], text=True, capture_output=True
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            expected = "ascend910B1" if flag == "ON" else "ascend910B1;kirinx90"
            self.assertEqual((build / "enabled").read_text(), expected)
        # Missing simulation must not silently produce a green full run.
        for module, exclude, success in (
            ("all", "OFF", False),
            ("ascendc_ut_basic_api_kirinx90", "OFF", False),
            ("all", "ON", True),
            ("ascendc_ut_basic_api_ascend910", "OFF", True),
        ):
            with self.subTest(module=module, exclude=exclude):
                result = subprocess.run(
                    [
                        "cmake",
                        "-S",
                        source,
                        "-B",
                        build,
                        "-DTEST_MOD=" + module,
                        "-DASC_LLT_EXCLUDE_KIRIN=" + exclude,
                        "-DCMAKE_DISABLE_FIND_PACKAGE_tikicpulib=TRUE",
                    ],
                    text=True,
                    capture_output=True,
                )
                self.assertEqual(result.returncode == 0, success, result.stderr)
                if not success:
                    self.assertIn("tikicpulib", result.stderr)

    def test_exclusion_does_not_leak_to_other_builds(self):
        args = self.arguments("--test_exclude_kirin")
        self.assertIn("-DASC_LLT_EXCLUDE_KIRIN=ON", args)
        self.assertFalse(any("kirin" in name for name in args if name.startswith("ascendc_ut_")))
        self.assertIn("ascendc_ut_c_api_ascend960dt_AIV", args)
        for option in ("-t", "--adv_test", "--basic_test_five"):
            self.assertIn("-DASC_LLT_EXCLUDE_KIRIN=OFF", self.arguments(option))

    def ci_files(self):
        util = self.root / "scripts/util"
        util.mkdir(parents=True)
        for name in ("parse_changed_files.py", "select_llt_targets.py"):
            shutil.copyfile(ROOT / "scripts/util" / name, util / name)
        build = self.root / "build"
        build.mkdir(exist_ok=True)
        (build / "llt_sources.tsv").touch()
        return build, self.root / "pr_filelist.txt"

    def test_workflow_full_selection(self):
        workflow = (ROOT / ".gitcode/workflows/PR-pipeline_asc-devkit.yml").read_text()
        jobs = re.findall(r"ut_type: '([a-z_]+)'[\s\S]*?arch: '(x64|arm64)'", workflow)
        x64 = [job for job, arch in jobs if arch == "x64"]
        self.assertEqual(len(set(x64)), 7)
        self.assertEqual([job for job, arch in jobs if arch == "arm64"], ["arm_test"])
        self.assertIn('modules: "' + " ".join(x64) + '"', workflow)
        build, changes = self.ci_files()
        changes.write_text("build.sh\n")
        legacy, balanced = [], []
        for part in x64:
            args = self.arguments("--" + part)
            legacy.extend(args[i + 1] for i, a in enumerate(args) if a == "--target")
            args = self.arguments("--" + part, "--cov", "-f", str(changes))
            self.assertIn("-DENABLE_GCOV=ON", args)
            report = json.loads((build / "llt" / (part + "_report.json")).read_text())
            targets = [args[i + 1] for i, a in enumerate(args) if a == "--target"]
            self.assertEqual(targets, report["candidates"] + ["collect_coverage_data"])
            balanced.extend(report["execution"])
        self.assertCountEqual(legacy, balanced)
        self.assertEqual(len(balanced), len(set(balanced)))
        args = self.arguments("--arm_test", "--cov", "-f", str(changes))
        self.assertEqual(
            [args[i + 1] for i, a in enumerate(args) if a == "--target"],
            [a for a in self.arguments("--arm_test") if a.startswith(("ascendc_", "adv_api_", "c_api_"))]
            + ["collect_coverage_data"],
        )

    def test_early_start_shared_source_selection(self):
        build, changes = self.ci_files()
        source = Path("tests/api/basic_api/early_start/test_early_start.cpp")
        (self.root / source).parent.mkdir(parents=True)
        shutil.copyfile(ROOT / source, self.root / source)
        targets = [
            "ascendc_ut_early_start_2201_v3",
            "ascendc_ut_early_start_2201_force",
            "ascendc_ut_early_start_3510_v3",
            "ascendc_ut_early_start_3510_force",
        ]
        (build / "llt_sources.tsv").write_text("".join(f"{target}\t{self.root}\t{source}\n" for target in targets))
        changes.write_text(f"{source}\n")
        args = self.arguments("--basic_test_five", "--cov", "-f", str(changes))
        self.assertCountEqual(
            [args[i + 1] for i, arg in enumerate(args) if arg == "--target"],
            ["run_" + target for target in targets] + ["collect_coverage_data"],
        )

    def test_9201_compat_sync_selection(self):
        self.check_compat_selection(
            "--basic_test_five",
            "ascendc_ut_c_api_ascend960dt_compat",
            Path("tests/api/c_api/npu_arch_9201/sync/test_compat_sync.cpp"),
        )

    def test_9201_kfc_compat_selection(self):
        self.check_compat_selection(
            "--basic_test_two",
            "ascendc_ut_basic_api_kfc_compat_9201",
            Path("tests/api/basic_api/ascendc_case_kfc_comm/KfcCompat9201Test.cpp"),
        )

    def check_compat_selection(self, part, target, source):
        build, changes = self.ci_files()
        self.assertIn(target, self.arguments(part))
        (self.root / source).parent.mkdir(parents=True)
        shutil.copyfile(ROOT / source, self.root / source)
        (build / "llt_sources.tsv").write_text(f"{target}\t{self.root}\t{source}\n")
        changes.write_text(f"{source}\n")
        args = self.arguments(part, "--cov", "-f", str(changes))
        self.assertEqual(
            [args[i + 1] for i, a in enumerate(args) if a == "--target"], ["run_" + target, "collect_coverage_data"]
        )

    def test_coverage_selects_only_reassigned_target(self):
        build, changes = self.ci_files()
        source = Path("tests/api/basic_api/test_vector.cpp")
        (self.root / source).parent.mkdir(parents=True)
        (self.root / source).touch()
        target = "ascendc_ut_basic_api_ascend960dt_968b7_AIV_BASIC"
        (build / "llt_sources.tsv").write_text(f"{target}\t{self.root}\t{source}\n")
        changes.write_text(f"{source}\n")
        args = self.arguments("--basic_test_two", "--cov", "-f", str(changes))
        self.assertEqual(
            [args[i + 1] for i, a in enumerate(args) if a == "--target"], ["run_" + target, "collect_coverage_data"]
        )
        for part in ("--basic_test_three", "--basic_test_four"):
            with self.subTest(part=part):
                with self.assertRaises(subprocess.CalledProcessError) as skipped:
                    self.arguments(part, "--cov", "-f", str(changes))
                self.assertEqual(skipped.exception.returncode, 200)
                self.assertNotIn("--build", (self.root / "args").read_text().splitlines())
        with patch.dict(os.environ, LLT_CI_LAYOUT="legacy"):
            args = self.arguments("--basic_test_four", "--cov", "-f", str(changes))
            self.assertIn(target, args)
            self.assertNotIn("run_" + target, args)

    def test_kirin_file_in_original_coverage_jobs(self):
        build, changes = self.ci_files()
        basic = "ascendc_ut_basic_api_kirindev0002"
        reg = "ascendc_ut_reg_compute_kirindev0002"
        source = Path("tests/api/basic_api/ascendc_case_kirindev0002/test_copy.cpp")
        shared = Path("tests/api/common/k3_pvwrap.cpp")
        for path in (source, shared):
            (self.root / path).parent.mkdir(parents=True)
            (self.root / path).touch()
        (build / "llt_sources.tsv").write_text(
            f"{basic}\t{self.root}\t{source}\n{basic}\t{self.root}\t{shared}\n{reg}\t{self.root}\t{shared}\n"
        )
        changes.write_text(f"{source}\n")
        args = self.arguments("--basic_test_two", "--cov", "-f", str(changes))
        self.assertEqual(
            [args[i + 1] for i, a in enumerate(args) if a == "--target"], ["run_" + basic, "collect_coverage_data"]
        )
        with self.assertRaises(subprocess.CalledProcessError) as skip:
            self.arguments("--basic_test_five", "--cov", "-f", str(changes))
        self.assertEqual(skip.exception.returncode, 200)
        changes.write_text(f"{source.parent}\n{shared}\n")
        for part, target in (("--basic_test_two", basic), ("--basic_test_five", reg)):
            self.assertIn("run_" + target, self.arguments(part, "--cov", "-f", str(changes)))

    def test_checks_without_counters_do_not_collect(self):
        build, changes = self.ci_files()
        changes.write_text("build.sh\n")
        (build / "llt_sources.tsv").write_text(f"another_part\t{self.root}\ttests/api/other.cpp\n")
        with self.assertRaises(subprocess.CalledProcessError) as result:
            self.arguments("--basic_test_three", "--cov", "-f", str(changes))
        self.assertEqual(result.exception.returncode, 200)
        args = (self.root / "args").read_text().splitlines()
        self.assertIn("ascendc_run_all_header_checks", args)
        self.assertNotIn("collect_coverage_data", args)

    def test_lcov_parallelism_is_opt_in_and_versioned(self):
        script = ROOT / "tests/cmake/scripts/generate_cpp_cov.sh"
        info = self.root / "coverage.info"
        info.touch()
        for name in ("lcov", "genhtml"):
            binary = self.root / name
            binary.write_text(
                '#!/bin/bash\nif [[ "$1" == --version ]]; then echo "LCOV version $VERSION"; '
                'else echo "$*" >> commands; fi\n'
            )
            binary.chmod(0o755)
        for version, jobs, expected in (("1.14", "4", 0), ("2.0", "1", 0), ("2.0", "4", 2)):
            env = dict(os.environ, PATH=f"{self.root}:{os.environ['PATH']}", VERSION=version, ASC_LLT_COV_JOBS=jobs)
            commands = self.root / "commands"
            commands.write_text("")
            subprocess.run(
                ["bash", script, self.root, info, self.root, "/opt/cann"],
                env=env,
                cwd=self.root,
                check=True,
                capture_output=True,
            )
            self.assertEqual(commands.read_text().count("--parallel 4"), expected)

    def test_explicit_chip_registration(self):
        registry = self.root / "tests/llt_chip_tasks.tsv"
        row = "9999\tascendc_ut_new_chip\tbasic_test_two\tadv_test_two\tarm_test\n"
        with registry.open("a") as stream:
            stream.write(row)
        self.assertIn("ascendc_ut_new_chip", self.arguments("--basic_test_two"))
        self.assertIn("ascendc_ut_new_chip", self.arguments("--arm_test"))
        _, changes = self.ci_files()
        changes.write_text("build.sh\n")
        self.assertIn("ascendc_ut_new_chip", self.arguments("--adv_test_two", "--cov", "-f", str(changes)))
        with registry.open("a") as stream:
            stream.write(row)
        with self.assertRaises(subprocess.CalledProcessError):
            self.arguments("--basic_test_two")

    def test_pr_filelist_protocol(self):
        build, changes = self.ci_files()
        changes.write_text(
            "SECURITY.md\nSECURITY_en.md\ndocs/en/quick_start.md\ndocs/zh/quick_start.md\n"
            "download_3rd_party.sh\nscripts/fetch_cann_cmake.cmake\n"
        )
        args = self.arguments("--basic_test_five", "-f", str(changes))
        report = json.loads((build / "llt/basic_test_five_report.json").read_text())
        self.assertTrue(report["fallback"])
        self.assertEqual(report["candidates"], report["execution"])
        self.assertEqual(len(report["paths"]), 6)
        self.assertEqual([v["reason"] for v in report["files"].values()].count("SKIP"), 4)
        self.assertEqual([args[i + 1] for i, arg in enumerate(args) if arg == "--target"], report["candidates"])
        changes.write_text("SECURITY.md\ndocs/zh/quick_start.md\n")
        with self.assertRaises(subprocess.CalledProcessError) as skip:
            self.arguments("--basic_test_five", "-f", str(changes))
        self.assertEqual(skip.exception.returncode, 200)


if __name__ == "__main__":
    unittest.main()
