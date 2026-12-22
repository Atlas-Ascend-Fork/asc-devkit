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

"""由模式注释和问题集生成文档：

    docs/table-dictionary.md                        表与字段字典，内容来自 schema.sql 的注释
    docs/question-bank.md                           典型问题、查法与答案，内容来自 tests/questions.json
    docs/sources.md                                 来源清单，内容来自数据库里的来源登记

    python3 scripts/build_docs.py                   # 生成全部三份
    python3 scripts/build_docs.py --check           # 只检查生成物是否最新，过期时退出码为 1
    python3 scripts/build_docs.py --db path.sqlite3 # 用指定数据库，不临时构建

这些都是生成物，不要手工修改。改了 schema.sql 的注释、数据或 tests/questions.json 之后重新运行。
只用 Python 标准库，兼容 Python 3.10+。
"""

from __future__ import annotations

import argparse
import json
import sqlite3
import sys
import tempfile
from pathlib import Path

MODULE_ROOT = Path(__file__).resolve().parents[1]
if str(MODULE_ROOT) not in sys.path:
    sys.path.insert(0, str(MODULE_ROOT))

import build_db as loader  # noqa: E402


def targets():
    return {
        "dictionary": Path("docs") / "table-dictionary.md",
        "questions": Path("docs") / "question-bank.md",
        "sources": Path("docs") / "sources.md",
    }


DOMAIN_ORDER = [
    "provenance",
    "identity",
    "topology",
    "vocabulary",
    "spec",
    "path",
    "constraint",
    "feature",
    "change",
    "caveat",
    "meta",
]
DOMAIN_LABEL = {
    "provenance": "来源",
    "identity": "身份",
    "topology": "拓扑",
    "vocabulary": "词表",
    "spec": "规格",
    "path": "通路",
    "constraint": "约束",
    "feature": "特性",
    "change": "变更",
    "caveat": "分歧",
    "meta": "元数据",
}
DATA_DIRECTORY = {
    "provenance": "provenance",
    "identity": "identity",
    "topology": "topology",
    "vocabulary": "vocabulary",
    "spec": "spec",
    "path": "path",
    "constraint": "constraint",
    "feature": "feature",
    "change": "change",
    "caveat": "caveat",
    "meta": None,
}

SOURCE_COLUMNS = (
    "source_key",
    "title",
    "publisher",
    "tier",
    "doc_kind",
    "repo",
    "path",
    "url",
    "commit_hash",
    "sha256",
    "arch_code",
    "product_scope",
    "fact_count",
)

CONVENTIONS = [
    "主键都是整数，对外稳定、可读的标识是各表的 `code`、`node_key`、`spec_key`、`path_key` 等字段。写 SQL 时用这些字段筛选和连接。",
    "每张事实表都有 `evidence`、`source_id`、`source_line` 三列，说明模型对这一行的采信程度和出处。",
    "数值一律换算成规范单位（字节、字节/拍、字节/秒、赫兹、次/秒、个）；`value_text`、`source_quote` 保留原文写法。",
    "`*_condition` 关联表表示“在这几个条件同时成立时”，多枚条件之间是与的关系。没有挂条件的行表示无条件成立，或在默认配置下成立。",
    "查不到不等于零。某个架构没有某个组件时不写 0 值规格，而是不建这个组件，或把通路记为 `removed`、把特性记为 `unsupported`。",
]


def cell(value):
    """Markdown 表格单元里的写法：None 留空，整数形式的浮点数去掉小数点，竖线转义。"""
    if value is None:
        return ""
    if isinstance(value, bool):
        return "是" if value else "否"
    if isinstance(value, float) and value.is_integer():
        value = int(value)
    return str(value).replace("|", "\\|").replace("\n", " ")


def table(headers, rows):
    lines = ["| " + " | ".join(headers) + " |", "| " + " | ".join("---" for _ in headers) + " |"]
    lines += ["| " + " | ".join(cell(value) for value in row) + " |" for row in rows]
    return lines


