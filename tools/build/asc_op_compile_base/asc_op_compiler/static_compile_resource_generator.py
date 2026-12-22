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
"""Build and publish static compile Manifests with rollback support."""

import copy
import fcntl
import json
import logging
import os
import filecmp
from dataclasses import dataclass, replace
from pathlib import Path
import re
import shutil
import tempfile
from typing import Optional, Tuple

from asc_op_compile_base.common import context as context_module
from asc_op_compile_base.common import error_mgr
from asc_op_compile_base.asc_op_compiler import ascendc_common_utility as utility_module
from asc_op_compile_base.asc_op_compiler import global_storage as storage_module

from . import static_compile_resource_id
from .static_compile_resource_id import ResourceIdError

_TILING_DATA_TEMPLATE = "@@STATIC_VALUE_tiling_data@@"
_LINK_OPTION = ("-m", "aicorelinux", "-Ttext=0", "-q", "-x")


class ManifestGenerationError(RuntimeError):
    pass


class ManifestResourceError(ManifestGenerationError):
    pass


class ManifestCommandError(ManifestGenerationError):
    pass


class ManifestPublishError(ManifestGenerationError):
    pass


@dataclass(frozen=True)
class ConstantInfoRecord:
    """Describe one constant resource referenced by a Manifest Kernel."""

    name: str
    parameter_index: int
    byte_size: int
    template_path: str
    template: str


@dataclass(frozen=True)
class KernelCompileRecord:
    """Bind one logical Tiling Key to its physical compile commands."""

    kernel_name: str
    tiling_key: str
    compile_tiling_key: str
    constant_infos: Tuple[ConstantInfoRecord, ...]
    commands: Tuple[object, ...]
    link_options: Tuple[str, ...] = _LINK_OPTION


@dataclass(frozen=True)
class ManifestInputSnapshot:
    """Bundle compiler outputs required to build one Kernel Manifest package."""

    soc_version: str
    kernel_spec_dir: str
    resource_id: Optional[str]
    compile_info: object
    basic_compile_info: object
    tiling_info: object
    workspace_idx: int
    sk_compile_info: Optional[object] = None
    constant_infos: Optional[Tuple[ConstantInfoRecord, ...]] = None
    constant_info_size_by_tiling_key: Optional[dict] = None
    source_maps: Optional[dict] = None


@dataclass(frozen=True)
class _ManifestPackage:
    manifest: dict
    resources: dict


def _read_regular_file(path, description):
    try:
        return Path(path).read_bytes()
    except OSError as error:
        raise ManifestResourceError(f"failed to read {description}: {path}") from error


def build_tiling_key_group_index(*compile_contexts):
    # Grouped keys reuse the master's physical command but keep logical identities.
    master_to_slaves = {}
    slave_to_master = {}
    for context in compile_contexts:
        if context is None:
            continue
        group_map = getattr(context, "tiling_key_group_map", {}) or {}
        for master, slaves in group_map.items():
            master = str(master)
            known_slaves = list(master_to_slaves.setdefault(master, ()))
            for slave in slaves:
                slave = str(slave)
                if slave == master:
                    raise ManifestCommandError(f"tiling key {master} cannot be both master and slave")
                previous_master = slave_to_master.get(slave)
                if previous_master is not None and previous_master != master:
                    raise ManifestCommandError(f"tiling key {slave} belongs to multiple masters")
                slave_to_master[slave] = master
                if slave not in known_slaves:
                    known_slaves.append(slave)
            master_to_slaves[master] = tuple(known_slaves)
    for master in master_to_slaves:
        if master in slave_to_master:
            raise ManifestCommandError(f"tiling key {master} cannot be both master and slave")
    return master_to_slaves, slave_to_master


def _logical_symbol(compile_symbol, compile_tiling_key, logical_tiling_key):
    # Replace only the trailing physical key so user symbol prefixes remain intact.
    if logical_tiling_key == compile_tiling_key:
        return compile_symbol
    for core_suffix in ("", "_mix_aic", "_mix_aiv"):
        master_suffix = f"_{compile_tiling_key}{core_suffix}"
        if compile_symbol.endswith(master_suffix):
            return compile_symbol[: -len(master_suffix)] + f"_{logical_tiling_key}{core_suffix}"
    raise ManifestCommandError(
        f"compile symbol {compile_symbol} does not end with master tiling key {compile_tiling_key}"
    )


