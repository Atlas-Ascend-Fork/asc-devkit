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

"""Operator-agnostic roofline estimation CLI.

Consumes public JSON outputs exported by ``find-hardware-facts``
(``--identity-json``, ``--specs-json``, ``--throughput-json``, or combined ``--facts-json``)
plus explicit workload bandwidth assumptions (``--gm-bw-tbps`` or ``--hardware-json``).
"""

from __future__ import annotations

import argparse
import importlib
import sys
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPTS))
bridge = importlib.import_module("_engine_bridge")
flow_runtime = importlib.import_module("flow_runtime")


def build_case_for(op):
    def build_case(case, attrs, ctx):
        return flow_runtime.build(op, case, attrs, ctx)

    return build_case


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument(
        "--op",
        required=True,
        help="Operator flow name under references/examples/<op>_flow.json or explicit path to *_flow.json",
    )
    ap.add_argument("--cases", type=Path, required=True, help="Performance test case JSON")
    ap.add_argument(
        "--facts-json", type=Path, help="Combined JSON with {identity, specs, throughput} from find-hardware-facts"
    )
    ap.add_argument("--identity-json", type=Path, help="Output of `query.py identity --arch 3510 --format json`")
    ap.add_argument("--specs-json", type=Path, help="Output of `query.py specs --arch 3510 --format json --limit 5000`")
    ap.add_argument(
        "--throughput-json", type=Path, help="Output of `query.py throughput --arch 3510 --format json --limit 5000`"
    )
    ap.add_argument("--hardware-json", type=Path, help="Optional caller workload bandwidth & overhead JSON profile")
    ap.add_argument("--instruction-json", type=Path, help="Optional pre-built vector instruction DB JSON")
    ap.add_argument("--simt-json", type=Path, help="Optional pre-built SIMT instruction DB JSON")
    ap.add_argument(
        "--gm-bw-tbps",
        type=float,
        help="Explicit workload GM bandwidth assumption in TB/s (required unless --hardware-json)",
    )
    ap.add_argument("--l2-bw-tbps", type=float, help="Optional L2 bandwidth assumption in TB/s")
    ap.add_argument("--fixed-overhead-us", type=float, help="Optional fixed launch overhead floor in microseconds")
    ap.add_argument("--emit-jsonl", type=Path, help="Emit derived standard cases as JSONL")
    ap.add_argument("--show-case", action="store_true", help="Print derived standard case dicts")
    args = ap.parse_args(argv)
    bridge.run_build(
        build_case_for(args.op),
        args.cases,
        show_case=args.show_case,
        emit_jsonl=args.emit_jsonl,
        facts_json=args.facts_json,
        identity_json=args.identity_json,
        specs_json=args.specs_json,
        throughput_json=args.throughput_json,
        hardware_json=args.hardware_json,
        instruction_json=args.instruction_json,
        simt_json=args.simt_json,
        gm_bw_tbps=args.gm_bw_tbps,
        l2_bw_tbps=args.l2_bw_tbps,
        fixed_overhead_us=args.fixed_overhead_us,
    )


if __name__ == "__main__":
    main()
