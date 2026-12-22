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

"""Skill 自带的只读查询入口：定位硬件事实模型，把查询参数转给它的 query.py。

    python3 scripts/hardware_query.py discover
    python3 scripts/hardware_query.py specs --arch 3510 --component UB --json
    python3 scripts/hardware_query.py sql "SELECT subject, display FROM v_spec LIMIT 5"

模型目录按下面的顺序查找，取第一个同时有 query.py、build_db.py 和 schema.sql 的：
    1. 环境变量 ASC_HARDWARE_HOME（兼容 ASC_HARNESS_HARDWARE_HOME）指定的模型目录
    2. 与本 Skill 同仓的 modules/facts/hardware
    3. 环境变量 ASC_WORKSPACE 指向工作区下的 .asc_harness/resources/facts/hardware
    4. 从当前目录逐级向上，工作区里的 .asc_harness/resources/facts/hardware 或仓内的 .asc_harness/modules/facts/hardware

这个入口只接受查询命令和只读 SQL；构建、校验等维护命令不属于 Skill 能力，会被拒绝。
退出码与 query.py 相同：0 成功，1 查询失败，2 参数错误或使用了不支持的命令，130 被中断；
找不到模型目录时为 1。只用 Python 标准库，兼容 Python 3.10+。
"""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
QUERY_COMMANDS = frozenset(
    {
        "discover",
        "identity",
        "binning",
        "specs",
        "compare",
        "constraints",
        "paths",
        "dtype",
        "queue",
        "features",
        "changes",
        "conflicts",
        "search",
        "evidence",
        "sources",
        "sql",
        "dictionary",
    }
)
MAINTENANCE_COMMANDS = frozenset({"build", "check"})
OPTIONS_WITH_VALUE = frozenset({"--format", "--limit", "--columns", "--width", "--db", "--module-root"})


def candidates():
    explicit = (os.environ.get("ASC_HARDWARE_HOME") or os.environ.get("ASC_HARNESS_HARDWARE_HOME") or "").strip()
    if explicit:
        yield Path(explicit).expanduser()
    yield HERE.parents[3] / "facts" / "hardware"  # <仓库>/.asc_harness/modules/skills/query/<skill>/scripts
    workspace = os.environ.get("ASC_WORKSPACE", "").strip()
    if workspace:
        yield Path(workspace).expanduser() / ".asc_harness" / "resources" / "facts" / "hardware"
    folder = Path.cwd()
    for _ in range(12):
        yield folder / ".asc_harness" / "resources" / "facts" / "hardware"
        yield folder / ".asc_harness" / "modules" / "facts" / "hardware"
        if folder == folder.parent:
            break
        folder = folder.parent


def locate() -> Path | None:
    for folder in candidates():
        if (folder / "query.py").is_file() and (folder / "build_db.py").is_file() and (folder / "schema.sql").is_file():
            return folder.resolve()
    return None


def command_of(argv: list[str]) -> str | None:
    """取 argv 里的子命令；跳过 query.py 的公共选项及其取值。"""
    skip = False
    for argument in argv:
        if skip:
            skip = False
            continue
        if argument in OPTIONS_WITH_VALUE:
            skip = True
            continue
        if argument.startswith("-"):
            continue
        return argument
    return None


def main(argv: list[str] | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv == ["--module-root"]:
        module = locate()
        if module is None:
            print(
                "hardware_query: 没有找到硬件事实模型目录（应有 query.py、build_db.py 与 schema.sql）。",
                file=sys.stderr,
            )
            return 1
        print(module)
        return 0
    command = command_of(argv)
    if command in MAINTENANCE_COMMANDS or any(
        argument == "--verify-root" or argument.startswith("--verify-root=") for argument in argv
    ):
        print(
            f"hardware_query: 该 Skill 只用于查询硬件事实，不允许执行维护或检查操作：{command or '--verify-root'}",
            file=sys.stderr,
        )
        return 2
    module = locate()
    if module is None:
        print("hardware_query: 没有找到硬件事实模型目录（应有 query.py、build_db.py 与 schema.sql）。", file=sys.stderr)
        return 1
    result = subprocess.run([sys.executable, "-B", "-X", "utf8", str(module / "query.py"), *argv])
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
