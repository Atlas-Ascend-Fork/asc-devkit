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

"""Generate and validate the progressive-disclosure agent reading surface for C API samples."""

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
FAMILY_SCHEMA = "capi-samples-agent-family/1"
SAMPLE_SCHEMA = "capi-sample/1"
OUTLINE_SCHEMA = "capi-sample-outline/2"

# Reading-surface budgets (enforced by `build.py check` per SAMPLE_AUTHORING_RULES.md).
MAX_INDEX_MD_LINES = 60
MAX_AGENT_JSON_BYTES = 16 * 1024
MAX_FAMILY_SHARD_BYTES = 32 * 1024
MAX_APIS_MD_LINES = 200
MAX_APIS_MD_BYTES = 40 * 1024
MAX_CARD_LINES = 80
COMMON_API_MIN_SAMPLES = 25

# Controlled coarse-grained operator families (L0 -> L1 grouping).
FAMILIES: dict[str, dict[str, str]] = {
    "matmul": {"rep": "matmul", "summary": "稠密、批量、融合、StreamK 与分组矩阵乘（AIC / MIX）"},
    "quant_matmul": {"rep": "quant_matmul", "summary": "MXFP8/MXFP4/W4A8/双层量化矩阵乘及路由归约"},
    "flash_attention": {"rep": "flash_attn", "summary": "标准及 FP8/HiF8/MXFP8 全量化 FlashAttention 与融合 RoPE"},
    "mla_sparse_attention": {"rep": "sparse_flash_mla", "summary": "FlashMLA、块稀疏/混合量化 MLA 与 Mega 融合注意力"},
    "indexer": {"rep": "quant_lightning_indexer", "summary": "Lightning/Sparse/QSA/STEM/Mega 稀疏索引打分与重索引"},
    "prologue_epilogue": {"rep": "mla_prolog_v4", "summary": "MLA/Attn/Indexer 前后处理投影、RoPE、KV 缓存与压缩"},
    "kda": {"rep": "flash_kda", "summary": "KDA 递推 prefill/decode、上下文并行、状态池与回放"},
    "metadata_scheduling": {
        "rep": "sparse_flash_mla_metadata",
        "summary": "AICPU 下沉单 AIV/SIMD 纯整数核间负载均衡调度元数据",
    },
    "vector_indexing": {"rep": "engram_gate", "summary": "逐元素、门控、RMSNorm、动态量化与离散 Gather/Scatter"},
    "collective_comm": {"rep": "moonep", "summary": "MoE 专家并行多卡单边通信原语（HCCL + AIV-Comm UbMem）"},
}

# Controlled computation/dataflow patterns (rendered with definitions in index/patterns.md).
PATTERNS: dict[str, str] = {
    "atomic": "并发写入冲突控制与硬件原子累加（SIMT `asc_atomic_add` 或 DMA 原子加）",
    "block-sparse": "按块索引筛选有效 KV/候选块，跳过无效块计算",
    "chunked-recurrence": "按 chunk 分块递推状态，块内矩阵化与块间递推分离",
    "collective": "多卡/跨 rank 集体同步、单边内存读写与专家并行通信原语",
    "context-parallel": "跨 rank 长序列上下文并行（CP）预处理与主递推计算",
    "conv1d": "因果 1D 卷积与相邻投影/递推算子融合",
    "decode": "自回归单步或短序列 decode 阶段低延迟计算",
    "elementwise": "逐元素向量算术、归约或激活融合",
    "gating": "归一化/点积门控生成与加权融合",
    "gemm": "通用、批量、分组或融合矩阵乘与 Cube 累加计算",
    "indexing": "离散轴索引收集、散布、重排或按索引寻址访存",
    "kv-cache": "KV Cache 读写、更新或分页布局访问",
    "masking": "因果掩码、滑窗掩码或条件透传/过滤",
    "metadata-scheduling": "纯整数核间负载均衡、任务分片与调度元数据生成（无浮点矩阵乘）",
    "online-softmax": "流式维护 softmax 最大值与归一化因子，避免物化完整分数矩阵",
    "paged-kv": "分页 KV Cache 与 block table 间接页表寻址",
    "prefill": "长序列批量 prefill 阶段高吞吐计算",
    "projection": "Attention/MoE 前后处理中的线性投影与多矩阵融合",
    "quantization": "FP8/MXFP8/MXFP4/HiF8 等低比特量化、反量化或微缩放计算",
    "replay": "只读 checkpoint 递推并输出回放记录，或将回放提交回状态池",
    "rmsnorm": "片上 RMSNorm 归一化及与投影/RoPE/残差融合",
    "rope": "旋转位置编码（RoPE / 逆 RoPE）融合计算",
    "simt": "基于 SIMT 线程/warp 模型的离散访存、贪心调度或细粒度并行",
    "snapshot": "按索引将 token 递推状态写入状态快照池",
    "sparse-attention": "稀疏注意力计算或稀疏候选块打分与 TopK 筛选",
    "state-passing": "跨 chunk 或跨步传递隐状态与中间缓存",
    "state-pool": "按槽位索引读写共享递归状态池",
}

