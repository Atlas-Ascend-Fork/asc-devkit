# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Bound Python-level side effects during an offline rendering command."""

from contextlib import contextmanager
from contextvars import ContextVar
import json
import os
from pathlib import Path
import sys

_active = ContextVar("offline_report", default=None)
_installed = False


def _audit(event, args):
    state = _active.get()
    if state is None:
        return
    root, writes, blocked = state
    if event == "open":
        path, _, flags = args
        if isinstance(path, int):
            return
        if not flags & (os.O_WRONLY | os.O_RDWR | os.O_CREAT | os.O_TRUNC | os.O_APPEND):
            if not os.fsdecode(path).startswith(("/dev/davinci", "/dev/devmm", "/dev/hisi_hdc")):
                return
        else:
            target = Path(os.fsdecode(path)).resolve()
            if target.is_relative_to(root):
                writes.add(target.relative_to(root).as_posix())
                return
    elif event in {"os.mkdir", "os.rename"}:
        paths = args[:2] if event == "os.rename" else args[:1]
        if all(Path(os.fsdecode(p)).resolve().is_relative_to(root) for p in paths):
            return
    elif event not in {
        "subprocess.Popen",
        "os.system",
        "os.posix_spawn",
        "os.spawn",
        "os.exec",
        "os.fork",
        "os.remove",
        "os.rmdir",
        "os.symlink",
        "os.link",
        "os.chmod",
        "os.truncate",
        "os.utime",
        "socket.connect",
    }:
        return
    blocked.append(event)
    raise PermissionError(f"offline rendering blocked {event}")


@contextmanager
def offline_report(source, destination):
    global _installed
    archive, root = Path(source).resolve(), Path(destination).resolve()
    if archive.is_relative_to(root) or root.is_relative_to(archive):
        raise ValueError("offline --input and --output must be disjoint")
    if not (archive / "collection_manifest.json").is_file():
        raise ValueError("collection_manifest.json missing from --input")
    root.mkdir(parents=True, exist_ok=True)
    if any(root.iterdir()):
        raise ValueError("offline --output must be a new or empty directory")
    if not _installed:
        sys.addaudithook(_audit)
        _installed = True
    writes, blocked = set(), []
    token = _active.set((root, writes, blocked))
    try:
        yield
        if blocked:
            raise PermissionError("offline rendering attempted forbidden operations")
    finally:
        try:
            receipt = {"mode": "visualize", "writes": sorted(writes), "blocked": blocked}
            (root / "offline_execution.json").write_text(json.dumps(receipt, indent=2), encoding="utf-8")
        finally:
            _active.reset(token)
