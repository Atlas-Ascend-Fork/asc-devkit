# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""950 C API event, participant and buffer evidence analysis."""

from collections import defaultdict
import re

from frontend import calls, CONTROL, DIRECTIVE
from regions import regional_checks


PAIR = {"asc_sync_notify", "asc_sync_wait"}
CROSS = re.compile(r"asc_sync_(inter|subblock|block|intra)_(arrive|wait)$")
PIPES = {"PIPE_MTE1", "PIPE_MTE2", "PIPE_MTE3", "PIPE_M", "PIPE_V", "PIPE_S", "PIPE_FIX"}
SIMPLE = {"asc_init", "asc_copy_gm2ub_align", "asc_copy_ub2gm_align", "sizeof", "alignas"}
BARRIERS = {"asc_sync", "asc_sync_pipe", "asc_sync_data_barrier"}
AIV_PIPES = {"PIPE_S", "PIPE_V", "PIPE_MTE2", "PIPE_MTE3"}
AIC_DESTINATIONS = {
    "PIPE_S": {"PIPE_MTE2", "PIPE_FIX"},
    "PIPE_M": {"PIPE_MTE1", "PIPE_FIX"},
    "PIPE_MTE1": {"PIPE_M", "PIPE_MTE2", "PIPE_FIX"},
    "PIPE_MTE2": {"PIPE_S", "PIPE_MTE1", "PIPE_FIX"},
    "PIPE_FIX": {"PIPE_S", "PIPE_M", "PIPE_MTE1", "PIPE_MTE2"},
}
SHORTCUTS = {
    "asc_sync_mte2": ("PIPE_MTE2", ("PIPE_MTE3", "PIPE_V")),
    "asc_sync_mte3": ("PIPE_MTE3", ("PIPE_MTE2", "PIPE_V")),
    "asc_sync_vec": ("PIPE_V", ("PIPE_MTE2", "PIPE_MTE3", "PIPE_S")),
}


def literal(value):
    match = re.fullmatch(r"(?:EVENT_ID)?(-?(?:0[xX][0-9a-fA-F]+|0|[1-9]\d*))[uUlL]*", value)
    return int(match[1], 0) if match else None