class _KernelCompileRecordBuilder:
    """Join compiler metadata with recorded commands for every logical Kernel."""

    def __init__(self, snapshot, constant_infos, constant_info_size_by_tiling_key):
        self._snapshot = snapshot
        self._constant_infos = tuple(constant_infos)
        self._constant_info_size_by_tiling_key = constant_info_size_by_tiling_key
        self._constant_info_files = tuple(dict.fromkeys(item.template_path for item in self._constant_infos))
        self.master_to_slaves, self._slave_to_master = build_tiling_key_group_index(
            snapshot.basic_compile_info, snapshot.sk_compile_info
        )

    @staticmethod
    def _resolve_tiling_key(item, logical_keys):
        tiling_key_value = item.get("tilingKey")
        if tiling_key_value is not None:
            return str(tiling_key_value)
        try:
            return next(key for key in logical_keys if item["kernelName"].endswith("_" + key))
        except StopIteration as error:
            raise ManifestCommandError(f"cannot determine tiling key for kernel {item['kernelName']}") from error

    def build(self) -> Tuple[KernelCompileRecord, ...]:
        compile_info = self._snapshot.compile_info
        metadata_json_path = os.path.join(os.path.dirname(compile_info.dst_file), compile_info.kernel_name + ".json")
        metadata = json.loads(Path(metadata_json_path).read_text(encoding="utf-8"))
        # Physical commands are indexed before slave keys are expanded.
        commands_by_key = self._group_commands_by_tiling_key()
        logical_keys = sorted(set(commands_by_key) | set(self._slave_to_master), key=len, reverse=True)
        exact_sizes = {
            name: {str(key): value for key, value in sizes.items()}
            for name, sizes in (self._constant_info_size_by_tiling_key or {}).items()
        }
        return tuple(
            self._build_record(item, commands_by_key, logical_keys, exact_sizes) for item in metadata["kernelList"]
        )

    def _group_commands_by_tiling_key(self):
        snapshot = self._snapshot
        all_commands = list(self._build_context_commands(snapshot.basic_compile_info, "basic"))
        if snapshot.sk_compile_info is not None:
            all_commands.extend(self._build_context_commands(snapshot.sk_compile_info, "sk"))
        commands_by_key = {}
        for command in all_commands:
            commands_by_key.setdefault(command.tiling_key, []).append(command)
        return commands_by_key

    def _build_record(self, item, commands_by_key, logical_keys, exact_sizes):
        tiling_key = self._resolve_tiling_key(item, logical_keys)
        compile_tiling_key = self._slave_to_master.get(tiling_key, tiling_key)
        try:
            physical_commands = commands_by_key[compile_tiling_key]
        except KeyError as error:
            raise ManifestCommandError(
                f"master tiling key {compile_tiling_key} has no physical compile command"
            ) from error
        commands = tuple(
            replace(
                command,
                tiling_key=tiling_key,
                compile_tiling_key=compile_tiling_key,
                compiled_symbol=_logical_symbol(command.compile_symbol, compile_tiling_key, tiling_key),
            )
            for command in physical_commands
        )
        return KernelCompileRecord(
            kernel_name=item["kernelName"],
            tiling_key=tiling_key,
            compile_tiling_key=compile_tiling_key,
            constant_infos=self._resolve_constant_infos(tiling_key, compile_tiling_key, exact_sizes),
            commands=commands,
            link_options=_LINK_OPTION,
        )

    def _resolve_constant_infos(self, tiling_key, compile_tiling_key, exact_sizes):
        resolved = []
        for constant_info in self._constant_infos:
            sizes = exact_sizes.get(constant_info.name, {})
            byte_size = sizes.get(tiling_key, sizes.get(compile_tiling_key, constant_info.byte_size))
            resolved.append(replace(constant_info, byte_size=byte_size))
        return tuple(resolved)

    def _build_context_commands(self, compile_info, object_type):
        recorded_commands = compile_info.compile_command_session.records
        if not recorded_commands:
            raise ManifestCommandError(f"{object_type} Manifest generation requires recorded dynamic compile commands")
        # Import lazily because compile command generation also imports this module.
        from .ascendc_compile_base import add_op_system_run_cfg_option

        commands = []
        for spec in recorded_commands:
            argv = list(spec.argv)
            if object_type == "basic":
                add_op_system_run_cfg_option(
                    argv,
                    compile_info,
                    self._snapshot.tiling_info,
                    spec.tiling_key,
                    spec.core_type,
                    definition_key=spec.tiling_key,
                )
            commands.append(
                replace(
                    spec,
                    argv=tuple(argv),
                    compile_tiling_key=str(spec.tiling_key),
                    compile_symbol=spec.compiled_symbol,
                    object_type=object_type,
                    constant_info_files=self._constant_info_files,
                )
            )
        return tuple(commands)


def static_tiling_template_text(dynamic_header):
    # Replace runtime Tiling access macros with compile-time constant decoding.
    final_endif = dynamic_header.rfind("#endif")

    class_names = []
    class_name_pattern = r"InitTilingData<([A-Za-z_][A-Za-z0-9_:]*)>"
    ignored_class_names = {"T", "tiling_struct", "tiling_type", "type", "Type"}
    for name in re.findall(class_name_pattern, dynamic_header):
        if name not in ignored_class_names:
            class_names.append(name)
    class_name = class_names[0] if class_names else None
    slash = "\\"
    lines = [
        "#ifdef CONST_TILING",
        f"static constexpr uint8_t __ascendc_static_tiling_data[] = {_TILING_DATA_TEMPLATE};",
    ]
    for macro in (
        "GET_TILING_DATA",
        "GET_TILING_DATA_WITH_STRUCT",
        "GET_TILING_DATA_MEMBER",
        "GET_TILING_DATA_PTR_WITH_STRUCT",
        "__tiling_data_ptr__",
    ):
        lines.extend([f"#ifdef {macro}", f"#undef {macro}", "#endif"])
    lines.append("#define __tiling_data_ptr__ const")
    if class_name is None:
        lines.append("#define GET_TILING_DATA(tiling_data, tiling_arg)")
    else:
        lines.extend(
            [
                f"#define GET_TILING_DATA(tiling_data, tiling_arg) {slash}",
                f"    REGISTER_TILINGDATA_SIZE({class_name}, __COUNTER__); {slash}",
                f"    static constexpr {class_name} tiling_data = {slash}",
                f"        convert_from_bytes<{class_name}>(__ascendc_static_tiling_data);",
            ]
        )
    lines.extend(
        [
            f"#define GET_TILING_DATA_WITH_STRUCT(tiling_struct, tiling_data, tiling_arg) {slash}",
            f"    REGISTER_TILINGDATA_SIZE(tiling_struct, __COUNTER__); {slash}",
            f"    static constexpr tiling_struct tiling_data = {slash}",
            "        convert_from_bytes<tiling_struct>(__ascendc_static_tiling_data);",
            f"#define GET_TILING_DATA_MEMBER(tiling_type, member, var, tiling) {slash}",
            f"    REGISTER_TILINGDATA_SIZE(tiling_type, __COUNTER__); {slash}",
            f"    static constexpr tiling_type __ascendc_static_full_##var = {slash}",
            f"        convert_from_bytes<tiling_type>(__ascendc_static_tiling_data); {slash}",
            "    auto& var = __ascendc_static_full_##var.member;",
            f"#define GET_TILING_DATA_PTR_WITH_STRUCT(tiling_struct, dst_ptr, tiling_ptr) {slash}",
            f"    REGISTER_TILINGDATA_SIZE(tiling_struct, __COUNTER__); {slash}",
            f"    static constexpr tiling_struct __ascendc_static_full_##dst_ptr = {slash}",
            f"        convert_from_bytes<tiling_struct>(__ascendc_static_tiling_data); {slash}",
            "    __tiling_data_ptr__ tiling_struct *dst_ptr = &__ascendc_static_full_##dst_ptr;",
            "#endif",
            "",
        ]
    )
    result = dynamic_header[:final_endif] + "\n" + "\n".join(lines)
    result += dynamic_header[final_endif:]
    return result


