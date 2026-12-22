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

"""Read-only query entry for shipped and user-level Ascend C knowledge wikis.

The script reads the committed ``catalog.json`` of shipped wikis and the index
of user-level wikis, returns routing summaries, and leaves full-card reading to
the agent's file tools. It never builds indexes, downloads repositories, or
writes files. Only the Python standard library is used.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import re
import sys
from pathlib import Path

SCHEMA_VERSION = 2
SHIPPED_SOURCE = "shipped-wikis"
USER_SOURCE = "user-wikis"
SKIPPED_DIRS = {"scripts", "tests", "docs", "templates", "__pycache__"}
FALLBACK = {"name": "fallback", "priority": 3, "available": False, "reason": "fallback_not_configured"}
SOURCE_PRIORITY = {SHIPPED_SOURCE: 0, USER_SOURCE: 1}
ASCII_WORD = re.compile(r"[a-z0-9][a-z0-9_.+-]*")
CJK_RUN = re.compile(r"[一-鿿]+")
SLUG = re.compile(r"[a-z0-9][a-z0-9-]*")
TEXT_FIELDS = (("title", 5.0), ("use_when", 3.0), ("identifiers", 3.0), ("tags", 2.5), ("summary", 2.0))
FULL_TEXT_WEIGHT = 1.5
LITERAL_FIELDS = (
    ("title", 3.0),
    ("identifiers", 3.0),
    ("use_when", 2.0),
    ("summary", 2.0),
    ("tags", 2.0),
    ("body", 1.5),
)
MIN_SCORE = 0.2
RELATIVE_FLOOR = 0.4
USER_QUOTA = 3
DEFAULT_CATEGORIES = [
    {"id": "environment", "title": "环境与构建", "summary": "", "subcategories": []},
    {"id": "debugging", "title": "问题排查", "summary": "", "subcategories": []},
    {"id": "implementation", "title": "实现方法", "summary": "", "subcategories": []},
    {"id": "precision", "title": "精度与验证", "summary": "", "subcategories": []},
    {"id": "optimization", "title": "性能优化", "summary": "", "subcategories": []},
    {"id": "migration", "title": "迁移与平台差异", "summary": "", "subcategories": []},
]
DEFAULT_MODELS = ["simd", "simt", "regbase", "cube"]
DEFAULT_SCOPES = ["host", "kernel", "cross-core", "toolchain"]
DEFAULT_PLATFORMS = ["950", "a2", "a3", "310p", "310b", "910", "agnostic"]


class QueryError(ValueError):
    def __init__(self, code, message, details=None):
        super().__init__(message)
        self.code = code
        self.details = details


def error_payload(command, code, message, details=None):
    return {
        "schema_version": SCHEMA_VERSION,
        "ok": False,
        "command": command,
        "error": {"code": code, "message": message, **({"details": details} if details is not None else {})},
        "warnings": [],
    }


# ---------------------------------------------------------------- roots


def find_workspace(explicit=None):
    if explicit:
        path = Path(explicit).expanduser().resolve()
        if not path.is_dir():
            raise QueryError("invalid_argument", f"workspace is not a directory: {path}")
        return path
    folder = Path.cwd().resolve()
    for candidate in (folder, *folder.parents):
        if any((candidate / ".asc_harness" / base / "wikis" / "cards").is_dir() for base in ("resources", "modules")):
            return candidate
    return None


def find_user_wikis_root():
    configured = os.environ.get("ASC_USER_WIKIS_ROOT", "").strip()
    if configured:
        return Path(configured).expanduser().resolve()
    return None


def find_shipped_root(workspace=None):
    """The shipped card tree sits in ``cards`` under the wikis module, next to docs and scripts."""
    roots = []
    explicit = os.environ.get("ASC_WIKIS_HOME", "").strip()
    if explicit:
        p = Path(explicit).expanduser()
        roots.append(p)
        if (p / "catalog.json").is_file():
            return p.resolve()
    script = Path(__file__).resolve()
    if len(script.parents) >= 5:
        roots.append(script.parents[4] / "wikis")
    if workspace is not None:
        roots.extend(workspace / ".asc_harness" / base / "wikis" for base in ("resources", "modules"))
    for root in roots:
        if (root / "cards").is_dir():
            return (root / "cards").resolve()
    return None


def repair_command(root):
    interpreter = Path(sys.executable).as_posix()
    script = (Path(__file__).resolve().parents[4] / "wikis" / "scripts" / "build_index.py").as_posix()
    return f'"{interpreter}" "{script}" --root "{Path(root).as_posix()}" --write'


# ---------------------------------------------------------------- vocabulary


def load_config(shipped_root):
    """Vocabulary for validating filters: the ``wiki.json`` inside the shipped card tree.

    It is shipped next to ``index.md`` and ``catalog.json``, so the skill depends on the card tree
    alone and reads nothing else from the wikis module. The built-in defaults apply when no shipped
    tree was found or the file cannot be read.
    """
    config = {
        "categories": DEFAULT_CATEGORIES,
        "platforms": DEFAULT_PLATFORMS,
        "platform_aliases": {},
        "platform_prefixes": [],
        "ambiguous_platforms": {},
        "exec_models": DEFAULT_MODELS,
        "scopes": DEFAULT_SCOPES,
        "tag_values": {},
    }
    if shipped_root is None:
        return config
    try:
        data = json.loads((shipped_root / "wiki.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return config
    if not isinstance(data, dict):
        return config
    for key in (
        "categories",
        "platforms",
        "platform_aliases",
        "platform_prefixes",
        "ambiguous_platforms",
        "exec_models",
        "scopes",
        "tag_values",
    ):
        value = data.get(key)
        if isinstance(value, (list, dict)) and value:
            config[key] = value
    return config


def normalize_platform(token, config):
    if token is None:
        return None
    allowed = {str(item).casefold(): str(item) for item in config.get("platforms") or DEFAULT_PLATFORMS}
    value = re.sub(r"[\s_\-]", "", token.casefold())
    if value in allowed:
        return allowed[value]
    compact = {}
    for key, target in (config.get("platform_aliases") or {}).items():
        compact[re.sub(r"[\s_\-]", "", key)] = str(target)
    if value in compact:
        return compact[value]
    for prefix, target in config.get("platform_prefixes") or []:
        if value.startswith(re.sub(r"[\s_\-]", "", prefix.casefold())):
            return target
    for prefix, targets in (config.get("ambiguous_platforms") or {}).items():
        if value == re.sub(r"[\s_\-]", "", prefix.casefold()):
            raise QueryError(
                "invalid_argument",
                f"platform {token!r} covers {', '.join(targets)}; name the one you target",
                {"candidates": targets},
            )
    raise QueryError("invalid_argument", f"unknown platform: {token!r}", {"available": sorted(allowed.values())})


def check_vocabulary(config, args):
    """Validate category, subcategory, tag, exec_model and scope filters against the vocabulary."""
    categories = {row["id"]: row for row in config.get("categories") or []}
    if args.category and args.category not in categories:
        raise QueryError("invalid_argument", f"unknown category: {args.category!r}", {"available": sorted(categories)})
    if args.subcategory:
        parts = args.subcategory.strip("/").split("/")
        name = parts[-1]
        owners = [
            key
            for key, row in categories.items()
            if any(child["id"] == name for child in row.get("subcategories") or [])
        ]
        if args.category:
            owners = [owner for owner in owners if owner == args.category]
        if not owners:
            available = []
            for key, row in categories.items():
                for child in row.get("subcategories") or []:
                    available.append(f"{key}/{child['id']}")
            raise QueryError(
                "invalid_argument", f"unknown subcategory: {args.subcategory!r}", {"available": sorted(available)}
            )
        args.category = owners[0]
        args.subcategory = name
    values = config.get("tag_values") or {}
    for tag in args.tag:
        match = re.fullmatch(r"([a-z0-9-]+)/([A-Za-z0-9][A-Za-z0-9_.-]*)", tag)
        if match is None:
            raise QueryError("invalid_argument", f"tag must be facet/value: {tag!r}")
        facet, value = match.group(1), match.group(2)
        if facet in ("api", "error"):
            if facet == "error" and not value.isdigit():
                raise QueryError("invalid_argument", f"error tag must name an error code: {tag!r}")
            continue
        if facet == "tool":
            if value not in values.get("tool", {}):
                raise QueryError(
                    "invalid_argument",
                    f"unknown tool tag value: {value!r}",
                    {"available": sorted(values.get("tool") or {})},
                )
            continue
        if facet not in values:
            raise QueryError(
                "invalid_argument", f"unknown tag facet: {facet!r}", {"facets": sorted(values) + ["api", "error"]}
            )
        if value not in values[facet]:
            raise QueryError(
                "invalid_argument", f"unknown {facet} tag value: {value!r}", {"available": sorted(values[facet])}
            )
    for value in args.exec_model:
        if value not in (config.get("exec_models") or DEFAULT_MODELS):
            raise QueryError(
                "invalid_argument",
                f"unknown exec model: {value!r}",
                {"available": list(config.get("exec_models") or DEFAULT_MODELS)},
            )
    for value in args.scope:
        if value not in (config.get("scopes") or DEFAULT_SCOPES):
            raise QueryError(
                "invalid_argument",
                f"unknown scope: {value!r}",
                {"available": list(config.get("scopes") or DEFAULT_SCOPES)},
            )


# ---------------------------------------------------------------- tokenizing and scoring


STOP_CHARS = set(
    "的了很想要怎么如何候吗呢是和与或有把被给会就都也还又再而等这那到从让使之所以且于则但虽什哪谁我你他它们个些"
)
STOP_WORDS = {
    "the",
    "a",
    "an",
    "of",
    "to",
    "in",
    "on",
    "for",
    "and",
    "or",
    "is",
    "are",
    "how",
    "what",
    "when",
    "with",
    "using",
    "use",
}
TOP_WEIGHT = 5.0
FIELD_ORDER = [name for name, _ in TEXT_FIELDS] + ["full_text", "phrase", "platform"]


def tokens(text):
    """Lower-cased word tokens plus Chinese bigrams, with grammatical particles left out."""
    result = set()
    for word in ASCII_WORD.findall(str(text or "").casefold()):
        result.update(part for part in (word, *re.split(r"[_.+-]+", word)) if len(part) >= 2 and part not in STOP_WORDS)
    for run in CJK_RUN.findall(str(text or "")):
        for first, second in zip(run, run[1:]):
            bigram = first + second
            if not set(bigram) & STOP_CHARS:
                result.add(bigram)
        if len(run) == 1 and run not in STOP_CHARS:
            result.add(run)
    return result


def field_text(card, name):
    value = card.get(name)
    if name == "tags":
        return " ".join(str(item).replace("/", " ") for item in value or [])
    if isinstance(value, list):
        return " ".join(str(item) for item in value)
    return str(value or "")


class Scorer:
    """Coverage scoring over the cards that passed the filters.

    A card scores the share of the query that it matches, weighted by how prominently each token
    appears (title > triggers and identifiers > tags > summary > body) and by inverse document
    frequency over the cards that passed the filters.
    """

    def __init__(self, pairs):
        """``pairs`` is a list of ((source, path), card) records."""
        self.count = max(len(pairs), 1)
        self.frequency = {}
        self.field_tokens = {}
        for key, card in pairs:
            seen = set()
            for name, _ in TEXT_FIELDS:
                field = tokens(field_text(card, name))
                self.field_tokens[(key, name)] = field
                seen |= field
            for token in seen:
                self.frequency[token] = self.frequency.get(token, 0) + 1
        self.default_idf = math.log(1 + self.count)

    def idf(self, token):
        return math.log(1 + self.count / self.frequency.get(token, 0)) if token in self.frequency else self.default_idf

    def score(self, key, card, query, *, match, platform=None, root=None, full_text=False):
        if match == "literal":
            return self._literal(card, query, root)
        wanted = tokens(query)
        if not wanted:
            return 0.0, []
        weights = dict(TEXT_FIELDS)
        fields = {name: self.field_tokens.get((key, name), set()) for name in weights}
        if full_text and root is not None:
            weights["full_text"] = FULL_TEXT_WEIGHT
            fields["full_text"] = tokens(read_body(root, card["path"]))
        total = mass = 0.0
        matched = set()
        for token in wanted:
            if not full_text and token not in self.frequency:
                # Words no card contains cannot tell cards apart; they would only dilute the score.
                continue
            weight = self.idf(token)
            mass += weight
            hits = [name for name, field in fields.items() if token in field]
            if hits:
                total += weight * min(sum(weights[name] for name in hits), TOP_WEIGHT)
                matched.update(hits)
        if not mass:
            return 0.0, []
        score = total / mass / TOP_WEIGHT
        haystack = " ".join(field_text(card, name) for name in ("title", "use_when", "summary")).casefold()
        if query.strip().casefold() in haystack:
            score += 0.1
            matched.add("phrase")
        if platform and platform in (card.get("platforms") or []):
            score = min(score + 0.05, 1.0)
            matched.add("platform")
        return round(min(score, 1.0), 4), [name for name in FIELD_ORDER if name in matched]

    def _literal(self, card, needle, root):
        needle = needle.casefold()
        total, matched = 0.0, []
        for name, value in LITERAL_FIELDS:
            if name == "body":
                text = read_body(root, card["path"]).casefold() if root is not None else ""
            else:
                text = field_text(card, name).casefold()
            if needle and needle in text:
                total += value
                matched.append(name)
        return round(total / sum(value for _, value in LITERAL_FIELDS), 4), matched


def read_body(root, relative):
    try:
        text = (Path(root) / relative).read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""
    end = text.find("\n---", 3)
    if text.startswith("---") and end >= 0:
        body_start = end + 4
        return text[body_start:]
    return text


# ---------------------------------------------------------------- catalogs


def _safe_relative(path):
    if not isinstance(path, str) or not path or "\\" in path or path.startswith("/"):
        return False
    return all(part not in ("", ".", "..") for part in path.split("/"))


def card_files(root):
    root = Path(root)
    for path in sorted(root.rglob("*.md")):
        relative = path.relative_to(root)
        if not relative.parts or relative.name == "index.md" or len(relative.parts) < 2:
            continue
        if any(part in SKIPPED_DIRS or part.startswith(".") for part in relative.parts):
            continue
        yield path, relative.as_posix()


def user_index_problem(root, catalog):
    actual = {}
    for path, relative in card_files(root):
        try:
            actual[relative] = hashlib.sha256(path.read_bytes()).hexdigest()
        except OSError:
            return "user_index_stale"
    indexed = {card["path"]: card.get("sha256") for card in catalog["cards"]}
    if actual != indexed:
        return "user_index_stale"
    digest = hashlib.sha256()
    for card in sorted(catalog["cards"], key=lambda item: item["id"]):
        digest.update(card["id"].encode("utf-8"))
        digest.update(b"\0")
        digest.update(str(card.get("sha256")).encode("ascii"))
        digest.update(b"\n")
    return None if digest.hexdigest() == catalog.get("content_fingerprint") else "user_index_stale"


def load_catalog(root, source):
    if root is None or not Path(root).is_dir():
        return None, {"available": False, "reason": "root_missing"}
    root = Path(root).resolve()
    path = root / "catalog.json"
    if not path.is_file():
        return None, {"available": False, "reason": "catalog_missing"}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        data = None
    invalid = {"available": False, "reason": "catalog_invalid"}
    if source == "user":
        invalid["repair"] = repair_command(root)
    if (
        not isinstance(data, dict)
        or data.get("schema_version") != SCHEMA_VERSION
        or not isinstance(data.get("cards"), list)
        or not isinstance(data.get("categories"), list)
        or not isinstance(data.get("content_fingerprint"), str)
    ):
        return None, dict(invalid)
    for card in data["cards"]:
        if (
            not isinstance(card, dict)
            or not isinstance(card.get("id"), str)
            or not _safe_relative(card.get("path"))
            or not isinstance(card.get("title"), str)
            or not isinstance(card.get("summary"), str)
            or not isinstance(card.get("sha256"), str)
        ):
            return None, dict(invalid)
    if not (root / "index.md").is_file():
        return None, {"available": False, "reason": "navigation_index_missing"}
    if source == "user":
        problem = user_index_problem(root, data)
        if problem:
            return None, {"available": False, "reason": problem, "repair": repair_command(root)}
    return {"root": root, "catalog": data, "source": source}, {"available": True}


def load_sources(shipped_root, user_root):
    shipped, shipped_state = load_catalog(shipped_root, "shipped")
    if user_root is None:
        user, user_state = None, {"available": False, "reason": "user_wikis_not_installed"}
    else:
        user, user_state = load_catalog(user_root, "user")
    if user_state.get("reason") == "catalog_missing":
        has_cards = any(True for _ in card_files(user_root))
        user_state = (
            {"available": False, "reason": "user_index_missing", "repair": repair_command(user_root)}
            if has_cards
            else {"available": False, "reason": "user_wikis_empty"}
        )
    elif user_state.get("reason") == "navigation_index_missing":
        user_state = {"available": False, "reason": "user_index_missing", "repair": repair_command(user_root)}
    elif user_state.get("reason") == "root_missing":
        user_state = {"available": False, "reason": "user_wikis_not_installed"}
    return shipped, user, shipped_state, user_state


def source_rows(shipped_root, user_root, shipped_state, user_state, shipped, user):
    rows = []
    for name, priority, root, state, item in (
        (SHIPPED_SOURCE, 1, shipped_root, shipped_state, shipped),
        (USER_SOURCE, 2, user_root, user_state, user),
    ):
        row = {"name": name, "priority": priority, "available": bool(state.get("available"))}
        if row["available"]:
            row["cards"] = len(item["catalog"]["cards"])
            row["fingerprint"] = item["catalog"]["content_fingerprint"]
        else:
            row["reason"] = state.get("reason")
            if state.get("repair"):
                row["repair"] = state["repair"]
        rows.append(row)
    rows.append(dict(FALLBACK))
    return rows


def source_warnings(rows):
    warnings = []
    for row in rows:
        if row["name"] == SHIPPED_SOURCE and not row["available"]:
            warnings.append(
                {
                    "code": "shipped_index_unavailable",
                    "source": SHIPPED_SOURCE,
                    "message": (
                        "随包 wikis 索引不可用，请在工作区运行 "
                        "python3 .asc_harness/resources/wikis/scripts/build_index.py --write "
                        "或在源码仓运行 python3 .asc_harness/modules/wikis/scripts/build_index.py --write"
                    ),
                    "reason": row.get("reason"),
                }
            )
        if (
            row["name"] == USER_SOURCE
            and not row["available"]
            and row.get("reason") not in (None, "user_wikis_empty", "user_wikis_not_installed")
        ):
            warnings.append(
                {
                    "code": row.get("reason"),
                    "source": USER_SOURCE,
                    "message": "用户级 wikis 索引不可用",
                    "repair": row.get("repair"),
                }
            )
    return warnings


def local_path(item, card):
    root = item["root"].resolve()
    path = (root / card["path"]).resolve()
    return str(path if path.is_relative_to(root) else root / card["path"])


def source_name(item):
    return SHIPPED_SOURCE if item["source"] == "shipped" else USER_SOURCE


def card_entry(card, item):
    return {
        "source": source_name(item),
        "kind": "card",
        "id": card["id"],
        "title": card["title"],
        "summary": card["summary"],
        "use_when": card.get("use_when") or [],
        "platforms": card.get("platforms") or [],
        "exec_model": card.get("exec_model") or [],
        "scope": card.get("scope") or [],
        "tags": card.get("tags") or [],
        "status": card.get("status"),
        "local_path": local_path(item, card),
    }


# ---------------------------------------------------------------- commands


def category_rows(items):
    merged = {}
    for item in items:
        for row in item["catalog"]["categories"]:
            entry = merged.setdefault(
                row["id"],
                {
                    "kind": "category",
                    "id": row["id"],
                    "title": row.get("title") or row["id"],
                    "summary": row.get("summary") or "",
                    "count": 0,
                    "counts": {},
                    "children": {},
                },
            )
            entry["count"] += row.get("count") or 0
            entry["counts"][item["source"]] = row.get("count") or 0
            for child in row.get("children") or []:
                sub = entry["children"].setdefault(
                    child["id"],
                    {
                        "kind": "subcategory",
                        "id": child["id"],
                        "title": child.get("title") or child["id"],
                        "summary": child.get("summary") or "",
                        "count": 0,
                    },
                )
                sub["count"] += child.get("count") or 0
    for entry in merged.values():
        entry["children"] = [entry["children"][key] for key in sorted(entry["children"])]
    return [merged[key] for key in merged]


def discover_payload(workspace, sources, rows):
    items = [item for item in sources if item is not None]
    return {
        "schema_version": SCHEMA_VERSION,
        "ok": True,
        "command": "discover",
        "workspace": str(workspace) if workspace else None,
        "sources": rows,
        "categories": category_rows(items),
        "warnings": source_warnings(rows),
    }


def chosen_items(sources, source_choice):
    """Return [(short source name, item)] for the sources the caller asked for."""
    return [
        (name, item)
        for name, item in zip(("shipped", "user"), sources)
        if item is not None and source_choice in ("auto", name)
    ]


def browse_payload(sources, rows, source_choice, path, limit, offset, config=None):
    chosen = chosen_items(sources, source_choice)
    if not path:
        categories = category_rows([item for _, item in chosen])
        return {
            "schema_version": SCHEMA_VERSION,
            "ok": True,
            "command": "browse",
            "path": None,
            "source": source_choice,
            "entries": categories,
            "total": len(categories),
            "offset": offset,
            "truncated": False,
            "sources": rows,
            "warnings": source_warnings(rows),
        }
    parts = [part for part in path.strip("/").split("/") if part]
    if not parts or len(parts) > 2 or any(not SLUG.fullmatch(part) for part in parts):
        raise QueryError("invalid_argument", f"invalid wiki path: {path!r}; use <category> or <category>/<subcategory>")
    config_cats = {row["id"]: row for row in (config or {}).get("categories") or []}
    known_path = False
    if len(parts) == 1 and parts[0] in config_cats:
        known_path = True
    elif len(parts) == 2 and parts[0] in config_cats:
        known_path = any(child["id"] == parts[1] for child in config_cats[parts[0]].get("subcategories") or [])
    entries = {}
    if len(parts) == 1:
        for _, item in chosen:
            for row in item["catalog"]["categories"]:
                if row["id"] != parts[0]:
                    continue
                for child in row.get("children") or []:
                    entry = entries.setdefault(
                        child["id"],
                        {
                            "kind": "subcategory",
                            "id": child["id"],
                            "path": f"{parts[0]}/{child['id']}",
                            "title": child.get("title") or child["id"],
                            "summary": child.get("summary") or "",
                            "count": 0,
                        },
                    )
                    entry["count"] += child.get("count") or 0
        if known_path:
            for child in config_cats[parts[0]].get("subcategories") or []:
                entries.setdefault(
                    child["id"],
                    {
                        "kind": "subcategory",
                        "id": child["id"],
                        "path": f"{parts[0]}/{child['id']}",
                        "title": child.get("title") or child["id"],
                        "summary": child.get("summary") or "",
                        "count": 0,
                    },
                )
    ordered = [entries[key] for key in sorted(entries)]
    for _, item in chosen:
        for card in item["catalog"]["cards"]:
            if card.get("category") == parts[0] and card.get("subcategory") == (parts[1] if len(parts) == 2 else None):
                ordered.append(card_entry(card, item))
    ordered.sort(key=lambda row: (row["kind"] != "subcategory", SOURCE_PRIORITY.get(row.get("source"), 0), row["id"]))
    if not ordered and not known_path:
        raise QueryError("not_found", f"wiki path not found: {path!r}")
    total = len(ordered)
    page_end = offset + limit
    page = ordered[offset:page_end]
    return {
        "schema_version": SCHEMA_VERSION,
        "ok": True,
        "command": "browse",
        "path": path,
        "source": source_choice,
        "entries": page,
        "total": total,
        "offset": offset,
        "truncated": offset + len(page) < total,
        "sources": rows,
        "warnings": source_warnings(rows),
    }


def matches_filters(card, platform, args):
    platforms = card.get("platforms") or []
    if platform and platform not in platforms and "agnostic" not in platforms:
        return False
    if args.category and card.get("category") != args.category:
        return False
    if args.subcategory and card.get("subcategory") != args.subcategory:
        return False
    if args.exec_model and not set(args.exec_model) & set(card.get("exec_model") or []):
        return False
    if args.scope and not set(args.scope) & set(card.get("scope") or []):
        return False
    if args.tag and not set(args.tag) <= set(card.get("tags") or []):
        return False
    status = card.get("status") or "stable"
    if status == "deprecated" and not args.include_deprecated:
        return False
    return True


def search_payload(sources, rows, source_choice, args, platform):
    chosen = chosen_items(sources, source_choice)
    pools = [[card for card in item["catalog"]["cards"] if matches_filters(card, platform, args)] for _, item in chosen]
    # One scorer over both sources keeps scores comparable when the results are merged.
    scorer_pairs = []
    for (_, item), pool in zip(chosen, pools):
        for card in pool:
            scorer_pairs.append(((source_name(item), card["path"]), card))
    scorer = Scorer(scorer_pairs)
    candidates = []
    for (_, item), pool in zip(chosen, pools):
        for card in pool:
            score, matched = scorer.score(
                (source_name(item), card["path"]),
                card,
                args.query,
                match=args.match,
                platform=platform,
                root=item["root"],
                full_text=args.full_text,
            )
            if score > 0:
                entry = card_entry(card, item)
                entry.update(score=score, match_fields=matched)
                candidates.append(entry)
    best = max((row["score"] for row in candidates), default=0.0)
    floor = 0.02 if args.match == "literal" else max(MIN_SCORE, RELATIVE_FLOOR * best)
    candidates = [row for row in candidates if row["score"] >= floor]
    # Ties go to the card that matches in more fields, then to the shipped source, then to a stable id order.
    candidates.sort(
        key=lambda row: (-row["score"], -len(row["match_fields"]), SOURCE_PRIORITY[row["source"]], row["id"])
    )
    if source_choice == "auto":
        quota_merge(candidates, args.limit + args.offset)
    hits = {SHIPPED_SOURCE: 0, USER_SOURCE: 0}
    for row in candidates:
        hits[row["source"]] += 1
    total = len(candidates)
    page_start = args.offset
    page_end = args.offset + args.limit
    page = candidates[page_start:page_end]
    for rank, row in enumerate(page, args.offset + 1):
        row["rank"] = rank
    return {
        "schema_version": SCHEMA_VERSION,
        "ok": True,
        "command": "search",
        "query": args.query,
        "filters": {
            "platform": platform,
            "category": args.category,
            "subcategory": args.subcategory,
            "exec_model": args.exec_model,
            "scope": args.scope,
            "tags": args.tag,
            "match": args.match,
            "full_text": bool(args.full_text),
            "source": source_choice,
        },
        "sources": rows,
        "hits_by_source": hits,
        "total": total,
        "offset": args.offset,
        "truncated": args.offset + len(page) < total,
        "results": page,
        "warnings": source_warnings(rows),
    }


def quota_merge(candidates, span):
    """Reserve room for user-level hits; otherwise a large shipped corpus always crowds them out."""
    reserve = min(USER_QUOTA, max(span // 3, 1))
    seated = sum(1 for row in candidates[:span] if row["source"] == USER_SOURCE)
    picks = [row for row in candidates if row["source"] == USER_SOURCE][seated:reserve]
    for row in picks:
        del candidates[next(index for index, item in enumerate(candidates) if item is row)]
    insert_at = min(span, len(candidates)) - len(picks)
    for offset, row in enumerate(picks):
        candidates.insert(insert_at + offset, row)
        row["match_fields"].append("source_quota")


# ---------------------------------------------------------------- output


def render_text(payload):
    command = payload.get("command")
    lines = []
    if not payload.get("ok"):
        error = payload.get("error") or {}
        return f"{command or 'wiki'}: {error.get('code')}: {error.get('message')}"
    for warning in payload.get("warnings") or []:
        lines.append(
            f"! {warning.get('code')}: {warning.get('message')}"
            + (f"（修复：{warning['repair']}）" if warning.get("repair") else "")
        )
    if lines:
        lines.append("")
    if command == "discover":
        for row in payload["sources"]:
            state = f"available, {row['cards']} cards" if row["available"] else f"unavailable ({row.get('reason')})"
            lines.append(f"{row['name']}: {state}")
        lines.append("")
        for row in payload["categories"]:
            lines.append(f"- {row['id']}（{row['title']}，{row['count']} 张）：{row['summary']}")
            for child in row["children"]:
                lines.append(f"    - {child['id']}（{child['title']}，{child['count']} 张）：{child['summary']}")
    elif command == "browse":
        for entry in payload["entries"]:
            if entry.get("kind") == "card":
                lines.append(f"- [{entry['source']}] {entry['title']}（{entry['id']}）")
                lines.append(f"    {entry['summary']}")
                lines.append(f"    {entry['local_path']}")
            elif entry.get("kind") == "subcategory":
                lines.append(f"- {entry['id']}（{entry['title']}，{entry['count']} 张）：{entry['summary']}")
            else:
                lines.append(f"- {entry['id']}（{entry['title']}，{entry['count']} 张）：{entry['summary']}")
        if payload.get("truncated"):
            lines.append(f"（已省略后续条目，offset={payload['offset'] + len(payload['entries'])} 继续）")
    elif command == "search":
        if not payload["results"]:
            lines.append("没有匹配结果。放宽过滤条件或换用现象、错误码、API 名等词再试。")
        for row in payload["results"]:
            lines.append(
                f"{row['rank']}. [{row['source']}] {row['title']}（{row['id']}） score={row['score']} "
                f"match={','.join(row['match_fields'])}"
            )
            lines.append(f"    {row['summary']}")
            lines.append(f"    {row['local_path']}")
        hidden = {name: count for name, count in payload["hits_by_source"].items()}
        lines.append(
            f"（命中：随包 {hidden.get(SHIPPED_SOURCE, 0)}，用户级 {hidden.get(USER_SOURCE, 0)}；"
            f"本次返回 {len(payload['results'])} 条）"
        )
    return "\n".join(lines)


def emit(payload, pretty):
    if pretty == "text":
        print(render_text(payload))
    else:
        print(json.dumps(payload, ensure_ascii=False, separators=(",", ":"), indent=2 if pretty == "pretty" else None))
    if not payload.get("ok"):
        return 2 if payload["error"]["code"] == "invalid_argument" else 1
    for warning in payload.get("warnings") or []:
        if warning.get("code") == "shipped_index_unavailable":
            return 1
    return 0


def build_parser():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--workspace", type=Path, help="operator workspace root (default: discover from cwd)")
    common.add_argument(
        "--format",
        choices=("json", "text", "pretty"),
        default="json",
        help="json is one compact line; text is a short human listing; pretty is indented JSON",
    )
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("discover", parents=[common], help="source state and category routing summaries")
    browse = sub.add_parser(
        "browse", parents=[common], help="list categories, the subcategories of a category, or the cards of a path"
    )
    browse.add_argument("path", nargs="?")
    browse.add_argument("--source", choices=("auto", "shipped", "user"), default="auto")
    browse.add_argument("--limit", type=int, default=30)
    browse.add_argument("--offset", type=int, default=0)
    search = sub.add_parser(
        "search", parents=[common], help="rank cards by a question, a symptom, an error code or an API name"
    )
    search.add_argument("query")
    search.add_argument("--platform", help="target platform; cards listing it or agnostic match")
    search.add_argument("--category")
    search.add_argument("--subcategory", help="<subcategory> or <category>/<subcategory>")
    search.add_argument(
        "--exec-model", action="append", default=[], help="simd, simt, regbase or cube; repeatable (OR)"
    )
    search.add_argument(
        "--scope", action="append", default=[], help="host, kernel, cross-core or toolchain; repeatable (OR)"
    )
    search.add_argument("--tag", action="append", default=[], help="facet/value; repeatable (AND)")
    search.add_argument("--source", choices=("auto", "shipped", "user"), default="auto")
    search.add_argument("--match", choices=("text", "literal"), default="text")
    search.add_argument("--full-text", action="store_true", help="text match: also score the card bodies")
    search.add_argument("--limit", type=int, default=8)
    search.add_argument("--offset", type=int, default=0)
    search.add_argument("--include-deprecated", action="store_true")
    return parser


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    command = args.command
    try:
        workspace = find_workspace(args.workspace)
        shipped_root = find_shipped_root(workspace)
        user_root = find_user_wikis_root()
        config = load_config(shipped_root)
        shipped, user, shipped_state, user_state = load_sources(shipped_root, user_root)
        rows = source_rows(shipped_root, user_root, shipped_state, user_state, shipped, user)
        if command == "discover":
            payload = discover_payload(workspace, (shipped, user), rows)
        elif command == "browse":
            if not 1 <= args.limit <= 200 or args.offset < 0:
                raise QueryError("invalid_argument", "--limit must be 1..200 and --offset must be >= 0")
            payload = browse_payload((shipped, user), rows, args.source, args.path, args.limit, args.offset, config)
        else:
            if not 1 <= args.limit <= 50 or args.offset < 0:
                raise QueryError("invalid_argument", "--limit must be 1..50 and --offset must be >= 0")
            check_vocabulary(config, args)
            platform = normalize_platform(args.platform, config) if args.platform else None
            payload = search_payload((shipped, user), rows, args.source, args, platform)
        return emit(payload, args.format)
    except QueryError as error:
        return emit(error_payload(command, error.code, str(error), error.details), args.format)
    except (OSError, ValueError, KeyError, TypeError, AttributeError, IndexError) as error:
        return emit(error_payload(command, "internal_error", f"{type(error).__name__}: {error}"), args.format)


if __name__ == "__main__":
    raise SystemExit(main())