# Controlled canonical logical tensor dtypes.
CANONICAL_DTYPES: set[str] = {
    "bfloat16",
    "bool",
    "complex64",
    "float16",
    "float32",
    "float4_e2m1fn",
    "float64",
    "float8_e4m3fn",
    "float8_e5m2",
    "float8_e8m0fnu",
    "hifloat8",
    "int16",
    "int32",
    "int64",
    "int8",
    "uint16",
    "uint32",
    "uint8",
}

CORE_TYPES: set[str] = {"aic", "aiv", "mix-aic-aiv", "aiv-simd-simt", "simt"}
PROGRAMMING_MODELS: set[str] = {"simd_c_api", "cube_c_api", "simt_api", "aiv_comm"}
TAG_RE = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")

REQUIRED_CARD_SECTIONS = (
    "何时使用 / 何时不要使用",
    "数据流与并行",
    "ABI 与 profile",
    "关键 API 与阅读入口",
    "正确性、构建与验证",
    "限制与相似对比",
    "建议阅读顺序",
)

FILE_ROLES = {
    "CMakeLists.txt": "CMake ASC 独立可执行构建配置",
    "README.md": "样例构建与验证说明",
    "sample_runner.h": "ACL 初始化、文件 I/O 搬运与参数加载辅助头文件",
    "tests/golden.py": "纯 CPU 参考真值计算",
    "tests/validate.py": "精简纯 CPU Host 编排、可执行程序拉起与精度校验",
    "tests/fixtures.json": "合并后的静态用例与调度元数据 fixture",
}

NON_ASC_SIGNAL_PATTERNS = (
    ("aiv_comm::*", re.compile(r"\baiv_comm\b")),
    ("Hccl*", re.compile(r"\bHccl[A-Z]\w*\b")),
    ("asc_simt.h / SIMT", re.compile(r"asc_simt\.h|\basc_syncthreads\b|\bthreadIdx\b")),
    ("__simd_vf__ (direct call)", re.compile(r"\b__simd_vf__\b")),
    ("__cube__ (AIC kernel)", re.compile(r"\b__cube__\b")),
)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


def dump(value) -> str:
    return json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2) + "\n"


def samples(root: Path):
    return sorted(p for p in root.iterdir() if p.is_dir() and (p / "sample.json").is_file())


def rel(root: Path, path: Path) -> str:
    return path.relative_to(root).as_posix()


def sample_profiles(meta: dict) -> list[dict]:
    build_cfg = meta.get("build")
    if not isinstance(build_cfg, dict):
        return []
    profiles = build_cfg.get("profiles")
    return profiles if isinstance(profiles, list) else []


