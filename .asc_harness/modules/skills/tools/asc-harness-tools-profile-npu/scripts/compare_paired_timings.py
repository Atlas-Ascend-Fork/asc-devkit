# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Summarize complete, interleaved timing pairs from one measurement session."""

import argparse
import csv
from decimal import Decimal, InvalidOperation
import json
import math
from pathlib import Path
from statistics import median


FIELDS = {"case", "variant", "block", "order", "us"}


def read_pairs(stream, baseline, candidate, case):
    """Select two versions and match only within the same case and block."""
    reader = csv.DictReader(stream, strict=True)
    fields = reader.fieldnames or []
    if not FIELDS.issubset(fields) or len(set(fields)) != len(fields):
        raise ValueError("expected unique columns including case,variant,block,order,us")
    groups = {}
    positions = set()
    for row in reader:
        if None in row or any(row[key] is None for key in FIELDS):
            raise ValueError(f"line {reader.line_num}: malformed row")
        name, variant, block = (row[key].strip() for key in ("case", "variant", "block"))
        if case is not None and name != case:
            continue
        if not name or not block or not variant:
            raise ValueError(f"line {reader.line_num}: missing case, block or variant")
        try:
            order = int(row["order"])
        except ValueError as error:
            raise ValueError(f"line {reader.line_num}: invalid execution order") from error
        position = name, block, order
        if order < 0 or position in positions:
            raise ValueError(f"line {reader.line_num}: negative or duplicate execution order in {name}/{block}")
        positions.add(position)
        if variant not in (baseline, candidate):
            continue
        try:
            elapsed = Decimal(row["us"])
        except InvalidOperation as error:
            raise ValueError(f"line {reader.line_num}: invalid time") from error
        if not elapsed.is_finite() or not 0 < float(elapsed) < math.inf:
            raise ValueError(f"line {reader.line_num}: require positive finite us")
        pair = groups.setdefault(name, {}).setdefault(block, {})
        if variant in pair:
            raise ValueError(f"{name}/{block}: duplicate {variant}")
        pair[variant] = order, elapsed
    if not groups:
        raise ValueError("no matching measurements")
    return groups


def summarize(case, blocks, baseline, candidate):
    a, b, differences = [], [], []
    orders = {}
    for block, pair in blocks.items():
        if len(pair) != 2:
            raise ValueError(f"{case}/{block}: incomplete pair")
        (i, x), (j, y) = pair[baseline], pair[candidate]
        a.append(x)
        b.append(y)
        differences.append(y - x)
        orders.setdefault("AB" if i < j else "BA", []).append(y - x)
    left, right, delta = median(a), median(b), median(differences)
    order_medians = {order: median(values) for order, values in orders.items()}
    return {
        "pairs": len(blocks),
        "baseline_us": float(left),
        "candidate_us": float(right),
        "median_delta_us": float(delta),
        "mad_us": float(median(abs(d - delta) for d in differences)),
        "wins": sum(d < 0 for d in differences),
        "ties": differences.count(0),
        "losses": sum(d > 0 for d in differences),
        "direction_conflict": (right - left) * delta < 0,
        "order_direction_conflict": (order_medians["AB"] * order_medians["BA"] < 0 if len(orders) == 2 else None),
        "by_order": {
            order: {"pairs": len(orders[order]), "median_delta_us": float(value)}
            for order, value in sorted(order_medians.items())
        },
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path, help="UTF-8 CSV with case,variant,block,order,us")
    parser.add_argument("--baseline", required=True, type=str.strip, help="reference variant A")
    parser.add_argument("--candidate", required=True, type=str.strip, help="tested variant B")
    parser.add_argument("--case", type=str.strip, help="limit comparison to this case")
    args = parser.parse_args()
    if not args.baseline or not args.candidate or args.baseline == args.candidate:
        parser.error("choose two distinct, nonempty variants")
    try:
        with args.csv.open(newline="", encoding="utf-8-sig") as stream:
            groups = read_pairs(stream, args.baseline, args.candidate, args.case)
        cases = {name: summarize(name, blocks, args.baseline, args.candidate) for name, blocks in groups.items()}
        print(
            json.dumps(
                {"baseline": args.baseline, "candidate": args.candidate, "cases": cases}, allow_nan=False, indent=2
            )
        )
    except (OSError, csv.Error, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
