# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Collect source-level slot and mutex evidence for human review."""

import re

from frontend import calls


INDEXED = re.compile(r"\b(\w+)\s*\[([^\[\]]+)\]")
ASSIGNMENT = re.compile(r"\b([A-Za-z_]\w*)\s*=(?!=)\s*([^;{}]+);")


def slot(expr, aliases):
    match = INDEXED.search(expr)
    if match:
        raw = re.sub(r"\s+", "", match[2])
        return {"base": match[1], "slot": aliases.get(raw, raw), "raw": raw}
    return None


def regional_checks(path, function, pair_only):
    findings = []
    previous = {}
    locks = {}
    aliases = {}
    assignments = iter(ASSIGNMENT.finditer(function.body))
    assignment = next(assignments, None)

    def record(code, line, message, key, evidence):
        findings.append(
            {
                "file": path,
                "line": line,
                "function": function.name,
                "rule": code,
                "message": message,
                "event": key,
                "confidence": "candidate",
                "evidence": evidence,
            }
        )

    if not pair_only:
        unsigned = set(re.findall(r"\b(?:uint32_t|uint64_t|size_t|unsigned(?:\s+int)?)\s+(\w+)", function.body))
        for index in re.finditer(r"\(\s*(\w+)\s*-\s*1[uUlL]*\s*\)\s*%\s*(\w+)", function.body):
            if index[1] in unsigned:
                record(
                    "CAPI-SYNC-010",
                    function.start_line + function.body.count("\n", 0, index.start()),
                    "Check first iteration of unsigned previous-slot expression",
                    [index[1], index[2]],
                    {"expression": index[0]},
                )

    for name, _, args, line, offset in calls(function):
        while assignment and assignment.end() <= offset:
            expression = re.sub(r"\s+", "", assignment[2])
            aliases[assignment[1]] = aliases.get(expression, expression)
            assignment = next(assignments, None)
        if name in ("asc_lock", "asc_unlock") and len(args) in (2, 3):
            pipe, mutex = args[:2]
            mode = args[2] if len(args) == 3 else "ASC_LOCK_BLOCK"
            key = [pipe, mutex, mode]
            if name == "asc_lock":
                if mutex in locks:
                    record("CAPI-SYNC-008", line, "Nested lock of same mutex ID", key, locks[mutex])
                locks[mutex] = {"lock_line": line, "key": key}
            else:
                held = locks.pop(mutex, {})
                if held.get("key") != key:
                    record("CAPI-SYNC-008", line, "Unlock lacks matching pipe, ID and mode", key, held)
        if pair_only:
            continue
        if name in ("asc_copy_gm2ub_align", "asc_copy_ub2gm_align") and len(args) >= 2:
            pipe, region = ("PIPE_MTE2", args[0]) if name == "asc_copy_gm2ub_align" else ("PIPE_MTE3", args[1])
            previous[pipe] = (slot(region, aliases), line)
        elif name == "asc_sync_notify" and len(args) == 3 and args[0] in previous:
            event_slot = slot(args[2], aliases)
            region, producer_line = previous[args[0]]
            if event_slot and region and region["slot"] != event_slot["slot"]:
                record(
                    "CAPI-SYNC-014",
                    line,
                    "Buffer and event table use different slot expressions",
                    args,
                    {"producer_line": producer_line, "buffer": region, "event_slot": event_slot},
                )
    for held in locks.values():
        record("CAPI-SYNC-008", held["lock_line"], "No matching unlock in function", held["key"], held)
    return findings
