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

"""Generate and validate the agent reading surface for standalone CMake ASC samples."""

from __future__ import annotations

import argparse
import ast
import hashlib
import json
from pathlib import Path
import re
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
SCHEMA = "capi-samples-agent-index/1"
PATTERNS = {
    "chunked-recurrence",
    "online-softmax",
    "state-passing",
    "state-pool",
    "conv1d",
    "gating",
    "rmsnorm",
    "rope",
    "quantization",
    "paged-kv",
    "block-sparse",
    "sparse-attention",
    "kv-cache",
    "projection",
    "decode",
    "prefill",
    "context-parallel",
    "replay",
    "snapshot",
    "masking",
}
REQUIRED_CARD_SECTIONS = (
    "何时使用 / 何时不要使用",
    "数据流与并行",
    "ABI 与 profile",
    "关键 API 与阅读入口",
    "正确性、构建与验证",
    "限制与相似对比",
    "建议阅读顺序",
)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


def dump(value) -> str:
    return json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2) + "\n"


def samples(root: Path):
    return sorted(p for p in root.iterdir() if p.is_dir() and (p / "sample.json").is_file())


def rel(root: Path, path: Path) -> str:
    return path.relative_to(root).as_posix()


def source_files(sample: Path):
    names = {"sample.json", "build-spec.json", "README.md", "CMakeLists.txt", "sample_runner.h"}
    files = [sample / n for n in names if (sample / n).is_file()]
    for path in sample.rglob("*"):
        if not path.is_file():
            continue
        rel_parts = path.relative_to(sample).parts
        if "__pycache__" in rel_parts or (rel_parts and rel_parts[0] == "build"):
            continue
        if path.name not in names and path.name not in {"SAMPLE_CARD.md", "outline.json"}:
            files.append(path)
    return sorted(files)


def validate_meta(root: Path, sample: Path, meta: dict, all_ids: set[str]):
    errors = []
    if meta.get("schema") != "capi-sample/1" or meta.get("id") != sample.name:
        errors.append("invalid sample schema or id")
    retrieval = meta.get("retrieval")
    if not isinstance(retrieval, dict):
        errors.append("missing retrieval")
        return errors
    patterns = retrieval.get("patterns")
    if not isinstance(retrieval.get("golden_entry"), str) or not retrieval["golden_entry"]:
        errors.append("missing golden_entry")
    if not isinstance(patterns, list) or any(p not in PATTERNS for p in patterns):
        errors.append("unknown pattern")
    for key in ("similar_to", "contrast_with"):
        values = retrieval.get(key, [])
        if not isinstance(values, list) or any(v not in all_ids or v == meta.get("id") for v in values):
            errors.append("broken relation")
    order = retrieval.get("read_order")
    if not isinstance(order, list) or not 3 <= len(order) <= 6:
        errors.append("invalid read_order")
    else:
        for item in order:
            if (
                not isinstance(item, str)
                or item.startswith("/")
                or ".." in Path(item).parts
                or not (sample / item).is_file()
            ):
                errors.append("read_order path missing")
    if len(str(meta.get("description", ""))) > 200 or len(str(retrieval.get("best_for", ""))) > 120:
        errors.append("description or best_for too long")
    card = sample / "SAMPLE_CARD.md"
    if not card.is_file():
        errors.append("card_missing")
    else:
        text = card.read_text(encoding="utf-8")
        if not text.startswith(f"# {meta.get('title')} ({meta.get('id')})"):
            errors.append("card_invalid")
        if len(text.splitlines()) > 80 or any(f"## {section}" not in text for section in REQUIRED_CARD_SECTIONS):
            errors.append("card_invalid")
        for link in re.findall(r"`([^`]+)`", text):
            if ":" in link:
                link = link.split(":", 1)[0]
            if link == "outline.json" or " " in link:
                continue
            if link == "case_io.py":
                if not (root / "case_io.py").is_file():
                    errors.append("card_link_missing:case_io.py")
                continue
            if link.endswith((".py", ".json", ".md", ".sh", ".h", ".txt")) and not (sample / link).is_file():
                errors.append(f"card_link_missing:{link}")
    return errors


