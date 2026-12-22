#!/usr/bin/env python3
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Collect Kernel Spec resources with compiler-provided source paths for RUN delivery."""

import argparse
from dataclasses import dataclass, field
import fcntl
import json
import logging
import os
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import tempfile


def _default_export_jobs():
    return max(1, len(os.sched_getaffinity(0)) * 7 // 10)


class BundleError(RuntimeError):
    pass


def _checked_path(value):
    path = Path(os.path.abspath(value))
    if any(parent.is_symlink() for parent in (path, *path.parents)):
        raise BundleError(f"symlink is not permitted: {path}")
    return path


def _relative(value):
    if not isinstance(value, str) or not value or "\\" in value or any(c in value for c in "\n\r\0"):
        raise BundleError(f"invalid relative path: {value!r}")
    path = PurePosixPath(value)
    if path.is_absolute() or ".." in path.parts or path == PurePosixPath("."):
        raise BundleError(f"path must stay below its root: {value}")
    return path


def _bound_source(value, binding):
    installed = _relative(value)
    if len(installed.parts) == 1:
        raise BundleError(f"source_file must include the package directory: {value}")
    if not binding:
        raise BundleError(f"missing producer source for {value}")
    source = _checked_path(binding)
    if source.name != installed.name:
        raise BundleError(f"source_file does not match producer source: {value}: {source}")
    if not source.is_file():
        raise BundleError(f"source file is missing: {source}")


def _files(root):
    root = _checked_path(root)
    if not root.is_dir():
        raise BundleError(f"directory is missing: {root}")

    def walk_error(error):
        raise error

    for directory, dirs, files in os.walk(root, onerror=walk_error):
        if len(Path(os.path.relpath(directory, root)).parts) > 64:
            raise BundleError(f"directory nesting exceeds 64: {directory}")
        dirs.sort()
        for name in sorted(dirs + files):
            path = Path(directory) / name
            # Ancestors were checked at the root or when os.walk visited their parent.
            if path.is_symlink():
                raise BundleError(f"symlink is not permitted: {path}")
            if name in files:
                if not path.is_file():
                    raise BundleError(f"non-regular file: {path}")
                yield path


def _tool(value):
    found = shutil.which(value)
    if not found:
        raise BundleError(f"executable tool is missing: {value}")
    return Path(found).resolve()


def _atomic_write(output, write):
    descriptor, name = tempfile.mkstemp(prefix="." + output.name + ".", dir=output.parent)
    try:
        with os.fdopen(descriptor, "wb") as stream:
            write(stream)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(name, output)
        directory_fd = os.open(output.parent, os.O_RDONLY | os.O_DIRECTORY)
        try:
            os.fsync(directory_fd)
        finally:
            os.close(directory_fd)
    finally:
        if os.path.exists(name):
            os.unlink(name)


def _link_or_copy_resource(source, destination):
    # Published resources are immutable; stage their contents without copying them again.
    try:
        os.link(source, destination)
    except OSError:
        shutil.copy2(source, destination)
    return destination


@dataclass
class ResourceUnit:
    manifest_path: Path
    manifest_json: bytes
    resource_root: Path


@dataclass
class KernelSpecBundleBuilder:
    """Collect one delivery's resources and export its shared library."""

    input_dir: list
    output: str
    work_dir: str
    exporter: str
    cxx: str
    make: str
    keep_temp: bool = False
    jobs: int = field(default_factory=_default_export_jobs)
    source_bindings: dict = field(default_factory=dict)

    def _collect(self):
        units = []
        bindings = self.source_bindings
        for directory in sorted(set(self.input_dir)):
            root = _checked_path(directory)
            is_manifest = root.is_file()
            manifests = [root] if is_manifest else [p for p in _files(root) if p.name.endswith("_manifest.json")]
            if not manifests:
                logging.warning("Kernel Spec: no manifests in input directory, skipping: %s", directory)
                continue
            for path in manifests:
                manifest = json.loads(path.read_text(encoding="utf-8"))
                resource_id = manifest.get("resource_id")
                if is_manifest and resource_id != path.parent.name:
                    raise BundleError(f"Kernel Spec resource ID does not match its directory: {path}")
                _bound_source(manifest.get("source_file"), bindings.get(str(root)))
                resource_root = _checked_path(path.parent / _relative(manifest.get("resource_path")))
                encoded = json.dumps(manifest, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
                unit = ResourceUnit(path, encoded, resource_root)
                # Forward every candidate so exporter owns duplicate-ID selection.
                units.append((resource_id, unit))
        # Preserve valid-ID ordering and let exporter diagnose missing or malformed IDs.
        return sorted(units, key=lambda item: (item[0] if isinstance(item[0], str) else "", str(item[1].manifest_path)))

    @staticmethod
    def write_install_entry(install_script, output, exported=True):
        path = str(output) if exported else Path(output).name
        path = path.replace("\\", "\\\\").replace('"', '\\"').replace("$", "\\$")
        if not exported:
            command = 'file(REMOVE "$ENV{DESTDIR}${spec_destination}/' + path + '")\n'
        else:
            # CMake's timestamp comparison can skip changed resources generated within the same second.
            command = (
                "unset(_spec_install_always)\n"
                "if(DEFINED ENV{CMAKE_INSTALL_ALWAYS})\n"
                '  set(_spec_install_always "$ENV{CMAKE_INSTALL_ALWAYS}")\n'
                "endif()\n"
                "set(ENV{CMAKE_INSTALL_ALWAYS} 1)\n"
                'file(INSTALL DESTINATION "${spec_destination}" TYPE FILE FILES "' + path + '")\n'
                "unset(ENV{CMAKE_INSTALL_ALWAYS})\n"
                "if(DEFINED _spec_install_always)\n"
                '  set(ENV{CMAKE_INSTALL_ALWAYS} "${_spec_install_always}")\n'
                "  unset(_spec_install_always)\n"
                "endif()\n"
            )
        install_script.parent.mkdir(parents=True, exist_ok=True)
        _atomic_write(install_script, lambda stream: stream.write(command.encode("utf-8")))

    def build(self, install_script=None):
        """Export resources and publish the optional installation entry only on success."""
        install = _checked_path(install_script) if install_script else None
        if install:
            install.unlink(missing_ok=True)
        output = _checked_path(self.output)
        if output.suffix != ".so":
            raise BundleError("RUN resource output must have the .so suffix")
        work = _checked_path(self.work_dir)
        for value in self.input_dir:
            root = _checked_path(value)
            if root == work or root in work.parents or root in output.parents:
                raise BundleError(f"work/output overlap manifest input directory: {root}")
        output.parent.mkdir(parents=True, exist_ok=True)
        work.mkdir(parents=True, exist_ok=True)
        # Output ownership, rather than work-dir ownership, serializes separate callers.
        lock_root = output.parent
        with open(_checked_path(lock_root / ("." + output.name + ".lock")), "a+") as lock:
            fcntl.flock(lock.fileno(), fcntl.LOCK_EX)
            exported = self._export(output, work)
            if install:
                self.write_install_entry(install, output, exported)
            return exported

    @staticmethod
    def _stage_resource_units(units, bundle_dir):
        collected = bundle_dir / "collected"
        for index, (_resource_id, unit) in enumerate(units):
            # Validate the resource tree before staging it.
            for _ in _files(unit.resource_root):
                pass
            # Use private ordinal directories; resource IDs are data, never filesystem paths.
            destination = collected / f"{index:08d}"
            destination.mkdir(parents=True)
            resource_path = unit.resource_root.relative_to(unit.manifest_path.parent)
            shutil.copytree(
                unit.resource_root, destination / resource_path, symlinks=True, copy_function=_link_or_copy_resource
            )
            (destination / "resource_manifest.json").write_bytes(unit.manifest_json)
        return collected

    def _run_exporter(self, tools, bundle_dir, collected, output):
        argv = [
            str(tools["exporter"]),
            "--input-dir",
            str(collected),
            "--output",
            str(output),
            "--cxx",
            str(tools["cxx"]),
            "--make",
            str(tools["make"]),
            "--jobs",
            str(self.jobs),
        ]
        if self.keep_temp:
            argv.append("--save-temp-files")
        env = dict(os.environ, TMPDIR=str(bundle_dir))
        with open(bundle_dir / "build.log", "wb") as log:
            result = subprocess.run(argv, stdout=log, stderr=subprocess.STDOUT, env=env, check=False)
        if result.returncode:
            with open(bundle_dir / "build.log", "rb") as log:
                log.seek(max(0, log.seek(0, os.SEEK_END) - 8192))
                detail = log.read().decode("utf-8", errors="replace")
            raise BundleError(f"exporter failed ({result.returncode}): {detail}")

    def _export(self, output, work):
        units = self._collect()
        if not units:
            logging.info("Kernel Spec: no resources to export for %s", output)
            output.unlink(missing_ok=True)
            return False
        tools = {name: _tool(getattr(self, name)) for name in ("exporter", "cxx", "make")}
        if self.jobs < 1:
            raise BundleError("jobs must be positive")
        bundle_dir = Path(tempfile.mkdtemp(prefix=".bundle-", dir=work))
        try:
            logging.info(
                "Kernel Spec: building %s from %d manifests (requested jobs=%d)", output, len(units), self.jobs
            )
            collected = self._stage_resource_units(units, bundle_dir)
            self._run_exporter(tools, bundle_dir, collected, output)
            # asc_compile_exporter owns atomic publication and cross-filesystem handling.
            if not output.is_file():
                raise BundleError(f"exporter succeeded without publishing output: {output}")
            return True
        finally:
            if self.keep_temp:
                print(f"Kernel Spec diagnostics retained: {bundle_dir}")
            else:
                shutil.rmtree(bundle_dir)


def _producer_resources(context, directory):
    if not directory.is_dir():
        raise BundleError(f"Kernel Spec input directory is missing: {directory}")
    inputs = []
    source_bindings = {}
    source_root = _checked_path(context.source_root)
    copied_root = _checked_path(context.copied_source_root)
    receipts = []
    for root, directories, files in os.walk(directory):
        if ".producer-result.json" in files:
            receipts.append(Path(root) / ".producer-result.json")
            directories.clear()
    receipts.sort()
    failed_groups = set()
    records = []
    for receipt in receipts:
        result = json.loads(receipt.read_text(encoding="utf-8"))
        status = result.get("status")
        group = receipt.relative_to(directory).parts[:2]
        if status == "failed" and context.allow_failed:
            failed_groups.add(group)
        records.append((receipt, result, group))
    for receipt, result, group in records:
        if group in failed_groups:
            logging.warning("Kernel Spec: skipping failed producer group %s", "/".join(group))
            continue
        status = result.get("status")
        if status not in {"completed", "filtered"}:
            raise BundleError(f"Kernel Spec producer {receipt.parent}: {status}: {result.get('reason', '')}")
        resources = result.get("resources")
        if not isinstance(resources, list) or (status == "completed" and not resources):
            raise BundleError(f"Kernel Spec producer has no resource records: {receipt}")
        if status == "filtered" and not result.get("reason"):
            raise BundleError(f"Kernel Spec filtered producer has no reason: {receipt}")
        for resource in resources:
            resource_directory = _checked_path(receipt.parent / _relative(resource["directory"]))
            manifests = sorted(resource_directory.glob("*_manifest.json"))
            if not manifests:
                raise BundleError(f"Kernel Spec resource is missing: {resource_directory}")
            source = _checked_path(resource["source"])
            relative = source.relative_to(source_root)
            if not (copied_root / relative).is_file():
                raise BundleError(f"Kernel Spec source is missing from the install input: {source}")
            for manifest in manifests:
                inputs.append(str(manifest))
                source_bindings[str(manifest)] = str(source)
    return inputs, source_bindings


def bundle_resources(request):
    work = _checked_path(request.work_dir)
    install_script = work / "install.cmake"
    install_script.unlink(missing_ok=True)
    output = request.output or work / "op_jit/libcust_opjit.so"
    inputs, source_bindings = _producer_resources(request, work / "input")
    KernelSpecBundleBuilder(
        input_dir=inputs,
        output=str(output),
        work_dir=str(work / "work"),
        exporter=request.exporter,
        cxx=request.cxx,
        make=request.make,
        keep_temp=request.keep_temp,
        jobs=request.jobs,
        source_bindings=source_bindings,
    ).build(install_script)


def main():
    """Build the resources produced by the package's kernel targets."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", required=True)
    parser.add_argument("--copied-source-root", required=True)
    parser.add_argument("--keep-temp", action="store_true")
    parser.add_argument("--allow-failed", action="store_true")
    parser.add_argument("--work-dir", required=True)
    parser.add_argument("--output", help="Output shared library path (default: <work-dir>/op_jit/libcust_opjit.so)")
    parser.add_argument(
        "--jobs", type=int, default=_default_export_jobs(), help="Parallel exporter build jobs (default: %(default)s)"
    )
    for name in ("exporter", "cxx", "make"):
        parser.add_argument("--" + name, required=True)
    request = parser.parse_args()
    logging.basicConfig(level=logging.INFO)
    try:
        bundle_resources(request)
    except (BundleError, OSError, ValueError, KeyError, TypeError, AttributeError) as error:
        parser.exit(1, f"Kernel Spec build failed: {error}\n")


if __name__ == "__main__":
    main()