def source_files(sample: Path):
    names = {"sample.json", "README.md", "CMakeLists.txt", "sample_runner.h"}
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
    if meta.get("schema") != SAMPLE_SCHEMA or meta.get("id") != sample.name:
        errors.append("invalid sample schema or id")
    if meta.get("family") not in FAMILIES:
        errors.append(f"unknown family:{meta.get('family')}")
    if (sample / "build-spec.json").exists():
        errors.append("legacy build-spec.json must be merged into sample.json build.profiles")

    dtypes = meta.get("dtypes")
    if not isinstance(dtypes, list) or not dtypes or any(d not in CANONICAL_DTYPES for d in dtypes):
        errors.append(f"invalid_dtypes:{dtypes}")
    elif len(dtypes) != len(set(dtypes)):
        errors.append("duplicate_dtypes")

    tags = meta.get("tags")
    if not isinstance(tags, list) or not tags:
        errors.append("missing_tags")
    else:
        bad_tags = [t for t in tags if not isinstance(t, str) or not TAG_RE.fullmatch(t)]
        if bad_tags:
            errors.append(f"invalid_tags:{bad_tags}")
        if len(tags) != len(set(tags)):
            errors.append("duplicate_tags")

    execution = meta.get("execution")
    if execution is not None:
        if not isinstance(execution, dict):
            errors.append("invalid_execution")
        else:
            core_type = execution.get("core_type")
            if core_type not in CORE_TYPES:
                errors.append(f"invalid_core_type:{core_type}")
            models = execution.get("programming_models")
            if not isinstance(models, list) or not models or any(m not in PROGRAMMING_MODELS for m in models):
                errors.append(f"invalid_programming_models:{models}")

    build_cfg = meta.get("build")
    if not isinstance(build_cfg, dict) or not isinstance(build_cfg.get("profiles"), list) or not build_cfg["profiles"]:
        errors.append("missing build.profiles")
    else:
        seen_profiles = set()
        for entry in build_cfg["profiles"]:
            if not isinstance(entry, dict):
                errors.append("invalid build profile entry")
                continue
            pname = entry.get("profile")
            source = entry.get("source")
            target = entry.get("target")
            if not all(isinstance(v, str) and v for v in (pname, source, target)):
                errors.append("build profile requires profile, source, target")
                continue
            if pname in seen_profiles:
                errors.append(f"duplicate profile:{pname}")
            seen_profiles.add(pname)
            if (
                source.startswith("/")
                or ".." in Path(source).parts
                or not source.startswith("kernels/")
                or not source.endswith(".asc")
                or not (sample / source).is_file()
            ):
                errors.append(f"invalid_kernel_path:{source}")
            variants = entry.get("variants")
            if variants is not None and (
                not isinstance(variants, list) or any(not isinstance(v, str) or not v for v in variants)
            ):
                errors.append(f"invalid_variants:{pname}")

    retrieval = meta.get("retrieval")
    if not isinstance(retrieval, dict):
        errors.append("missing retrieval")
        return errors
    patterns = retrieval.get("patterns")
    if not isinstance(retrieval.get("golden_entry"), str) or not retrieval["golden_entry"]:
        errors.append("missing golden_entry")
    if not isinstance(patterns, list) or not patterns or any(p not in PATTERNS for p in patterns):
        errors.append("unknown_pattern")
    elif len(patterns) != len(set(patterns)):
        errors.append("duplicate_pattern")
    for key in ("similar_to", "contrast_with"):
        values = retrieval.get(key, [])
        if not isinstance(values, list) or any(v not in all_ids or v == meta.get("id") for v in values):
            errors.append("broken_relation")
        elif len(values) != len(set(values)):
            errors.append(f"duplicate_relation:{key}")
    sim_set = set(retrieval.get("similar_to", []))
    con_set = set(retrieval.get("contrast_with", []))
    if sim_set & con_set:
        errors.append(f"overlapping_relations:{sorted(sim_set & con_set)}")

    order = retrieval.get("read_order")
    if not isinstance(order, list) or not 3 <= len(order) <= 6 or order[0] != "SAMPLE_CARD.md":
        errors.append("invalid read_order")
    else:
        for item in order:
            if not isinstance(item, str) or item.startswith("/") or ".." in Path(item).parts:
                errors.append("read_order path invalid")
            elif item != "outline.json" and not (sample / item).is_file():
                errors.append(f"read_order path missing:{item}")

    if len(str(meta.get("description", ""))) > 200 or len(str(retrieval.get("best_for", ""))) > 120:
        errors.append("description or best_for too long")

    card = sample / "SAMPLE_CARD.md"
    if not card.is_file():
        errors.append("card_missing")
    else:
        text = card.read_text(encoding="utf-8")
        if not text.startswith(f"# {meta.get('title')} ({meta.get('id')})"):
            errors.append("card_invalid")
        if len(text.splitlines()) > MAX_CARD_LINES:
            errors.append(f"budget_exceeded:SAMPLE_CARD.md:{len(text.splitlines())}>{MAX_CARD_LINES}")
        if any(f"## {section}" not in text for section in REQUIRED_CARD_SECTIONS):
            errors.append("card_invalid")
        for link in re.findall(r"`([^`]+)`", text):
            if ":" in link:
                link = link.split(":", 1)[0]
            if link in {"outline.json", "case.txt"} or " " in link:
                continue
            if link == "case_io.py":
                if not (root / "case_io.py").is_file():
                    errors.append("card_link_missing:case_io.py")
                continue
            if link.endswith((".py", ".json", ".md", ".sh", ".h", ".txt")) and not (sample / link).is_file():
                errors.append(f"card_link_missing:{link}")
    return errors


def validate_graph_symmetry(docs: dict[str, dict]) -> list[str]:
    errors = []
    for sid, meta in sorted(docs.items()):
        for peer in meta["retrieval"].get("similar_to", []):
            peer_sims = docs[peer]["retrieval"].get("similar_to", [])
            if sid not in peer_sims:
                errors.append(f"asymmetric_relation:{sid}->similar_to->{peer}")
    return errors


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


def parse_kernel_source(path: Path) -> dict:
    definitions: dict[str, int] = {}
    launches: list[tuple[str, int, str | None]] = []
    main_line: int | None = None
    tiling_entries: dict[str, int] = {}
    vf_entries: dict[str, int] = {}
    lines = path.read_text(encoding="utf-8").splitlines()
    for number, line in enumerate(lines, 1):
        stripped = line.strip()
        if stripped.startswith("//"):
            continue
        if "__global__" in line:
            match = re.search(r"\b__global__\s+__aicore__\s+void\s+(\w+)\s*\(", line)
            if match:
                definitions[match[1]] = number
        if "<<<" in line:
            match = re.match(r"\s*(\w+)\s*(<[^>]+>)?\s*<<<", line)
            if match:
                targs = match[2].strip() if match[2] else None
                launches.append((match[1], number, targs))
        if main_line is None and re.match(r"^\s*int\s+main\s*\(", line):
            main_line = number
        if "__simd_vf__" in line or "__simt_vf__" in line:
            m_vf = re.search(r"\bvoid\s+(\w+)\s*\(", line)
            if m_vf and m_vf[1] not in vf_entries:
                vf_entries[m_vf[1]] = number
        m_tiling = re.search(r"\b(?:Compute|Build|Select|Plan)\w*(?:Tiling|Plan|Geometry|Schedule)\s*\(", line)
        if m_tiling and not stripped.startswith(("if", "return", "//", "for", "while")):
            fn_name = m_tiling.group(0).rstrip("(").strip()
            # Ensure it looks like a definition (has a return type token before fn_name)
            prefix = line[: m_tiling.start()].strip()
            if (
                prefix
                and not prefix.endswith(("=", "(", ",", "!", "&", "|", "?", ":"))
                and fn_name not in tiling_entries
            ):
                tiling_entries[fn_name] = number

    if not definitions or definitions.keys() != {name for name, _, _ in launches}:
        raise ValueError(f"kernel_entry_mismatch: {path}")

    entries = []
    for name, number, targs in launches:
        item = {"symbol": name, "line": definitions[name], "launch": number}
        if targs:
            item["template_args"] = targs
        entries.append(item)
    return {"entries": entries, "main_line": main_line, "tiling_entries": tiling_entries, "vf_entries": vf_entries}