FILE_ROLES = {
    "CMakeLists.txt": "CMake ASC 独立可执行构建配置",
    "sample_runner.h": "ACL 初始化、文件 I/O 搬运与参数加载辅助头文件",
    "build-spec.json": "profile 与 kernels/*.asc 源码、构建目标映射",
    "tests/golden.py": "纯 CPU 参考真值计算",
    "tests/validate.py": "精简纯 CPU Host 编排、可执行程序拉起与精度校验",
    "tests/fixtures.json": "合并后的 AICPU 调度元数据与用例数据",
}


def python_entry(path: Path, name: str):
    tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
    nodes = tree.body
    for part in name.split("."):
        node = next(
            (item for item in nodes if isinstance(item, (ast.ClassDef, ast.FunctionDef)) and item.name == part), None
        )
        if node is None:
            raise ValueError(f"entry_missing: {path}: {name}")
        nodes = node.body
    if not isinstance(node, ast.FunctionDef):
        raise ValueError(f"expected_function: {path}: {name}")
    return {name: node.lineno}


def kernel_entries(path: Path):
    definitions = {}
    launches = []
    with path.open(encoding="utf-8") as stream:
        for number, line in enumerate(stream, 1):
            if "__global__" in line:
                match = re.search(r"\b__global__\s+__aicore__\s+void\s+(\w+)\s*\(", line)
                if match:
                    definitions[match[1]] = number
            if "<<<" in line:
                match = re.match(r"\s*(\w+)\s*<<<", line)
                if match:
                    launches.append((match[1], number))
    if not definitions or definitions.keys() != {name for name, _ in launches}:
        raise ValueError(f"kernel_entry_mismatch: {path}")
    return [{"symbol": name, "line": definitions[name], "launch": number} for name, number in launches]


def outline(sample: Path, meta: dict):
    files = {}
    for name, role in FILE_ROLES.items():
        path = sample / name
        if not path.is_file():
            if name in {"CMakeLists.txt", "sample_runner.h", "tests/golden.py", "tests/validate.py"}:
                raise ValueError(f"file_missing: {path}")
            continue
        item = {"role": role}
        if name == "tests/golden.py":
            item["entries"] = python_entry(path, meta["retrieval"]["golden_entry"])
        elif name == "tests/validate.py":
            entries = {}
            entries.update(python_entry(path, sample.name))
            entries.update(python_entry(path, "main"))
            item["entries"] = entries
        files[name] = item
    kernels = {}
    spec = json.loads((sample / "build-spec.json").read_text(encoding="utf-8"))
    for profile in spec["profiles"]:
        source = profile["source"]
        if (
            source.startswith("/")
            or ".." in Path(source).parts
            or not source.startswith("kernels/")
            or not source.endswith(".asc")
        ):
            raise ValueError(f"invalid_kernel_path: {source}")
        kernels[profile["profile"]] = {"path": source, "entries": kernel_entries(sample / source)}
    paths = set(files) | {item["path"] for item in kernels.values()} | {"sample.json"}
    manifest = {name: sha256(sample / name) for name in paths}
    return {
        "schema": "capi-sample-outline/2",
        "sample": sample.name,
        "fingerprint": "sha256:" + hashlib.sha256(dump(manifest).encode()).hexdigest(),
        "files": files,
        "kernels": kernels,
    }