def _portable_wrapper_text(source_content, original_source_path, sk_slave_symbols=()):
    # Remove host-specific paths and restore the ABI expected by logical SK slaves.
    wrapper_text = source_content.decode("utf-8")
    absolute_include = f'#include "{original_source_path}"'
    wrapper_text = wrapper_text.replace(absolute_include, f'#include "{os.path.basename(original_source_path)}"', 1)
    for symbol in sk_slave_symbols:
        pattern = (
            rf"(\bvoid\s+{re.escape(symbol)}\s*\(\s*)"
            r"uint64_t\s+args_offset(\s*\))"
        )
        replacement = r"\1__gm__ uint64_t *param, sk::SkSystemArgs *sargs\2"
        wrapper_text = re.sub(pattern, replacement, wrapper_text, count=1)
    return wrapper_text


def _add_resource(resources, logical_path, content):
    resources[logical_path] = content
    return logical_path


def _core_suffix(core_type):
    return "aic" if core_type == "cube" else "aiv"


def _output_placeholder(name):
    return "${output}/" + name


def _resource_placeholder(resource_path, logical_path):
    return "${resource}/" + resource_path + "/" + logical_path


def _replace_path_token(value, source, replacement):
    if value == source:
        return replacement
    if value.endswith(source):
        prefix = value[: len(value) - len(source)]
        if prefix in ("-I", "-iquote", "-include", "-isystem"):
            return prefix + replacement
    return value


def _parse_include_option(argv, index):
    value = argv[index]
    if value == "-I" and index + 1 < len(argv):
        return argv[index + 1], 2
    if value.startswith("-I") and value != "-I":
        return value[2:], 1
    return None, 1


def _normalize_source_include_options(argv, source_file_path, replacement, insertion_before=None):
    source_dir = os.path.dirname(source_file_path)
    normalized = []
    source_include_added = False
    index = 0
    while index < len(argv):
        value = argv[index]
        include_path, option_size = _parse_include_option(argv, index)
        if include_path is None:
            normalized.append(value)
            index += option_size
            continue
        if include_path == source_dir:
            if replacement is not None and not source_include_added:
                normalized.extend(["-I", replacement])
                source_include_added = True
            index += option_size
            continue
        normalized.extend(argv[index : index + option_size])
        index += option_size
    if replacement is not None and not source_include_added:
        insertion_index = next(
            (
                index
                for index, value in enumerate(normalized)
                if insertion_before is not None and value == insertion_before
            ),
            len(normalized),
        )
        normalized[insertion_index:insertion_index] = ["-I", replacement]
    return normalized


def gen_sk_bind_source(pairs, basic_attribute, sk_attribute):
    """Keep DCCI capability selectable when recorded sources are specialized.
    Capability bits are assembled by compile-time macros, cap_bitmap:
    * bit 0 (value 1): enable wait-pre-task-end capability.
    * bit 1 (value 2): enable set-next-task-start capability.
    * bit 2 (value 4): disable SK DCCI when the GM Get/SetValue DCCI macro is defined.
    """
    lines = [
        '#include "kernel_operator.h"',
        "#ifdef __ASCENDC_ENABLE_WAIT_PRE_TASK_END",
        "#define __ASCENDC_SK_CAP_WAIT_FLAG__ 0b1ULL",
        "#else",
        "#define __ASCENDC_SK_CAP_WAIT_FLAG__ 0b0ULL",
        "#endif",
        "#ifdef __ASCENDC_ENABLE_SET_NEXT_TASK_START",
        "#define __ASCENDC_SK_CAP_SET_FLAG__ 0b10ULL",
        "#else",
        "#define __ASCENDC_SK_CAP_SET_FLAG__ 0b0ULL",
        "#endif",
        "#ifdef __ASCENDC_SUPER_KERNEL_ENABLE_GM_GET_SET_VALUE_DCCI__",
        "#define __ASCENDC_SK_CAP_DISABLE_DCCI__ 0b100ULL",
        "#else",
        "#define __ASCENDC_SK_CAP_DISABLE_DCCI__ 0b0ULL",
        "#endif",
    ]
    cap_bitmap = "(__ASCENDC_SK_CAP_WAIT_FLAG__ | __ASCENDC_SK_CAP_SET_FLAG__ | __ASCENDC_SK_CAP_DISABLE_DCCI__)"
    for basic_symbol, sk_symbol in pairs:
        lines.extend(
            [
                f'extern "C" {basic_attribute} void {basic_symbol}();',
                f'extern "C" {sk_attribute} void {sk_symbol}();',
                f'extern "C" {sk_attribute} void {sk_symbol}_split1();',
                f'extern "C" {sk_attribute} void {sk_symbol}_split2();',
                f'extern "C" {sk_attribute} void {sk_symbol}_split3();',
                f"SK_BIND({basic_symbol}, {cap_bitmap}, {sk_symbol}, "
                f"{sk_symbol}_split1, {sk_symbol}_split2, {sk_symbol}_split3);",
            ]
        )
    return ("\n".join(lines) + "\n").encode("utf-8")


def _factor_common_compile(commands, resource_path):
    # Factor only the common prefix after the compiler executable.
    prefixes = []
    for command in commands:
        argv = command["cmd"]
        source_index = next(
            index for index, value in enumerate(argv) if value.startswith("${resource}/" + resource_path + "/src/")
        )
        prefixes.append(argv[1:source_index])
    common = list(prefixes[0])
    for prefix in prefixes[1:]:
        length = 0
        while length < min(len(common), len(prefix)) and common[length] == prefix[length]:
            length += 1
        common = common[:length]
    for command in commands:
        command["cmd"][1 : 1 + len(common)] = ["${options:common_compile}"]
    return common


def _write_resources(stage_dir, resource_path, resources):
    resource_root = os.path.join(stage_dir, resource_path)
    for logical_path, content in sorted(resources.items()):
        destination = os.path.join(resource_root, *logical_path.split("/"))
        os.makedirs(os.path.dirname(destination), exist_ok=True)
        Path(destination).write_bytes(content)


def _fsync_tree(root):
    for directory, _, files in os.walk(root, topdown=False):
        for name in files:
            with open(os.path.join(directory, name), "rb") as file_obj:
                os.fsync(file_obj.fileno())
        descriptor = os.open(directory, os.O_RDONLY)
        try:
            os.fsync(descriptor)
        finally:
            os.close(descriptor)