def outline(sample: Path, meta: dict):
    files = {}
    for name, role in FILE_ROLES.items():
        path = sample / name
        if not path.is_file():
            if name in {"CMakeLists.txt", "sample_runner.h", "tests/golden.py", "tests/validate.py"}:
                raise ValueError(f"file_missing: {path}")
            continue
        item: dict = {"role": role}
        if name == "tests/golden.py":
            item["entries"] = python_entry(path, meta["retrieval"]["golden_entry"])
        elif name == "tests/validate.py":
            entries = {}
            entries.update(python_entry(path, sample.name))
            entries.update(python_entry(path, "main"))
            item["entries"] = entries
        files[name] = item
    kernels = {}
    for profile in sample_profiles(meta):
        source = profile["source"]
        if (
            source.startswith("/")
            or ".." in Path(source).parts
            or not source.startswith("kernels/")
            or not source.endswith(".asc")
        ):
            raise ValueError(f"invalid_kernel_path: {source}")
        parsed = parse_kernel_source(sample / source)
        entry: dict = {"path": source, "target": profile["target"], "entries": parsed["entries"]}
        if profile.get("variants"):
            entry["variants"] = profile["variants"]
        if parsed["main_line"] is not None:
            entry["main_line"] = parsed["main_line"]
        if parsed["tiling_entries"]:
            entry["tiling_entries"] = parsed["tiling_entries"]
        if parsed["vf_entries"]:
            entry["vf_entries"] = parsed["vf_entries"]
        kernels[profile["profile"]] = entry
    paths = set(files) | {item["path"] for item in kernels.values()} | {"sample.json"}
    manifest = {name: sha256(sample / name) for name in paths}
    return {
        "schema": OUTLINE_SCHEMA,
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
    if not errors:
        errors.extend(validate_graph_symmetry(docs))
    if errors:
        raise ValueError("; ".join(errors))
    outlines = {sid: outline(root / sid, docs[sid]) for sid in docs}
    cards = {sid: sha256(root / sid / "SAMPLE_CARD.md") for sid in docs}
    families: dict[str, list[dict]] = {}
    for sid, meta in docs.items():
        retrieval = meta["retrieval"]
        profiles = sample_profiles(meta)
        variants = []
        for prof in profiles:
            variants.extend(prof.get("variants") or [])
        execution = meta.get("execution") or {}
        record = {
            "id": sid,
            "title": meta["title"],
            "description": meta["description"],
            "aliases": meta.get("aliases", []),
            "patterns": retrieval["patterns"],
            "tags": meta.get("tags", []),
            "dtypes": meta.get("dtypes", []),
            "target": meta.get("target", {}),
            "core_type": execution.get("core_type", "aiv"),
            "programming_models": execution.get("programming_models", ["simd_c_api"]),
            "profiles": len(profiles),
            "variants": variants,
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
            "schema": FAMILY_SCHEMA,
            "family": family,
            "description": FAMILIES[family]["summary"],
            "samples": sorted(records, key=lambda x: x["id"]),
        }
    return docs, outlines, family_data, source_fp


GLOSSARY = """# 样例字段速查

按当前文件或字段名查阅。索引中的路径相对 `samples/`，样例内部路径相对 `samples/<id>/`。

## L0 选择样例族 · index.md 与 index/agent.json

| 字段 | 如何使用 |
| --- | --- |
| `schema` | 文件格式及版本（总索引 `capi-samples-agent-index/1`、分片 `capi-samples-agent-family/1`、元数据 `capi-sample/1`、地图 `capi-sample-outline/2`）。 |
| `sample_count`、`profile_count` | 样例总数、各样例构建配置数之和。单源码合并后默认每样例 1 个 profile，运行期变体列于 `variants`。 |
| `families.<family>` | 粗粒度算子族。`count` 是族内样例数，`page` 指向 Markdown 导览表，`shard` 指向含完整候选字段与 `card_sha256` 的 JSON 分片。 |
| `routes` | `patterns` 按受控计算模式找样例，`graph` 查相似/对比关系，`apis` 按分组 API/特性反查，`traversal` 查渐进遍历规则，`glossary` 指向本页。 |
| `fingerprint`、`source_fingerprint` | 前者标识索引清单，交接记录中的 `index_fingerprint` 取此值；后者汇总样例源文件与 `case_io.py` 哈希，卡片另用 `card_sha256` 追踪。 |

## L1 筛选候选 · index/families/<family>.json

| 字段 | 如何使用 |
| --- | --- |
| `family`、`description`、`samples[]` | 当前算子族说明及候选列表。优先读 `.json` 分片一次获取全部筛选维度与 `card_sha256`。 |
| `id`、`title`、`aliases` | 用 `id` 定位样例目录，`title`/`aliases` 用于已知名称与别名匹配。 |
| `best_for`、`patterns`、`tags` | `best_for` 说明适用参考场景；`patterns` 为 `patterns.md` 使用的受控计算模式；`tags` 为统一 `kebab-case` 补充标签。 |
| `dtypes` | 统一逻辑张量数据类型（如 `float8_e4m3fn`、`float4_e2m1fn`、`float8_e8m0fnu`、`bfloat16`、`int32`），区分于底层打包载体 `uint8`；具体支持组合与约束回查 `tests/validate.py`。 |
| `target`、`core_type`、`programming_models` | 目标产品/架构/CANN 版本（如 `dav-3510`、`>=9.3.0`）、执行核类型（`aic`/`aiv`/`mix-aic-aiv`/`aiv-simd-simt`/`simt`）与编程模型（`simd_c_api`/`cube_c_api`/`simt_api`/`aiv_comm`）。 |
| `profiles`、`variants` | `profiles` 为构建配置数，`variants` 为单份 Tiling 驱动源码覆盖的运行期变体列表。 |
| `similar_to`、`contrast_with` | `similar_to` 为双向对称的同类实现邻居；`contrast_with` 为易混但语义/架构不同的对照样例。 |
| `card`、`card_sha256` | `SAMPLE_CARD.md` 的路径和内容哈希，交接契约中用 `card_sha256` 绑定卡片版本。 |

## L2 判断适用性 · SAMPLE_CARD.md

| 字段 | 如何使用 |
| --- | --- |
| `## 何时使用 / 何时不要使用` | 快速判断当前样例的语义、布局与非目标边界是否满足任务需求；若均不满足在 L2 早停。 |
| `## 数据流与并行`、`## 限制与相似对比` | 核对核类型（AIC/AIV/MIX/SIMT）、分块/缓冲/对齐限制及与近邻样例的核心差异。 |

## L3 定位源码 · outline.json

| 字段 | 如何使用 |
| --- | --- |
| `sample`、`fingerprint` | 样例 ID 与该地图覆盖文件及 `sample.json` 的内容指纹。 |
| `files.<路径>.role`、`entries` | 文件职责与 Python 函数名到定义行的映射（`tests/validate.py` 同时登记算子入口函数与 `main`）。 |
| `kernels.<profile>.path`、`target`、`variants` | `.asc` 源码路径、CMake 可执行目标名及运行时覆盖变体列表。 |
| `kernels.<profile>.main_line`、`tiling_entries`、`vf_entries` | 直接定位 `.asc` 中的 `main()`、Host Tiling/规划函数与 `__simd_vf__`/`__simt_vf__` 向量核函数行号，无需全文件扫描。 |
| `kernels.<profile>.entries[]` | `symbol` 是 `__global__` 核函数名，`template_args`（可选，仅模板核启动存在）区分同名核函数的不同模板特化分支，`line` 是定义行，`launch` 是 `<<<>>>` 启动行（均从 1 开始）。 |

## L4 核对契约与构建协议 · sample.json、CMakeLists.txt、sample_runner.h 与 tests/*

| 字段 / 文件 | 如何使用 |
| --- | --- |
| `target`、`execution`、`limitations` | `sample.json` 中声明的目标产品/架构/最低 CANN 版本、核执行模型与编程模型、已知限制与非目标边界。 |
| `retrieval.read_order`、`golden_entry` | `sample.json` 中的建议阅读顺序（首位 `SAMPLE_CARD.md`，紧接 `outline.json`）及 `tests/golden.py` 入口函数名（多原语样例需回查 `tests/validate.py` 核对各原语真值调用）。 |
| `sample.json` (`build.profiles[]`) | 唯一构建事实源（原 `build-spec.json` 已合并至此），登记 `profile`、`source`、`target`、`variants`。 |
| `CMakeLists.txt` | 通过 `find_package(ASC REQUIRED)` 与 `add_executable` 注册目标，支持 `-DSAMPLE_PROFILES` 与 `-DCMAKE_ASC_RUN_MODE=npu|sim`。 |
| `sample_runner.h`、`../case_io.py` | `SampleRunner` 与顶层 `case_io.py` 组成纯 CPU 文件 I/O 组包与 ACL 搬运协议，参数槽位顺序与 `main()` 中的 `Load*` 一一对应。 |
| `tests/validate.py`、`tests/fixtures.json` | `tests/validate.py` 负责纯 CPU Host 编排、参数守卫与零 `assert` 精度校验；静态用例与调度元数据统一打包在 `tests/fixtures.json`。 |

## 命令行返回值 · cli.py

`schema_version` 和 `command` 标识返回格式及命令。先看 `ok`、`status`，失败查 `error`，成功读 `data`。

| 操作 | `data` 中的字段 |
| --- | --- |
| `list` | `count` 为匹配总数，`truncated` 指示是否因 `--limit` 截断，`items` 含 `id`、`family`、`core_type`、`patterns`、`variants`、`card`、`profiles`。 |
| `show` | `card` 为卡片正文；`--section profiles` 返回名称列表，完整结果的 `profiles` 为构建记录数组；`--section limits` 返回 `limitations`，完整结果用 `limits`。 |
"""


TRAVERSAL = """# Agent 遍历规则（渐进式披露）

1. **L0 读地图**：读 `index.md`（≤ 60 行）确定算子族与库覆盖边界；从 `index/agent.json` 取 `fingerprint` 作为 `index_fingerprint`。若算子明显不在库覆盖领域内，在 L0/L1 提前停止并记录 `no_match`。
2. **L1 筛候选（上限 5 个）**：按算子族直接读 `index/families/<family>.json`（一次拿到 `dtypes`/`core_type`/`variants`/`card_sha256`），按需辅以 `index/patterns.md`、`index/graph.md` 或 `index/apis.md`（已知硬件原语时）。
3. **L2 读短卡（上限 3 个）**：读候选 `SAMPLE_CARD.md`（≤ 80 行），比较适用条件、数据流与已知限制。若均不满足核心语义，在 L2 提前停止并交付 `no_match` 与缺口。
4. **L3 定点源码（1 主 + 最多 1 辅）**：读 `outline.json`，按 `main_line`、`tiling_entries`、`vf_entries` 及 `entries[]`（含 `line`/`launch` 与可选 `template_args`）定点读源码章节，避免整文件盲读。
5. **L4 核对契约**：回到 `sample.json`（含 `build.profiles`）、`CMakeLists.txt`、`sample_runner.h`、`tests/validate.py`、`tests/golden.py` 与任务 spec 核对 ABI、layout、dtype、同步与 workspace。

严禁先全库 grep，也不要把样例当作算子契约；无匹配时如实记录 `no_match`、已查候选与缺口。
"""


def _api_category(api: str) -> str:
    if any(
        tok in api
        for tok in (
            "mmad",
            "l12l0",
            "l0c",
            "l12bt",
            "gm2l1",
            "ub2l1",
            "fill_l1",
            "fixpipe",
            "hf32",
            "nd2nz",
            "dn2nz",
            "transto5hd",
        )
    ):
        return "矩阵乘与分形搬运（Cube / MX / FixPipe）"
    if any(
        tok in api
        for tok in (
            "e4m3",
            "e5m2",
            "e2m1",
            "hif8",
            "bfloat162",
            "float2",
            "half2",
            "int322",
            "quant",
            "dequant",
            "round",
        )
    ):
        return "量化与低比特类型转换"
    if any(
        tok in api
        for tok in (
            "sync",
            "_lock",
            "_unlock",
            "_bar",
            "dcci",
            "atomic",
            "ldcg",
            "stcg",
            "load_dev",
            "store_dev",
            "set_ctrl",
            "get_ctrl",
            "pipe",
        )
    ):
        return "同步、缓存一致性与原子操作（Sync / DCCI / Atomic）"
    return "向量搬运、规约、掩码与数学（MTE / Vector）"


def render_apis_md(root: Path, docs: dict[str, dict]) -> str:
    apis: dict[str, set[str]] = {}
    signals: dict[str, set[str]] = {}
    for sid, meta in docs.items():
        combined_txt = []
        for profile in sample_profiles(meta):
            source = root / sid / profile.get("source", "")
            if source.is_file():
                text = source.read_text(encoding="utf-8", errors="replace")
                combined_txt.append(text)
                for api in set(re.findall(r"\b(asc_[A-Za-z0-9_]+)\s*(?:<[^;]*?>)?\s*\(", text)):
                    apis.setdefault(api, set()).add(sid)
        joined = "\n".join(combined_txt)
        for label, pat in NON_ASC_SIGNAL_PATTERNS:
            if pat.search(joined):
                if label == "__simd_vf__ (direct call)" and "asc_vf_call" in joined:
                    continue
                signals.setdefault(label, set()).add(sid)

    common = []
    grouped: dict[str, list[tuple[str, list[str]]]] = {
        "矩阵乘与分形搬运（Cube / MX / FixPipe）": [],
        "量化与低比特类型转换": [],
        "同步、缓存一致性与原子操作（Sync / DCCI / Atomic）": [],
        "向量搬运、规约、掩码与数学（MTE / Vector）": [],
    }
    for api, sids in sorted(apis.items()):
        ordered = sorted(sids)
        if len(ordered) > COMMON_API_MIN_SAMPLES:
            common.append((api, len(ordered)))
        else:
            grouped[_api_category(api)].append((api, ordered))

    lines = [
        "# API 索引（按能力域分组）",
        "",
        "用于从关键硬件 API/编程特性反查样例（仅列具区分度的接口；核函数/VF/Tiling 入口行号见各样例 `outline.json`）。",
    ]
    if common:
        lines += [
            "",
            f"## 通用基础 API（全库出现 > {COMMON_API_MIN_SAMPLES} 个样例，省略全量名单）",
            "",
            ", ".join(f"`{api}`({cnt})" for api, cnt in sorted(common)),
        ]
    for title, items in grouped.items():
        if not items:
            continue
        lines += ["", f"## {title}", ""]
        lines += [f"- `{api}`: {', '.join(ids)}" for api, ids in items]
    if signals:
        lines += ["", "## SIMT、VF 与多卡通信（非 `asc_*` 关键特性）", ""]
        for label, sids in sorted(signals.items()):
            ordered = sorted(sids)
            if len(ordered) > COMMON_API_MIN_SAMPLES:
                lines.append(
                    f"- `{label}`: 全库 {len(ordered)} 个样例（省略全量名单；见各 family 分片 `programming_models`）"
                )
            else:
                lines.append(f"- `{label}`: {', '.join(ordered)}")
    return "\n".join(lines) + "\n"


def render_surfaces(
    root: Path, docs: dict[str, dict], family_data: dict[str, dict], source_fp: str
) -> tuple[dict, dict[Path, str]]:
    files_to_write: dict[Path, str] = {}
    index = root / "index"
    families_dir = index / "families"
    families_meta = {}

    for family, data in family_data.items():
        records = data["samples"]
        families_meta[family] = {
            "count": len(records),
            "description": FAMILIES[family]["summary"],
            "page": f"index/families/{family}.md",
            "shard": f"index/families/{family}.json",
        }
        shard_text = dump(data)
        if len(shard_text.encode("utf-8")) > MAX_FAMILY_SHARD_BYTES:
            shard_bytes = len(shard_text.encode("utf-8"))
            raise ValueError(f"budget_exceeded:index/families/{family}.json:{shard_bytes}>{MAX_FAMILY_SHARD_BYTES}")
        files_to_write[families_dir / f"{family}.json"] = shard_text

        md_lines = [
            f"# {family} family（{len(records)} 个样例）",
            "",
            (
                f"> {FAMILIES[family]['summary']}。完整字段（`aliases`/`tags`/`variants`/`card_sha256`）"
                f"见 [`{family}.json`]({family}.json)。"
            ),
            "",
            "| sample | core_type | dtypes | description | patterns |",
            "| --- | --- | --- | --- | --- |",
        ]
        for r in records:
            md_lines.append(
                f"| [`{r['id']}`](../../{r['card']}) | `{r['core_type']}` | {', '.join(r['dtypes'])} | "
                f"{r['description']} | {', '.join(r['patterns'])} |"
            )
        files_to_write[families_dir / f"{family}.md"] = "\n".join(md_lines) + "\n"

    patterns_map: dict[str, list[str]] = {}
    for sid, meta in docs.items():
        for pattern in meta["retrieval"]["patterns"]:
            patterns_map.setdefault(pattern, []).append(sid)

    pat_lines = ["# 计算模式索引", "", "| pattern | 定义 | 样例 |", "| --- | --- | --- |"]
    for p in sorted(patterns_map):
        pat_lines.append(f"| `{p}` | {PATTERNS[p]} | {', '.join(sorted(patterns_map[p]))} |")
    files_to_write[index / "patterns.md"] = "\n".join(pat_lines) + "\n"

    apis_text = render_apis_md(root, docs)
    apis_lines = len(apis_text.splitlines())
    apis_bytes = len(apis_text.encode("utf-8"))
    if apis_lines > MAX_APIS_MD_LINES or apis_bytes > MAX_APIS_MD_BYTES:
        raise ValueError(
            f"budget_exceeded:index/apis.md:lines={apis_lines}/{MAX_APIS_MD_LINES},"
            f"bytes={apis_bytes}/{MAX_APIS_MD_BYTES}"
        )
    files_to_write[index / "apis.md"] = apis_text

    graph_lines = ["# 样例关系图（按算子族分组）", ""]
    for family, data in sorted(family_data.items()):
        graph_lines.append(f"## {family}")
        graph_lines.append("")
        for rec in data["samples"]:
            sim = ", ".join(rec["similar_to"]) or "—"
            con = ", ".join(rec["contrast_with"]) or "—"
            graph_lines.append(f"- `{rec['id']}` similar_to {sim}; contrast_with {con}")
        graph_lines.append("")
    files_to_write[index / "graph.md"] = "\n".join(graph_lines)
    files_to_write[index / "glossary.md"] = GLOSSARY
    files_to_write[index / "traversal.md"] = TRAVERSAL

    manifest = {
        "schema": SCHEMA,
        "source_fingerprint": source_fp,
        "sample_count": len(docs),
        "profile_count": sum(len(sample_profiles(meta)) for meta in docs.values()),
        "target": {"products": ["Ascend950"], "architecture": "dav-3510", "cann_version": ">=9.3.0"},
        "excluded_domains": ["conv2d", "conv3d", "pooling"],
        "families": families_meta,
        "routes": {name: f"index/{name}.md" for name in ("patterns", "apis", "graph", "glossary", "traversal")},
    }
    manifest["fingerprint"] = "sha256:" + hashlib.sha256(dump(manifest).encode()).hexdigest()
    agent_text = dump(manifest)
    if len(agent_text.encode("utf-8")) > MAX_AGENT_JSON_BYTES:
        raise ValueError(f"budget_exceeded:index/agent.json:{len(agent_text.encode('utf-8'))}>{MAX_AGENT_JSON_BYTES}")
    files_to_write[index / "agent.json"] = agent_text

    idx_lines = [
        "# C API 样例库（Agent 入口）",
        "",
        (
            f"范围：{len(docs)} 个样例 / {manifest['profile_count']} 个 profile / "
            f"{len(family_data)} 个算子族 / Ascend950 (`dav-3510`) / CANN >= 9.3.0。"
        ),
        (
            "当前已收录算子族："
            + "、".join(f"`{f}`（{FAMILIES[f]['summary']}）" for f in sorted(family_data))
            + "；暂不含 Conv2D/Conv3D/Pooling 类样例。样例仅作参考实现，不是算子契约。"
            if len(family_data) <= 3
            else (
                "覆盖 LLM Attention/MLA/KDA、MatMul/QuantMatMul、Indexer、Prologue/Epilogue、"
                "AIV/SIMD 调度 Metadata、基础 Vector/Gather/Scatter 与多卡 EP 通信；"
                "暂不含 Conv2D/Conv3D/Pooling 类样例。样例仅作参考实现，不是算子契约。"
            )
        ),
        "",
        "## 三步使用",
        "",
        "1. 读本页 family 表确认算子族（超出覆盖范围时直接早停记 `no_match`）；",
        (
            "2. 读 `index/families/<family>.json`（一次获全量筛选字段与 `card_sha256`），"
            "辅以 `patterns.md` / `graph.md` / `apis.md`，选 ≤ 5 个候选；"
        ),
        "3. 读 ≤ 3 张 `SAMPLE_CARD.md`，再用 1 主 + ≤ 1 辅的 `outline.json` 定点读源码。",
        "",
        "## Family",
        "",
        "| family | 样例数 | 代表样例 | 说明 |",
        "| --- | ---: | --- | --- |",
    ]
    for family, data in sorted(family_data.items()):
        rep = FAMILIES[family]["rep"]
        summary = FAMILIES[family]["summary"]
        idx_lines.append(f"| [{family}](index/families/{family}.json) | {len(data['samples'])} | `{rep}` | {summary} |")
    idx_lines += [
        "",
        "## 其他入口",
        "",
        "- 总清单与索引指纹：[`index/agent.json`](index/agent.json)",
        (
            "- 按计算模式：[`index/patterns.md`](index/patterns.md) · "
            "按 API/原语：[`index/apis.md`](index/apis.md) · "
            "按相似/对比关系：[`index/graph.md`](index/graph.md)"
        ),
        "- 渐进遍历规则：[`index/traversal.md`](index/traversal.md) · 字段速查：[`index/glossary.md`](index/glossary.md)",
    ]
    index_text = "\n".join(idx_lines) + "\n"
    if len(index_text.splitlines()) > MAX_INDEX_MD_LINES:
        raise ValueError(f"budget_exceeded:index.md:{len(index_text.splitlines())}>{MAX_INDEX_MD_LINES}")
    files_to_write[root / "index.md"] = index_text
    return manifest, files_to_write


def write_atomic(path: Path, content: str):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", newline="\n", dir=path.parent, delete=False) as stream:
        stream.write(content)
        temporary = Path(stream.name)
    temporary.replace(path)


def build(root: Path):
    docs, outlines, family_data, source_fp = generated(root)
    manifest, surface_files = render_surfaces(root, docs, family_data, source_fp)
    families_dir = root / "index" / "families"
    if families_dir.is_dir():
        for stale in families_dir.iterdir():
            if stale.is_file() and stale.stem not in family_data:
                stale.unlink()
    for sid, document in outlines.items():
        write_atomic(root / sid / "outline.json", dump(document))
    for path, content in surface_files.items():
        write_atomic(path, content)
    return {
        "status": "built",
        "sample_count": manifest["sample_count"],
        "profile_count": manifest["profile_count"],
        "family_count": len(family_data),
        "fingerprint": manifest["fingerprint"],
    }


def check(root: Path):
    docs, outlines, family_data, source_fp = generated(root)
    manifest, surface_files = render_surfaces(root, docs, family_data, source_fp)
    families_dir = root / "index" / "families"
    if families_dir.is_dir():
        stale_files = sorted(
            stale.name for stale in families_dir.iterdir() if stale.is_file() and stale.stem not in family_data
        )
        if stale_files:
            raise ValueError(f"index_stale: stale family files: {stale_files}")
    for path, expected in surface_files.items():
        if not path.is_file() or path.read_text(encoding="utf-8") != expected:
            raise ValueError(f"index_stale: {rel(root, path)}")
    for sid, item in outlines.items():
        path = root / sid / "outline.json"
        if not path.is_file() or json.loads(path.read_text(encoding="utf-8")) != item:
            raise ValueError(f"outline_stale: {sid}")
    return {
        "status": "fresh",
        "sample_count": len(docs),
        "family_count": len(family_data),
        "fingerprint": manifest["fingerprint"],
    }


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