def open_database(explicit):
    """返回 (连接, 摘要, 临时目录)；没有显式数据库时在临时目录构建一份。"""
    if explicit:
        connection = loader.connect_readonly(explicit)
        try:
            row_counts = json.loads(
                connection.execute("SELECT value FROM schema_meta WHERE key = 'row_counts'").fetchone()[0]
            )
        finally:
            connection.close()
        return loader.connect_readonly(explicit), {"row_counts": row_counts}, None
    temporary = tempfile.TemporaryDirectory(prefix="hardware-docs-")
    path = Path(temporary.name) / "hardware.sqlite3"
    try:
        summary = loader.build(MODULE_ROOT / "schema.sql", MODULE_ROOT / "data", path, MODULE_ROOT / "checks.sql")
    except BaseException:
        temporary.cleanup()
        raise
    return loader.connect_readonly(path), summary, temporary


def schema_info():
    return loader.parse_schema((MODULE_ROOT / "schema.sql").read_text(encoding="utf-8"))


def keys_of(connection, name):
    """字段 -> 键标记：主键，或外键及其指向的表。"""
    marks = {row[1]: "主键" for row in connection.execute(f"PRAGMA table_info({name})") if row[5]}
    for row in connection.execute(f"PRAGMA foreign_key_list({name})"):
        marks[row[3]] = f"外键 → {row[2]}"
    return marks


def table_dictionary(connection, summary):
    schema = schema_info()
    counts = (
        summary["row_counts"]
        if summary
        else json.loads(connection.execute("SELECT value FROM schema_meta WHERE key = 'row_counts'").fetchone()[0])
    )
    order = {domain: rank for rank, domain in enumerate(DOMAIN_ORDER)}
    tables = sorted(schema["tables"], key=lambda name: (order.get(schema["tables"][name]["domain"], 99), name))
    views = sorted(schema["views"], key=lambda name: (order.get(schema["views"][name]["domain"], 99), name))

    lines = [
        "# 表与字段字典",
        "",
        "由 `scripts/build_docs.py` 根据 `schema.sql` 的注释生成，不要手工修改。"
        "想看某个字段的含义，也可以运行 `python3 query.py dictionary --table 表名`。",
        "",
        "## 速览",
        "",
    ]
    rows = []
    for domain in DOMAIN_ORDER:
        members = [name for name in tables if schema["tables"][name]["domain"] == domain]
        owned = [name for name in views if schema["views"][name]["domain"] == domain]
        rows.append(
            [
                DOMAIN_LABEL[domain],
                f"`{domain}`",
                "、".join(f"[{name}](#{name})" for name in members) or "—",
                "、".join(f"[{name}](#{name})" for name in owned) or "—",
            ]
        )
    lines += table(["领域", "编码", "表", "只读视图"], rows)
    lines += ["", "## 阅读约定", ""] + [f"- {item}" for item in CONVENTIONS] + [""]
    for domain in DOMAIN_ORDER:
        members = [name for name in tables if schema["tables"][name]["domain"] == domain]
        owned = [name for name in views if schema["views"][name]["domain"] == domain]
        if not members and not owned:
            continue
        directory = DATA_DIRECTORY[domain]
        lines += [
            f"## {DOMAIN_LABEL[domain]}（`{domain}`）",
            "",
            f"数据文件在 `data/{directory}/`。" if directory else "构建时生成，没有数据文件。",
            "",
        ]
        for name in members:
            info = schema["tables"][name]
            marks = keys_of(connection, name)
            lines += [f'<a id="{name}"></a>', "", f"### `{name}`", "", f"共 {counts.get(name, 0)} 行。", ""]
            lines += [part for part in info["comment"].split("\n") if part.strip()]
            lines += [""]
            lines += table(
                ["字段", "类型", "键", "说明"],
                [[column, kind, marks.get(column, ""), comment] for column, kind, comment in info["columns"]],
            )
            lines += [""]
        if owned:
            lines += [
                "### 本领域的只读视图",
                "",
                "视图把常用的连接写好了，查询时优先用视图。视图的列名和含义见各自的说明。",
                "",
            ]
            for name in owned:
                comment = schema["views"][name]["comment"] or ""
                lines += [f'<a id="{name}"></a>', "", f"#### `{name}`", ""]
                lines += [part for part in comment.split("\n") if part.strip()]
                columns = [row[1] for row in connection.execute(f"PRAGMA table_info({name})")]
                lines += ["", "**列**：" + "、".join(f"`{column}`" for column in columns), ""]
    return "\n".join(lines).rstrip() + "\n"


