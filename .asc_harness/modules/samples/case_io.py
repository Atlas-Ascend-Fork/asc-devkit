# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Shared pure-CPU file-I/O runner and descriptors for standalone CMake ASC samples.

Serializes CPU tensors (preserving storage aliasing and byte offsets), scalars,
FractalNZ descriptors, and POD structs into a temporary case directory, invokes
the compiled CMake executable, and copies updated device buffers back in-place.
"""

from __future__ import annotations

import base64
import contextvars
import hashlib
import json
import math
import os
import struct
import subprocess
import tempfile
from pathlib import Path

_BUILD_DIR: contextvars.ContextVar[Path | None] = contextvars.ContextVar("asc_sample_build_dir", default=None)


def set_build_dir(path: str | os.PathLike[str] | None) -> None:
    """Override the directory searched for compiled profile executables."""
    _BUILD_DIR.set(None if path is None else Path(path).resolve())


def get_build_dir(sample_root: str | os.PathLike[str]) -> Path:
    """Return the active build directory containing compiled profile executables."""
    override = _BUILD_DIR.get()
    if override is not None:
        return override
    env_dir = os.environ.get("ASC_SAMPLE_BUILD_DIR")
    if env_dir:
        return Path(env_dir).resolve()
    return Path(sample_root).resolve() / "build"


def results_dir(sample_root: str | os.PathLike[str]) -> Path:
    """Return the writable output directory for validation reports and failure dumps."""
    root = Path(sample_root).resolve()
    env_dir = os.environ.get("ASC_SAMPLE_RESULTS_DIR")
    path = Path(env_dir) if env_dir else Path(tempfile.gettempdir()) / "asc-sample-results" / root.name
    path.mkdir(parents=True, exist_ok=True)
    return path


def cube_core_num() -> int:
    """Return the configured AIC (cube) core count for host scheduling (default 32)."""
    return int(os.environ.get("ASC_SAMPLE_CUBE_CORES", "32"))


def vector_core_num() -> int:
    """Return the configured AIV (vector) core count for host scheduling (default 64)."""
    return int(os.environ.get("ASC_SAMPLE_VECTOR_CORES", "64"))


class FractalNZ:
    """CPU physical FRACTAL_NZ tensor paired with its logical 2D/3D shape."""

    def __init__(self, storage, logical_shape, dtype=None):
        self.storage = storage
        self.logical_shape = tuple(logical_shape)
        self.dtype = storage.dtype if dtype is None else dtype
        self.shape = self.logical_shape
        self.device = storage.device
        self.format = 29

    @property
    def ndim(self) -> int:
        return len(self.shape)

    @property
    def layout(self):
        import torch

        return torch.strided

    @property
    def requires_grad(self) -> bool:
        return self.storage.requires_grad

    def stride(self):
        strides = []
        for i in range(self.ndim):
            tail_start = i + 1
            strides.append(math.prod(self.shape[tail_start:]))
        return tuple(strides)

    def is_contiguous(self) -> bool:
        return True

    def numel(self) -> int:
        return math.prod(self.shape)

    def element_size(self) -> int:
        return self.storage.element_size()

    def untyped_storage(self):
        return self.storage.untyped_storage()

    def data_ptr(self) -> int:
        return self.storage.data_ptr()

    def view(self, dtype):
        import torch

        if dtype != torch.uint8:
            raise ValueError("Only uint8 raw byte views are supported on FractalNZ")
        return FractalNZ(self.storage, self.logical_shape, dtype)


class MXScale(FractalNZ):
    """Allocation-root physical E8M0 scale storage (O/16, K/64, 16, 2), logical (K/64, O, 2)."""


def decode_fixture_arrays(arrays_doc: dict[str, dict]) -> dict[str, object]:
    """Decode base64-encoded numpy arrays into CPU torch tensors with SHA256 verification."""
    import numpy as np
    import torch

    decoded = {}
    for name, item in arrays_doc.items():
        raw = base64.b64decode(item["data_base64"], validate=True)
        if hashlib.sha256(raw).hexdigest() != item["sha256"]:
            raise ValueError(f"Fixture bytes changed: {name}")
        arr = np.frombuffer(raw, dtype=np.dtype(item["dtype"])).reshape(item["shape"]).copy()
        decoded[name] = torch.from_numpy(arr)
    return decoded


def load_fixture_group(path: str | os.PathLike[str], group: str = "default") -> list[dict]:
    """Load one fixture group from a consolidated tests/fixtures.json bundle."""
    doc = json.loads(Path(path).read_text(encoding="utf-8"))
    if doc.get("format") != "asc-sample-fixtures-bundle/1":
        raise ValueError(f"Unknown fixture bundle format in {path}")
    return doc["groups"][group]["cases"]


def _resolve_executable(sample_root: Path, profile: str, build_dir: Path | None) -> Path:
    directory = get_build_dir(sample_root) if build_dir is None else Path(build_dir).resolve()
    for candidate in (directory / profile, directory / f"{profile}.exe"):
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(
        f"Executable for profile {profile!r} not found in {directory}. "
        f"Build it first with: cmake -B build && cmake --build build --target {profile}"
    )


def _storage_u8_view(storage):
    import torch

    nbytes = storage.nbytes()
    if nbytes == 0:
        return torch.empty((0,), dtype=torch.uint8)
    return torch.empty((0,), dtype=torch.uint8).set_(storage, 0, (nbytes,), (1,))


def run_profile(
    sample_root: str | os.PathLike[str],
    profile: str,
    *args,
    build_dir: str | os.PathLike[str] | None = None,
    readback: bool = True,
) -> None:
    """Execute a compiled ASC profile binary on CPU tensors via file I/O."""
    import numpy as np
    import torch

    root = Path(sample_root).resolve()
    executable = _resolve_executable(root, profile, Path(build_dir) if build_dir is not None else None)

    storage_to_id: dict[int, int] = {}
    buffers: list[tuple[int, object, int]] = []

    def register_storage(tensor: torch.Tensor) -> tuple[int, int]:
        if tensor.device.type != "cpu":
            raise ValueError(f"Expected CPU tensor for file-I/O launch, got {tensor.device}")
        if tensor.requires_grad:
            raise ValueError("Forward-only detached tensors are required")
        storage = tensor.untyped_storage()
        nbytes = int(storage.nbytes())
        byte_offset = int(tensor.storage_offset()) * int(tensor.element_size())
        if nbytes == 0:
            key = -len(buffers) - 1
            buf_id = len(buffers)
            storage_to_id[key] = buf_id
            buffers.append((buf_id, storage, 0))
            return buf_id, 0
        ptr = int(storage.data_ptr())
        if ptr not in storage_to_id:
            buf_id = len(buffers)
            storage_to_id[ptr] = buf_id
            buffers.append((buf_id, storage, nbytes))
        return storage_to_id[ptr], byte_offset

    with tempfile.TemporaryDirectory(prefix=f"asc_case_{profile}_") as tmp:
        case_dir = Path(tmp)
        arg_lines: list[str] = []

        for idx, value in enumerate(args):
            if isinstance(value, FractalNZ):
                storage_tensor = value.storage
                if not isinstance(storage_tensor, torch.Tensor) or storage_tensor.ndim != 4:
                    raise ValueError(f"Arg {idx}: FractalNZ requires a rank-4 physical storage tensor")
                if not storage_tensor.is_contiguous():
                    raise ValueError(f"Arg {idx}: FractalNZ physical storage must be contiguous")
                buf_id, byte_offset = register_storage(storage_tensor)
                logical_shape = tuple(int(v) for v in value.logical_shape)
                logical_stride = tuple(int(v) for v in value.stride())
                if len(logical_shape) != 2 or len(logical_stride) != 2:
                    raise ValueError(f"Arg {idx}: FractalNZ kernel ABI requires rank-2 logical shape")
                phys_shape = tuple(int(v) for v in storage_tensor.shape)
                phys_stride = tuple(int(v) for v in storage_tensor.stride())
                fields = [buf_id, byte_offset, *logical_shape, *logical_stride, *phys_shape, *phys_stride]
                arg_lines.append("tensor_nz " + " ".join(str(x) for x in fields))
            elif isinstance(value, torch.Tensor):
                if not (1 <= value.ndim <= 5):
                    raise ValueError(f"Arg {idx}: unsupported tensor rank {value.ndim}")
                buf_id, byte_offset = register_storage(value)
                shape = [int(v) for v in value.shape]
                stride = [int(v) for v in value.stride()]
                fields = [value.ndim, buf_id, byte_offset, *shape, *stride]
                arg_lines.append("tensor " + " ".join(str(x) for x in fields))
            elif isinstance(value, bool):
                arg_lines.append(f"int {int(value)}")
            elif isinstance(value, int):
                arg_lines.append(f"int {value}")
            elif isinstance(value, float):
                bits = struct.unpack("<I", struct.pack("<f", float(value)))[0]
                arg_lines.append(f"f32_bits {bits:08x}")
            elif isinstance(value, (bytes, bytearray)) or hasattr(value, "to_bytes"):
                raw = bytes(value) if isinstance(value, (bytes, bytearray)) else bytes(value.to_bytes())
                fname = f"arg_{idx}.bin"
                (case_dir / fname).write_bytes(raw)
                arg_lines.append(f"bytes {len(raw)} {fname}")
            else:
                raise TypeError(f"Arg {idx}: unsupported argument type {type(value).__name__}")

        buf_lines: list[str] = [f"buffers {len(buffers)}"]
        for buf_id, storage, nbytes in buffers:
            if nbytes == 0:
                buf_lines.append(f"buf {buf_id} 0 empty - -")
                continue
            in_name = f"buf_{buf_id}.bin"
            out_name = f"out_{buf_id}.bin" if readback else "-"
            _storage_u8_view(storage).numpy().tofile(str(case_dir / in_name))
            mode = "inout" if readback else "in"
            buf_lines.append(f"buf {buf_id} {nbytes} {mode} {in_name} {out_name}")

        manifest = "\n".join(buf_lines + [f"args {len(arg_lines)}"] + arg_lines) + "\n"
        (case_dir / "case.txt").write_text(manifest, encoding="utf-8")

        subprocess.run([str(executable), str(case_dir)], check=True)

        if readback:
            for buf_id, storage, nbytes in buffers:
                if nbytes == 0:
                    continue
                out_path = case_dir / f"out_{buf_id}.bin"
                data = np.fromfile(str(out_path), dtype=np.uint8)
                if data.size != nbytes:
                    raise RuntimeError(f"Output buffer {buf_id} size mismatch: expected {nbytes}, got {data.size}")
                _storage_u8_view(storage).copy_(torch.from_numpy(data))


class ProfileRunner:
    """Callable handle bound to one compiled profile executable."""

    def __init__(self, sample_root: str | os.PathLike[str], profile: str):
        self.sample_root = Path(sample_root).resolve()
        self.profile = profile

    def __call__(self, *args, readback: bool = True) -> None:
        run_profile(self.sample_root, self.profile, *args, readback=readback)