def generated(root: Path):
    docs = {}
    all_ids = {p.name for p in samples(root)}
    errors = []
    for sample in samples(root):
        meta = json.loads((sample / "sample.json").read_text(encoding="utf-8"))
        errors.extend(f"{sample.name}: {error}" for error in validate_meta(root, sample, meta, all_ids))
        docs[sample.name] = meta
    if errors:
        raise ValueError("; ".join(errors))
    outlines = {sid: outline(root / sid, docs[sid]) for sid in docs}
    cards = {sid: sha256(root / sid / "SAMPLE_CARD.md") for sid in docs}
    families = {}
    for sid, meta in docs.items():
        retrieval = meta["retrieval"]
        record = {
            "id": sid,
            "title": meta["title"],
            "description": meta["description"],
            "aliases": meta.get("aliases", []),
            "patterns": retrieval["patterns"],
            "tags": meta.get("tags", []),
            "dtypes": meta.get("dtypes", []),
            "profiles": len(
                json.loads((root / sid / "build-spec.json").read_text(encoding="utf-8")).get("profiles", [])
            ),
            "best_for": retrieval["best_for"],
            "card": f"{sid}/SAMPLE_CARD.md",
            "card_sha256": "sha256:" + cards[sid],
            "similar_to": retrieval.get("similar_to", []),
            "contrast_with": retrieval.get("contrast_with", []),
        }
        families.setdefault(meta["family"], []).append(record)
    source_manifest = {}
    for sample in samples(root):
        for p in source_files(sample):
            source_manifest[rel(root, p)] = sha256(p)
    if (root / "case_io.py").is_file():
        source_manifest["case_io.py"] = sha256(root / "case_io.py")
    source_fp = "sha256:" + hashlib.sha256(dump(source_manifest).encode()).hexdigest()
    family_data = {}
    for family, records in sorted(families.items()):
        family_data[family] = {
            "schema": "capi-samples-agent-family/1",
            "family": family,
            "samples": sorted(records, key=lambda x: x["id"]),
        }
    return docs, outlines, family_data, source_fp