def _fsync_directory(path):
    descriptor = os.open(path, os.O_RDONLY)
    try:
        os.fsync(descriptor)
    finally:
        os.close(descriptor)


def _publish_directory(stage_dir, target_dir):
    # Move the previous package aside so it can be restored if publication fails.
    parent = os.path.dirname(target_dir)
    backup_dir = tempfile.mkdtemp(prefix=".manifest.backup.", dir=parent)
    os.rmdir(backup_dir)
    moved_previous = False
    published = False
    try:
        if os.path.lexists(target_dir):
            os.replace(target_dir, backup_dir)
            moved_previous = True
        os.replace(stage_dir, target_dir)
        published = True
        _fsync_directory(parent)
    except Exception as error:
        if published and os.path.lexists(target_dir):
            os.replace(target_dir, stage_dir)
        if moved_previous and not os.path.lexists(target_dir):
            os.replace(backup_dir, target_dir)
        raise ManifestPublishError("failed to publish Manifest directory") from error
    if moved_previous:
        shutil.rmtree(backup_dir)


def _same_file_contents(left, right):
    # filecmp caches comparisons by path and stat, even with shallow=False.
    with open(left, "rb") as left_file, open(right, "rb") as right_file:
        if os.fstat(left_file.fileno()).st_size != os.fstat(right_file.fileno()).st_size:
            return False
        while True:
            chunk = left_file.read(64 * 1024)
            if chunk != right_file.read(64 * 1024):
                return False
            if not chunk:
                return True


class ManifestSourcePaths:
    """Resolve recorded include paths without changing the commands used for compilation."""

    _FLAGS = ("-isystem", "-iquote", "-idirafter", "-include", "-I")
    _MARKER = "${source_file_path}"

    def __init__(self, source_file, source_maps=None):
        source = Path(os.path.abspath(source_file))
        self._source_dir = source.parent
        self._source_name = source.name
        self._source_maps = {Path(os.path.abspath(root)): Path(dest) for root, dest in (source_maps or {}).items()}
        self._installed_dir = self._installed_path(self._source_dir)
        self.source_file = source.name
        if self._installed_dir is not None:
            self.source_file = (self._installed_dir / source.name).as_posix()
        self.warned = set()
        self._source_roots = [source.parent]

    def _mapped(self, path):
        for root in self._source_roots:
            try:
                tail = path.relative_to(root)
            except ValueError:
                continue
            return self._MARKER if not tail.parts else self._MARKER + "/" + tail.as_posix()
        for root in (path, *path.parents):
            if root.name != self._source_dir.name:
                continue
            try:
                if not (root / self._source_name).is_file():
                    continue
                pending = [filecmp.dircmp(root, self._source_dir, ignore=[])]
                while pending:
                    current = pending.pop()
                    if current.left_only or current.right_only or current.common_funny:
                        break
                    if any(
                        not _same_file_contents(os.path.join(current.left, name), os.path.join(current.right, name))
                        for name in current.common_files
                    ):
                        break
                    pending.extend(current.subdirs.values())
                else:
                    self._source_roots.append(root)
                    tail = path.relative_to(root)
                    return self._MARKER if not tail.parts else self._MARKER + "/" + tail.as_posix()
            except OSError as error:
                logging.warning(
                    "Kernel Spec: cannot compare source directories '%s' and '%s': %s", root, self._source_dir, error
                )
        # A common directory inside a source copy belongs to the source tree.
        for parent in (path, *path.parents):
            if parent.name == "common" and parent.parent.name == "ascendc":
                relative = Path(os.path.relpath(parent, self._source_dir)).as_posix()
                if "src" in self._source_dir.parts:
                    relative = relative.replace("/ascendc/common", "/common")
                marker = self._MARKER if relative == "." else self._MARKER + "/" + relative
                tail = path.relative_to(parent)
                return marker if not tail.parts else marker + "/" + tail.as_posix()
        return None

    def _installed_path(self, path):
        # A per-operator mapping takes precedence over the shared source root.
        for root in (path, *path.parents):
            if root in self._source_maps:
                return self._source_maps[root] / path.relative_to(root)
        return None

    def _path(self, value, forced_include=False):
        if not os.path.isabs(value):
            return value
        path = Path(os.path.abspath(value))
        if self._installed_dir is not None:
            installed = self._installed_path(path)
            if installed is not None:
                relative = os.path.relpath(installed, self._installed_dir)
                return self._MARKER if relative == "." else self._MARKER + "/" + relative
        mapped = self._mapped(path)
        if mapped is not None:
            return mapped
        directory = path.parent if forced_include else path
        if directory not in self.warned:
            logging.warning(
                "Kernel Spec: external include directory '%s' has no installation mapping. "
                "Skipping manifest generation; place the dependency under the source directory or its "
                "ascendc/common directory.",
                directory,
            )
            self.warned.add(directory)
        return value

    def rewrite(self, argv):
        result = []
        tokens = iter(argv)
        for token in tokens:
            flag = next((flag for flag in self._FLAGS if token.startswith(flag)), None)
            if token == flag:
                result.append(token)
                path = next(tokens, None)
                if path is not None:
                    result.append(self._path(path, flag == "-include"))
            else:
                result.append(flag + self._path(token[len(flag) :], flag == "-include") if flag else token)
        return result


