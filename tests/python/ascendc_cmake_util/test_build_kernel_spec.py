# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

from argparse import Namespace
import ctypes
import json
import os
from pathlib import Path
import sys
import tempfile
import shutil
import subprocess

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "cmake/asc/fwk_modules/util"))
import ascendc_build_kernel_spec as bundle


@pytest.mark.parametrize("destdir", [False, True])
@pytest.mark.parametrize("install_always", [None, "0", "1"])
def test_install_replaces_changed_resource_with_same_timestamp(tmp_path, destdir, install_always):
    output = tmp_path / "build with spaces/libcust_opjit.so"
    output.parent.mkdir()
    output.write_bytes(b"new-resource")
    destination = tmp_path / "installed with spaces/op_jit"
    stage = tmp_path / "stage" if destdir else None
    installed = Path(str(stage) + str(destination)) if stage else destination
    installed.mkdir(parents=True)
    target = installed / output.name
    target.write_bytes(b"old-resource")
    for path in (output, target):
        os.utime(path, ns=(1_600_000_000_400_000_000,) * 2)
    script = tmp_path / "install.cmake"
    bundle.KernelSpecBundleBuilder.write_install_entry(script, output)
    driver = tmp_path / "driver.cmake"
    driver.write_text(
        f'set(spec_destination "{destination}")\ninclude("{script}")\n'
        'if(NOT CMAKE_INSTALL_MANIFEST_FILES)\n  message(FATAL_ERROR "missing install manifest")\nendif()\n'
        f'if(NOT "$ENV{{CMAKE_INSTALL_ALWAYS}}" STREQUAL "{install_always or ""}")\n'
        '  message(FATAL_ERROR "installation environment changed")\nendif()\n'
        + (
            'if(DEFINED ENV{CMAKE_INSTALL_ALWAYS})\n  message(FATAL_ERROR "environment leaked")\nendif()\n'
            if install_always is None
            else ""
        )
    )
    env = {key: value for key, value in os.environ.items() if key not in {"CMAKE_INSTALL_ALWAYS", "DESTDIR"}}
    if install_always is not None:
        env["CMAKE_INSTALL_ALWAYS"] = install_always
    if stage:
        env["DESTDIR"] = str(stage)
    result = subprocess.run(["cmake", "-P", str(driver)], env=env, text=True, capture_output=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert target.read_bytes() == output.read_bytes(), result.stdout


def test_export_rebuilds_with_unchanged_inputs(bundle_request):
    bundle_request.build()
    output = Path(bundle_request.output)
    os.utime(output, (1_600_000_000, 1_600_000_000))
    previous = output.stat().st_mtime_ns
    bundle_request.build()
    assert output.stat().st_mtime_ns != previous
    assert output.read_bytes().startswith(b"\x7fELF")


@pytest.fixture
def bundle_request(tmp_path):
    source = tmp_path / "src"
    source.mkdir()
    (source / "add.cpp").write_text("void add() {}\n")
    exporter = tmp_path / "exporter"
    exporter.write_text(
        "#!/usr/bin/env python3\n"
        "import json,sys,pathlib\n"
        "args=sys.argv[1:]\n"
        "root=pathlib.Path(args[args.index('--input-dir')+1])\n"
        "out=pathlib.Path(args[args.index('--output')+1])\n"
        "data=[json.loads(p.read_text()) for p in sorted(root.rglob('*_manifest.json'))]\n"
        "out.write_bytes(b'\\x7fELF'+json.dumps(data,sort_keys=True).encode())\n"
    )
    exporter.chmod(0o755)
    inp = tmp_path / "input"
    inp.mkdir()
    _unit(inp / "910b", "a" * 64)
    return bundle.KernelSpecBundleBuilder(
        input_dir=[str(inp)],
        source_bindings={str(inp): str(source / "add.cpp")},
        output=str(tmp_path / "output/libcust_opjit.so"),
        work_dir=str(tmp_path / "work"),
        exporter=str(exporter),
        cxx="c++",
        make="make",
        keep_temp=False,
        jobs=2,
    )


def _unit(root, resource_id, source_file="op_impl/dynamic/add.cpp"):
    resources = root / "resources"
    resources.mkdir(parents=True)
    (resources / "wrapper.cpp").write_text('#include "add.cpp"\n')
    manifest = {
        "resource_id": resource_id,
        "soc_version": "Ascend910B1",
        "source_file": source_file,
        "resource_path": "resources",
        "options": {"common_compile": ["-I${source_file_path}"]},
        "kernels": [
            {
                "kernel_name": "add",
                "objects": [
                    {
                        "object_name": "basic",
                        "object_type": "basic",
                        "commands": [
                            {
                                "type": "compile",
                                "cmd": [
                                    "c++",
                                    "${options:common_compile}",
                                    "${resource}/resources/wrapper.cpp",
                                    "-o",
                                    "${output}/add.o",
                                ],
                            }
                        ],
                        "outputs": ["${output}/add.o"],
                    }
                ],
            }
        ],
    }
    path = root / "add_manifest.json"
    path.write_text(json.dumps(manifest))
    return path


def _load_bundle(output):
    class String(ctypes.Structure):
        _fields_ = [("data", ctypes.c_void_p), ("size", ctypes.c_uint64)]

    class File(ctypes.Structure):
        _fields_ = [("name", String), ("path", String), ("data", ctypes.c_void_p), ("size", ctypes.c_uint64)]

    class Manifest(ctypes.Structure):
        _fields_ = [("json", String), ("files", ctypes.POINTER(File)), ("count", ctypes.c_uint64)]

    class Header(ctypes.Structure):
        _fields_ = [
            ("magic", ctypes.c_uint32),
            ("version", ctypes.c_uint32),
            ("size", ctypes.c_uint32),
            ("flags", ctypes.c_uint32),
        ]

    class Bundle(ctypes.Structure):
        _fields_ = [
            ("header", Header),
            ("manifests", ctypes.POINTER(Manifest)),
            ("count", ctypes.c_uint64),
            ("extensions", ctypes.c_void_p),
            ("extension_count", ctypes.c_uint64),
        ]

    library = ctypes.CDLL(str(output))
    library.AscendcGetCompileResourceBundle.restype = ctypes.POINTER(Bundle)
    return library, library.AscendcGetCompileResourceBundle().contents


def _source(bundle_request):
    return Path(bundle_request.source_bindings[bundle_request.input_dir[0]])


def _published(bundle_request):
    return json.loads(Path(bundle_request.output).read_bytes()[4:])


@pytest.fixture
def producer_context(bundle_request):
    source_root = str(_source(bundle_request).parent)
    return Namespace(
        source_root=source_root,
        copied_source_root=source_root,
        allow_failed=False,
        keep_temp=False,
        output=None,
        exporter=bundle_request.exporter,
        cxx=bundle_request.cxx,
        make=bundle_request.make,
        jobs=bundle_request.jobs,
    )


def _receipt(directory, status, resources=()):
    directory.mkdir(parents=True, exist_ok=True)
    resources = [{"directory": str(path.relative_to(directory)), "source": str(source)} for path, source in resources]
    (directory / ".producer-result.json").write_text(
        json.dumps({"status": status, "resources": resources, "reason": "test result"})
    )


@pytest.mark.parametrize("status", ["pending", "completed", "filtered", "failed", "invalid"])
def test_bundle_requires_explicit_producer_result(tmp_path, producer_context, status):
    work = tmp_path / "bundle"
    producer_context.work_dir = work
    _receipt(work / "input/ascend910b/Add", status)
    if status == "filtered":
        bundle.bundle_resources(producer_context)
        assert "file(REMOVE" in (work / "install.cmake").read_text()
    else:
        with pytest.raises(bundle.BundleError):
            bundle.bundle_resources(producer_context)
        assert not (work / "install.cmake").exists()


@pytest.mark.parametrize("status", ["completed", "filtered"])
@pytest.mark.parametrize("soc", ["ascend910b", "ascend950"])
def test_cli_accepts_custom_output_path(bundle_request, tmp_path, producer_context, status, soc):
    work = tmp_path / "bundle"
    task = work / "input" / soc / "Add"
    manifest = _unit(task / "variant" / ("a" * 64), "a" * 64)
    resources = [(manifest.parent, str(_source(bundle_request)))] if status == "completed" else []
    _receipt(task, status, resources)
    output = work / "op_jit/libopjit_math.so"
    exporter = Path(bundle_request.exporter)
    with exporter.open("a") as script:
        script.write("out.with_suffix('.jobs').write_text(args[args.index('--jobs')+1])\n")
    command = [sys.executable, bundle.__file__]
    options = {
        "source-root": producer_context.source_root,
        "copied-source-root": producer_context.copied_source_root,
        "work-dir": work,
        "output": output,
        "jobs": 16,
        "exporter": exporter,
        "cxx": "c++",
        "make": "make",
    }
    for name, value in options.items():
        command.extend(["--" + name, str(value)])
    result = subprocess.run(command, text=True, capture_output=True)
    assert result.returncode == 0, result.stdout + result.stderr
    script = (work / "install.cmake").read_text()
    assert not (work / "op_jit/libcust_opjit.so").exists()
    if status == "completed":
        assert output.read_bytes().startswith(b"\x7fELF")
        assert f'FILES "{output}"' in script
        assert output.with_suffix(".jobs").read_text() == "16"
    else:
        assert not output.exists()
        assert 'file(REMOVE "$ENV{DESTDIR}${spec_destination}/libopjit_math.so")' in script


def test_passes_sorted_duplicate_ids_to_exporter_and_preserves_input(bundle_request):
    root = Path(bundle_request.input_dir[0])
    original = (root / "910b/add_manifest.json").read_bytes()
    _unit(root / "950", "a" * 64)
    _unit(root / "other", "b" * 64)
    bundle_request.build()
    data = _published(bundle_request)
    assert [m["resource_id"] for m in data] == ["a" * 64, "a" * 64, "b" * 64]
    assert data[0]["source_file"] == "op_impl/dynamic/add.cpp"
    assert data[0]["options"]["common_compile"] == ["-I${source_file_path}"]
    assert (root / "910b/add_manifest.json").read_bytes() == original


def test_duplicate_id_order_is_preserved_past_ten_candidates(bundle_request):
    root = Path(bundle_request.input_dir[0])
    bundle_request.input_dir = []
    for index in range(11):
        candidate = root / f"candidate_{index:02d}"
        resource_id = str(index) * 64 if index < 2 else "a" * 64
        manifest_path = _unit(candidate, resource_id)
        manifest = json.loads(manifest_path.read_text())
        manifest["options"]["common_compile"].append(f"-DREVIEW_CANDIDATE={index}")
        manifest_path.write_text(json.dumps(manifest))
        bundle_request.input_dir.append(str(candidate))
        bundle_request.source_bindings[str(candidate)] = bundle_request.source_bindings[str(root)]

    bundle_request.build()

    published = _published(bundle_request)
    duplicate = next(manifest for manifest in published if manifest["resource_id"] == "a" * 64)
    assert "-DREVIEW_CANDIDATE=2" in duplicate["options"]["common_compile"]


def test_bundle_preserves_include_options(bundle_request):
    root = _source(bundle_request).parent
    path = Path(bundle_request.input_dir[0]) / "910b/add_manifest.json"
    manifest = json.loads(path.read_text())
    manifest["options"]["common_compile"] = [
        "-I",
        str(root),
        "-isystem" + str(root / "nested/include"),
        "-iquote",
        str(root / "not_created"),
        "-idirafter" + str(root),
        "-I/untouched",
    ]
    path.write_text(json.dumps(manifest))
    bundle_request.build()
    assert _published(bundle_request)[0]["options"] == manifest["options"]


def test_exporter_failure_preserves_output_and_cleans_bundle_dir(bundle_request):
    bundle_request.build()
    before = Path(bundle_request.output).read_bytes()
    Path(bundle_request.exporter).write_text("#!/bin/sh\necho failed\nexit 1\n")
    with pytest.raises(bundle.BundleError, match="exporter"):
        bundle_request.build()
    assert Path(bundle_request.output).read_bytes() == before
    assert not list(Path(bundle_request.work_dir).glob(".bundle-*"))


@pytest.mark.parametrize("empty_only", [False, True])
def test_empty_resource_directories_are_skipped(bundle_request, tmp_path, caplog, empty_only):
    empty = tmp_path / "empty"
    empty.mkdir()
    bundle_request.input_dir = [str(empty)] if empty_only else bundle_request.input_dir + [str(empty)]
    output = Path(bundle_request.output)
    if empty_only:
        output.parent.mkdir(parents=True)
        output.write_bytes(b"stale")
        bundle_request.exporter = "missing-exporter"
    assert bundle_request.build() is (not empty_only)
    assert "no manifests" in caplog.text
    if empty_only:
        assert not output.exists()
    else:
        assert len(_published(bundle_request)) == 1


@pytest.mark.parametrize("case", ["missing", "resource_escape", "source_escape", "symlink"])
def test_rejects_invalid_inputs(bundle_request, case, tmp_path):
    path = Path(bundle_request.input_dir[0]) / "910b/add_manifest.json"
    manifest = json.loads(path.read_text())
    if case == "missing":
        bundle_request.input_dir.append(str(tmp_path / "missing"))
    elif case == "resource_escape":
        manifest["resource_path"] = "../resources"
    elif case == "source_escape":
        manifest["source_file"] = "../add.cpp"
    elif case == "symlink":
        (path.parent / "resources/link").symlink_to(_source(bundle_request))
    path.write_text(json.dumps(manifest))
    with pytest.raises(bundle.BundleError):
        bundle_request.build()
    assert not Path(bundle_request.output).exists()


@pytest.mark.parametrize("kind", ["file", "directory", "broken", "root", "ancestor"])
def test_resource_walk_rejects_symlinks(tmp_path, kind):
    root = tmp_path / "input"
    nested = root / "nested"
    nested.mkdir(parents=True)
    target = tmp_path / "target"
    if kind in {"file", "directory"}:
        target.mkdir() if kind == "directory" else target.write_bytes(b"resource")
    link = nested / "link"
    if kind in {"root", "ancestor"}:
        link = tmp_path / "linked-input"
        link.symlink_to(root, target_is_directory=True)
        root = link / "nested" if kind == "ancestor" else link
    else:
        link.symlink_to(target, target_is_directory=kind == "directory")
    with pytest.raises(bundle.BundleError, match="symlink is not permitted"):
        list(bundle._files(root))


def test_keep_temp_preserves_exporter_diagnostics(bundle_request):
    bundle_request.build()
    bundle_request.keep_temp = True
    bundle_request.build()
    folders = list(Path(bundle_request.work_dir).glob(".bundle-*"))
    assert len(folders) == 1
    assert (folders[0] / "build.log").is_file()
    assert (folders[0] / "collected").is_dir()


def test_work_directory_cannot_contaminate_manifest_inputs(bundle_request):
    bundle_request.work_dir = str(Path(bundle_request.input_dir[0]) / "work")
    with pytest.raises(bundle.BundleError, match="overlap"):
        bundle_request.build()


@pytest.mark.parametrize("value", ["add.cpp", "/absolute/add.cpp", "op_impl/other.cpp"])
def test_rejects_incomplete_or_mismatched_source_file(bundle_request, value):
    path = Path(bundle_request.input_dir[0]) / "910b/add_manifest.json"
    manifest = json.loads(path.read_text())
    manifest["source_file"] = value
    path.write_text(json.dumps(manifest))
    with pytest.raises(bundle.BundleError, match="source_file|root"):
        bundle_request.build()


def test_publishes_across_filesystems(bundle_request):
    if (
        not Path("/dev/shm").is_dir()
        or Path("/dev/shm").stat().st_dev == Path(bundle_request.work_dir).parent.stat().st_dev
    ):
        pytest.skip("requires writable separate /dev/shm filesystem")
    with tempfile.TemporaryDirectory(prefix="kernel-spec-stage2-", dir="/dev/shm") as output_dir:
        bundle_request.output = str(Path(output_dir) / "libcust_opjit.so")
        bundle_request.build()
        assert _published(bundle_request)[0]["source_file"] == "op_impl/dynamic/add.cpp"


def test_exporter_writes_final_output_directly(bundle_request, tmp_path):
    output_record = tmp_path / "exporter-output.txt"
    exporter = tmp_path / "direct-exporter"
    exporter.write_text(
        "#!/usr/bin/env python3\n"
        "import json, pathlib, sys\n"
        "args=sys.argv[1:]\n"
        "output=pathlib.Path(args[args.index('--output') + 1])\n"
        f"pathlib.Path({str(output_record)!r}).write_text(str(output))\n"
        "output.write_bytes(b'\\x7fELF' + json.dumps([]).encode())\n"
    )
    exporter.chmod(0o755)
    bundle_request.exporter = str(exporter)
    bundle_request.build()
    assert Path(output_record.read_text()) == Path(bundle_request.output)


def test_preserves_empty_include_directories_in_resource_copy(bundle_request):
    path = Path(bundle_request.input_dir[0]) / "910b/add_manifest.json"
    (path.parent / "resources/empty_include").mkdir()
    manifest = json.loads(path.read_text())
    manifest["options"]["common_compile"].append("-I${resource}/resources/empty_include")
    path.write_text(json.dumps(manifest))
    bundle_request.keep_temp = True
    bundle_request.build()
    bundle_dir = next(Path(bundle_request.work_dir).glob(".bundle-*"))
    assert (bundle_dir / "collected" / "00000000" / "resources/empty_include").is_dir()


def test_resource_staging_across_filesystems(bundle_request, tmp_path):
    shared = Path("/dev/shm")
    if not shared.is_dir() or shared.stat().st_dev == tmp_path.stat().st_dev:
        pytest.skip("requires two writable filesystems")
    units = bundle_request._collect()
    with tempfile.TemporaryDirectory(dir=shared) as temporary:
        staged = bundle_request._stage_resource_units(units, Path(temporary))
        copied = staged / "00000000/resources/wrapper.cpp"
        original = units[0][1].resource_root / "wrapper.cpp"
        assert copied.read_bytes() == original.read_bytes()
        assert copied.stat().st_dev != original.stat().st_dev


@pytest.mark.skipif(not os.environ.get("ASCEND_TEST_COMPILE_EXPORTER"), reason="requires built asc_compile_exporter")
def test_real_exporter_builds_loadable_bundle_with_large_resource(bundle_request):
    bundle_request.exporter = os.environ["ASCEND_TEST_COMPILE_EXPORTER"]
    large = Path(bundle_request.input_dir[0]) / "910b/resources/large.h"
    payload = bytes(range(256)) * 4096 + b"\0"
    large.write_bytes(payload)
    bundle_request.build()

    library, exported = _load_bundle(bundle_request.output)
    assert exported.header.magic == 0x41435253
    assert exported.header.version == 1
    assert exported.count == 1
    manifest = exported.manifests[0]
    data = json.loads(ctypes.string_at(manifest.json.data, manifest.json.size))
    assert data["source_file"] == "op_impl/dynamic/add.cpp"
    assert data["options"]["common_compile"] == ["-I${source_file_path}"]
    resources = {ctypes.string_at(f.path.data, f.path.size).decode(): f for f in manifest.files[: manifest.count]}
    assert resources["resources/large.h"].size == 1024 * 1024 + 1
    assert ctypes.string_at(resources["resources/large.h"].data, len(payload)) == payload


@pytest.mark.skipif(not os.environ.get("ASCEND_TEST_COMPILE_EXPORTER"), reason="requires built asc_compile_exporter")
@pytest.mark.parametrize(
    "difference", ["equivalent", "manifest", "resource", "empty_directory", "empty_file", "source", "installed_path"]
)
def test_real_exporter_keeps_first_duplicate_id(bundle_request, tmp_path, difference):
    bundle_request.exporter = os.environ["ASCEND_TEST_COMPILE_EXPORTER"]
    bundle_request.build()
    published = Path(bundle_request.output).read_bytes()
    path = _unit(Path(bundle_request.input_dir[0]) / "duplicate", "a" * 64)
    bundle_request.build()
    if difference == "manifest":
        manifest = json.loads(path.read_text())
        manifest["soc_version"] = "Ascend950"
        path.write_text(json.dumps(manifest))
    elif difference == "resource":
        (path.parent / "resources/wrapper.cpp").write_text("different wrapper")
    elif difference == "empty_directory":
        (path.parent / "resources/include").mkdir()
    elif difference == "empty_file":
        (path.parent / "resources/empty.h").write_text("")
    elif difference in {"source", "installed_path"}:
        other = tmp_path / "other_source/add.cpp"
        other.parent.mkdir()
        other.write_text("different source" if difference == "source" else "void add() {}\n")
        if difference == "installed_path":
            manifest = json.loads(path.read_text())
            manifest["source_file"] = "other_layout/add.cpp"
            path.write_text(json.dumps(manifest))
        root = bundle_request.input_dir[0]
        bundle_request.input_dir = [str(Path(root) / "910b"), str(path.parent)]
        bundle_request.source_bindings = {
            bundle_request.input_dir[0]: bundle_request.source_bindings[root],
            str(path.parent): str(other),
        }
    bundle_request.build()
    assert Path(bundle_request.output).read_bytes() == published
    library, exported = _load_bundle(bundle_request.output)
    assert exported.count == 1
    manifest = exported.manifests[0]
    assert (
        json.loads(ctypes.string_at(manifest.json.data, manifest.json.size))["source_file"] == "op_impl/dynamic/add.cpp"
    )
    if difference != "equivalent":
        return
    manifest = json.loads(path.read_text())
    path.write_text(json.dumps(dict(reversed(list(manifest.items()))), indent=4))
    bundle_request.build()

    library, exported = _load_bundle(bundle_request.output)
    assert exported.count == 1


def test_requires_producer_source_binding(bundle_request):
    bundle_request.source_bindings.clear()
    with pytest.raises(bundle.BundleError, match="missing producer source"):
        bundle_request.build()


def test_preserves_shared_include_outside_kernel_root(bundle_request, tmp_path):
    shared = tmp_path / "shared"
    shared.mkdir()
    path = Path(bundle_request.input_dir[0]) / "910b/add_manifest.json"
    manifest = json.loads(path.read_text())
    manifest["options"]["common_compile"] = ["-I" + str(shared)]
    path.write_text(json.dumps(manifest))
    bundle_request.build()
    assert _published(bundle_request)[0]["options"]["common_compile"] == manifest["options"]["common_compile"]


@pytest.mark.parametrize("missing", [False, "manifest", "directory"])
def test_native_result_requires_every_same_name_resource(bundle_request, tmp_path, producer_context, missing):
    source = _source(bundle_request)
    directory = tmp_path / "native/input/ascend910b/Add/variant"
    resources = []
    for identity in ("a" * 64, "b" * 64):
        _unit(directory / "same_kernel" / identity, identity)
        resources.append((directory / "same_kernel" / identity, source))
    if missing == "directory":
        shutil.rmtree(directory / "same_kernel" / ("b" * 64))
    elif missing == "manifest":
        (directory / "same_kernel" / ("b" * 64) / "add_manifest.json").unlink()
    _receipt(directory, "completed", resources)
    if missing:
        with pytest.raises(bundle.BundleError, match="resource is missing"):
            bundle._producer_resources(producer_context, tmp_path / "native/input")
    else:
        inputs, bindings = bundle._producer_resources(producer_context, tmp_path / "native/input")
        assert len(inputs) == 2
        assert set(bindings.values()) == {str(source)}


def test_native_result_binds_actual_sources(bundle_request, tmp_path, producer_context):
    source = _source(bundle_request)
    other = source.parent / "other/add.cpp"
    directory = tmp_path / "native/input/ascend910b/Add/variant"
    first = directory / "same_kernel" / ("a" * 64)
    _unit(first, "a" * 64, "op_impl/dynamic/add.cpp")
    second = directory / "same_kernel" / ("b" * 64)
    other.parent.mkdir()
    other.write_text("void second() {}")
    _unit(second, "b" * 64, "op_impl/dynamic/other/add.cpp")
    _receipt(directory, "completed", [(first, source), (second, other)])
    inputs, bindings = bundle._producer_resources(producer_context, tmp_path / "native/input")
    first_manifest = str(first / "add_manifest.json")
    second_manifest = str(second / "add_manifest.json")
    assert inputs == [first_manifest, second_manifest]
    assert bindings == {first_manifest: str(source), second_manifest: str(other)}
    bundle_request.input_dir = inputs
    bundle_request.source_bindings = bindings
    bundle_request.build()
    assert {manifest["source_file"] for manifest in _published(bundle_request)} == {
        "op_impl/dynamic/add.cpp",
        "op_impl/dynamic/other/add.cpp",
    }


@pytest.mark.parametrize("other_pending", [False, True])
def test_skip_failed_group_ignores_its_pending_siblings_only(tmp_path, producer_context, other_pending):
    directory = tmp_path / "input"
    for op, variant, status in [("Add", "first", "pending"), ("Add", "second", "failed")]:
        _receipt(directory / "ascend910b" / op / variant, status)
    if other_pending:
        _receipt(directory / "ascend910b/Mul/first", "pending")
    producer_context.allow_failed = True
    if other_pending:
        with pytest.raises(bundle.BundleError, match="pending"):
            bundle._producer_resources(producer_context, directory)
    else:
        assert bundle._producer_resources(producer_context, directory) == ([], {})


def test_missing_input_preserves_previous_bundle(tmp_path, producer_context):
    producer_context.work_dir = tmp_path / "bundle"
    output = producer_context.work_dir / "op_jit/libcust_opjit.so"
    output.parent.mkdir(parents=True)
    output.write_bytes(b"previous")
    install = producer_context.work_dir / "install.cmake"
    install.touch()
    with pytest.raises(bundle.BundleError, match="input directory is missing"):
        bundle.bundle_resources(producer_context)
    assert output.read_bytes() == b"previous"
    assert not install.exists()


@pytest.mark.skipif(not os.environ.get("ASCEND_TEST_COMPILE_EXPORTER"), reason="requires built asc_compile_exporter")
@pytest.mark.parametrize(
    "package_path", [None, "packages/vendors/acme/my_kernel", "opp/built-in/impl", "custom/my_kernel"]
)
def test_package_path_preserves_source_and_resolves_manifest(tmp_path, bundle_request, package_path):
    package_arg = f'PACKAGE_PATH "{package_path}"' if package_path else ""
    source = _source(bundle_request)
    build = tmp_path / "build"
    prefix = tmp_path / "installed"
    task = tmp_path / "producer/ascend910b/Add/variant"
    package_path = package_path or "packages/vendors/acme/op_impl/ai_core/tbe/acme_impl/dynamic"
    relative = package_path.removeprefix("packages/vendors/acme/").removeprefix("opp/built-in/")
    manifest = _unit(task / "add" / ("a" * 64), "a" * 64, f"{relative}/{source.name}")
    _receipt(task, "completed", [(manifest.parent, source)])
    modules = Path(bundle.__file__).parents[1]
    (tmp_path / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.16)
project(custom_path CXX)
include("{modules}/func.cmake")
set(ASCEND_PYTHON_EXECUTABLE "{sys.executable}")
set(ASCENDC_KERNEL_SPEC_EXPORTER "{os.environ["ASCEND_TEST_COMPILE_EXPORTER"]}")
set(ASCEND_COMPUTE_UNIT "")
set(ASCEND_SKIP_FAILED_COMPUTE_UNIT OFF)
set_property(GLOBAL PROPERTY _ASC_PKG_demo_TYPE RUN)
set_property(GLOBAL PROPERTY _ASC_PKG_demo_VENDOR_NAME acme)
set_property(GLOBAL PROPERTY _ASC_PKG_demo_KERNEL_SPEC_MODE Normal)
set_property(GLOBAL PROPERTY _ASC_PKG_demo_KERNEL_SPEC_BUILD_DIR "{build}/jit")
set_property(GLOBAL PROPERTY _ASC_PKG_demo_CODE_GEN_DIRS "{build}/autogen")
foreach(flag IN ITEMS ENABLE_CPACK ENABLE_SOURCE_PACKAGE ENABLE_BINARY_PACKAGE)
  set_property(GLOBAL PROPERTY _ASC_PKG_demo_${{flag}} ON)
endforeach()
set_property(GLOBAL PROPERTY ASCENDC_KERNEL_TARGET kernel)
set_property(GLOBAL PROPERTY _ASC_TGT_KERNEL_kernel_SRC_BASE "{source.parent}")
set_property(GLOBAL PROPERTY _ASC_TGT_KERNEL_kernel_BINARY_DIR "{build}/kernel")
file(WRITE "{build}/kernel/tbe/op_info_cfg/ai_core/npu_supported_ops.json" "{{}}")
add_custom_target(kernel_copy_kernel_srcs
  COMMAND ${{CMAKE_COMMAND}} -E copy_directory "{source.parent}" "{build}/kernel/binary/dynamic"
  COMMAND ${{CMAKE_COMMAND}} -E copy_directory "{tmp_path}/producer" "{build}/jit/input")
npu_op_package_add(demo LIBRARY kernel {package_arg})
add_dependencies(kernel_copy_kernel_srcs demo_kernel_spec_prepare)
''')
    configure = subprocess.run(["cmake", "-S", tmp_path, "-B", build], capture_output=True, text=True)
    if package_path == "custom/my_kernel":
        assert configure.returncode != 0
        assert "KERNEL_SPEC_MODE requires PACKAGE_PATH" in configure.stderr
        return
    configure.check_returncode()
    subprocess.run(["cmake", "--build", build, "--target", "binary"], check=True)
    subprocess.run(["cmake", "--install", build, "--prefix", prefix], check=True)
    assert (prefix / package_path / source.name).read_bytes() == source.read_bytes()
    if package_path.startswith("opp/built-in/"):
        root = prefix / "opp/built-in"
        resource = next(root.glob("op_impl/ai_core/tbe/op_jit/lib/linux/*/libopjit_demo.so"))
    else:
        root = prefix / "packages/vendors/acme"
        resource = root / "op_impl/ai_core/tbe/op_jit/libcust_opjit.so"
    library, exported = _load_bundle(resource)
    data = exported.manifests[0].json
    installed = root / json.loads(ctypes.string_at(data.data, data.size))["source_file"]
    assert installed.read_bytes() == source.read_bytes()
    assert installed == prefix / package_path / source.name
    assert not (root / "op_impl/ai_core/tbe/op_jit/src").exists()