GLOSSARY = (
    """# 样例字段速查

按当前文件或字段名查阅。索引中的路径相对 `samples/`，样例内部路径相对 `samples/<id>/`。

## L0 选择样例族 · index.md 与 index/agent.json

| 字段 | 如何使用 |
| --- | --- |
| `schema` | 文件格式及版本。先确认正在读总索引、family 分片、样例元数据还是源码地图。 |
| `sample_count`、`profile_count` | 样例总数、各样例构建配置数之和。同名 profile 可出现在不同样例中。 |
| `families.<family>` | `family` 是样例族。`count` 是族内样例数，`page` 指向 Markdown 简表，`shard` 指向含完整候选字段的 JSON 分片。 |
| `routes` | `patterns` 按计算模式找样例，`graph` 查相似和对比关系，`apis` 查源码中出现的 API，`traversal` 查阅读顺序，`glossary` 指向本页。 |
"""
    "| `fingerprint`、`source_fingerprint` | 前者标识索引清单，检索记录中的 `index_fingerprint` 取此值。"
    "后者汇总样例源文件与 `case_io.py` 哈希，卡片另用 `card_sha256` 追踪。 |\n"
    """
## L1 筛选候选 · index/families/<family>.json

| 字段 | 如何使用 |
| --- | --- |
| `family`、`samples[]` | 当前样例族及其候选列表。用 `id` 定位样例目录，`title`、`aliases` 用于匹配名称和别名。 |
| `description`、`best_for` | 前者概述算子功能，后者说明适合参考的场景。 |
| `patterns`、`tags` | 前者是 `patterns.md` 使用的受控计算模式，后者是补充检索标签。`apis.md` 命中仅说明某份源码包含该调用，具体 profile 需回查。 |
| `similar_to`、`contrast_with` | `graph.md` 中用于寻找相似实现或对比差异的样例 ID。是否等价需逐场景核对。 |
| `dtypes` | 已登记的数据类型。空列表表示未列出，支持范围需查 `tests/validate.py` 和具体 profile。 |
| `profiles` | 此处为配置数量。具体名称见 `build-spec.json` 的 `profiles[].profile`。 |
| `card`、`card_sha256` | `SAMPLE_CARD.md` 的路径和内容哈希。用后者记录实际参考的卡片版本。 |

## L2 判断适用性 · SAMPLE_CARD.md 与 sample.json

| 字段 | 如何使用 |
| --- | --- |
| `target.products`、`target.architecture` | 样例面向的产品和编译架构。结合任务设备与 SDK 核对。 |
| `limitations` | 已知限制，结合卡片中的适用条件、数据流、并行方式及验证说明决定是否深读。 |
| `retrieval` | `best_for`、`patterns`、`similar_to`、`contrast_with` 在此维护，生成分片时展开到候选记录。 |
| `retrieval.read_order` | 样例建议阅读的文件顺序。按当前问题选择文件。 |
| `retrieval.golden_entry` | `tests/golden.py` 中计算真值的函数或 `类名.方法名`。在 `tests/validate.py` 核对实际传参和比较方式。 |

## L3 定位源码 · outline.json

| 字段 | 如何使用 |
| --- | --- |
| `sample`、`fingerprint` | 样例 ID 和该地图所引用文件及 `sample.json` 的内容指纹。此处的指纹仅覆盖当前样例。 |
| `files.<路径>.role` | 文件职责，用于定位 CMake 配置、运行辅助头文件、纯 CPU 驱动/校验脚本、真值或合并后的 fixture 包。 |
| `files.<路径>.entries` | 函数名到定义行的映射（`tests/validate.py` 同时登记算子入口函数与 `main`）。 |
| `kernels.<profile>.path` | 选定配置的独立 `.asc` 源码路径，对应 `build-spec.json` 中的 `source`。 |
| `kernels.<profile>.entries[]` | `symbol` 是设备函数名，`line` 是定义行，`launch` 是 `<<<>>>` 启动语句行。行号从 1 开始。 |

## 核对构建与运行协议 · build-spec.json、CMakeLists.txt 与 sample_runner.h

"""
    "每个 profile 对应一份独立 `kernels/<profile>.asc`，由 `CMakeLists.txt` 编译为可执行程序，"
    "在 `main()` 中通过 `asc_sample::SampleRunner` 装载参数并以 `<<<blocks, 0, stream>>>` 启动核函数。\n"
    """
| 字段 / 文件 | 如何使用 |
| --- | --- |
| `operator`、`architecture`、`profiles[]` | 算子名称、目标架构（如 `dav-3510`）和 profile 列表。 |
| `profiles[].profile`、`source`、`target` | profile 名称、`kernels/<profile>.asc` 源码路径和 CMake 可执行目标名。 |
"""
    "| `CMakeLists.txt` | 通过 `find_package(ASC REQUIRED)` 与 `add_executable` 注册各 profile 目标，"
    "支持 `-DSAMPLE_PROFILES` 按需筛选与 `-DCMAKE_ASC_RUN_MODE=npu|sim`。 |\n"
    "| `sample_runner.h` | `SampleRunner` 解析 `<case_dir>/case.txt`，通过 ACL 完成设备内存分配、"
    "H2D/D2H 搬运与流同步；参数槽位顺序与 `main()` 中的 `Load*` 调用一一对应。 |\n"
    "| `../case_io.py`、`tests/validate.py`、`tests/fixtures.json` | "
    "顶层 `case_io.py` 负责文件 I/O 组包与子进程拉起；"
    "`tests/validate.py` 包含精简纯 CPU Host 编排（tiling、workspace、多核串联、结构体打包）与精度校验；"
    "需要 AICPU 调度元数据的样例统一打包在 `tests/fixtures.json`。 |\n"
    """
## 命令行返回值 · cli.py

`schema_version` 和 `command` 标识返回格式及命令。先看 `ok`、`status`，失败时查 `error`，成功时读取 `data`。

| 操作 | `data` 中的字段 |
| --- | --- |
| `list` | `count` 是匹配总数，`items` 受 `--limit` 限制。每项的 `card` 是路径，`profiles` 是数量。 |
"""
    "| `show` | `card` 是卡片正文。`--section profiles` 返回名称列表，完整结果的 `profiles` 包含构建记录。"
    "`--section limits` 返回 `limitations`，完整结果用 `limits`。 |\n"
)