def quote(argument):
    """按 shell 规则给一个参数加引号：没有空格或特殊字符就原样输出。"""
    if argument and not any(char in argument for char in " '\"|;()<>$`*?[]"):
        return argument
    return "'" + argument.replace("'", "'\\''") + "'"


def shell(command):
    return "python3 query.py " + " ".join(quote(part) for part in command)


def sources_document(connection):
    rows = [
        dict(zip(SOURCE_COLUMNS, row))
        for row in connection.execute(
            "SELECT source_key, title, publisher, tier, doc_kind, repo, path, url, commit_hash, sha256, arch_code,"
            " product_scope, fact_count FROM v_source ORDER BY repo, source_key"
        )
    ]
    lines = [
        "# 来源清单",
        "",
        "由 `scripts/build_docs.py` 根据数据库里的来源登记生成，不要手工修改。登记在 `data/provenance/source_document.csv`。",
        "",
        f"共 {len(rows)} 份来源，支撑 {sum(row['fact_count'] for row in rows)} 条事实（规格、规格分档及其归属、"
        "SoC 版本号的编号规则、通路、约束、数据类型支持、队列深度、特性、架构变更和文档分歧）。",
        "",
        "## 取数时固定的版本",
        "",
    ]
    pins = {}
    for row in rows:
        if row["repo"] and row["commit_hash"]:
            pins.setdefault(row["repo"], set()).add(row["commit_hash"])
        elif row["sha256"]:
            pins.setdefault(row["doc_kind"], set()).add(row["sha256"])
    lines += table(
        ["来源仓库", "固定到的版本"], [[repo, "、".join(sorted(values))] for repo, values in sorted(pins.items())]
    )
    lines += [
        "",
        "仓库文档按提交号固定，在线地址也指向同一个提交。核对时先检出这个提交，再用 `query.py sources --verify-root`。",
        "",
        "## 清单",
        "",
    ]
    groups = {}
    for row in rows:
        groups.setdefault(row["repo"] or row["doc_kind"], []).append(row)
    names = {
        "asc-devkit": "asc-devkit（昇腾官方开发文档）",
        "cannbot-knowledge": "cannbot-knowledge（社区知识卡）",
        "platform-config": "平台配置汇总（platform_config）",
        "whitepaper": "厂商规格（白皮书）",
        "AscendNPU-IR": "AscendNPU-IR（昇腾编译器的目标规格表）",
        "mind-cluster": "mind-cluster（昇腾集群调度开源项目的文档）",
    }
    for repo, items in sorted(groups.items()):
        lines += [f"### {names.get(repo, repo)}", ""]
        lines += table(
            ["来源编码", "标题", "类型", "架构", "事实数", "路径"],
            [
                [
                    f"`{row['source_key']}`",
                    row["title"],
                    row["doc_kind"],
                    row["arch_code"] or "跨架构",
                    row["fact_count"],
                    row["path"],
                ]
                for row in items
            ],
        )
        lines += [""]
    lines += [
        "## 来源等级与采信程度",
        "",
        "来源等级（`tier`）描述文档本身，采信程度（`evidence`）描述模型对某一条事实的信任，两者不是一回事。"
        "官方文档里口径不全的数字，采信程度同样记为 `partial`。",
        "",
    ]
    lines += table(
        ["来源等级", "含义"],
        [
            ["official-doc", "官方文档"],
            ["vendor-spec", "厂商规格（白皮书）"],
            ["knowledge-card", "社区知识卡"],
            ["community-derived", "社区按芯片配置整理"],
        ],
    )
    lines += [
        "",
        "## 怎样复核",
        "",
        "```bash",
        "python3 query.py sources                                           # 只列清单",
        "python3 query.py sources --verify-root asc-devkit=/path/to/asc-devkit",
        "python3 query.py sources --verify-root whitepaper=/path/to/dir-with-the-pdf",
        "python3 query.py sources --verify-root AscendNPU-IR=/path/to/AscendNPU-IR"
        " --verify-root mind-cluster=/path/to/mind-cluster",
        "```",
        "",
        "复核会先比对文件哈希，再逐条到登记的行里找原文摘录。白皮书是 PDF，需要 `pdftotext`，"
        "或者用环境变量 `ASC_PDFTOTEXT` 指定它的路径。",
        "",
    ]
    return "\n".join(lines).rstrip() + "\n"