class _ManifestPackageBuilder:
    """Prepare all resources and replay commands before publishing a package."""

    def __init__(self, snapshot: ManifestInputSnapshot):
        self._snapshot = snapshot
        compile_info = snapshot.compile_info
        tiling_info = snapshot.tiling_info
        manifest_tiling_size = tiling_info.default_tiling_size
        if manifest_tiling_size <= 0:
            manifest_tiling_size = compile_info.max_tiling_size
        manifest_tiling_sizes = dict(tiling_info.tiling_key_data_size)
        manifest_tiling_sizes.update(compile_info.compiled_tiling_key_data_size_map)
        constant_infos = snapshot.constant_infos or (
            ConstantInfoRecord(
                name="tiling_data",
                parameter_index=snapshot.workspace_idx + 1,
                byte_size=manifest_tiling_size,
                template_path=tiling_info.tiling_data_file_path,
                template=_TILING_DATA_TEMPLATE,
            ),
        )
        constant_info_sizes = snapshot.constant_info_size_by_tiling_key or {"tiling_data": manifest_tiling_sizes}
        record_builder = _KernelCompileRecordBuilder(snapshot, constant_infos, constant_info_sizes)
        self._kernels = record_builder.build()
        self._master_to_slaves = record_builder.master_to_slaves
        self._source_file_path = compile_info.src_file
        self._origin_func_name = compile_info.origin_func_name
        self._resource_path = "resources"
        self._resources = {}
        self._wrapper_paths = {}
        self._constant_info_logicals = {}
        self._wrapper_commands = []
        self._source_paths = ManifestSourcePaths(self._source_file_path, snapshot.source_maps)

    @staticmethod
    def _append_sk_objcopy_commands(commands, rewrite_specs, split_specs):
        for symbol_options, output in rewrite_specs:
            commands.append(
                {
                    "type": "objcopy",
                    "cmd": ["${env:ASCEND_HOME_PATH}/bin/llvm-objcopy", *symbol_options, output, output],
                }
            )
        for static_symbol, sk_output, split_index, split_name in split_specs:
            commands.append(
                {
                    "type": "objcopy",
                    "cmd": [
                        "${env:ASCEND_HOME_PATH}/bin/llvm-objcopy",
                        f"--redefine-sym={static_symbol}={static_symbol}_split{split_index}",
                        sk_output,
                        _output_placeholder(split_name),
                    ],
                }
            )

    @staticmethod
    def _build_sk_split_specs(kernel, core_suffix, static_symbol, final_output, multiple_cores):
        specs = []
        for split_index in range(1, 4):
            split_name = f"{kernel.kernel_name}.sk_split{split_index}.o"
            if multiple_cores:
                split_name = f"{kernel.kernel_name}.{core_suffix}.sk_split{split_index}.o"
            specs.append((static_symbol, final_output, split_index, split_name))
        return tuple(specs)

    def build(self) -> Optional[_ManifestPackage]:
        self._collect_resources()
        manifest = self._build_manifest()
        if self._source_paths.warned:
            return None
        return _ManifestPackage(manifest, self._resources)

    def _sk_slave_symbols(self, record):
        master_key = record.compile_tiling_key
        return tuple(
            (key, _logical_symbol(record.compile_symbol, master_key, key))
            for key in self._master_to_slaves.get(master_key, ())
        )

    def _collect_resources(self):
        # Copy each generated wrapper once even when several logical keys reuse it.
        records_by_source = {}
        for kernel in self._kernels:
            for record in kernel.commands:
                records_by_source.setdefault(record.source_path, []).append(record)
        for source_path, records in records_by_source.items():
            logical = "src/" + os.path.basename(source_path)
            source_content = _read_regular_file(source_path, "generated wrapper")
            sk_groups = {
                (record.compile_tiling_key, record.compile_symbol): record
                for record in records
                if record.object_type == "sk"
            }
            sk_slave_symbols = tuple(
                dict.fromkeys(symbol for record in sk_groups.values() for _, symbol in self._sk_slave_symbols(record))
            )
            wrapper = _portable_wrapper_text(source_content, self._source_file_path, sk_slave_symbols)
            if any(record.object_type == "basic" for record in records):
                wrapper = (
                    f"#if defined(STATIC_SPECIALIZATION)\n#include <static_kernel_stub.inc>\n#else\n{wrapper}\n#endif\n"
                )
            self._wrapper_paths[source_path] = _add_resource(self._resources, logical, content=wrapper.encode("utf-8"))

        # Constant templates are shared resources with per-Kernel logical values.
        templates_by_path = {}
        for kernel in self._kernels:
            for constant_info in kernel.constant_infos:
                templates_by_path.setdefault(constant_info.template_path, set()).add(constant_info.template)
        for path, template_markers in templates_by_path.items():
            source_text = _read_regular_file(path, "constant info template").decode("utf-8")
            logical = "include/" + os.path.basename(path)
            if _TILING_DATA_TEMPLATE in template_markers:
                source_text = static_tiling_template_text(source_text)
            self._constant_info_logicals[path] = _add_resource(
                self._resources, logical, content=source_text.encode("utf-8")
            )

    def _build_manifest(self):
        # Preserve cube-before-vector ordering for deterministic Manifest output.
        manifest_kernels = []
        for kernel in self._kernels:
            basic_records = sorted(
                (record for record in kernel.commands if record.object_type == "basic"),
                key=lambda record: (0 if record.core_type == "cube" else 1),
            )
            objects = [self._build_basic_object(kernel, basic_records)]
            sk_records = sorted(
                (record for record in kernel.commands if record.object_type == "sk"),
                key=lambda record: (0 if record.core_type == "cube" else 1),
            )
            if sk_records:
                objects.append(self._build_sk_object(kernel, basic_records, sk_records))
            manifest_kernel = {
                "kernel_name": kernel.kernel_name,
                "constant_infos": [
                    {
                        "name": constant_info.name,
                        "parameter_index": constant_info.parameter_index,
                        "arg_type": "pointer",
                        "byte_size": constant_info.byte_size,
                        "file": _resource_placeholder(
                            self._resource_path, self._constant_info_logicals[constant_info.template_path]
                        ),
                        "template": constant_info.template,
                    }
                    for constant_info in kernel.constant_infos
                ],
                "link_options": list(kernel.link_options),
                "objects": objects,
            }
            if sk_records and self._snapshot.sk_compile_info is not None:
                # Source-wide inference is shared by logical Tiling Keys. Do not persist
                # enabled SK_BIND bits: those are zero when the original early-start is off.
                set_flag = getattr(self._snapshot.sk_compile_info, "super_kernel_early_start_set_flag", None)
                wait_flag = getattr(self._snapshot.sk_compile_info, "super_kernel_early_start_wait_flag", None)
                if isinstance(set_flag, bool) and isinstance(wait_flag, bool):
                    manifest_kernel["sk_early_start"] = {"set": set_flag, "wait": wait_flag}
            manifest_kernels.append(manifest_kernel)

        common_compile = _factor_common_compile(self._wrapper_commands, self._resource_path)
        return {
            "soc_version": self._snapshot.soc_version,
            "resource_id": self._snapshot.resource_id,
            "source_file": self._source_paths.source_file,
            "resource_path": self._resource_path,
            "options": {"common_compile": common_compile},
            "kernels": manifest_kernels,
        }

    def _build_basic_object(self, kernel, records):
        commands = []
        outputs = []
        for record in records:
            output_name = f"{kernel.kernel_name}.{_core_suffix(record.core_type)}.o"
            command = {"type": "compile", "cmd": self._normalize_compile_command(record, output_name)}
            commands.append(command)
            self._wrapper_commands.append(command)
            outputs.append(_output_placeholder(output_name))
        return {"object_name": "basic", "object_type": "basic", "commands": commands, "outputs": outputs}

    def _build_sk_object(self, kernel, basic_records, sk_records):
        basic_by_core = {record.core_type: record for record in basic_records}
        commands = []
        outputs = []
        symbol_rewrite_specs = []
        split_specs = []
        bind_pairs = []
        multiple_cores = len(sk_records) > 1
        for record in sk_records:
            basic_record = basic_by_core[record.core_type]
            command, final_output, rewrite_spec, record_splits, bind_pair = self._plan_sk_compile(
                kernel, basic_record, record, multiple_cores
            )
            commands.append(command)
            self._wrapper_commands.append(command)
            outputs.append(final_output)
            if rewrite_spec is not None:
                symbol_rewrite_specs.append(rewrite_spec)
            split_specs.extend(record_splits)
            bind_pairs.append(bind_pair)

        # SK compile outputs are followed by bind and symbol-rewrite commands.
        bind_output_name = self._append_sk_bind_command(kernel, bind_pairs, commands)
        self._append_sk_objcopy_commands(commands, symbol_rewrite_specs, split_specs)
        outputs.extend(_output_placeholder(split_name) for _, _, _, split_name in split_specs)
        outputs.append(_output_placeholder(bind_output_name))
        return {"object_name": "sk", "object_type": "sk", "commands": commands, "outputs": outputs}

    def _plan_sk_compile(self, kernel, basic_record, record, multiple_cores):
        static_sk_symbol = basic_record.compiled_symbol + "_static_sk"
        compile_static_sk_symbol = basic_record.compile_symbol + "_static_sk"
        core_suffix = _core_suffix(record.core_type)
        final_output_name = (
            f"{kernel.kernel_name}.{core_suffix}.sk.o" if multiple_cores else f"{kernel.kernel_name}.sk.o"
        )
        command = {
            "type": "compile",
            "cmd": self._normalize_compile_command(
                record, final_output_name, target_symbol=compile_static_sk_symbol, tiling_key=kernel.compile_tiling_key
            ),
        }
        final_output = _output_placeholder(final_output_name)
        symbol_options = []
        if kernel.tiling_key != kernel.compile_tiling_key:
            symbol_options.extend(
                [
                    f"--redefine-sym={record.compiled_symbol}={static_sk_symbol}",
                    f"--strip-symbol={compile_static_sk_symbol}",
                ]
            )
        # Remove unused group entries before split copies duplicate their global symbols.
        for slave_key, symbol in self._sk_slave_symbols(record):
            if slave_key != kernel.tiling_key:
                symbol_options.append(f"--strip-symbol={symbol}")
        rewrite_spec = (tuple(symbol_options), final_output) if symbol_options else None
        split_specs = self._build_sk_split_specs(kernel, core_suffix, static_sk_symbol, final_output, multiple_cores)
        bind_pair = (basic_record.compiled_symbol, static_sk_symbol)
        return command, final_output, rewrite_spec, split_specs, bind_pair

    def _append_sk_bind_command(self, kernel, bind_pairs, commands):
        sk_attribute = self._snapshot.sk_compile_info.global_kernel_attribute
        basic_attribute = self._snapshot.basic_compile_info.global_kernel_attribute
        bind_name = f"sk_bind_{kernel.kernel_name}.cpp"
        bind_logical = _add_resource(
            self._resources,
            "src/" + bind_name,
            content=gen_sk_bind_source(bind_pairs, basic_attribute or sk_attribute, sk_attribute),
        )
        output_name = f"{kernel.kernel_name}.sk_bind.o"
        commands.append({"type": "compile", "cmd": self._build_bind_command(bind_logical, output_name)})
        return output_name

    def _normalize_compile_command(self, record, output_name, target_symbol=None, tiling_key=None):
        # Convert a recorded host compile command into a relocatable Manifest command.
        argv = self._prepare_compile_argv(record)
        source_reference = _resource_placeholder(self._resource_path, self._wrapper_paths[record.source_path])
        normalized = self._replace_compile_paths(argv, record, output_name, source_reference)
        self._rewrite_static_sk_symbols(normalized, target_symbol, tiling_key)
        source_index = normalized.index(source_reference)
        if "-DCONST_TILING" not in normalized:
            normalized.insert(source_index, "-DCONST_TILING")
        return normalized

    def _prepare_compile_argv(self, record):
        argv = _normalize_source_include_options(
            list(record.argv), self._source_file_path, "${source_file_path}", insertion_before=record.source_path
        )
        argv = [value for value in argv if not value.startswith("-D__SUPER_KERNEL_DYNAMIC_BLOCK_NUM__")]
        compiler_index = next(index for index, value in enumerate(argv) if os.path.basename(value) == "bisheng")
        argv = argv[compiler_index:]
        argv[0] = "${env:ASCEND_HOME_PATH}/bin/bisheng"
        return argv

    def _replace_compile_paths(self, argv, record, output_name, source_reference):
        constant_info_references = {
            path: _resource_placeholder(self._resource_path, self._constant_info_logicals[path])
            for path in record.constant_info_files
        }
        output_reference = _output_placeholder(output_name)
        cann_root = os.environ.get("ASCEND_HOME_PATH", "")
        normalized = []
        for value in argv:
            if value == record.source_path:
                value = source_reference
            else:
                value = _replace_path_token(value, record.source_path, source_reference)
            value = _replace_path_token(value, record.output_path, output_reference)
            for constant_info_file, reference in constant_info_references.items():
                value = _replace_path_token(value, constant_info_file, reference)
            if cann_root and cann_root in value:
                value = value.replace(cann_root, "${env:ASCEND_HOME_PATH}")
            normalized.append(value)

        for index, value in enumerate(normalized):
            if value == record.source_path:
                normalized[index] = source_reference
            if value.startswith("-include") and record.source_path in value:
                normalized[index] = value.replace(record.source_path, source_reference)
        return self._source_paths.rewrite(normalized)

    def _rewrite_static_sk_symbols(self, argv, target_symbol, tiling_key):
        if target_symbol is None:
            return
        origin_func_name = self._origin_func_name
        auto_gen_prefix = f"-Dauto_gen_{origin_func_name}_kernel="
        origin_prefix = f"-D{origin_func_name}="
        for index, value in enumerate(argv):
            if value.startswith(auto_gen_prefix):
                argv[index] = auto_gen_prefix + target_symbol
            elif value.startswith(origin_prefix):
                argv[index] = origin_prefix + f"{origin_func_name}_{tiling_key}_tilingkey"

    def _build_bind_command(self, source_logical, output_name):
        sk_compile_info = self._snapshot.sk_compile_info
        recorded_commands = sk_compile_info.compile_command_session.sk_bind_records
        recorded = recorded_commands[0] if recorded_commands else None
        if recorded is None:
            raise ManifestCommandError("SK Manifest generation requires a recorded sk-bind command")
        source_reference = _resource_placeholder(self._resource_path, source_logical)
        output_reference = _output_placeholder(output_name)
        argv = list(recorded.argv)
        compiler_index = next(index for index, value in enumerate(argv) if os.path.basename(value) == "bisheng")
        argv = argv[compiler_index:]
        argv[0] = "${env:ASCEND_HOME_PATH}/bin/bisheng"
        argv = _normalize_source_include_options(argv, self._source_file_path, None)
        cann_root = os.environ.get("ASCEND_HOME_PATH", "")
        normalized = []
        for value in argv:
            if value == recorded.source_path:
                value = source_reference
            else:
                value = _replace_path_token(value, recorded.source_path, source_reference)
            value = _replace_path_token(value, recorded.output_path, output_reference)
            if value == "-DCONST_TILING" or value.startswith("-D__SUPER_KERNEL_DYNAMIC_BLOCK_NUM__"):
                continue
            if cann_root and cann_root in value:
                value = value.replace(cann_root, "${env:ASCEND_HOME_PATH}")
            normalized.append(value)
        return self._source_paths.rewrite(normalized)