def render_index(root: Path, docs, family_data, source_fp):
    index = root / "index"
    index.mkdir(exist_ok=True)
    families = {}
    families_dir = index / "families"
    families_dir.mkdir(exist_ok=True)
    for stale in families_dir.iterdir():
        if stale.is_file() and stale.stem not in family_data:
            stale.unlink()
    for family, data in family_data.items():
        records = data["samples"]
        families[family] = {
            "count": len(records),
            "page": f"index/families/{family}.md",
            "shard": f"index/families/{family}.json",
        }
        (families_dir / f"{family}.json").write_text(dump(data), encoding="utf-8", newline="\n")
        lines = [f"# {family} family", "", "| sample | description | patterns |", "| --- | --- | --- |"]
        lines += [f"| `{r['id']}` | {r['description']} | {', '.join(r['patterns'])} |" for r in records]
        (families_dir / f"{family}.md").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    patterns = {}
    apis = {}
    for sid, meta in docs.items():
        for pattern in meta["retrieval"]["patterns"]:
            patterns.setdefault(pattern, []).append(sid)
        spec = json.loads((root / sid / "build-spec.json").read_text(encoding="utf-8"))
        for profile in spec.get("profiles", []):
            source = root / sid / profile.get("source", "")
            if source.is_file():
                for api in sorted(
                    set(
                        re.findall(
                            r"\b(asc_[A-Za-z0-9_]+)\s*(?:<[^;]*?>)?\s*\(",
                            source.read_text(encoding="utf-8", errors="replace"),
                        )
                    )
                ):
                    apis.setdefault(api, set()).add(sid)
    (index / "patterns.md").write_text(
        "# 计算模式索引\n\n"
        + "\n".join(f"- `{p}`: {', '.join(sorted(v))}" for p, v in sorted(patterns.items()))
        + "\n",
        encoding="utf-8",
        newline="\n",
    )
    (index / "apis.md").write_text(
        "# API 索引\n\n"
        + "\n".join(f"- `{api}`: {', '.join(sorted(ids))}" for api, ids in sorted(apis.items()))
        + "\n",
        encoding="utf-8",
        newline="\n",
    )
    graph = [
        f"- `{sid}` similar_to {', '.join(meta['retrieval'].get('similar_to', [])) or '—'}; "
        f"contrast_with {', '.join(meta['retrieval'].get('contrast_with', [])) or '—'}"
        for sid, meta in sorted(docs.items())
    ]
    (index / "graph.md").write_text("# 样例关系图\n\n" + "\n".join(graph) + "\n", encoding="utf-8", newline="\n")
    (index / "glossary.md").write_text(GLOSSARY, encoding="utf-8", newline="\n")
    (index / "traversal.md").write_text(
        "# Agent 遍历规则\n\n"
        "1. L0 读 `index.md`，确认 family。\n"
        "2. L1 读 family、patterns、graph，最多选 5 个候选。\n"
        "3. L2 读最多 3 个 `SAMPLE_CARD.md`。\n"
        "4. L3 读 1 个主参考和 1 个辅参考的 `outline.json` 与对应入口源码。\n"
        "5. 回到 `tests/validate.py`、`CMakeLists.txt`、`sample_runner.h`、profile 与任务 spec 核对适用性。\n\n"
        "不要先全库 grep，也不要把样例当作算子契约。没有匹配时记录 `no_match` 和缺口。\n",
        encoding="utf-8",
        newline="\n",
    )
    manifest = {
        "schema": SCHEMA,
        "source_fingerprint": source_fp,
        "sample_count": len(docs),
        "profile_count": sum(
            len(json.loads((root / sid / "build-spec.json").read_text(encoding="utf-8")).get("profiles", []))
            for sid in docs
        ),
        "families": families,
        "routes": {name: f"index/{name}.md" for name in ("patterns", "apis", "graph", "glossary", "traversal")},
    }
    manifest["fingerprint"] = "sha256:" + hashlib.sha256(dump(manifest).encode()).hexdigest()
    (index / "agent.json").write_text(dump(manifest), encoding="utf-8", newline="\n")
    lines = [
        "# C API 样例库（Agent 入口）",
        "",
        f"范围：{len(docs)} 个样例 / {manifest['profile_count']} 个 profile。"
        "样例采用 CMake + `.asc` + `<<<>>>` 独立可执行方式组织，仅作参考实现，不是算子契约。",
        "",
        "## 三步使用",
        "",
        "1. 读本页 family 表；",
        "2. 读 family、patterns 或 graph，选 1–3 个候选；",
        "3. 读候选 `SAMPLE_CARD.md`，再按 `outline.json` 定点读源码。",
        "",
        "## Family",
        "",
        "| family | 样例数 | 代表样例 |",
        "| --- | ---: | --- |",
    ]
    lines += [
        f"| {family} | {len(data['samples'])} | {data['samples'][0]['id']} |"
        for family, data in sorted(family_data.items())
    ]
    lines += [
        "",
        "## 其他入口",
        "",
        "- `index/patterns.md`",
        "- `index/apis.md`",
        "- `index/graph.md`",
        "- `index/traversal.md`",
        "- 字段含义或路径不清楚时，按当前文件名或字段名查[字段速查](index/glossary.md)对应小节。",
    ]
    (root / "index.md").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    return manifest


