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

"""Shared CLI argument error guidance and unified text/JSON error formatting for API query CLIs."""

from __future__ import annotations

import argparse
import json
import sys
from typing import Any, NoReturn

_GLOBAL_VALUE_OPTS = frozenset({"--root", "--index-dir", "--arch", "--comment-mode", "--scope", "--max-chars"})
_KNOWN_SUBCOMMANDS = frozenset(
    {"rules", "catalog", "search", "lookup", "read", "discover", "status", "index-build", "index-status"}
)

_SUBCOMMAND_FLAG_HINTS: dict[tuple[str, str], str] = {
    ("lookup", "--full"): (
        "Use `lookup <symbol> --read --override-id <id>` (or `--dtype <t> --read` / `--max-chars 0`) "
        "instead of `--full`."
    ),
    ("search", "--match"): (
        "`search` does not accept `--match`; pass free-text/subword keywords as a positional query, "
        "or use `--api <name|prefix*>` for exact/wildcard symbol matching."
    ),
    (
        "search",
        "--symbol",
    ): "Use `--api <name|prefix*>` with `search`, or run `lookup <symbol> --read` for a specific API.",
    (
        "search",
        "--name",
    ): "Use `--api <name|prefix*>` with `search`, or run `lookup <symbol> --read` for a specific API.",
    (
        "search",
        "--query",
    ): 'Pass search terms as a positional argument (e.g. `search "<keywords>"`) instead of `--query`.',
    (
        "search",
        "--grep",
    ): 'Pass search terms as a positional argument (e.g. `search "<keywords>"`) instead of `--grep`.',
    ("search", "-q"): 'Pass search terms as a positional argument (e.g. `search "<keywords>"`) instead of `-q`.',
    ("search", "--read"): (
        "`--read` belongs to `lookup`, not `search`; find symbols with `search` first, "
        "then run `lookup <symbol|override_id> --read`."
    ),
    ("lookup", "--profile"): (
        "`lookup` filters by `--dtype` / `--arity` / `--override-id` (plus `--header` for SIMT), "
        "not `--profile`; use `search` or `catalog` to filter by `--profile`."
    ),
    ("lookup", "--domain"): (
        "`lookup` filters by `--dtype` / `--arity` / `--override-id` (plus `--header` for SIMT), "
        "not `--domain`; use `search` or `catalog` to filter by `--domain`."
    ),
    ("rules", "--domain"): (
        "`rules` accepts `--profile <profile_id>`, not `--domain`; "
        "run `catalog --domain <VF|AIV|AIC|Scalar|Core>` to list profiles in a domain first."
    ),
    ("read", "--annotations"): "Header comments are read directly from upstream headers; omit `--annotations`.",
}

_GLOBAL_FLAG_HINTS: dict[str, str] = {
    "--product": "Use `--arch <arch>` (default: dav-3510) to select the target architecture instead of `--product`.",
    "--soc": "Use `--arch <arch>` (default: dav-3510) to select the target architecture instead of `--soc`.",
    "--full": "Use `lookup <symbol> --read --override-id <id>` (or `--max-chars 0`) instead of `--full`.",
    "--symbol": "Use `lookup <symbol> --read` or `search --api <symbol>` instead of `--symbol`.",
    "--query": 'Use `search "<keywords>"` with a positional query string instead of `--query`.',
    "--grep": 'Use `search "<keywords>"` with a positional query string instead of `--grep`.',
    "-q": 'Use `search "<keywords>"` with a positional query string instead of `-q`.',
}


def detect_subcommand(argv: list[str]) -> str | None:
    """Return the first recognized query subcommand in argv, skipping global value flags."""
    skip = False
    for tok in argv:
        if skip:
            skip = False
            continue
        if tok in _GLOBAL_VALUE_OPTS:
            skip = True
            continue
        if tok.startswith("-"):
            continue
        if tok in _KNOWN_SUBCOMMANDS:
            return tok
        return None
    return None


def explicit_json_requested(argv: list[str]) -> bool:
    """Return True iff the caller explicitly requested `--format json` on the CLI."""
    for idx, tok in enumerate(argv):
        if tok == "--format=json":
            return True
        if tok == "--format" and idx + 1 < len(argv) and argv[idx + 1] == "json":
            return True
    return False


def explicit_text_requested(argv: list[str]) -> bool:
    """Return True iff the caller explicitly requested `--format text` on the CLI."""
    for idx, tok in enumerate(argv):
        if tok == "--format=text":
            return True
        if tok == "--format" and idx + 1 < len(argv) and argv[idx + 1] == "text":
            return True
    return False