def audit_function(path, function, definitions, checked, frontend_gaps):
    events, findings, gaps, accesses, dependencies = [], [], [], [], []
    base = {"file": path, "function": function.name}
    active = {}
    mutex_releases = defaultdict(dict)
    edges = []
    last_writes = {}
    last_full = -1
    statements = list(calls(function))
    uncertain = bool(frontend_gaps or CONTROL.search(function.body) or DIRECTIVE.search(function.body))

    def gap(line, reason):
        gaps.append({**base, "line": line, "reason": reason})

    def finding(code, line, message, event, definite=False, **evidence):
        findings.append(
            {
                **base,
                "line": line,
                "rule": "CAPI-SYNC-" + code,
                "message": message,
                "event": list(event),
                "confidence": "definite" if definite else "candidate",
                "evidence": evidence,
            }
        )

    if uncertain:
        gap(function.start_line, "Control flow or preprocessing needs the active build context")
    if not function.kernel:
        gap(function.start_line, "Device helper entry state depends on caller")

    def access(expr, mode, pipe, line, order):
        region = re.sub(r"\s+", "", expr)
        item = {**base, "line": line, "region": region, "mode": mode, "pipe": pipe}
        accesses.append(item)
        last = last_writes.get(region)
        if last:
            producer, issued = last
            if producer["pipe"] != pipe:
                covered = last_full > issued or any(
                    source == producer["pipe"] and dest == pipe and issued < notify <= wait < order
                    for source, dest, notify, wait in edges
                )
                dependencies.append({"producer": producer, "consumer": item, "covered_in_source": covered})
                if not covered and checked != "pair":
                    finding(
                        "005",
                        line,
                        "No observed cross-pipe edge covers this buffer access",
                        [producer["pipe"], pipe],
                        producer=producer,
                        consumer=item,
                    )
        if mode == "write":
            last_writes[region] = (item, order)

    for order, (name, template, args, line, offset) in enumerate(statements):
        cross_match = CROSS.fullmatch(name)
        if name in PAIR or name.startswith("asc_sync") or name in {"asc_lock", "asc_unlock"}:
            events.append({**base, "line": line, "api": name, "args": args, "role": function.role})
        if name in PAIR:
            if len(args) != 3:
                gap(line, "Unresolved event signature")
                uncertain = True
                active.clear()
                continue
            src, dst, event = [arg.removeprefix("pipe_t::").removeprefix("event_t::") for arg in args]
            value = literal(event)
            key = (src, dst, f"EVENT_ID{value}" if value is not None else event)
            if "PIPE_ALL" in (src, dst) or (value is not None and not 0 <= value < 8):
                finding("001", line, "Event argument outside documented domain", key, not uncertain)
            elif value is None or src not in PIPES or dst not in PIPES:
                gap(line, "Symbolic event key: " + ", ".join(key))
                uncertain = True
                active.clear()
            elif (function.role == "AIV" and (src == dst or not {src, dst} <= AIV_PIPES)) or (
                function.role == "AIC" and dst not in AIC_DESTINATIONS.get(src, set())
            ):
                finding("001", line, "Unsupported 3510 pipe direction for " + function.role, key, not uncertain)
            elif name == "asc_sync_notify":
                if key in active:
                    finding(
                        "002",
                        line,
                        "Repeated notify before consumption",
                        key,
                        not uncertain,
                        notify_line=active[key][1],
                    )
                active[key] = (order, line)
            elif key in active:
                issued, _ = active.pop(key)
                edges.append((src, dst, issued, order))
            else:
                finding(
                    "003",
                    line,
                    "Wait has no preceding matching notify in this function",
                    key,
                    function.kernel and not uncertain,
                )
        elif cross_match:
            gap(line, "Cross-core participant topology and counter state require review")
            if len(args) == 2:
                number = literal(args[1])
                maximum = 31 if cross_match[1] == "intra" and function.role != "AIV" else 15
                if number is not None and not 0 <= number <= maximum:
                    finding("001", line, "Cross-core ID outside documented domain", args, not uncertain)
        elif name in ("asc_lock", "asc_unlock") and len(args) in (2, 3):
            pipe, mutex = args[:2]
            mode = args[2] if len(args) == 3 else "ASC_LOCK_BLOCK"
            if name == "asc_unlock":
                mutex_releases[mutex][pipe] = order
            elif mode == "ASC_LOCK_BLOCK":
                for released_pipe, release_order in mutex_releases[mutex].items():
                    edges.append((released_pipe, pipe, release_order, order))
        elif name in SHORTCUTS:
            if name == "asc_sync_vec" and not args:
                last_full = order
                continue
            if len(args) != 1 or literal(args[0]) not in range(8):
                gap(line, "Unknown convenience API event slot")
                active.clear()
                uncertain = True
                continue
            source, destinations = SHORTCUTS[name]
            for dest in destinations:
                key = (source, dest, f"EVENT_ID{literal(args[0])}")
                if key in active:
                    finding(
                        "002",
                        line,
                        "Convenience API reuses outstanding notify",
                        key,
                        not uncertain,
                        notify_line=active.pop(key)[1],
                    )
                edges.append((source, dest, order, order))
        elif name in BARRIERS:
            if name == "asc_sync" or (name == "asc_sync_pipe" and args == ["PIPE_ALL"]):
                last_full = order
                if checked != "pair" and re.search(r"\b(?:for|while)\b", function.body[:offset]):
                    finding("006", line, "Check full-pipeline barrier cost against a measured variant", args)
        elif name in {"asc_copy_gm2ub_align", "asc_copy_ub2gm_align"} and len(args) >= 2:
            pipe = "PIPE_MTE2" if name == "asc_copy_gm2ub_align" else "PIPE_MTE3"
            access(args[1], "read", pipe, line, order)
            access(args[0], "write", pipe, line, order)
        elif name == "asc_atomic_add" and args:
            access(args[0], "read", "PIPE_S", line, order)
            access(args[0], "write", "PIPE_S", line, order)
            gap(line, "Review GM and DCache visibility for scalar atomic access")
        elif name == "asc_vf_call" and template in definitions:
            vf = definitions[template]
            for operation, _, operands, _, _ in calls(vf):
                index = {"asc_loadalign": 1, "asc_storealign": 0}.get(operation)
                if index is not None and len(operands) > index:
                    root = re.match(r"\w+", operands[index])
                    if root and root[0] in vf.params and vf.params.index(root[0]) < len(args):
                        actual = args[vf.params.index(root[0])]
                        access(actual, "read" if index else "write", "PIPE_V", line, order)
            gap(line, "VF access summary covers recognized aligned load/store bases only")
            uncertain = True
        elif name not in SIMPLE and name not in {"if", "for", "while", "switch"}:
            gap(line, "Unmodeled call: " + name)
            active.clear()
            uncertain = True
    for key, (_, line) in active.items():
        finding("007", line, "Notify has no observed consumer before function end", key)
    findings.extend(regional_checks(path, function, checked == "pair"))
    return events, findings, gaps, accesses, dependencies


def cross_candidates(events):
    participants = defaultdict(lambda: defaultdict(list))
    for event in events:
        match = CROSS.fullmatch(event["api"])
        if match and len(event["args"]) == 2:
            mode, side = match.groups()
            raw_id = event["args"][1]
            number = literal(raw_id)
            channel = str(number) if number is not None else raw_id
            role = event.get("participant") or event["role"]
            if mode == "intra":
                if number is not None and role in ("AIV0", "AIV1", "AIC"):
                    channel = str(number + 16 if role == "AIV1" else number)
                    to_aic = (side == "arrive") == role.startswith("AIV")
                    channel += " to AIC" if to_aic else " from AIC"
                else:
                    channel = "unresolved topology"
            participants[mode, channel][side].append(event)
    findings = []
    for (mode, channel), sides in participants.items():
        if len(sides) == 1:
            for event in next(iter(sides.values())):
                findings.append(
                    {
                        **event,
                        "rule": "CAPI-SYNC-004",
                        "confidence": "candidate",
                        "event": [mode, channel],
                        "message": "Cross-core peer absent from scan",
                        "evidence": {"observed": event["api"]},
                    }
                )
    return findings
