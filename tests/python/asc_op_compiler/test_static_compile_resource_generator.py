#!/usr/bin/python3
# coding=utf-8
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
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock


FRAMEWORK_PATH = os.path.realpath(os.path.join(os.path.dirname(__file__), "../../../tools/build"))
if FRAMEWORK_PATH not in sys.path:
    sys.path.insert(0, FRAMEWORK_PATH)

from asc_op_compile_base.asc_op_compiler.ascendc_common_utility import (
    CompileCommandMode,
    CompileCommandSession,
    KernelCompileCommand,
    SkBindCommand,
)
from asc_op_compile_base.asc_op_compiler import static_compile_resource_generator as generator
from asc_op_compile_base.common.context.op_context import OpContext


class TestStaticCompileResourceGenerator(unittest.TestCase):
    wraps_basic_source = True

    def setUp(self):
        self.temp_dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp_dir.cleanup)
        self.root = self.temp_dir.name
        self.input_root = os.path.join(self.root, "inputs")
        self.output_root = os.path.join(self.root, "output")
        self.resource_id = "a" * 64
        self.output_dir = os.path.join(self.output_root, "add_custom", self.resource_id)
        self.manifest_name = "add_custom_manifest.json"
        self.cann_root = os.path.join(self.root, "cann")
        os.makedirs(os.path.join(self.cann_root, "bin"))
        os.makedirs(os.path.join(self.cann_root, "include"))
        self.bisheng = os.path.join(self.cann_root, "bin", "bisheng")
        Path(self.bisheng).touch()
        self.env_patch = mock.patch.dict(os.environ, {"ASCEND_HOME_PATH": self.cann_root}, clear=False)
        self.env_patch.start()
        self.addCleanup(self.env_patch.stop)

        os.makedirs(self.input_root)
        self.source_path = os.path.join(self.input_root, "add_custom.cpp")
        Path(self.source_path).write_text('extern "C" void add_custom() {}\n', encoding="utf-8")
        for attribute, filename in {
            "wrapper_path": "add_custom_kernel.cpp",
            "sk_wrapper_path": "add_custom_sk_kernel.cpp",
        }.items():
            wrapper_path = os.path.join(self.input_root, filename)
            setattr(self, attribute, wrapper_path)
            guard = Path(filename).stem.upper()
            Path(wrapper_path).write_text(
                f'#ifndef {guard}\n#define {guard}\n#include "{self.source_path}"\n'
                'extern "C" void auto_gen_add_custom_kernel() { add_custom(); }\n#endif\n',
                encoding="utf-8",
            )
        self.sk_bind_path = os.path.join(self.input_root, "sk_bind.cpp")
        Path(self.sk_bind_path).write_text('#include "kernel_operator.h"\n', encoding="utf-8")
        self.tiling_path = os.path.join(self.input_root, "add_custom_tiling_data.h")
        Path(self.tiling_path).write_text(
            "#ifndef ADD_CUSTOM_TILING_DATA_H\n"
            "#define ADD_CUSTOM_TILING_DATA_H\n"
            "#define GET_TILING_DATA(tiling_data, tiling_arg) int tiling_data = 0\n"
            "#endif\n",
            encoding="utf-8",
        )
        self.dynamic_object = os.path.join(self.input_root, "AddCustom.o")
        Path(self.dynamic_object).write_bytes(b"\x7fELFtest-object")
        self.metadata_path = os.path.join(self.input_root, "add_custom.json")
        self.write_metadata("add_custom_100000")

    def write_metadata(self, *kernel_names):
        Path(self.metadata_path).write_text(
            json.dumps({"kernelList": [{"kernelName": name} for name in kernel_names]}), encoding="utf-8"
        )

    def make_compile_context(
        self, *, kernel_name="add_custom", code_channel=2, kernel_types=None, wrapper_path=None, symbols=None
    ):
        return SimpleNamespace(
            kernel_name=kernel_name,
            origin_func_name="add_custom",
            code_channel=code_channel,
            hard_sync=False,
            no_set_kernel_type=kernel_types is None,
            tiling_key_list=["100000"],
            tiling_key_kernel_type=kernel_types or {},
            raw_tiling_key_kernel_type=kernel_types or {},
            tiling_key_group_map={},
            src_file=self.source_path,
            gen_kernel_func_file=wrapper_path or self.wrapper_path,
            dst_file=self.dynamic_object,
            global_kernel_symbols=list(symbols or []),
            global_kernel_attribute="__global__ [aicore]",
            max_tiling_size=0,
            compiled_tiling_key_data_size_map={},
            compile_command_session=CompileCommandSession(CompileCommandMode.EXECUTE_AND_RECORD),
            super_kernel_early_start_set_flag=False,
            super_kernel_early_start_wait_flag=False,
        )

    def make_recorded_commands(self, compile_info, options, constant_info_files, chip_version):
        if compile_info.no_set_kernel_type:
            core_types = (
                ("cube", "vec")
                if compile_info.code_channel == 0
                else ("cube" if compile_info.code_channel == 1 else "vec",)
            )
        else:
            kernel_type = compile_info.tiling_key_kernel_type["100000"].name
            core_types = ("cube",) if "AIC_ONLY" in kernel_type else ("vec",)
        commands = []
        for index, core_type in enumerate(core_types):
            suffix = ""
            if len(core_types) > 1:
                suffix = "_mix_aic" if core_type == "cube" else "_mix_aiv"
            compiled_symbol = (
                compile_info.global_kernel_symbols[index]
                if compile_info.global_kernel_symbols
                else f"{compile_info.kernel_name}_100000{suffix}"
            )
            output_path = os.path.join(self.input_root, f"static_{core_type}.o")
            argv = [
                self.bisheng,
                "-c",
                "-O3",
                *options.compile_options,
                "-DCONST_TILING",
                compile_info.gen_kernel_func_file,
                f"--cce-aicore-arch=dav-{chip_version}-{core_type}",
                "--cce-aicore-only",
                f"-Dauto_gen_add_custom_kernel={compiled_symbol}",
                "-DTILING_KEY_VAR=100000UL",
                "-Dadd_custom=add_custom_100000_tilingkey",
                "-o",
                output_path,
            ]
            for constant_info_file in constant_info_files:
                argv.extend(["-include", constant_info_file])
            raw_kernel_type = compile_info.raw_tiling_key_kernel_type.get(
                "100000", compile_info.tiling_key_kernel_type.get("100000")
            )
            if chip_version == "c310" and getattr(raw_kernel_type, "name", "") == "KERNEL_TYPE_AIC_ONLY":
                argv.append("-DRAW_AIC_ONLY_DUMP_TENSOR")
            commands.append(
                KernelCompileCommand(
                    tiling_key="100000",
                    compiled_symbol=compiled_symbol,
                    core_type=core_type,
                    source_path=compile_info.gen_kernel_func_file,
                    argv=tuple(argv),
                    output_path=output_path,
                )
            )
        return tuple(commands)

    def make_options(self, *, source_include_style=None):
        source_include = []
        if source_include_style == "joined":
            source_include = ["-I" + self.input_root]
        elif source_include_style == "split":
            source_include = ["-I", self.input_root]
        return SimpleNamespace(
            compile_options=[
                "-I" + os.path.join(self.cann_root, "include"),
                *source_include,
                "-I" + os.path.join(self.input_root, "missing_joined"),
                "-I",
                os.path.join(self.input_root, "missing_split"),
            ],
            mllvm_options=[],
        )

    def make_records(
        self,
        *,
        basic_context=None,
        basic_options=None,
        sk_context=None,
        sk_options=None,
        chip_version="c220",
        tiling_key_data_size=None,
        default_tiling_size=16,
        constant_infos=None,
        constant_info_size_by_tiling_key=None,
    ):
        constant_infos = constant_infos or (
            generator.ConstantInfoRecord(
                name="tiling_data",
                parameter_index=4,
                byte_size=default_tiling_size,
                template_path=self.tiling_path,
                template="@@STATIC_VALUE_tiling_data@@",
            ),
        )
        basic_context = basic_context or self.make_compile_context()
        basic_options = basic_options or self.make_options()
        constant_info_files = tuple(dict.fromkeys(item.template_path for item in constant_infos))
        record_inputs = [(basic_context, basic_options, CompileCommandMode.EXECUTE_AND_RECORD)]
        if sk_context is not None:
            record_inputs.append((sk_context, sk_options or self.make_options(), CompileCommandMode.RECORD_ONLY))
        for context, options, mode in record_inputs:
            context.compile_command_session = CompileCommandSession(mode)
            for command in self.make_recorded_commands(context, options, constant_info_files, chip_version):
                context.compile_command_session.submit(command)
        tiling_key_data_size = {"100000": 8} if tiling_key_data_size is None else tiling_key_data_size
        size_by_tiling_key = (
            {"tiling_data": tiling_key_data_size}
            if constant_info_size_by_tiling_key is None
            else constant_info_size_by_tiling_key
        )
        tiling_info = SimpleNamespace(
            default_tiling_size=default_tiling_size,
            tiling_key_data_size=tiling_key_data_size,
            tiling_data_file_path=self.tiling_path,
        )
        self._last_snapshot = generator.ManifestInputSnapshot(
            soc_version="Ascend910B",
            kernel_spec_dir=self.output_root,
            resource_id=self.resource_id,
            compile_info=basic_context,
            basic_compile_info=basic_context,
            sk_compile_info=sk_context,
            tiling_info=tiling_info,
            workspace_idx=3,
            constant_infos=constant_infos,
            constant_info_size_by_tiling_key=size_by_tiling_key,
        )
        return generator._KernelCompileRecordBuilder(self._last_snapshot, constant_infos, size_by_tiling_key).build()

    def make_request(
        self,
        records,
        *,
        sk_kernel_attribute="",
        basic_kernel_attribute="",
        sk_bind_compile_options=(),
        sk_bind_command=None,
    ):
        if sk_bind_command is None and sk_bind_compile_options:
            sk_bind_output = os.path.join(self.input_root, "sk_bind.o")
            sk_bind_command = SkBindCommand(
                source_path=self.sk_bind_path,
                argv=(
                    self.bisheng,
                    "-c",
                    "-O3",
                    *tuple(sk_bind_compile_options),
                    "-xcce",
                    self.sk_bind_path,
                    "--cce-aicore-arch=dav-c220-cube",
                    "--cce-aicore-only",
                    "-std=c++17",
                    "-DTILING_KEY_VAR=0",
                    "-o",
                    sk_bind_output,
                ),
                output_path=sk_bind_output,
            )
        snapshot = self._last_snapshot
        if snapshot.sk_compile_info is not None:
            snapshot.sk_compile_info.global_kernel_attribute = sk_kernel_attribute
            snapshot.basic_compile_info.global_kernel_attribute = basic_kernel_attribute
            if sk_bind_command is not None:
                snapshot.sk_compile_info.compile_command_session.submit_sk_bind(sk_bind_command)
        return snapshot

    def test_native_publication_preserves_same_kernel_resource_ids(self):
        result = {"resources": []}

        def publish(identity, options=None, source_maps=None):
            snapshot = self.make_request(self.make_records(basic_options=options))
            info = snapshot.compile_info
            info.is_debug = False
            info.compile_log_path = None
            compilation = generator.KernelSpecCompilation.__new__(generator.KernelSpecCompilation)
            compilation.enabled = True
            compilation._requested = True
            compilation._kernel_spec_mode = "Normal"
            compilation._result = result
            compilation.compile_info = info
            compilation.basic_compile_info = snapshot.basic_compile_info
            compilation.sk_compile_info = None
            compilation.kernel_spec_dir = snapshot.kernel_spec_dir
            with mock.patch.object(generator.static_compile_resource_id, "embed_resource_id", return_value=identity):
                compilation.generate_resource_id(info)
            compilation.publish_manifest(snapshot.tiling_info, snapshot.workspace_idx, source_maps)
            directory = Path(self.output_root, "add_custom", identity)
            return directory

        identities = ("a" * 64, "b" * 64)
        published = {}
        for identity in identities:
            directory = publish(identity)
            manifest = json.loads(next(directory.glob("*_manifest.json")).read_text())
            published[identity] = (directory, next(directory.glob("*_manifest.json")).read_bytes())
            self.assertEqual(manifest["resource_id"], identity)
            self.assertEqual(manifest["source_file"], "add_custom.cpp")
        self.assertEqual(
            result["resources"],
            [{"directory": "add_custom/" + identity, "source": self.source_path} for identity in identities],
        )
        self.assertNotEqual(published[identities[0]][0], published[identities[1]][0])

        stale = published[identities[0]][0] / "stale-resource"
        stale.touch()
        result["resources"].clear()
        directory = publish(identities[0])
        self.assertFalse(stale.exists())
        self.assertEqual(directory, published[identities[0]][0])
        self.assertEqual(next(directory.glob("*_manifest.json")).read_bytes(), published[identities[0]][1])
        self.assertEqual(
            next(published[identities[1]][0].glob("*_manifest.json")).read_bytes(), published[identities[1]][1]
        )

        options = self.make_options()
        options.compile_options.append("-I" + os.path.join(self.root, "external"))
        directory = publish(identities[1], options)
        self.assertEqual([path.name for path in directory.iterdir()], [".manifest-skipped"])
        self.assertEqual(result["_filtered_reason"], "unmapped external include directories")
        self.assertEqual([item["directory"] for item in result["resources"]], ["add_custom/" + identities[0]])

        source_maps = {
            self.root: "ascendc",
            self.input_root: "ascendc/add/op_kernel",
            os.path.join(self.root, "external"): "ascendc/common/catlass",
        }
        options.compile_options.extend(["-iquote", os.path.join(self.root, "external", "include")])
        directory = publish(identities[1], options, source_maps)
        manifest = next(directory.glob("*_manifest.json")).read_text()
        self.assertEqual(json.loads(manifest)["source_file"], "ascendc/add/op_kernel/add_custom.cpp")
        self.assertIn("-I${source_file_path}/../../common/catlass", manifest)
        self.assertIn("${source_file_path}/../../common/catlass/include", manifest)
        self.assertNotIn(self.root, manifest)

    def generate(self, snapshot):
        return generator.ManifestPackageWriter(snapshot).write()

    def resource_logical_path(self, manifest, reference):
        prefix = "${resource}/" + manifest["resource_path"] + "/"
        self.assertTrue(reference.startswith(prefix))
        return reference[len(prefix) :]

    def test_include_paths_are_relative_to_installed_source(self):
        marker = "${source_file_path}"
        cases = (
            ("dynamic/add.cpp", "ascendc/common", "../ascendc/common"),
            ("src/fa/op_kernel/fa.cpp", "src/ascendc/common", "../../common"),
            ("impl/ascendc/a/op_kernel/dynamic/a.cpp", "impl/ascendc/common", "../../../common"),
        )
        for source, common_root, common_relative in cases:
            with self.subTest(source=source):
                source = Path(self.root, source)
                paths = generator.ManifestSourcePaths(source)
                common = Path(self.root, common_root)
                argv = [f"-I{source.parent}", "-I", str(common), f"-include{common}/header.h"]
                expected = [
                    f"-I{marker}",
                    "-I",
                    f"{marker}/{common_relative}",
                    f"-include{marker}/{common_relative}/header.h",
                ]
                self.assertEqual(paths.rewrite(argv), expected)
                self.assertFalse(paths.warned)
        paths = generator.ManifestSourcePaths(Path(self.root, "external/add.cpp"))
        self.assertEqual(paths.rewrite(["-I" + str(Path(self.root, "external"))]), ["-I${source_file_path}"])

    def make_copied_source_tree(self, header_dir="detail"):
        original = Path(self.root, "original", "op_kernel")
        (original / header_dir).mkdir(parents=True)
        (original / "kernel.cpp").write_text(f'#include "{header_dir}/config.h"\n', encoding="utf-8")
        (original / header_dir / "config.h").write_text("#define VALUE 1\n", encoding="utf-8")
        copied = Path(self.root, "copied", "op_kernel")
        shutil.copytree(original, copied)
        return original, copied

    def test_copied_source_paths_do_not_depend_on_argument_order(self):
        original, copied = self.make_copied_source_tree()
        marker = "${source_file_path}"
        cases = (
            ([f"-I{original}", "-I", str(original / "detail")], [f"-I{marker}", "-I", f"{marker}/detail"]),
            (["-I", str(original / "detail"), f"-I{original}"], ["-I", f"{marker}/detail", f"-I{marker}"]),
            (
                ["-include", str(original / "detail/config.h"), f"-I{original}"],
                ["-include", f"{marker}/detail/config.h", f"-I{marker}"],
            ),
            ([f"-include{original}/detail/config.h"], [f"-include{marker}/detail/config.h"]),
        )
        for argv, expected in cases:
            with self.subTest(argv=argv):
                paths = generator.ManifestSourcePaths(copied / "kernel.cpp")
                self.assertEqual(paths.rewrite(argv), expected)
                self.assertFalse(paths.warned)

    def test_copied_source_common_paths_do_not_depend_on_argument_order(self):
        header_dir = "ascendc/common"
        original, copied = self.make_copied_source_tree(header_dir)
        marker = "${source_file_path}"
        include_root = f"-I{original}"
        include_header = ["-include", str(original / header_dir / "config.h")]
        mapped_root = f"-I{marker}"
        mapped_header = ["-include", f"{marker}/{header_dir}/config.h"]
        cases = (
            ([include_root, *include_header], [mapped_root, *mapped_header]),
            ([*include_header, include_root], [*mapped_header, mapped_root]),
            (include_header, mapped_header),
        )
        for argv, expected in cases:
            with self.subTest(argv=argv):
                paths = generator.ManifestSourcePaths(copied / "kernel.cpp")
                self.assertEqual(paths.rewrite(argv), expected)
                self.assertFalse(paths.warned)

    def test_copied_source_rechecks_contents_between_manifests(self):
        original, copied = self.make_copied_source_tree()
        argv = [f"-I{original}"]
        paths = generator.ManifestSourcePaths(copied / "kernel.cpp")
        self.assertEqual(paths.rewrite(argv), ["-I${source_file_path}"])

        header = copied / "detail/config.h"
        metadata = header.stat()
        header.write_text("#define VALUE 2\n", encoding="utf-8")
        os.utime(header, ns=(metadata.st_atime_ns, metadata.st_mtime_ns))

        paths = generator.ManifestSourcePaths(copied / "kernel.cpp")
        with self.assertLogs(level="WARNING"):
            self.assertEqual(paths.rewrite(argv), argv)
        self.assertEqual(paths.warned, {original})

    def test_copied_source_compares_tags_subdirectory(self):
        original, copied = self.make_copied_source_tree("detail/tags")
        argv = [f"-I{original}"]
        self.assertEqual(generator.ManifestSourcePaths(copied / "kernel.cpp").rewrite(argv), ["-I${source_file_path}"])

        (copied / "detail/tags/config.h").write_text("#define VALUE 2\n", encoding="utf-8")
        with self.assertLogs(level="WARNING"):
            self.assertEqual(generator.ManifestSourcePaths(copied / "kernel.cpp").rewrite(argv), argv)

    def test_copied_source_reports_unreadable_subdirectory(self):
        original, copied = self.make_copied_source_tree()
        unreadable = original / "detail"
        listdir = os.listdir

        def list_readable(path):
            if Path(path) == unreadable:
                raise PermissionError(13, "Permission denied", str(unreadable))
            return listdir(path)

        paths = generator.ManifestSourcePaths(copied / "kernel.cpp")
        argv = [f"-I{original}"]
        with mock.patch.object(os, "listdir", side_effect=list_readable):
            with self.assertLogs(level="WARNING") as logs:
                self.assertEqual(paths.rewrite(argv), argv)
        self.assertIn(str(original), logs.output[0])
        self.assertIn(str(copied), logs.output[0])
        self.assertIn("Permission denied", logs.output[0])

    def test_copied_source_rejects_file_directory_mismatch(self):
        original, copied = self.make_copied_source_tree()
        header = copied / "detail/config.h"
        header.unlink()
        header.mkdir()
        paths = generator.ManifestSourcePaths(copied / "kernel.cpp")
        argv = [f"-I{original}"]
        with self.assertLogs(level="WARNING"):
            self.assertEqual(paths.rewrite(argv), argv)
        self.assertEqual(paths.warned, {original})

    def test_replace_path_token_preserves_unrelated_arguments(self):
        source = "/tmp/kernel.cpp"
        replacement = "${resource}/kernel.cpp"
        for prefix in ("", "-I", "-iquote", "-include", "-isystem"):
            with self.subTest(prefix=prefix):
                self.assertEqual(
                    generator._replace_path_token(prefix + source, source, replacement), prefix + replacement
                )
        for value in ("-DNAME=" + source, source + ".backup", "prefix" + source, "-I" + source + "/child"):
            with self.subTest(value=value):
                self.assertEqual(generator._replace_path_token(value, source, replacement), value)

    def test_normalize_source_include_options(self):
        replacement = "${source_file_path}"
        source_argument = self.wrapper_path
        missing_include = os.path.join(self.input_root, "missing")
        cases = (
            ("split", ["-I", self.input_root], []),
            ("joined", ["-I" + self.input_root], []),
            ("missing split", ["-I", missing_include], ["-I", missing_include]),
            ("missing joined", ["-I" + missing_include], ["-I" + missing_include]),
        )
        for name, include_options, preserved in cases:
            with self.subTest(name=name):
                argv = [self.bisheng, *include_options, source_argument]
                self.assertEqual(
                    generator._normalize_source_include_options(
                        argv, self.source_path, replacement, insertion_before=source_argument
                    ),
                    [self.bisheng, *preserved, "-I", replacement, source_argument],
                )

    def test_manifest_package_writer_writes_snapshot(self):
        compile_info = self.make_compile_context()
        compile_info.dst_file = os.path.join(self.input_root, "add_custom.o")
        compile_info.src_file = self.source_path
        compile_info.max_tiling_size = 32
        compile_info.compiled_tiling_key_data_size_map = {"100000": 24}
        Path(compile_info.dst_file).write_bytes(b"\x7fELFtest-object")
        self.write_metadata("add_custom_100000")
        options = self.make_options()
        for command in self.make_recorded_commands(compile_info, options, (self.tiling_path,), "c220"):
            compile_info.compile_command_session.submit(command)
        tiling_info = SimpleNamespace(
            default_tiling_size=0, tiling_key_data_size={"100000": 16}, tiling_data_file_path=self.tiling_path
        )
        snapshot = generator.ManifestInputSnapshot(
            soc_version="Ascend910B",
            kernel_spec_dir=self.output_root,
            resource_id=self.resource_id,
            compile_info=compile_info,
            basic_compile_info=compile_info,
            tiling_info=tiling_info,
            workspace_idx=3,
        )

        manifest_path = generator.ManifestPackageWriter(snapshot).write()

        self.assertEqual(manifest_path, os.path.join(self.output_dir, self.manifest_name))
        manifest = json.loads(Path(manifest_path).read_text(encoding="utf-8"))
        self.assertEqual(manifest["resource_id"], self.resource_id)
        self.assertEqual(manifest["kernels"][0]["kernel_name"], "add_custom_100000")
        self.assertEqual(manifest["kernels"][0]["constant_infos"][0]["byte_size"], 24)
        self.assertEqual(manifest["kernels"][0]["constant_infos"][0]["arg_type"], "pointer")
        self.assertTrue(os.path.isdir(os.path.join(self.output_dir, "resources")))

    def test_basic_mix_manifest_uses_static_wrapper_and_tiling_template(self):
        records = self.make_records(basic_context=self.make_compile_context(code_channel=0))
        Path(self.wrapper_path).write_text(
            Path(self.wrapper_path).read_text(encoding="utf-8")
            + "// wrapper content read during Manifest generation\n",
            encoding="utf-8",
        )
        result = self.generate(self.make_request(records))

        manifest = json.loads(Path(result).read_text(encoding="utf-8"))
        self.assertEqual(
            set(manifest), {"soc_version", "resource_id", "source_file", "resource_path", "options", "kernels"}
        )
        self.assertEqual(manifest["source_file"], "add_custom.cpp")
        self.assertEqual(manifest["resource_path"], "resources")
        self.assertEqual(manifest["options"]["common_compile"][:2], ["-c", "-O3"])

        kernel = manifest["kernels"][0]
        self.assertEqual(kernel["link_options"], ["-m", "aicorelinux", "-Ttext=0", "-q", "-x"])
        constant_info = kernel["constant_infos"][0]
        self.assertEqual(constant_info["template"], "@@STATIC_VALUE_tiling_data@@")
        self.assertEqual(constant_info["file"], "${resource}/resources/include/add_custom_tiling_data.h")
        template_path = os.path.join(
            self.output_dir, "resources", self.resource_logical_path(manifest, constant_info["file"])
        )
        template_text = Path(template_path).read_text(encoding="utf-8")
        self.assertEqual(template_text.count("@@STATIC_VALUE_tiling_data@@"), 1)

        basic = kernel["objects"][0]
        self.assertEqual(basic["object_name"], "basic")
        self.assertEqual(basic["object_type"], "basic")
        self.assertEqual(basic["outputs"], ["${output}/add_custom_100000.aic.o", "${output}/add_custom_100000.aiv.o"])
        serialized = json.dumps(manifest)
        self.assertNotIn("intermediates", serialized)
        for old_name in ("static_inputs", "token", "obj_name", "obj_type", "option", "link_option"):
            self.assertNotIn(f'"{old_name}"', serialized)
        self.assertNotIn(self.source_path, serialized)
        self.assertNotIn(self.wrapper_path, serialized)
        self.assertNotIn(self.tiling_path, serialized)
        resource_root = os.path.join(self.output_dir, "resources")
        self.assertEqual(
            {os.path.relpath(path, resource_root) for path in Path(resource_root).rglob("*") if path.is_file()},
            {"src/add_custom_kernel.cpp", "include/add_custom_tiling_data.h"},
        )
        self.assertFalse(os.path.exists(os.path.join(resource_root, "src", "add_custom.cpp")))

        for command in basic["commands"]:
            self.assertEqual(command["type"], "compile")
            self.assertNotIn("stage", command)
            expanded_cmd = list(command["cmd"])
            option_index = expanded_cmd.index("${options:common_compile}")
            expanded_cmd[option_index : option_index + 1] = manifest["options"]["common_compile"]
            self.assertIn("-DCONST_TILING", expanded_cmd)
            self.assertNotIn("-DSTATIC_SPECIALIZATION", expanded_cmd)
            self.assertTrue(
                any(
                    expanded_cmd[index : index + 2] == ["-I", "${source_file_path}"]
                    for index in range(len(expanded_cmd) - 1)
                )
            )
            self.assertNotIn("-I${source_file_path}", expanded_cmd)
            self.assertLess(
                expanded_cmd.index("${source_file_path}"),
                next(
                    index for index, value in enumerate(expanded_cmd) if value.startswith("${resource}/resources/src/")
                ),
            )
            self.assertIn("-I${source_file_path}/missing_joined", expanded_cmd)
            self.assertIn("${source_file_path}/missing_split", expanded_cmd)
            include_index = expanded_cmd.index("-include")
            self.assertEqual(expanded_cmd[include_index + 1], constant_info["file"])

        wrapper_reference = next(
            arg for arg in basic["commands"][0]["cmd"] if arg.startswith("${resource}/resources/src/")
        )
        wrapper_path = os.path.join(
            self.output_dir, "resources", self.resource_logical_path(manifest, wrapper_reference)
        )
        wrapper_text = Path(wrapper_path).read_text(encoding="utf-8")
        self.assertNotIn("@@STATIC_VALUE_tiling_data@@", wrapper_text)
        self.assertNotIn(self.source_path, wrapper_text)
        self.assertIn('#include "add_custom.cpp"', wrapper_text)
        self.assertIn("wrapper content read during Manifest generation", wrapper_text)
        if self.wraps_basic_source:
            self.assertTrue(
                wrapper_text.startswith(
                    "#if defined(STATIC_SPECIALIZATION)\n#include <static_kernel_stub.inc>\n#else\n"
                )
            )
            self.assertTrue(wrapper_text.endswith("// wrapper content read during Manifest generation\n\n#endif\n"))
        else:
            self.assertNotIn("STATIC_SPECIALIZATION", wrapper_text)

    def test_static_tiling_template_overrides_pointer_access(self):
        dynamic_header = (
            "#ifndef ADD_CUSTOM_TILING_DATA_H\n"
            "#define ADD_CUSTOM_TILING_DATA_H\n"
            "#define __tiling_data_ptr__ __gm__ const\n"
            "#define GET_TILING_DATA_PTR_WITH_STRUCT(tiling_struct, dst_ptr, tiling_ptr) "
            "__tiling_data_ptr__ tiling_struct *dst_ptr = (__tiling_data_ptr__ tiling_struct *)tiling_ptr\n"
            "#endif\n"
        )

        template_text = generator.static_tiling_template_text(dynamic_header)

        dynamic_definition, static_definition = template_text.split("#ifdef CONST_TILING\n", 1)
        self.assertIn("#define __tiling_data_ptr__ __gm__ const\n", dynamic_definition)
        self.assertIn("#undef __tiling_data_ptr__\n#endif\n#define __tiling_data_ptr__ const\n", static_definition)
        self.assertIn("#undef GET_TILING_DATA_PTR_WITH_STRUCT", static_definition)
        self.assertIn("__ascendc_static_tiling_data", static_definition)
        self.assertIn("__ascendc_static_full_##dst_ptr", static_definition)
        self.assertIn(
            "__tiling_data_ptr__ tiling_struct *dst_ptr = &__ascendc_static_full_##dst_ptr;", static_definition
        )
        self.assertNotIn("(__tiling_data_ptr__ tiling_struct *)tiling_ptr", static_definition)

    def test_static_tiling_template_ignores_generic_class_name(self):
        dynamic_header = "InitTilingData<T>();\nInitTilingData<ValidTiling>();\n#endif\n"

        template_text = generator.static_tiling_template_text(dynamic_header)

        self.assertIn("REGISTER_TILINGDATA_SIZE(ValidTiling", template_text)
        self.assertNotIn("REGISTER_TILINGDATA_SIZE(T,", template_text)

    def test_multiple_constant_infos_share_one_template(self):
        block_dim_template = "@@STATIC_VALUE_block_dim@@"
        tiling_header = Path(self.tiling_path).read_text(encoding="utf-8")
        Path(self.tiling_path).write_text(
            tiling_header.replace(
                "#endif\n",
                "#ifdef CONST_TILING\n"
                "static constexpr uint32_t __ascendc_static_block_dim = "
                f"{block_dim_template};\n"
                "#endif\n"
                "#endif\n",
            ),
            encoding="utf-8",
        )
        constant_infos = (
            generator.ConstantInfoRecord(
                name="tiling_data",
                parameter_index=4,
                byte_size=8,
                template_path=self.tiling_path,
                template="@@STATIC_VALUE_tiling_data@@",
            ),
            generator.ConstantInfoRecord(
                name="block_dim",
                parameter_index=5,
                byte_size=4,
                template_path=self.tiling_path,
                template=block_dim_template,
            ),
        )
        records = self.make_records(
            constant_infos=constant_infos,
            constant_info_size_by_tiling_key={"tiling_data": {"100000": 8}, "block_dim": {"100000": 4}},
        )

        result = self.generate(self.make_request(records))

        manifest = json.loads(Path(result).read_text(encoding="utf-8"))
        kernel = manifest["kernels"][0]
        self.assertEqual(
            kernel["constant_infos"],
            [
                {
                    "name": "tiling_data",
                    "parameter_index": 4,
                    "arg_type": "pointer",
                    "byte_size": 8,
                    "file": "${resource}/resources/include/add_custom_tiling_data.h",
                    "template": "@@STATIC_VALUE_tiling_data@@",
                },
                {
                    "name": "block_dim",
                    "parameter_index": 5,
                    "arg_type": "pointer",
                    "byte_size": 4,
                    "file": "${resource}/resources/include/add_custom_tiling_data.h",
                    "template": block_dim_template,
                },
            ],
        )
        template_path = os.path.join(self.output_dir, "resources", "include", "add_custom_tiling_data.h")
        template_text = Path(template_path).read_text(encoding="utf-8")
        for constant_info in kernel["constant_infos"]:
            self.assertEqual(template_text.count(constant_info["template"]), 1)
        for command in kernel["objects"][0]["commands"]:
            expanded_cmd = list(command["cmd"])
            option_index = expanded_cmd.index("${options:common_compile}")
            expanded_cmd[option_index : option_index + 1] = manifest["options"]["common_compile"]
            self.assertEqual(
                [expanded_cmd[index + 1] for index, value in enumerate(expanded_cmd[:-1]) if value == "-include"].count(
                    kernel["constant_infos"][0]["file"]
                ),
                1,
            )

    def test_unused_grouped_tiling_keys_do_not_block_records(self):
        compile_context = self.make_compile_context()
        compile_context.tiling_key_group_map = {"100000": ["100001"]}

        records = self.make_records(basic_context=compile_context)
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0].tiling_key, "100000")

    def test_missing_exact_tiling_size_uses_default_size(self):
        records = self.make_records(default_tiling_size=16, tiling_key_data_size={"200000": 8})

        self.assertEqual(records[0].constant_infos[0].byte_size, 16)

    def test_grouped_tiling_key_reuses_master_compile_identity(self):
        self.write_metadata("add_custom_100000", "add_custom_100001")
        compile_context = self.make_compile_context(code_channel=0)
        compile_context.tiling_key_group_map = {"100000": ["100001"]}

        records = self.make_records(basic_context=compile_context, tiling_key_data_size={"100000": 8, "100001": 12})

        self.assertEqual(
            [(record.tiling_key, record.compile_tiling_key) for record in records],
            [("100000", "100000"), ("100001", "100000")],
        )
        self.assertEqual([record.constant_infos[0].byte_size for record in records], [8, 12])
        master_commands, slave_commands = (records[0].commands, records[1].commands)
        self.assertEqual(
            [command.compile_symbol for command in slave_commands],
            [command.compiled_symbol for command in master_commands],
        )
        self.assertEqual(
            [command.compiled_symbol for command in slave_commands],
            ["add_custom_100001_mix_aic", "add_custom_100001_mix_aiv"],
        )
        for command in slave_commands:
            self.assertIn("-DTILING_KEY_VAR=100000UL", command.argv)
            self.assertIn(f"-Dauto_gen_add_custom_kernel={command.compile_symbol}", command.argv)
            self.assertIn("-Dadd_custom=add_custom_100000_tilingkey", command.argv)

        result = self.generate(self.make_request(records))
        manifest = json.loads(Path(result).read_text(encoding="utf-8"))
        self.assertEqual(
            [kernel["kernel_name"] for kernel in manifest["kernels"]], ["add_custom_100000", "add_custom_100001"]
        )
        slave_basic = manifest["kernels"][1]["objects"][0]
        self.assertEqual(
            slave_basic["outputs"], ["${output}/add_custom_100001.aic.o", "${output}/add_custom_100001.aiv.o"]
        )
        for command in slave_basic["commands"]:
            self.assertIn("-DTILING_KEY_VAR=100000UL", command["cmd"])
            self.assertTrue(
                any(
                    value.startswith("-Dauto_gen_add_custom_kernel=add_custom_100000_mix_ai")
                    for value in command["cmd"]
                )
            )

        self.write_metadata("add_custom_100001")
        exact_slave_records = self.make_records(basic_context=compile_context, tiling_key_data_size={"100001": 12})
        self.assertEqual(exact_slave_records[0].constant_infos[0].byte_size, 12)

        c310_records = self.make_records(
            basic_context=compile_context, chip_version="c310", tiling_key_data_size={"100000": 8, "100001": 12}
        )
        c310_slave = c310_records[0]
        self.assertEqual(c310_slave.compile_tiling_key, "100000")
        self.assertTrue(all("--cce-aicore-arch=dav-c310-" in " ".join(command.argv) for command in c310_slave.commands))

    def test_shared_commands_keep_each_logical_kernel_and_bind_independent(self):
        keys = ("100000", "100001", "100002")
        self.write_metadata(*(f"add_custom_{key}" for key in keys))
        basic = self.make_compile_context(code_channel=0)
        sk = self.make_compile_context(kernel_name="add_custom_sk", code_channel=0, wrapper_path=self.sk_wrapper_path)
        basic.tiling_key_group_map = sk.tiling_key_group_map = {keys[0]: list(keys[1:])}
        options = self.make_options(source_include_style="joined")
        records = self.make_records(basic_context=basic, sk_context=sk, basic_options=options, sk_options=options)
        snapshot = self.make_request(records, sk_bind_compile_options=options.compile_options)
        sessions = (basic.compile_command_session, sk.compile_command_session)
        original_commands = tuple(session.records for session in sessions)

        package = generator._ManifestPackageBuilder(snapshot).build()

        self.assertEqual(
            [kernel["kernel_name"] for kernel in package.manifest["kernels"]], [f"add_custom_{key}" for key in keys]
        )
        for key, kernel in zip(keys, package.manifest["kernels"]):
            basic_object, sk_object = kernel["objects"]
            for suffix, command in zip(("aic", "aiv"), basic_object["commands"]):
                self.assertIn(f"${{output}}/add_custom_{key}.{suffix}.o", command["cmd"])
            for suffix, command in zip(("aic", "aiv"), sk_object["commands"]):
                self.assertIn(f"${{output}}/add_custom_{key}.{suffix}.sk.o", command["cmd"])
                self.assertIn("-DTILING_KEY_VAR=100000UL", command["cmd"])
            bind_source = f"src/sk_bind_add_custom_{key}.cpp"
            bind_command = sk_object["commands"][2]["cmd"]
            self.assertIn(f"${{resource}}/resources/{bind_source}", bind_command)
            self.assertIn(f"${{output}}/add_custom_{key}.sk_bind.o", bind_command)
            self.assertIn(f"add_custom_{key}_mix_aic_static_sk", package.resources[bind_source].decode())
            self.assertIn(f"add_custom_{key}_mix_aiv_static_sk", package.resources[bind_source].decode())
            for obj in kernel["objects"]:
                for command in obj["commands"]:
                    for argument in command["cmd"]:
                        if argument.startswith("${resource}/resources/"):
                            self.assertIn(argument.removeprefix("${resource}/resources/"), package.resources)
        self.assertEqual(original_commands, tuple(session.records for session in sessions))
        compiles = [
            command["cmd"]
            for kernel in package.manifest["kernels"]
            for obj in kernel["objects"]
            for command in obj["commands"]
            if command["type"] == "compile"
        ]
        self.assertEqual(len({id(command) for command in compiles}), len(compiles))

    def test_logical_symbol_rewrites_only_trailing_tiling_key(self):
        cases = (
            ("op100000_add_100000", "op100000_add_100001"),
            ("op100000_add_100000_mix_aic", "op100000_add_100001_mix_aic"),
            ("op100000_add_100000_mix_aiv", "op100000_add_100001_mix_aiv"),
        )
        for compile_symbol, expected in cases:
            with self.subTest(compile_symbol=compile_symbol):
                self.assertEqual(generator._logical_symbol(compile_symbol, "100000", "100001"), expected)

        with self.assertRaisesRegex(generator.ManifestCommandError, "does not end with master tiling key 100000"):
            generator._logical_symbol("op100000_add_200000_mix_aic", "100000", "100001")

    def test_grouped_tiling_key_rejects_ambiguous_or_missing_master(self):
        first_context = self.make_compile_context()
        first_context.tiling_key_group_map = {"100000": ["100001"]}
        second_context = self.make_compile_context()
        second_context.tiling_key_group_map = {"200000": ["100001"]}
        with self.assertRaisesRegex(generator.ManifestCommandError, "tiling key 100001 belongs to multiple masters"):
            generator.build_tiling_key_group_index(first_context, second_context)

        self.write_metadata("add_custom_100001")
        first_context.tiling_key_group_map = {"200000": ["100001"]}
        with self.assertRaisesRegex(
            generator.ManifestCommandError, "master tiling key 200000 has no physical compile command"
        ):
            self.make_records(basic_context=first_context)

        self.write_metadata("add_custom_unknown")
        with self.assertRaisesRegex(
            generator.ManifestCommandError, "cannot determine tiling key for kernel add_custom_unknown"
        ):
            self.make_records()

    def test_grouped_tiling_key_sk_renames_slave_symbol_after_master_compile(self):
        self.write_metadata("add_custom_100001")
        basic_context = self.make_compile_context(
            code_channel=0, symbols=["add_custom_100000_mix_aic", "add_custom_100000_mix_aiv"]
        )
        sk_context = self.make_compile_context(
            kernel_name="add_custom_sk",
            code_channel=0,
            wrapper_path=self.sk_wrapper_path,
            symbols=["add_custom_sk_100000_mix_aic", "add_custom_sk_100000_mix_aiv"],
        )
        basic_context.tiling_key_group_map = {"100000": ["100001"]}
        sk_context.tiling_key_group_map = {"100000": ["100001"]}
        Path(self.sk_wrapper_path).write_text(
            "#ifndef ADD_CUSTOM_SK_KERNEL\n"
            "#define ADD_CUSTOM_SK_KERNEL\n"
            f'#include "{self.source_path}"\n'
            "namespace sk { class SkSystemArgs; }\n"
            "#define __gm__\n"
            'extern "C" void auto_gen_add_custom_kernel(\n'
            "    __gm__ uint64_t *param, sk::SkSystemArgs *sargs) {}\n"
            'extern "C" __sk__ void add_custom_sk_100001_mix_aic(\n'
            "    uint64_t args_offset) {\n"
            "    auto_gen_add_custom_kernel(param, sargs);\n"
            "}\n"
            "#endif\n",
            encoding="utf-8",
        )
        options = self.make_options(source_include_style="joined")
        sk_options = self.make_options(source_include_style="joined")
        sk_options.compile_options.append("-D__SUPER_KERNEL_DYNAMIC_BLOCK_NUM__=4")
        records = self.make_records(
            basic_context=basic_context,
            basic_options=options,
            sk_context=sk_context,
            sk_options=sk_options,
            tiling_key_data_size={"100001": 12},
        )

        result = self.generate(
            self.make_request(
                records,
                sk_kernel_attribute="__global__ [aicore]",
                basic_kernel_attribute="__global__ [aicore]",
                sk_bind_compile_options=[*options.compile_options, "-DREAL_BIND_ARGV"],
            )
        )

        manifest = json.loads(Path(result).read_text(encoding="utf-8"))
        self.assertNotIn("-D__SUPER_KERNEL_DYNAMIC_BLOCK_NUM__=4", json.dumps(manifest))
        sk_object = manifest["kernels"][0]["objects"][1]
        self.assertIn("-DREAL_BIND_ARGV", sk_object["commands"][2]["cmd"])
        self.assertTrue(all("stage" not in command for command in sk_object["commands"]))
        sk_compiles = sk_object["commands"][:2]
        for core_suffix, command in zip(("aic", "aiv"), sk_compiles):
            self.assertIn("-DTILING_KEY_VAR=100000UL", command["cmd"])
            self.assertIn(f"-Dauto_gen_add_custom_kernel=add_custom_100000_mix_{core_suffix}_static_sk", command["cmd"])
            self.assertIn("-Dadd_custom=add_custom_100000_tilingkey", command["cmd"])
            self.assertIn(f"${{output}}/add_custom_100001.{core_suffix}.sk.o", command["cmd"])

        logical_renames = sk_object["commands"][3:5]
        for core_suffix, command in zip(("aic", "aiv"), logical_renames):
            self.assertEqual(command["type"], "objcopy")
            self.assertIn(
                f"--redefine-sym=add_custom_sk_100001_mix_{core_suffix}=add_custom_100001_mix_{core_suffix}_static_sk",
                command["cmd"],
            )
            self.assertIn(f"--strip-symbol=add_custom_100000_mix_{core_suffix}_static_sk", command["cmd"])
            expected_output = f"${{output}}/add_custom_100001.{core_suffix}.sk.o"
            self.assertEqual(command["cmd"][-2:], [expected_output, expected_output])

        referenced_outputs = set()
        for command in sk_object["commands"]:
            for value in command["cmd"]:
                if value.startswith("${output}/"):
                    referenced_outputs.add(value)
        self.assertEqual(referenced_outputs, set(sk_object["outputs"]))

        self.assertEqual(
            sk_object["outputs"],
            [
                "${output}/add_custom_100001.aic.sk.o",
                "${output}/add_custom_100001.aiv.sk.o",
                "${output}/add_custom_100001.aic.sk_split1.o",
                "${output}/add_custom_100001.aic.sk_split2.o",
                "${output}/add_custom_100001.aic.sk_split3.o",
                "${output}/add_custom_100001.aiv.sk_split1.o",
                "${output}/add_custom_100001.aiv.sk_split2.o",
                "${output}/add_custom_100001.aiv.sk_split3.o",
                "${output}/add_custom_100001.sk_bind.o",
            ],
        )
        bind_reference = next(
            value for value in sk_object["commands"][2]["cmd"] if value.startswith("${resource}/resources/src/sk_bind_")
        )
        bind_source = Path(
            self.output_dir, "resources", self.resource_logical_path(manifest, bind_reference)
        ).read_text(encoding="utf-8")
        for core_suffix in ("aic", "aiv"):
            self.assertIn(
                f"SK_BIND(add_custom_100001_mix_{core_suffix}, "
                "(__ASCENDC_SK_CAP_WAIT_FLAG__ | __ASCENDC_SK_CAP_SET_FLAG__ | __ASCENDC_SK_CAP_DISABLE_DCCI__), "
                f"add_custom_100001_mix_{core_suffix}_static_sk,",
                bind_source,
            )
        sk_wrapper_reference = next(
            value for value in sk_compiles[0]["cmd"] if value.startswith("${resource}/resources/src/")
        )
        static_sk_wrapper = Path(
            self.output_dir, "resources", self.resource_logical_path(manifest, sk_wrapper_reference)
        ).read_text(encoding="utf-8")
        self.assertIn(
            "add_custom_sk_100001_mix_aic(\n    __gm__ uint64_t *param, sk::SkSystemArgs *sargs)", static_sk_wrapper
        )
        self.assertNotIn("uint64_t args_offset", static_sk_wrapper)
        self.assertNotIn("STATIC_SPECIALIZATION", static_sk_wrapper)

    def test_sk_early_start_persists_raw_flags_for_all_combinations(self):
        for has_set in (False, True):
            for has_wait in (False, True):
                with self.subTest(set=has_set, wait=has_wait):
                    sk_context = self.make_compile_context(wrapper_path=self.sk_wrapper_path)
                    sk_context.super_kernel_early_start_set_flag = has_set
                    sk_context.super_kernel_early_start_wait_flag = has_wait
                    records = self.make_records(sk_context=sk_context)
                    result = self.generate(self.make_request(records, sk_bind_compile_options=("-O3",)))
                    kernel = json.loads(Path(result).read_text(encoding="utf-8"))["kernels"][0]
                    self.assertEqual(kernel["sk_early_start"], {"set": has_set, "wait": has_wait})
                    for obj in kernel["objects"]:
                        for command in obj["commands"]:
                            self.assertFalse(
                                any(
                                    "EARLY_START" in arg
                                    or "__ASCENDC_ENABLE_SET_NEXT_TASK_START" in arg
                                    or "__ASCENDC_ENABLE_WAIT_PRE_TASK_END" in arg
                                    for arg in command["cmd"]
                                )
                            )

    def test_basic_only_manifest_does_not_claim_known_sk_flags(self):
        records = self.make_records()
        result = self.generate(self.make_request(records))
        kernel = json.loads(Path(result).read_text(encoding="utf-8"))["kernels"][0]
        self.assertNotIn("sk_early_start", kernel)

    def test_missing_sk_inference_is_not_saved_as_false_flags(self):
        sk_context = self.make_compile_context(wrapper_path=self.sk_wrapper_path)
        del sk_context.super_kernel_early_start_set_flag
        records = self.make_records(sk_context=sk_context)
        result = self.generate(self.make_request(records, sk_bind_compile_options=("-O3",)))
        kernel = json.loads(Path(result).read_text(encoding="utf-8"))["kernels"][0]
        self.assertNotIn("sk_early_start", kernel)

    @unittest.skipUnless(all(shutil.which(tool) for tool in ("c++", "objcopy", "ld", "nm")), "host ELF tools required")
    def test_grouped_sk_objects_link_without_unselected_entries(self):
        basic_context = self.make_compile_context(symbols=["add_custom_100000"])
        sk_context = self.make_compile_context(wrapper_path=self.sk_wrapper_path, symbols=["add_custom_100000"])
        basic_context.tiling_key_group_map = {"100000": ["100001", "100002"]}
        sk_context.tiling_key_group_map = {"100000": ["100001", "100002"]}
        options = self.make_options(source_include_style="joined")
        Path(self.sk_wrapper_path).write_text(
            f'#include "{self.source_path}"\n'
            'extern "C" void add_custom_100001(uint64_t args_offset) {}\n'
            'extern "C" void add_custom_100002(uint64_t args_offset) {}\n',
            encoding="utf-8",
        )
        basic_source = Path(self.input_root, "grouped_basic.cpp")
        basic_source.write_text(
            'extern "C" void add_custom_100000() {}\n'
            'extern "C" void add_custom_100001() {}\n'
            'extern "C" void add_custom_100002() {}\n',
            encoding="utf-8",
        )
        sk_source = Path(self.input_root, "grouped_sk.cpp")
        sk_source.write_text(
            'extern "C" void add_custom_100000_static_sk() {}\n'
            'extern "C" void add_custom_100001() {}\n'
            'extern "C" void add_custom_100002() {}\n',
            encoding="utf-8",
        )
        basic_object = Path(self.input_root, "grouped_basic.o")
        subprocess.run(["c++", "-c", str(basic_source), "-o", str(basic_object)], check=True, capture_output=True)
        for key in ("100000", "100001", "100002"):
            with self.subTest(key=key):
                # Group aliases exist in the wrapper even when only one logical key is exported.
                self.write_metadata(f"add_custom_{key}")
                records = self.make_records(
                    basic_context=basic_context, sk_context=sk_context, basic_options=options, sk_options=options
                )
                result = self.generate(self.make_request(records, sk_bind_compile_options=options.compile_options))
                sk_object = json.loads(Path(result).read_text())["kernels"][0]["objects"][1]
                wrapper = Path(self.output_dir, "resources/src/add_custom_sk_kernel.cpp").read_text()
                self.assertNotIn("args_offset", wrapper)
                output_dir = Path(self.root, f"elf-{key}")
                output_dir.mkdir()
                raw_object = output_dir / f"add_custom_{key}.sk.o"
                subprocess.run(["c++", "-c", str(sk_source), "-o", str(raw_object)], check=True, capture_output=True)
                for command in sk_object["commands"]:
                    if command["type"] == "objcopy":
                        argv = [value.replace("${output}", str(output_dir)) for value in command["cmd"][1:]]
                        subprocess.run(["objcopy", *argv], check=True, capture_output=True)
                link_inputs = [
                    value.replace("${output}", str(output_dir))
                    for value in sk_object["outputs"]
                    if not value.endswith(".sk_bind.o")
                ]
                linked = subprocess.run(
                    ["ld", "-r", str(basic_object), *link_inputs, "-o", str(output_dir / "linked.o")],
                    capture_output=True,
                    text=True,
                )
                self.assertEqual(linked.returncode, 0, linked.stderr)
                symbols = subprocess.run(
                    ["nm", "--defined-only", str(output_dir / "linked.o")], check=True, capture_output=True, text=True
                ).stdout
                defined = {line.split()[-1] for line in symbols.splitlines()}
                static_symbol = f"add_custom_{key}_static_sk"
                self.assertTrue({static_symbol, *(f"{static_symbol}_split{i}" for i in range(1, 4))} <= defined)

    def test_sk_object_uses_static_symbol_bind_and_output_namespace(self):
        dynamic_sk_symbol = "add_custom_abcd1234_100000_tilingkey"
        basic_context = self.make_compile_context(symbols=["add_custom_100000"])
        sk_context = self.make_compile_context(
            kernel_name="add_custom_abcd1234", wrapper_path=self.sk_wrapper_path, symbols=[dynamic_sk_symbol]
        )
        options = self.make_options(source_include_style="joined")
        records = self.make_records(
            basic_context=basic_context, basic_options=options, sk_context=sk_context, sk_options=options
        )

        result = self.generate(
            self.make_request(
                records,
                sk_kernel_attribute="__global__ [aicore]",
                basic_kernel_attribute="__global__ [aicore]",
                sk_bind_compile_options=options.compile_options,
            )
        )
        manifest = json.loads(Path(result).read_text(encoding="utf-8"))
        sk_object = manifest["kernels"][0]["objects"][1]
        self.assertEqual(sk_object["object_name"], "sk")
        self.assertEqual(sk_object["object_type"], "sk")
        self.assertEqual(manifest["kernels"][0]["sk_early_start"], {"set": False, "wait": False})
        self.assertTrue(all("stage" not in command for command in sk_object["commands"]))
        self.assertEqual(
            sk_object["outputs"],
            [
                "${output}/add_custom_100000.sk.o",
                "${output}/add_custom_100000.sk_split1.o",
                "${output}/add_custom_100000.sk_split2.o",
                "${output}/add_custom_100000.sk_split3.o",
                "${output}/add_custom_100000.sk_bind.o",
            ],
        )
        sk_compile = sk_object["commands"][0]["cmd"]
        expanded_sk_compile = list(sk_compile)
        option_index = expanded_sk_compile.index("${options:common_compile}")
        expanded_sk_compile[option_index : option_index + 1] = manifest["options"]["common_compile"]
        self.assertTrue(
            any(
                expanded_sk_compile[index : index + 2] == ["-I", "${source_file_path}"]
                for index in range(len(expanded_sk_compile) - 1)
            )
        )
        self.assertIn("-Dauto_gen_add_custom_kernel=add_custom_100000_static_sk", sk_compile)
        self.assertIn("-Dadd_custom=add_custom_100000_tilingkey", sk_compile)
        self.assertEqual(sk_object["commands"][2]["cmd"][0], "${env:ASCEND_HOME_PATH}/bin/llvm-objcopy")
        bind_compile = sk_object["commands"][1]["cmd"]
        self.assertNotIn("${source_file_path}", bind_compile)
        self.assertNotIn(self.input_root, bind_compile)
        self.assertNotIn("-I" + self.input_root, bind_compile)
        self.assertIn("-I${source_file_path}/missing_joined", bind_compile)
        self.assertIn("${source_file_path}/missing_split", bind_compile)
        bind_reference = next(
            value for value in sk_object["commands"][1]["cmd"] if value.startswith("${resource}/resources/src/sk_bind_")
        )
        bind_path = os.path.join(self.output_dir, "resources", self.resource_logical_path(manifest, bind_reference))
        bind_text = Path(bind_path).read_text(encoding="utf-8")
        self.assertIn("add_custom_100000_static_sk", bind_text)
        self.assertNotIn(dynamic_sk_symbol, bind_text)

    def test_unmapped_bind_include_replaces_previous_resources_with_skip_marker(self):
        previous = self.generate(self.make_request(self.make_records()))
        self.assertTrue(Path(previous).is_file())
        sk = self.make_compile_context(kernel_name="add_custom_sk", wrapper_path=self.sk_wrapper_path)
        options = self.make_options(source_include_style="joined")
        external = Path(self.root, "unmapped-bind-dependency")
        external.mkdir()
        records = self.make_records(sk_context=sk, basic_options=options, sk_options=options)
        snapshot = self.make_request(records, sk_bind_compile_options=[*options.compile_options, "-I", str(external)])

        with self.assertLogs(level="WARNING") as warnings:
            result = self.generate(snapshot)

        self.assertIsNone(result)
        self.assertIn(str(external), "\n".join(warnings.output))
        self.assertEqual(
            [str(path.relative_to(self.output_dir)) for path in Path(self.output_dir).rglob("*") if path.is_file()],
            [".manifest-skipped"],
        )

    def test_publish_failure_restores_previous_kernel(self):
        request = self.make_request(self.make_records())
        os.makedirs(self.output_dir)
        marker = os.path.join(self.output_dir, "previous.txt")
        Path(marker).write_text("previous\n", encoding="utf-8")
        real_replace = os.replace

        def fail_stage_publish(source, destination):
            if destination == self.output_dir and os.path.basename(source).startswith(f".{self.resource_id}.stage."):
                raise OSError("publish failed")
            return real_replace(source, destination)

        with mock.patch.object(generator.os, "replace", side_effect=fail_stage_publish):
            with self.assertRaisesRegex(generator.ManifestPublishError, "failed to publish"):
                self.generate(request)

        self.assertEqual(Path(marker).read_text(encoding="utf-8"), "previous\n")
        self.assertFalse(any(name.startswith(".add_custom.stage.") for name in os.listdir(self.output_root)))

        with mock.patch.object(generator, "_fsync_directory", side_effect=OSError("fsync failed")):
            with self.assertRaisesRegex(generator.ManifestPublishError, "failed to publish"):
                self.generate(request)

        self.assertEqual(Path(marker).read_text(encoding="utf-8"), "previous\n")


