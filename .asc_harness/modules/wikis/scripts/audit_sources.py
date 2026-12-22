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

"""Show how an upstream change affects the shipped wikis cards.

Compares two commits of the upstream knowledge repository over the directories the
cards cite and reports, per card, which of its sources were added, modified, deleted
or renamed. Upstream files that no card cites are listed as curation candidates.
The checkout is only read: no hooks and no external diff drivers run.

    python3 .asc_harness/modules/wikis/scripts/audit_sources.py --checkout <cannbot-knowledge> --to <commit>
"""

import argparse
from collections import defaultdict
import json
import subprocess
import sys
from pathlib import Path

SHIPPED_ROOT = Path(__file__).resolve().parents[1] / "cards"
GIT_OPTIONS = [
    "-c",
    "core.fsmonitor=false",
    "-c",
    "core.hooksPath=/nonexistent",
    "diff",
    "--no-ext-diff",
    "--no-textconv",
    "--name-status",
    "-M",
]
LETTERS = {"A": "added", "M": "modified", "D": "deleted", "R": "renamed", "C": "copied", "T": "type-changed"}


def card_sources(root):
    """Map every cited upstream path (as `knowledge/...`) to the cards that cite it."""
    catalog = json.loads((root / "catalog.json").read_text(encoding="utf-8"))
    record_path = Path(root) / "sources.json"
    if not record_path.is_file():  # shipped layout: the pin sits next to the docs and scripts
        record_path = Path(__file__).resolve().parents[1] / "sources.json"
    record = json.loads(record_path.read_text(encoding="utf-8"))
    pinned = {row["repository"]: row for row in record["sources"] if row["repository"] == "cannbot-knowledge"}
    cited = defaultdict(list)
    for card in catalog["cards"]:
        for item in card.get("sources") or []:
            repository, _, rest = item.partition("@")
            commit, _, path = rest.partition(":")
            if repository in pinned and commit == pinned[repository]["commit"]:
                cited["knowledge/" + path].append(card["id"])
    return pinned, cited


def upstream_changes(checkout, before, after, paths):
    command = ["git", *GIT_OPTIONS, before, after, "--", *paths]
    result = subprocess.run(command, cwd=checkout, capture_output=True, text=True, encoding="utf-8")
    if result.returncode != 0:
        raise ValueError(result.stderr.strip() or f"git diff failed with exit code {result.returncode}")
    changes = []
    for line in result.stdout.splitlines():
        parts = line.split("\t")
        if len(parts) >= 2:
            changes.append((parts[0][0].upper(), parts[1], parts[-1]))
    return changes


def audit(root, checkout, before=None, after=None):
    pinned, cited = card_sources(root)
    repositories = [row for row in pinned.values() if row.get("commit")]
    if not repositories:
        raise ValueError("sources.json records no pinned commit")
    before = before or repositories[0]["commit"]
    after = after or "HEAD"
    path_set = set()
    for row in repositories:
        for path in row.get("paths") or []:
            path_set.add(path)
    paths = sorted(path_set)
    changes = upstream_changes(checkout, before, after, paths)
    affected = defaultdict(list)
    for letter, old, new in changes:
        for card in dict.fromkeys(cited.get(old, []) + cited.get(new, [])):
            affected[card].append(
                {
                    "status": LETTERS.get(letter, letter.lower()),
                    "path": new if letter == "R" else old,
                    **({"from": old} if letter == "R" else {}),
                }
            )
    candidates = [new for letter, _, new in changes if letter in "AC" and new not in cited and not cited.get(new)]
    cited_cards = set()
    for cards in cited.values():
        cited_cards.update(cards)
    return {
        "repository": repositories[0].get("repository"),
        "from": before,
        "to": after,
        "cards": len(cited_cards),
        "affected": {
            card: sorted(rows, key=lambda row: (row["path"], row["status"])) for card, rows in affected.items()
        },
        "candidates": candidates,
    }


def render(report):
    lines = [
        f"{report['repository']}: {report['from'][:12]} -> {report['to'][:12]}",
        f"受影响的卡片 {len(report['affected'])} / {report['cards']}（引用了变动来源的卡片）",
        "",
    ]
    for card, rows in sorted(report["affected"].items()):
        lines.append(card)
        for row in rows:
            lines.append(f"  {row['status']:9} {row['path']}" + (f" (原 {row['from']})" if row.get("from") else ""))
        lines.append("")
    lines.append(f"上游新增、没有卡片引用的文件 {len(report['candidates'])} 个（精选候选）")
    lines += [f"  {path}" for path in report["candidates"]]
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument(
        "--root", type=Path, default=SHIPPED_ROOT, help="wiki root (default: .asc_harness/modules/wikis/cards)"
    )
    parser.add_argument(
        "--checkout", type=Path, required=True, help="upstream knowledge repository checkout (read only)"
    )
    parser.add_argument(
        "--from", dest="before", help="commit to compare from (default: the commit pinned in sources.json)"
    )
    parser.add_argument("--to", dest="after", help="commit to compare to (default: HEAD of the checkout)")
    parser.add_argument("--json", action="store_true", help="print the report as JSON")
    args = parser.parse_args(argv)
    try:
        if not (args.checkout / ".git").exists():
            raise ValueError(f"not a git checkout: {args.checkout}")
        report = audit(args.root, args.checkout, args.before, args.after)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"wiki source audit failed: {error}", file=sys.stderr)
        return 1
    print(json.dumps(report, ensure_ascii=False, indent=1) if args.json else render(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