def write_atomic(path: Path, content: str):
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", newline="\n", dir=path.parent, delete=False) as stream:
        stream.write(content)
        temporary = Path(stream.name)
    temporary.replace(path)


def build(root: Path):
    docs, outlines, family_data, source_fp = generated(root)
    for sid, document in outlines.items():
        write_atomic(root / sid / "outline.json", dump(document))
    manifest = render_index(root, docs, family_data, source_fp)
    return {
        "status": "built",
        "sample_count": manifest["sample_count"],
        "profile_count": manifest["profile_count"],
        "fingerprint": manifest["fingerprint"],
    }


def check(root: Path):
    docs, outlines, family_data, source_fp = generated(root)
    agent = root / "index" / "agent.json"
    if not agent.is_file():
        raise ValueError("index_stale: index/agent.json missing")
    current = json.loads(agent.read_text(encoding="utf-8"))
    glossary = root / "index" / "glossary.md"
    if not glossary.is_file() or glossary.read_text(encoding="utf-8") != GLOSSARY:
        raise ValueError("index_stale: index/glossary.md")
    if current.get("source_fingerprint") != source_fp:
        raise ValueError("index_stale: source fingerprint changed")
    if current.get("sample_count") != len(docs) or set(current.get("families", {})) != set(family_data):
        raise ValueError("index_stale: manifest changed")
    for family, data in family_data.items():
        shard = root / "index" / "families" / f"{family}.json"
        page = root / "index" / "families" / f"{family}.md"
        if not shard.is_file() or not page.is_file():
            raise ValueError(f"index_stale: family shard missing: {family}")
        if json.loads(shard.read_text(encoding="utf-8")).get("schema") != "capi-samples-agent-family/1":
            raise ValueError(f"index_stale: family shard invalid: {family}")
    for sid, item in outlines.items():
        path = root / sid / "outline.json"
        if not path.is_file() or json.loads(path.read_text(encoding="utf-8")) != item:
            raise ValueError(f"outline_stale: {sid}")
    return {"status": "fresh", "sample_count": len(docs), "fingerprint": current.get("fingerprint")}


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("build", "check"))
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args(argv)
    try:
        result = build(args.root.resolve()) if args.command == "build" else check(args.root.resolve())
        print(dump(result), end="")
        return 0
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(dump({"status": "error", "message": str(error)}), end="")
        return 1


if __name__ == "__main__":
    sys.exit(main())
