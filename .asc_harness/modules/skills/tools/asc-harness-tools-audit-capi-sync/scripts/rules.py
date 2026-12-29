# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Single registry for the CAPI-SYNC audit rules.

The numeric IDs are part of the report contract. Keep the sequence contiguous and
update the rule table and tests together when a rule is added or removed.
"""

from __future__ import annotations

RULES = (
    ("CAPI-SYNC-001", "event-domain", "Validate event IDs, PIPE_ALL, and 950 pipe direction"),
    ("CAPI-SYNC-002", "duplicate-notify", "Detect notify before the previous event is consumed"),
    ("CAPI-SYNC-003", "unmatched-wait", "Detect a wait without a matching notify in the function"),
    ("CAPI-SYNC-004", "cross-core-topology", "Check cross-core participants, direction, and logical channel"),
    ("CAPI-SYNC-005", "data-dependency", "Detect a missing synchronization edge for a recognized data flow"),
    ("CAPI-SYNC-006", "loop-full-barrier", "Flag a full-pipeline barrier that occurs in a loop"),
    ("CAPI-SYNC-007", "unconsumed-notify", "Detect a notify left without an observed consumer"),
    ("CAPI-SYNC-008", "lock-pairing", "Validate lock and unlock pipe, mutex ID, and mode"),
    ("CAPI-SYNC-009", "unsigned-previous-slot", "Flag first-iteration underflow in (iteration-1)%N"),
    ("CAPI-SYNC-010", "buffer-event-slot", "Detect different slot expressions for transfer and notify"),
    ("CAPI-SYNC-011", "mix12-ready-producer", "Detect publish_ready without an L0C to UB producer"),
    ("CAPI-SYNC-012", "mix12-protocol-and-reuse", "Detect raw cross-core calls, early reuse, and missing drain"),
    ("CAPI-SYNC-013", "mix12-peer-pairing", "Detect AIC/AIV ready, release, and channel topology errors"),
    ("CAPI-SYNC-014", "ub-l0c-reuse", "Detect UB overlap and missing single-buffer L0C synchronization"),
    ("CAPI-SYNC-015", "multi-block-gm-partition", "Verify block-derived values reach a GM address or helper"),
    (
        "CAPI-SYNC-016",
        "mix12-dynamic-parameters",
        "Flag unprovable dynamic IDs, one-sided branches, and MIX12 barriers",
    ),
)

RULE_IDS = tuple(rule_id for rule_id, _, _ in RULES)
RULE_CATALOG = {rule_id: {"title": title, "description": description} for rule_id, title, description in RULES}
if RULE_IDS != tuple(f"CAPI-SYNC-{index:03d}" for index in range(1, len(RULES) + 1)):
    raise RuntimeError("CAPI-SYNC rule IDs must be contiguous starting at 001")


def validate_rule_ids(items) -> None:
    """Raise when a detector emits an unregistered CAPI-SYNC rule."""
    unknown = sorted(
        {
            item.get("rule")
            for item in items
            if isinstance(item, dict)
            and isinstance(item.get("rule"), str)
            and item["rule"].startswith("CAPI-SYNC-")
            and item["rule"] not in RULE_CATALOG
        }
    )
    if unknown:
        raise ValueError("Unregistered CAPI-SYNC rule(s): " + ", ".join(unknown))