class ManifestPackageWriter:
    """Publish a complete package using the existing staging and rollback protocol."""

    def __init__(self, snapshot: ManifestInputSnapshot):
        self._snapshot = snapshot
        self._manifest_name = f"{snapshot.compile_info.kernel_name}_manifest.json"
        target_dir = os.path.join(snapshot.kernel_spec_dir, snapshot.compile_info.kernel_name)
        if snapshot.resource_id is not None:
            target_dir = os.path.join(target_dir, snapshot.resource_id)
        self._target_dir = os.path.abspath(target_dir)
        self._parent_dir = os.path.dirname(self._target_dir)
        self._kernel_name = os.path.basename(self._target_dir)

    def write(self, *, skip_reason: Optional[str] = None) -> Optional[str]:
        os.makedirs(self._parent_dir, exist_ok=True)
        lock_path = os.path.join(self._parent_dir, f".{self._kernel_name}.manifest.lock")
        with open(lock_path, "a+", encoding="utf-8") as lock_file:
            fcntl.flock(lock_file.fileno(), fcntl.LOCK_EX)
            stage_dir = ""
            try:
                stage_dir = tempfile.mkdtemp(prefix=f".{self._kernel_name}.stage.", dir=self._parent_dir)
                package = None if skip_reason is not None else _ManifestPackageBuilder(self._snapshot).build()
                if package is None:
                    # A skipped package must replace old resources instead of reusing them.
                    reason = skip_reason or "Unmapped external include directories"
                    Path(stage_dir, ".manifest-skipped").write_text(reason + "\n", encoding="utf-8")
                else:
                    _write_resources(stage_dir, package.manifest["resource_path"], package.resources)
                    with open(os.path.join(stage_dir, self._manifest_name), "w", encoding="utf-8") as file_obj:
                        json.dump(package.manifest, file_obj, indent=2, ensure_ascii=False)
                        file_obj.write("\n")
                _fsync_tree(stage_dir)
                _publish_directory(stage_dir, self._target_dir)
                stage_dir = ""
                return None if package is None else os.path.join(self._target_dir, self._manifest_name)
            finally:
                if stage_dir and os.path.isdir(stage_dir):
                    shutil.rmtree(stage_dir)
                fcntl.flock(lock_file.fileno(), fcntl.LOCK_UN)