def question_bank(questions, intro):
    lines = [
        "# 典型问题与查法",
        "",
        intro,
        "",
        "由 `scripts/build_docs.py` 根据 `tests/questions.json` 生成，不要手工修改。"
        "`tests/test_questions.py` 用同一份文件里的预期答案做回归，数据一改，答案对不上的问题会被指出来。",
        "",
        "## 问题一览",
        "",
    ]
    lines += table(
        ["编号", "问题", "查法"], [[item["id"], item["question"], f"`{shell(item['command'])}`"] for item in questions]
    )
    lines.append("")
    for item in questions:
        expected = item["expect_sql"]
        lines += [
            f"## {item['id']}　{item['question']}",
            "",
            f"**属于**：{item['intent']}",
            "",
            "**查询命令**",
            "",
            "```bash",
            shell(item["command"]),
            "```",
            "",
            "**等价的 SQL**",
            "",
            "```sql",
            item["sql"],
            "```",
            "",
            "**答案**",
            "",
        ]
        lines += table(expected["columns"], expected["rows"])
        lines += ["", f"**要点**：{item['note']}", ""]
    return "\n".join(lines).rstrip() + "\n"


def render_all(connection, summary):
    questions = json.loads((MODULE_ROOT / "tests" / "questions.json").read_text(encoding="utf-8"))
    return {
        "dictionary": table_dictionary(connection, summary),
        "questions": question_bank(
            questions,
            f"这里列出 {len(questions)} 个 Ascend C 开发中常见的硬件问题。"
            "每个问题都给出一条查询命令和一段等价的 SQL，以及从当前数据得到的答案。",
        ),
        "sources": sources_document(connection),
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--db", default=None, help="直接用这个数据库文件，不临时构建")
    parser.add_argument("--check", action="store_true", help="只检查生成物是否最新")
    args = parser.parse_args(argv)
    connection, summary, temporary = open_database(args.db)
    try:
        rendered = render_all(connection, summary)
    except (loader.LoadError, OSError, sqlite3.Error) as error:
        print(f"build_docs: {error}", file=sys.stderr)
        return 1
    finally:
        connection.close()
        if temporary is not None:
            temporary.cleanup()
    stale = []
    for name, relative in targets().items():
        path = MODULE_ROOT / relative
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != rendered[name]:
                stale.append(str(relative))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(rendered[name], encoding="utf-8", newline="\n")
            print(f"{path.relative_to(MODULE_ROOT)}")
    if stale:
        print("这些生成物已经过期，请重新运行 scripts/build_docs.py：", file=sys.stderr)
        for item in stale:
            print(f"  {item}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
