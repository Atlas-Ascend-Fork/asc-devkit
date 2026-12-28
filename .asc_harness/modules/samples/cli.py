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

"""Read-only global samples information. Searching and source traversal stay in the skill."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent


def envelope(command, data=None, error=None):
    return {
        "schema_version": 1,
        "command": command,
        "ok": error is None,
        "status": "ok" if error is None else error["code"],
        "data": data,
        "error": error,
    }


def load(root):
    path = root / "index" / "agent.json"
    if not path.is_file():
        raise RuntimeError("index_missing")
    return json.loads(path.read_text(encoding="utf-8"))


def list_samples(root, args):
    manifest = load(root)
    rows = []
    for family, info in manifest["families"].items():
        shard = json.loads((root / info["shard"]).read_text(encoding="utf-8"))
        for row in shard["samples"]:
            if args.family and family not in args.family:
                continue
            if args.pattern and not set(args.pattern).issubset(row["patterns"]):
                continue
            if args.tag and not set(args.tag).issubset(row["tags"]):
                continue
            if args.dtype and not set(args.dtype).issubset(row.get("dtypes", [])):
                continue
            if args.core_type and row.get("core_type") not in args.core_type:
                continue
            if args.model and not set(args.model).issubset(row.get("programming_models", [])):
                continue
            rows.append(
                {
                    "id": row["id"],
                    "title": row["title"],
                    "family": family,
                    "core_type": row.get("core_type"),
                    "description": row["description"],
                    "patterns": row["patterns"],
                    "profiles": row["profiles"],
                    "variants": row.get("variants", []),
                    "card": row["card"],
                }
            )
    rows.sort(key=lambda row: row["id"])
    return {"count": len(rows), "truncated": len(rows) > args.limit, "items": rows[: args.limit]}


def show(root, args):
    manifest = load(root)
    for info in manifest["families"].values():
        shard = json.loads((root / info["shard"]).read_text(encoding="utf-8"))
        row = next((item for item in shard["samples"] if item["id"] == args.id), None)
        if row is None:
            continue
        sample = root / args.id
        meta = json.loads((sample / "sample.json").read_text(encoding="utf-8"))
        if args.section == "card":
            return {"id": args.id, "card": (sample / "SAMPLE_CARD.md").read_text(encoding="utf-8")}
        if args.section == "identity":
            return {
                key: meta.get(key)
                for key in ("schema", "id", "title", "description", "family", "aliases", "target", "execution")
            }
        if args.section == "limits":
            return {"id": args.id, "limitations": meta.get("limitations", [])}
        if args.section == "profiles":
            profiles = meta.get("build", {}).get("profiles", [])
            return {"id": args.id, "profiles": [p.get("profile") for p in profiles]}
        return {
            "identity": {key: meta.get(key) for key in ("id", "title", "description", "family", "target", "execution")},
            "card": (sample / "SAMPLE_CARD.md").read_text(encoding="utf-8"),
            "profiles": meta.get("build", {}).get("profiles", []),
            "limits": meta.get("limitations", []),
        }
    raise RuntimeError("unknown_sample")


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--samples-root", type=Path, default=ROOT)
    sub = parser.add_subparsers(dest="command", required=True)
    listing = sub.add_parser("list")
    listing.add_argument("--family", action="append", default=[])
    listing.add_argument("--pattern", action="append", default=[])
    listing.add_argument("--tag", action="append", default=[])
    listing.add_argument("--dtype", action="append", default=[])
    listing.add_argument("--core-type", action="append", default=[])
    listing.add_argument("--model", action="append", default=[])
    listing.add_argument("--limit", type=int, default=20)
    listing.add_argument("--format", choices=("json", "human"), default="json")
    showing = sub.add_parser("show")
    showing.add_argument("id")
    showing.add_argument("--section", choices=("identity", "card", "profiles", "limits", "all"), default="card")
    showing.add_argument("--format", choices=("json", "human"), default="json")
    args = parser.parse_args(argv)
    command = f"samples {args.command}"
    try:
        if args.command == "list" and args.limit < 1:
            raise ValueError("limit must be positive")
        data = (
            list_samples(args.samples_root.resolve(), args)
            if args.command == "list"
            else show(args.samples_root.resolve(), args)
        )
        if args.format == "human":
            if args.command == "list":
                print("\n".join(f"{x['id']}\t{x['family']}\t{x['title']}" for x in data["items"]))
            else:
                print(data.get("card", json.dumps(data, ensure_ascii=False, indent=2)))
        else:
            print(json.dumps(envelope(command, data), ensure_ascii=False, indent=2))
        return 0
    except RuntimeError as error:
        code = str(error)
        print(json.dumps(envelope(command, error={"code": code, "message": code}), ensure_ascii=False, indent=2))
        return 1
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(
            json.dumps(
                envelope(command, error={"code": "invalid_arguments", "message": str(error)}),
                ensure_ascii=False,
                indent=2,
            )
        )
        return 2


if __name__ == "__main__":
    sys.exit(main())