class KernelSpecCompilation:
    """Own Kernel Spec state, Resource ID publication, and cleanup lifecycle."""

    _GLOBAL_STATE_NAMES = (
        "ascendc_enable_super_kernel",
        "ascendc_sk_double_compile",
        "ascendc_sk_sub_combine_norm_workflow",
    )

    def __init__(self, compile_info, compile_option_tuple, tiling_info):
        context = self._context()
        global_var_storage = storage_module.global_var_storage
        self.compile_info = compile_info
        self.basic_compile_info = compile_info
        self.kernel_spec_dir = context.get_addition("kernel_spec_dir")
        self._result = context.get_addition("kernel_spec_result")
        self.resource_id = None
        self._cleaned = False
        # Save process-global SK state before the record-only replay changes it.
        self._global_state = {name: global_var_storage.get_variable(name) for name in self._GLOBAL_STATE_NAMES}
        is_sk_double_compile = (
            context.get_addition("super_kernel_sub_combine") is True
            and self._global_state["ascendc_enable_super_kernel"] is True
        )
        self._kernel_spec_mode = context.get_addition("kernel_spec_mode") or "None"
        self._requested = self._kernel_spec_mode in {"Normal", "SK"}
        self.enabled = self._requested and not tiling_info.static_shape_flag
        if self._result is not None and tiling_info.static_shape_flag:
            self._result["_filtered_reason"] = "static-shape kernel does not produce Kernel Spec resources"
        self._validate_configuration()
        self.record_sk_commands = self.enabled and self._kernel_spec_mode == "SK" and is_sk_double_compile
        self.sk_compile_info = None
        self.sk_compile_option_tuple = None
        self._initialize_sk_recording(compile_option_tuple)

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        if self.record_sk_commands:
            try:
                self.cleanup()
            finally:
                # Restore the entry state even when publication or cleanup fails.
                for name, value in self._global_state.items():
                    storage_module.global_var_storage.set_variable(name, value)
        return False

    def _manifest_error(self, reason):
        utility_module.CommonUtility.ascendc_raise_python_err(
            error_mgr.TBE_DEFAULT_PYTHON_ERROR_CODE,
            f"Kernel Spec manifest generation failed: kernel={self.compile_info.kernel_name}, "
            f"mode={self._kernel_spec_mode}, output_dir={self.kernel_spec_dir}; {reason}",
        )

    @staticmethod
    def _context():
        return context_module.get_context()

    @classmethod
    def create(cls, compile_info, compile_option_tuple, tiling_info):
        return cls(compile_info, compile_option_tuple, tiling_info)

    def select_basic_compile(self, compile_info_origin, compile_option_tuple_origin):
        if compile_option_tuple_origin is not None:
            self.basic_compile_info = compile_info_origin
        if self.enabled:
            # Execute the Normal compile and retain its commands for the Manifest.
            self.basic_compile_info.compile_command_session = utility_module.CompileCommandSession(
                utility_module.CompileCommandMode.EXECUTE_AND_RECORD
            )

    def generate_resource_id(self, compile_info):
        """Embed the Resource ID of the kernel object into itself."""
        if not self.enabled:
            return
        try:
            self.resource_id = static_compile_resource_id.embed_resource_id(
                compile_info.dst_file, compile_info.is_debug, compile_info.compile_log_path
            )
        except ResourceIdError as error:
            utility_module.CommonUtility.ascendc_raise_python_err(
                error_mgr.TBE_DEFAULT_PYTHON_ERROR_CODE, f"generate Resource ID failed, reason is: {error}"
            )

    def begin_sk_recording(self):
        if not self.record_sk_commands:
            return False
        # Restore SK state only for the record-only replay.
        self.basic_compile_info.global_kernel_symbols = [
            command.compiled_symbol for command in self.basic_compile_info.compile_command_session.records
        ]
        global_var_storage = storage_module.global_var_storage
        global_var_storage.set_variable("ascendc_enable_super_kernel", True)
        global_var_storage.set_variable("ascendc_sk_double_compile", True)
        global_var_storage.set_variable("ascendc_sk_sub_combine_norm_workflow", False)
        return True

    def publish_manifest(self, tiling_info, workspace_idx, source_maps=None):
        if not self._requested:
            return
        soc_version = storage_module.global_var_storage.get_variable("ascendc_short_soc_version")
        # The writer validates and publishes the complete package atomically.
        try:
            writer = ManifestPackageWriter(
                ManifestInputSnapshot(
                    soc_version=soc_version,
                    kernel_spec_dir=self.kernel_spec_dir,
                    resource_id=self.resource_id,
                    compile_info=self.compile_info,
                    basic_compile_info=self.basic_compile_info,
                    tiling_info=tiling_info,
                    workspace_idx=workspace_idx,
                    sk_compile_info=self.sk_compile_info,
                    source_maps=source_maps,
                )
            )
            if self.enabled:
                manifest_path = writer.write()
                if (
                    manifest_path
                    and self._kernel_spec_mode == "SK"
                    and not utility_module.CommonUtility.is_support_super_kernel()
                ):
                    # OPC wrappers capture stdout in the package build log.
                    print(
                        f"[WARNING] Kernel Spec fallback: kernel={self.compile_info.kernel_name}, soc={soc_version}, "
                        "requested=SK, effective=Normal, reason=SDK does not enable SuperKernel for this SoC",
                        flush=True,
                    )
                if self._result is None:
                    return
                if manifest_path is None:
                    self._result["_filtered_reason"] = "unmapped external include directories"
                    return
                self._result["resources"].append(
                    {
                        "directory": self.compile_info.kernel_name + "/" + self.resource_id,
                        "source": os.path.abspath(self.compile_info.src_file),
                    }
                )
            else:
                if self._result is None:
                    writer.write(skip_reason="Static shape compilation")
                logging.warning(
                    "Kernel Spec skipped manifest generation for kernel '%s' (mode=%s) compiled with a static shape.",
                    self.compile_info.kernel_name,
                    self._kernel_spec_mode,
                )
        except (ManifestGenerationError, OSError) as error:
            self._manifest_error(str(error))

    def cleanup(self):
        if self._cleaned:
            return
        self._cleaned = True
        if (
            self.record_sk_commands
            and self.sk_compile_info.gen_kernel_func_file
            and not storage_module.global_var_storage.get_variable("ascendc_compile_debug_config")
        ):
            utility_module.CommonUtility.remove_temp_file(self.sk_compile_info.gen_kernel_func_file)

    def _validate_configuration(self):
        if not self._requested:
            return
        common_utility = utility_module.CommonUtility
        if self.enabled and not (common_utility.is_v220() or common_utility.is_c310()):
            error_mgr.raise_tbe_python_err(
                error_mgr.TBE_DEFAULT_PYTHON_ERROR_CODE, "Kernel Spec only supports v220 and c310 architectures."
            )
        if not self.kernel_spec_dir:
            error_mgr.raise_tbe_python_err(
                error_mgr.TBE_DEFAULT_PYTHON_ERROR_CODE,
                "kernel_spec_dir is required when kernel_spec_mode is Normal or SK.",
            )

    def _initialize_sk_recording(self, compile_option_tuple):
        if not self.record_sk_commands:
            return
        self.sk_compile_info = copy.deepcopy(self.compile_info)
        self.sk_compile_option_tuple = copy.deepcopy(compile_option_tuple)
        self.sk_compile_info.compile_command_session = utility_module.CompileCommandSession(
            utility_module.CompileCommandMode.RECORD_ONLY
        )
        # Compile the normal object first, then replay the SK workflow to
        # record commands without producing a second set of objects.
        global_var_storage = storage_module.global_var_storage
        global_var_storage.set_variable("ascendc_enable_super_kernel", False)
        global_var_storage.set_variable("ascendc_sk_double_compile", False)
        global_var_storage.set_variable("ascendc_sk_sub_combine_norm_workflow", True)
