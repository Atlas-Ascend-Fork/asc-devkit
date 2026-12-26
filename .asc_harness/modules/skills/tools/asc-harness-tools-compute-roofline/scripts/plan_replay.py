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

"""Plan output spans for a replayable recurrence using integer work estimates."""

import argparse
import json


def plan(steps, parts, update, emit, store, dedicated):
    """Minimize the heaviest block, breaking ties by total updates per stripe."""
    if not 1 <= parts <= steps or min(update, emit) < 1 or store < 0:
        raise ValueError("require 1 <= parts <= steps, update/emit > 0 and store >= 0")

    def partition(limit):
        # Work backwards. For fixed end, the earliest feasible start leaves
        # the least work for earlier blocks. Reserve one output per earlier
        # block. The lower bound on start grows monotonically with end.
        spans = []
        if dedicated:
            cost = steps * update + store
            if cost > limit:
                return None
            spans.append((steps, steps, cost))
        end = steps
        for i in reversed(range(parts)):
            fixed = end * update + (store if not spans else 0)
            start = max(i, end - (limit - fixed) // emit)
            if start >= end:
                return None
            spans.append((start, end, fixed + (end - start) * emit))
            end = start
        return spans[::-1] if end == 0 else None

    low, high = 0, steps * (update + emit) + store
    while low < high:
        mid = (low + high) // 2
        if partition(mid) is None:
            low = mid + 1
        else:
            high = mid

    spans = partition(low)
    return {
        "parts": parts,
        "state_owner": "dedicated" if dedicated else "last",
        "peak_cost": low,
        "updates_per_stripe": sum(end for _, end, _ in spans),
        "spans": [
            {"start": start, "end": end, "cost": cost, "store_final": i == len(spans) - 1}
            for i, (start, end, cost) in enumerate(spans)
        ],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--steps", type=int, required=True, help="sequence length")
    parser.add_argument("--stripes", type=int, required=True, help="independent groups before splitting")
    parser.add_argument("--parts", type=int, required=True, help="nonempty output spans per stripe")
    parser.add_argument("--update", type=int, required=True, help="work per state update")
    parser.add_argument("--emit", type=int, required=True, help="extra work per output step")
    parser.add_argument("--store", type=int, required=True, help="work to write the final state once")
    args = parser.parse_args()
    if args.stripes < 1:
        parser.error("stripes must be positive")
    choices = [(1, False)]
    if args.parts != 1:
        choices.append((args.parts, False))
    choices.append((args.parts, True))
    plans = []
    for parts, dedicated in choices:
        try:
            result = plan(args.steps, parts, args.update, args.emit, args.store, dedicated)
        except ValueError as error:
            parser.error(str(error))
        result["blocks"] = len(result["spans"]) * args.stripes
        plans.append(result)
    print(json.dumps(plans, indent=2))


if __name__ == "__main__":
    main()
