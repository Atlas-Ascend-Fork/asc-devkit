#!/usr/bin/python
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""ELF input validation and real-link regression for SK/norm function isolation."""

import ast
import hashlib
import importlib.util
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[3]


def load_elf_reader():
    path = ROOT / "tools/build/asc_op_compile_base/asc_op_compiler/elf_symbols.py"
    spec = importlib.util.spec_from_file_location("_sk_elf_symbols_test", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.read_weak_func_symbols


def load_helpers(linker="ld.lld"):
    path = ROOT / "tools/build/asc_op_compile_base/asc_op_compiler/ascendc_compile_base.py"
    names = {"localize_symbols", "localize_weak_func_symbols"}
    nodes = []
    for node in ast.parse(path.read_text(encoding="utf-8")).body:
        if isinstance(node, ast.FunctionDef) and node.name in names:
            nodes.append(node)
    namespace = {
        "os": os,
        "shutil": shutil,
        "subprocess": subprocess,
        "read_weak_func_symbols": load_elf_reader(),
        "CCECInfo": SimpleNamespace(get_exe=lambda _: linker),
        "CommonUtility": SimpleNamespace(dump_compile_log=mock.Mock()),
        "CompileStage": SimpleNamespace(LINKRELOCATE="link"),
    }
    exec(compile(ast.Module(body=nodes, type_ignores=[]), str(path), "exec"), namespace)
    return namespace


def elf_fixture(endian="<", symbols=(("body", 2, 2, 1),)):
    names = b"\0"
    entries = bytes(24)
    for name, binding, kind, section in symbols:
        entries += struct.pack(endian + "IBBHQQ", len(names), binding << 4 | kind, 0, section, 0, 0)
        names += (name if isinstance(name, bytes) else name.encode()) + b"\0"
    strings_offset = 65
    symbols_offset = strings_offset + len(names)
    sections_offset = symbols_offset + len(entries)
    ident = b"\x7fELF" + bytes([2, 1 if endian == "<" else 2, 1]) + bytes(9)
    header = ident + struct.pack(endian + "HHIQQQIHHHHHH", 1, 62, 1, 0, 0, sections_offset, 0, 64, 0, 0, 64, 4, 0)
    sections = bytes(64)
    for kind, offset, size, link, entry_size in (
        (1, 64, 1, 0, 0),
        (3, strings_offset, len(names), 0, 0),
        (2, symbols_offset, len(entries), 2, 24),
    ):
        sections += struct.pack(endian + "IIQQQQIIQQ", 0, kind, 0, 0, offset, size, link, 0, 1, entry_size)
    return header + b"\xc3" + names + entries + sections


def extended_index_elf_fixture(endian="<"):
    """Place body in section 0xff00, with its index stored in SHT_SYMTAB_SHNDX."""
    text_index = 0xFF00
    section_count = text_index + 1
    names = b"\0body\0"
    section_names = b"\0.strtab\0.symtab\0.symtab_shndx\0.shstrtab\0.pad\0.text\0"
    symbols = bytes(24) + struct.pack(endian + "IBBHQQ", 1, 0x22, 0, 0xFFFF, 0, 1)
    indices = struct.pack(endian + "II", 0, text_index)
    payload = b"\xc3" + names + b"\0" + symbols + indices + section_names
    payload += bytes(-(64 + len(payload)) % 8)
    section_offset = 64 + len(payload)
    ident = b"\x7fELF" + bytes([2, 1 if endian == "<" else 2, 1]) + bytes(9)
    header = ident + struct.pack(endian + "HHIQQQIHHHHHH", 1, 62, 1, 0, 0, section_offset, 0, 64, 0, 0, 64, 0, 4)
    sections = [struct.pack(endian + "IIQQQQIIQQ", 0, 0, 0, 0, 0, section_count, 0, 0, 0, 0)]
    for name, kind, offset, size, link, info, align, entry_size in (
        (b".strtab", 3, 65, len(names), 0, 0, 1, 0),
        (b".symtab", 2, 72, len(symbols), 1, 1, 8, 24),
        (b".symtab_shndx", 18, 120, len(indices), 2, 0, 4, 4),
        (b".shstrtab", 3, 128, len(section_names), 0, 0, 1, 0),
    ):
        sections.append(
            struct.pack(
                endian + "IIQQQQIIQQ",
                section_names.index(name),
                kind,
                0,
                0,
                offset,
                size,
                link,
                info,
                align,
                entry_size,
            )
        )
    padding = struct.pack(endian + "IIQQQQIIQQ", section_names.index(b".pad"), 1, 0, 0, 0, 0, 0, 0, 1, 0)
    sections.append(padding * (text_index - len(sections)))
    sections.append(struct.pack(endian + "IIQQQQIIQQ", section_names.index(b".text"), 1, 6, 0, 64, 1, 0, 0, 1, 0))
    return header + payload + b"".join(sections)


class TestSkElfSymbols(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "input.o"

    def test_defined_weak_functions_only_in_both_byte_orders(self):
        symbols = (("body", 2, 2, 1), ("shared_state", 2, 1, 1), ("entry", 1, 2, 1), ("external", 2, 2, 0))
        for endian in ("<", ">"):
            with self.subTest(endian=endian):
                self.path.write_bytes(elf_fixture(endian, symbols))
                self.assertEqual(load_elf_reader()(self.path), ["body"])

    def test_ignores_non_utf8_file_names(self):
        self.path.write_bytes(elf_fixture(symbols=((b"source_\xff.cpp", 0, 4, 0xFFF1), ("body", 2, 2, 1))))
        self.assertEqual(load_elf_reader()(self.path), ["body"])

    def test_defined_weak_function_with_extended_section_index(self):
        for endian in ("<", ">"):
            with self.subTest(endian=endian):
                self.path.write_bytes(extended_index_elf_fixture(endian))
                self.assertEqual(load_elf_reader()(self.path), ["body"])

    def test_preserves_symbol_name_bytes(self):
        self.path.write_bytes(elf_fixture(symbols=((b"body_\xff", 2, 2, 1),)))
        names = load_elf_reader()(self.path)
        self.assertEqual([os.fsencode(name) for name in names], [b"body_\xff"])

    def test_rejects_truncated_and_invalid_tables(self):
        valid = elf_fixture()
        zero_entry = bytearray(valid)
        struct.pack_into("<Q", zero_entry, len(valid) - 8, 0)
        bad_name = bytearray(valid)
        symbols_offset = 65 + len(b"\0body\0")
        struct.pack_into("<I", bad_name, symbols_offset + 24, 999)
        for data in (b"", valid[:20], valid[:-1], zero_entry, bad_name):
            with self.subTest(length=len(data)):
                self.path.write_bytes(data)
                with self.assertRaisesRegex(ValueError, re.escape(str(self.path))):
                    load_elf_reader()(self.path)

    def test_objcopy_failure_propagates(self):
        helpers = load_helpers("ld.lld")
        with mock.patch.object(subprocess, "run", return_value=SimpleNamespace(returncode=1, stderr="failed")):
            with mock.patch.object(shutil, "which", return_value="/toolchain/bin/ld.lld"), mock.patch.object(
                os.path, "isfile", return_value=True
            ):
                with self.assertRaisesRegex(RuntimeError, "failed"):
                    helpers["localize_symbols"]("sk.o", ["body"])
        command = helpers["CommonUtility"].dump_compile_log.call_args.args[0]
        self.assertEqual(command[0], "/toolchain/bin/llvm-objcopy")

    def test_localize_uses_linker_toolchain_from_path(self):
        toolchain = self.path.parent / "toolchain"
        other = self.path.parent / "other"
        toolchain.mkdir()
        other.mkdir()
        linker = toolchain / "ld.lld"
        objcopy = other / "llvm-objcopy"
        for tool in (linker, objcopy):
            tool.touch(mode=0o755)
        helpers = load_helpers()
        with mock.patch.dict(os.environ, {"PATH": os.pathsep.join(map(str, (toolchain, other)))}):
            self.assertEqual(shutil.which("llvm-objcopy"), str(objcopy))
            toolchain_objcopy = toolchain / "llvm-objcopy"
            with mock.patch.object(subprocess, "run") as run:
                with self.assertRaisesRegex(RuntimeError, re.escape(str(toolchain_objcopy))):
                    helpers["localize_symbols"]("sk.o", ["body"])
                run.assert_not_called()
            toolchain_objcopy.touch(mode=0o755)
            with mock.patch.object(subprocess, "run", return_value=SimpleNamespace(returncode=0)) as run:
                helpers["localize_symbols"]("sk.o", ["body"])
            self.assertEqual(run.call_args.args[0][0], str(toolchain / "llvm-objcopy"))
            with mock.patch.object(subprocess, "run", side_effect=FileNotFoundError("missing")):
                with self.assertRaisesRegex(RuntimeError, re.escape(str(toolchain / "llvm-objcopy"))):
                    helpers["localize_symbols"]("sk.o", ["body"])

    def test_missing_linker_reports_path(self):
        helpers = load_helpers("missing-ld.lld")
        with mock.patch.object(shutil, "which", return_value=None):
            with self.assertRaisesRegex(RuntimeError, re.escape("missing-ld.lld")):
                helpers["localize_symbols"]("sk.o", ["body"])

    def test_empty_and_duplicate_symbol_lists(self):
        helpers = load_helpers()
        with mock.patch.object(subprocess, "run", return_value=SimpleNamespace(returncode=0)) as run, mock.patch.object(
            shutil, "which", return_value="/toolchain/bin/ld.lld"
        ), mock.patch.object(os.path, "isfile", return_value=True):
            helpers["localize_symbols"]("sk.o", [])
            run.assert_not_called()
            helpers["localize_symbols"]("sk.o", ["body", "body"])
            self.assertEqual(run.call_args.args[0], ["/toolchain/bin/llvm-objcopy", "--localize-symbol=body", "sk.o"])


class TestSkRealLink(unittest.TestCase):
    def setUp(self):
        self.compiler = shutil.which(os.getenv("CXX") or "g++")
        self.linker = shutil.which(os.getenv("SK_TEST_LD") or "ld.lld")
        if not self.compiler or not self.linker:
            self.skipTest("requires a host C++ compiler and ld.lld")
        objcopy = os.path.join(os.path.dirname(os.path.abspath(self.linker)), "llvm-objcopy")
        if not shutil.which(objcopy):
            self.skipTest(f"requires linker toolchain objcopy: {objcopy}")

    def test_extended_section_index_function_can_be_localized(self):
        with tempfile.TemporaryDirectory() as directory:
            obj = Path(directory) / "extended.o"
            obj.write_bytes(extended_index_elf_fixture())
            self.assertEqual(load_elf_reader()(obj), ["body"])
            load_helpers(self.linker)["localize_weak_func_symbols"]([str(obj)])
            self.assertEqual(load_elf_reader()(obj), [])
            merged = obj.with_name("merged.o")
            subprocess.run([self.linker, "-r", str(obj), "-o", str(merged)], check=True)

    def test_macro_variants_survive_while_objects_remain_shared(self):
        compiler, linker = self.compiler, self.linker
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            source = folder / os.fsdecode(b"variant_\xff.cpp")
            source.write_text("""__attribute__((weak)) int shared_state = 11;
                template<int> __attribute__((noinline)) int variant() { return RESULT; }
                extern "C" int ENTRY() { return variant<0>() + shared_state++; }
            """)
            objects = [folder / (name + ".o") for name in ("norm", "sk1", "sk2")]
            for obj in objects:
                result = 3 if obj.stem == "norm" else 7
                subprocess.run(
                    [
                        compiler,
                        "-O2",
                        "-c",
                        str(source),
                        f"-DRESULT={result}",
                        f"-DENTRY={obj.stem}_entry",
                        "-o",
                        str(obj),
                    ],
                    check=True,
                )
            main = folder / "main.cpp"
            main.write_text(
                'extern "C" int norm_entry(), sk1_entry(), sk2_entry();\n'
                "int main() { return norm_entry()!=14 || sk1_entry()!=19 || sk2_entry()!=20; }"
            )
            merged = folder / "merged.o"
            executable = folder / "check"
            subprocess.run([linker, "-r", *map(str, objects), "-o", str(merged)], check=True)
            subprocess.run([compiler, str(main), str(merged), "-o", str(executable)], check=True)
            # The baseline outcome depends on the host compiler/linker COMDAT choice.
            # The fixed path below must produce the expected per-macro variants.
            subprocess.run([str(executable)], check=False)
            norm_hash = hashlib.sha256(objects[0].read_bytes()).digest()
            helpers = load_helpers(linker)
            helpers["localize_weak_func_symbols"](list(map(str, objects[1:])))
            self.assertEqual(hashlib.sha256(objects[0].read_bytes()).digest(), norm_hash)
            for obj in objects[1:]:
                self.assertEqual(load_elf_reader()(obj), [])
            subprocess.run([linker, "-r", *map(str, objects), "-o", str(merged)], check=True)
            subprocess.run([compiler, str(main), str(merged), "-o", str(executable)], check=True)
            subprocess.run([str(executable)], check=True)

    def test_norm_definition_satisfies_bind_reference(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            sources = {
                "norm": 'extern "C" __attribute__((noinline)) int body() { return 3; }',
                "sk": 'extern "C" __attribute__((weak,noinline)) int body() { return 7; }\n'
                'extern "C" int sk_entry() { return body(); }',
                "bind": 'extern "C" int body();\nextern "C" int bind_entry() { return body(); }',
            }
            main = folder / "main.cpp"
            main.write_text(
                'extern "C" int body(), sk_entry(), bind_entry();\n'
                "int main() { return body()!=3 || sk_entry()!=7 || bind_entry()!=3; }"
            )
            for name, content in sources.items():
                source = folder / (name + ".cpp")
                source.write_text(content)
                subprocess.run(
                    [self.compiler, "-O2", "-c", str(source), "-o", str(source.with_suffix(".o"))], check=True
                )
            objects = [folder / (name + ".o") for name in sources]
            hashes = [hashlib.sha256(obj.read_bytes()).digest() for obj in (objects[0], objects[2])]
            load_helpers(self.linker)["localize_weak_func_symbols"]([str(objects[1])])
            self.assertEqual(hashes, [hashlib.sha256(obj.read_bytes()).digest() for obj in (objects[0], objects[2])])
            merged, executable = folder / "merged.o", folder / "check"
            subprocess.run([self.linker, "-r", *map(str, objects), "-o", str(merged)], check=True)
            subprocess.run([self.compiler, str(main), str(merged), "-o", str(executable)], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    unittest.main()