def build_cli_error_hints(message: str, *, subcommand: str | None = None) -> list[str]:
    """Return up to two actionable recovery hints for recognized mistyped CLI flags."""
    marker = "unrecognized arguments:"
    idx = message.find(marker)
    if idx == -1:
        return []
    start = idx + len(marker)
    tail = message[start:].strip()
    hints: list[str] = []
    seen: set[str] = set()
    for raw_tok in tail.split():
        if not raw_tok.startswith("-"):
            continue
        flag = raw_tok.split("=", 1)[0]
        hint = None
        if subcommand:
            hint = _SUBCOMMAND_FLAG_HINTS.get((subcommand, flag))
        if hint is None:
            hint = _GLOBAL_FLAG_HINTS.get(flag)
        if hint and hint not in seen:
            seen.add(hint)
            hints.append(hint)
            if len(hints) >= 2:
                break
    return hints


def build_error_envelope(
    command: str | None, *, code: str, message: str, hint: str | None = None, details: dict[str, Any] | None = None
) -> dict[str, Any]:
    """Return the canonical JSON error envelope matching output_renderer.build_json_error."""
    err_obj: dict[str, Any] = dict(details) if isinstance(details, dict) else {"code": code, "message": message}
    err_obj.setdefault("code", code)
    err_obj.setdefault("message", message)
    if hint and not err_obj.get("hint"):
        err_obj["hint"] = hint
    return {"ok": False, "command": command, "count": 0, "items": [], "hits": [], "overloads": [], "error": err_obj}


def emit_error(
    *,
    prog: str = "api_query.py",
    command: str | None = None,
    code: str,
    message: str,
    hint: str | None = None,
    details: dict[str, Any] | None = None,
    output_format: str = "text",
    exit_code: int = 2,
    raw_text: str | None = None,
) -> int:
    """Emit structured JSON to stdout in JSON mode, or clean human text to stderr in text mode."""
    if output_format == "json":
        payload = build_error_envelope(command, code=code, message=message, hint=hint, details=details)
        print(json.dumps(payload, ensure_ascii=False, indent=2))
        return exit_code
    if raw_text:
        print(raw_text, file=sys.stderr)
    else:
        print(f"{prog}: {message}", file=sys.stderr)
        if hint:
            print(f"hint: {hint}", file=sys.stderr)
    return exit_code


def emit_exception_error(
    err: Exception,
    *,
    prog: str = "api_query.py",
    command: str | None = None,
    output_format: str = "text",
    exit_code: int = 2,
) -> int:
    """Emit InvalidFilterError or ValueError cleanly in text or JSON mode without Traceback."""
    to_dict = getattr(err, "to_dict", None)
    if callable(to_dict):
        details = to_dict()
        return emit_error(
            prog=prog,
            command=command,
            code=str(details.get("code") or "invalid_argument"),
            message=str(details.get("message") or err),
            hint=details.get("hint"),
            details=details,
            output_format=output_format,
            exit_code=exit_code,
            raw_text=f"{prog}: {err}",
        )
    return emit_error(
        prog=prog,
        command=command,
        code="invalid_argument",
        message=str(err),
        output_format=output_format,
        exit_code=exit_code,
        raw_text=f"{prog}: error: {err}",
    )


class GuidedArgumentParser(argparse.ArgumentParser):
    """ArgumentParser that preserves exact argparse errors while adding mistyped-flag hints & JSON safety."""

    def __init__(self, *args: Any, default_json_commands: frozenset[str] | None = None, **kwargs: Any) -> None:
        super().__init__(*args, **kwargs)
        self._active_subcommand: str | None = None
        self._explicit_json: bool = False
        self._explicit_text: bool = False
        self._default_json_commands: frozenset[str] = default_json_commands or frozenset()

    def parse_known_args(self, args: Any = None, namespace: Any = None):
        raw = list(sys.argv[1:] if args is None else args)
        if self._active_subcommand is None:
            self._active_subcommand = detect_subcommand(raw)
        if not self._explicit_json:
            self._explicit_json = explicit_json_requested(raw)
        if not self._explicit_text:
            self._explicit_text = explicit_text_requested(raw)
        return super().parse_known_args(args, namespace)

    def error(self, message: str) -> NoReturn:
        subcmd = self._active_subcommand
        if subcmd is None:
            prog_parts = self.prog.split()
            if len(prog_parts) >= 2 and prog_parts[-1] in _KNOWN_SUBCOMMANDS:
                subcmd = prog_parts[-1]
        hints = build_cli_error_hints(message, subcommand=subcmd)
        want_json = self._explicit_json or (not self._explicit_text and subcmd in self._default_json_commands)
        if want_json:
            code = "unrecognized_arguments" if "unrecognized arguments:" in message else "invalid_arguments"
            payload = build_error_envelope(subcmd, code=code, message=message, hint=" ".join(hints) if hints else None)
            print(json.dumps(payload, ensure_ascii=False, indent=2))
            self.exit(2)
        self.print_usage(sys.stderr)
        sys.stderr.write(f"{self.prog}: error: {message}\n")
        for hint in hints:
            sys.stderr.write(f"hint: {hint}\n")
        self.exit(2)