def _load_adapter_generator():
    # Exercise the adapter implementation using the standalone host dependencies.
    name = "asc_op_compile_base.asc_op_compiler._adapter_generator_test"
    source = Path(FRAMEWORK_PATH) / "asc_op_compile_base/adapter/static_compile_resource_generator.py"
    spec = importlib.util.spec_from_file_location(name, source)
    module = importlib.util.module_from_spec(spec)
    dependencies = {
        name: module,
        "tbe.common": SimpleNamespace(context=generator.context_module),
        "tbe.tvm": SimpleNamespace(error_mgr=generator.error_mgr),
    }
    with mock.patch.dict(sys.modules, dependencies):
        spec.loader.exec_module(module)
    return module


class TestManifestPublication(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)

        def fail(_code, message):
            raise RuntimeError(message)

        patch = mock.patch.object(generator.utility_module.CommonUtility, "ascendc_raise_python_err", side_effect=fail)
        patch.start()
        self.addCleanup(patch.stop)

    def compilation(self, mode="Normal"):
        compilation = generator.KernelSpecCompilation.__new__(generator.KernelSpecCompilation)
        compilation.enabled = mode != "None"
        compilation._result = None
        compilation._requested = mode != "None"
        compilation._kernel_spec_mode = mode
        compilation.kernel_spec_dir = str(self.root)
        compilation.compile_info = SimpleNamespace(kernel_name="AddTest")
        compilation.basic_compile_info = compilation.compile_info
        compilation.sk_compile_info = None
        compilation.resource_id = "a" * 64
        compilation.record_sk_commands = False
        return compilation

    def test_static_shape_replaces_old_manifest_with_skip_marker(self):
        target = self.root / "AddTest"
        for mode in ("Normal", "SK"):
            with self.subTest(mode=mode):
                target.mkdir(exist_ok=True)
                (target / "AddTest_manifest.json").write_text("{}\n", encoding="utf-8")
                with OpContext() as context:
                    context.add_addition("kernel_spec_mode", mode)
                    context.add_addition("kernel_spec_dir", str(self.root))
                    tiling_info = SimpleNamespace(static_shape_flag=True)
                    compile_info = SimpleNamespace(kernel_name="AddTest")
                    compilation = generator.KernelSpecCompilation(compile_info, None, tiling_info)
                    with self.assertLogs(level="WARNING") as warnings:
                        compilation.publish_manifest(tiling_info, 0)

                self.assertEqual([path.name for path in target.iterdir()], [".manifest-skipped"])
                self.assertEqual(
                    (target / ".manifest-skipped").read_text(encoding="utf-8"), "Static shape compilation\n"
                )
                self.assertIn(f"kernel 'AddTest' (mode={mode})", warnings.output[0])
                self.assertIn("static shape", warnings.output[0])

    def test_publication_io_error_reports_task_context(self):
        with mock.patch.object(generator, "ManifestPackageWriter") as writer:
            writer.return_value.write.side_effect = OSError("disk full")
            with self.assertRaisesRegex(RuntimeError, "kernel=AddTest.*mode=Normal.*output_dir=.*disk full"):
                with self.compilation() as compilation:
                    compilation.publish_manifest(None, 4)

    def test_static_shape_receipt_keeps_other_resource_variants(self):
        variant = self.root / "AddTest" / ("a" * 64)
        variant.mkdir(parents=True)
        manifest = variant / "AddTest_manifest.json"
        manifest.write_text("{}\n", encoding="utf-8")
        result = {"resources": []}
        with OpContext() as context:
            context.add_addition("kernel_spec_mode", "SK")
            context.add_addition("kernel_spec_dir", str(self.root))
            context.add_addition("kernel_spec_result", result)
            tiling_info = SimpleNamespace(static_shape_flag=True)
            compile_info = SimpleNamespace(kernel_name="AddTest")
            compilation = generator.KernelSpecCompilation(compile_info, None, tiling_info)
            compilation.publish_manifest(tiling_info, 0)

        self.assertEqual(result["resources"], [])
        self.assertEqual(result["_filtered_reason"], "static-shape kernel does not produce Kernel Spec resources")
        self.assertEqual(manifest.read_text(encoding="utf-8"), "{}\n")

    def test_publication_uses_writer_without_rechecking_files(self):
        with mock.patch.object(generator, "ManifestPackageWriter") as writer, mock.patch.object(
            Path, "is_file", side_effect=AssertionError("publication is handled by the writer")
        ):
            writer.return_value.write.return_value = None
            with self.compilation() as compilation:
                compilation.publish_manifest(None, 4)
            writer.return_value.write.assert_called_once()
        with self.compilation("None"):
            pass
        compilation = self.compilation()
        compilation.enabled = False
        with compilation:
            pass

    def test_compilation_error_is_preserved(self):
        original = ValueError("device compile failed")
        with self.assertRaises(ValueError) as raised:
            with self.compilation():
                raise original
        self.assertIs(raised.exception, original)

    def test_generation_failure_still_cleans_up_and_restores_sk_state(self):
        compilation = self.compilation("SK")
        compilation.record_sk_commands = True
        compilation._global_state = {"ascendc_enable_super_kernel": False}
        compilation.cleanup = mock.Mock()
        with mock.patch.object(
            generator.storage_module.global_var_storage, "set_variable"
        ) as restore, mock.patch.object(
            generator, "ManifestPackageWriter", side_effect=generator.ManifestGenerationError("generation failed")
        ):
            with self.assertRaisesRegex(RuntimeError, "generation failed"):
                with compilation:
                    compilation.publish_manifest(None, 4)
            compilation.cleanup.assert_called_once()
            restore.assert_called_once_with("ascendc_enable_super_kernel", False)


class TestAdapterManifestPublication(TestManifestPublication):
    def setUp(self):
        original = generator
        globals()["generator"] = _load_adapter_generator()
        self.addCleanup(globals().__setitem__, "generator", original)
        super().setUp()


class TestAdapterStaticCompileResourceGenerator(TestStaticCompileResourceGenerator):
    wraps_basic_source = False

    def setUp(self):
        original = generator
        globals()["generator"] = _load_adapter_generator()
        self.addCleanup(globals().__setitem__, "generator", original)
        super().setUp()


if __name__ == "__main__":
    unittest.main()
