# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts/util"))
import select_llt_targets as selector


class SelectionTest(unittest.TestCase):
    def setUp(self):
        workspace = tempfile.TemporaryDirectory()
        self.addCleanup(workspace.cleanup)
        root = Path(workspace.name)
        override = patch.object(selector, "ROOT", root)
        override.start()
        self.addCleanup(override.stop)
        directory = root / "tests/api"
        (directory / "cube").mkdir(parents=True)
        (directory / "shared.h").write_text("")
        (directory / "cube/private.h").write_text('#include "../shared.h"')
        (directory / "cube/first.cpp").write_text('#include "private.h"')
        (directory / "cube/second.cpp").write_text("")
        (directory / "vector.cpp").write_text('#include "shared.h"')
        manifest = root / "sources.tsv"
        manifest.write_text(
            f"cube\t{directory}\tcube/first.cpp\n"
            f"other\t{directory}\tcube/second.cpp\n"
            f"vector\t{directory}\t{directory}/vector.cpp\n"
        )
        self.owners = selector.load_owners(manifest)

    def test_directory_and_mixed_changes(self):
        self.assertEqual(selector.affected_targets(["tests/api/cube"], self.owners), {"cube", "other"})
        paths = ["docs/a.md", "examples/a.cpp", "tests/api/vector.cpp", "tests/api/cube/first.cpp"]
        self.assertEqual(selector.affected_targets(paths, self.owners), {"cube", "vector"})

    def test_forced_checker_headers(self):
        directory = selector.ROOT / "tests/stub/headers"
        directory.mkdir(parents=True)
        (directory / "kernel_fp16.h").touch()
        (directory / "basic_syntax.h").touch()
        basic = {"ascendc_run_all_header_checks_cpu", "ascendc_run_all_header_checks_cpu_single"}
        self.assertEqual(selector.affected_targets(["tests/stub/headers/basic_syntax.h"], self.owners), basic)
        self.assertEqual(
            selector.affected_targets(["tests/stub/headers"], self.owners),
            basic | {"ascendc_run_all_reg_header_checks"},
        )

    def test_transitive_header(self):
        self.assertEqual(selector.affected_targets(["tests/api/shared.h"], self.owners), {"cube", "vector"})

    def test_production_header_and_directory(self):
        impl = selector.ROOT / "impl/module"
        impl.mkdir(parents=True)
        (impl / "private.h").write_text('#include "cycle.h"')
        (impl / "cycle.h").write_text('#include "private.h"')
        (selector.ROOT / "tests/api/shared.h").write_text('#include "impl/module/private.h"')
        for path in ("impl/module/private.h", "impl/module"):
            self.assertEqual(selector.affected_targets([path], self.owners), {"cube", "vector"})

    def test_relative_include_from_search_directory_without_depfiles(self):
        impl = selector.ROOT / "impl/detail"
        impl.mkdir(parents=True)
        (impl / "kernel.h").touch()
        (selector.ROOT / "tests/api/cube/private.h").write_text('#include "../../impl/detail/kernel.h"')
        (selector.ROOT / "tests/api/vector.cpp").write_text('#include "impl/detail/kernel.h"')
        self.assertEqual(selector.affected_targets(["impl/detail/kernel.h"], self.owners), {"cube", "vector"})

    def test_compiler_adds_macro_include_consumer(self):
        build = selector.ROOT / "build"
        obj = build / "tests/CMakeFiles/vector.dir"
        obj.mkdir(parents=True)
        header = "tests/api/cube/private.h"
        (obj / "test.cpp.o.d").write_text(f"test.o: test.cpp \\\n {selector.ROOT / header}\n")
        selected = selector.affected_targets([header], self.owners, build, ["cube", "vector"])
        self.assertEqual(selected, {"cube", "vector"})

    def test_kirin_backend_and_shared_sources(self):
        root = selector.ROOT
        build = root / "build"
        products = {
            "kirinx90": [3003],
            "kirin9030": [3113],
            "kirindev0001": [5161],
            "kirindev0002": [5163, 5165],
            "kirindev0003": [5163, 5165],
            "ascend910B1": [2201],
        }
        targets = {"ascendc_ut_basic_api_" + key: value for key, value in products.items()}
        directories = []
        for target, arches in targets.items():
            directory = build / "CMakeFiles" / (target + ".dir")
            directory.mkdir(parents=True)
            directories.append(str(directory))
            (directory / "flags.make").write_text(" ".join(f"-D__NPU_ARCH__={arch}" for arch in arches))
        (build / "CMakeFiles/TargetDirectories.txt").write_text("\n".join(directories))
        impl = root / "impl/basic_api"
        for backend in ("dav_l300", "dav_l311", "dav_5161"):
            (impl / backend).mkdir(parents=True)
            (impl / backend / "copy.h").write_text('#include "local.h"')
            (impl / backend / "local.h").touch()
        (impl / "dav_l300/private.h").touch()
        (impl / "dispatch.h").write_text("""
#if __NPU_ARCH__ == 3003
#include "dav_l300/copy.h"
#elif __NPU_ARCH__ == 3113
#include "dav_l311/copy.h"
#elif (__NPU_ARCH__ == 5161 || __NPU_ARCH__ == 5163)
#include "common.h"
#include "dav_5161/copy.h"
#endif
""")
        (root / "tests/api/vector.cpp").write_text('#include "impl/basic_api/dispatch.h"')
        self.owners[Path("tests/api/vector.cpp")] = set(targets)
        kirin = {t for t in targets if "kirin" in t}
        (root / "tests/main_global.cpp").touch()
        self.owners[Path("tests/main_global.cpp")] = kirin

        def select(*paths):
            return selector.affected_targets(paths, self.owners, build, targets)

        self.assertEqual(select("tests/main_global.cpp"), kirin)
        self.assertEqual(select("impl/basic_api/dav_l300"), {"ascendc_ut_basic_api_kirinx90"})
        self.assertEqual(select("impl/basic_api/dav_l311/local.h"), {"ascendc_ut_basic_api_kirin9030"})
        self.assertEqual(select("impl/basic_api/dav_5161"), {t for t in kirin if "dev" in t})
        self.assertEqual(select("impl/basic_api/dispatch.h"), set(targets))
        self.assertEqual(select("impl/basic_api/dav_l300", "tests/main_global.cpp"), kirin)
        # Exercise the actual part intersection, including arch-less host tools
        # and custom targets absent from llt_sources.tsv.
        tool = "ascendc_ut_aclrtc"
        checker = "ascendc_run_all_header_checks"
        self.owners[Path("tests/api/vector.cpp")].add(tool)
        candidates = list(targets) + [tool, checker]
        reg = impl / "reg_compute/dav_l311"
        reg.mkdir(parents=True)
        (reg / "private.h").touch()

        def part(*paths):
            return set(selector.select_part(paths, self.owners, build, candidates, {}))

        self.assertEqual(part("impl/basic_api/dav_l300"), {"ascendc_ut_basic_api_kirinx90"})
        self.assertEqual(part("impl/basic_api/reg_compute/dav_l311/private.h"), {"ascendc_ut_basic_api_kirin9030"})
        self.assertEqual(part("impl/basic_api/dav_5161"), {t for t in kirin if "dev" in t})
        self.assertEqual(
            part("impl/basic_api/dav_l300", "impl/basic_api/dav_l311", "docs/readme.md"),
            {"ascendc_ut_basic_api_kirinx90", "ascendc_ut_basic_api_kirin9030"},
        )
        self.assertEqual(part("impl/basic_api/dav_l300", "impl/basic_api/dispatch.h"), set(candidates))
        with (impl / "dispatch.h").open("a") as stream:
            stream.write('#include "dav_l300/copy.h"\n')
        self.assertEqual(part("impl/basic_api/dav_l300/local.h"), set(candidates))

    def test_unknown_preprocessor_conditions_do_not_prune(self):
        for expression in (
            b"#if __NPU_ARCH__ == 3003 || defined(DEBUG)",
            b"#else",
            b"#if ENABLE_KIRIN",
            b"#if __NPU_ARCH__ != 3113",
            b"#if __NPU_ARCH__ == 3003\n#endif",
        ):
            self.assertIsNone(selector.guarded_arches(expression))

    def test_fallback(self):
        for path in ["tests/api/deleted.cpp", "build.sh", "tests/api/../common.cpp"]:
            self.assertIsNone(selector.affected_targets(["tests/api/vector.cpp", path], self.owners))

    def test_unregistered_source(self):
        del self.owners[Path("tests/api/cube/first.cpp")]
        self.assertIsNone(selector.affected_targets(["tests/api/cube"], self.owners))
        self.assertIsNone(selector.affected_targets(["tests/api/shared.h"], self.owners))

    def test_production_header_cache_and_cross_module_consumers(self):
        root = selector.ROOT
        build = root / "build"
        modules = ["basic_api", "adv_api", "c_api", "tensor_api", "simt_api", "utils"]
        for module in modules:
            folder = root / "include" / module
            folder.mkdir(parents=True)
            (folder / "api.h").touch()
        shared = root / "tests/api/shared.h"
        shared.write_text("".join(f'#include "{m}/api.h"\n' for m in modules))
        candidates = ["cube", "vector", "other", "host_header_check"]

        def run(paths, state):
            report = {}
            result = selector.select_part(paths, self.owners, build, candidates, report)
            self.assertEqual(report["target_index"], state)
            return result

        paths = [f"include/{m}/api.h" for m in modules]
        self.assertEqual(run(paths, "rebuilt"), ["cube", "vector", "host_header_check"])
        self.assertEqual(run(paths, "hit"), ["cube", "vector", "host_header_check"])
        self.owners[Path("tests/api/vector.cpp")].add("other")
        self.assertEqual(run(paths, "rebuilt"), candidates)
        (root / "tests/api/vector.cpp").write_text("")
        self.assertEqual(run(paths, "rebuilt"), ["cube", "host_header_check"])
        (build / "llt/dependency_index.json").write_text("bad json")
        (build / "llt/target_index.json").write_text("bad json")
        self.assertEqual(run(paths, "rebuilt"), ["cube", "host_header_check"])

    def test_c_api_conditional_header(self):
        root = selector.ROOT
        build = root / "build"
        folder = root / "include/c_api"
        folder.mkdir(parents=True)
        (folder / "reg.h").touch()
        (folder / "asc_simd.h").write_text(
            "#if !defined(__NPU_ARCH__) || (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510 || "
            '__NPU_ARCH__ == 9201))\n#include "reg.h"\n#endif\n'
        )
        (root / "tests/api/shared.h").write_text('#include "c_api/asc_simd.h"')
        with patch.object(selector, "target_arches", return_value={"cube": {"2201"}, "vector": {"9201"}}):
            self.assertEqual(selector.affected_targets(["include/c_api/reg.h"], self.owners, build), {"vector"})
            self.assertEqual(
                selector.affected_targets(["include/c_api/asc_simd.h"], self.owners, build), {"cube", "vector"}
            )

    def test_c_api_module_selection_and_full_parent_fallback(self):
        parent = "ascendc_ut_c_api_ascend950pr_9599_AIV"
        sync, misc = parent + "__part_sync", parent + "__part_misc"
        source = "tests/api/vector.cpp"
        other = "tests/api/cube/first.cpp"
        owners = {Path(source): {parent, sync}, Path(other): {parent, misc, "aic"}}

        def run(paths):
            return selector.select_part(paths, owners, selector.ROOT / "build", [parent, "aic"], {})

        self.assertEqual(run([source, source, "docs/a.md"]), [sync])
        self.assertEqual(run([source, other]), [parent, "aic"])
        self.assertEqual(run(["tests/api/shared.h"]), [parent, "aic"])
        self.assertEqual(run([source, "build.sh"]), [parent, "aic"])


if __name__ == "__main__":
    unittest.main()
