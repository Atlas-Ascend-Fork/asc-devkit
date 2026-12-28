# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Standalone CMake ASC executable driver and validation for engram_gate."""

from __future__ import annotations

import argparse
import importlib
import json
import pathlib
import sys

import torch

_TESTS_DIR = pathlib.Path(__file__).resolve().parent
_ROOT = _TESTS_DIR.parent
for _p in (_TESTS_DIR, _ROOT.parent):
    if str(_p) not in sys.path:
        sys.path.insert(0, str(_p))

_case_io = importlib.import_module("case_io")
_golden_mod = importlib.import_module("golden")
results_dir = _case_io.results_dir
run_profile = _case_io.run_profile
set_build_dir = _case_io.set_build_dir
golden = _golden_mod.golden


def engram_gate(
    x, key, value, weight, image_mask=None, *, blocks: int = 64, eps: float = 1e-6, clamp_value: float = 1e-6
) -> torch.Tensor:
    """Invoke the unified tiling-driven Engram Gate executable via file I/O."""
    out = torch.empty_like(x)
    has_mask = 1 if image_mask is not None else 0
    args = [x, key, value, weight, out, int(blocks), float(eps), float(clamp_value), has_mask]
    if image_mask is not None:
        args.append(image_mask)
    run_profile(_ROOT, "engram_gate", *args)
    return out


def verify_case_result(
    x: torch.Tensor,
    key: torch.Tensor,
    value: torch.Tensor,
    weight: torch.Tensor,
    work_inputs: list[torch.Tensor],
    mask: torch.Tensor | None,
    work_mask: torch.Tensor | None,
    actual: torch.Tensor,
    expected: torch.Tensor,
) -> tuple[float, float]:
    """Validate precision, mask preservation, and input immutability without relying on assert."""
    error = (actual.double() - expected).abs()
    matched = (error <= 2**-6 + 2**-6 * expected.abs()).double().mean().item()
    max_error = error.max().item()
    if not (matched >= 0.99 and max_error <= 1.0):
        raise RuntimeError(
            f"Precision check failed: matched_ratio={matched:.6f} (< 0.99) or max_abs_error={max_error:.6f} (> 1.0)"
        )
    if mask is not None:
        if not torch.equal(actual[mask].view(torch.int16), x[mask].view(torch.int16)):
            raise RuntimeError("Masked output elements were modified instead of preserving x.")
        if work_mask is None or not torch.equal(work_mask.view(torch.uint8), mask.view(torch.uint8)):
            raise RuntimeError("Input mask tensor was mutated during kernel execution.")
    for name, tensor, ref in zip(("x", "key", "value", "weight"), work_inputs, (x, key, value, weight)):
        if not torch.equal(tensor.view(torch.uint8), ref.view(torch.uint8)):
            raise RuntimeError(f"Input tensor '{name}' was mutated during kernel execution.")
    return matched, max_error


def main() -> None:
    parser = argparse.ArgumentParser(description="Validate engram_gate CMake ASC executable.")
    parser.add_argument("--build-dir", help="Directory containing compiled executable")
    parser.add_argument(
        "--profile",
        action="append",
        choices=("engram_gate", "b56_maskFalse", "b56_maskTrue", "b64_maskFalse", "b64_maskTrue"),
        help="Validate only specified variant(s); repeatable (default: all 4 canonical variants)",
    )
    parser.add_argument(
        "--extended",
        action="store_true",
        help="Also run extended dynamic-tiling cases (tail!=0, non-resident weight, chunked huge-D)",
    )
    parser.add_argument("--report", default="precision-results.json", help="Output JSON report filename")
    args = parser.parse_args()
    if args.build_dir:
        set_build_dir(args.build_dir)
    selected_profiles = None
    if args.profile and "engram_gate" not in args.profile:
        selected_profiles = set(args.profile)

    torch.set_num_threads(4)
    out_dir = results_dir(_ROOT)
    rows = []
    for case in ("random", "zero", "signed_cancellation"):
        g = torch.Generator().manual_seed(20261128)
        x = torch.randn((72, 4, 5120), generator=g).bfloat16()
        key = torch.randn(x.shape, generator=g).bfloat16()
        value = torch.randn((72, 5120), generator=g).bfloat16()
        weight = torch.randn((4, 5120), generator=g)
        if case == "zero":
            x.zero_()
            key.zero_()
            value.zero_()
            weight.zero_()
        if case == "signed_cancellation":
            key = x.clone()
            weight[:, ::2] *= -1
            value.mul_(0.125)
        for blocks in (56, 64):
            for kind in ("none", "partial", "all"):
                variant = f"b{blocks}_mask{kind != 'none'}"
                if selected_profiles is not None and variant not in selected_profiles:
                    continue
                mask = (
                    None
                    if kind == "none"
                    else (torch.arange(72) % 2 == 0 if kind == "partial" else torch.ones(72, dtype=torch.bool))
                )
                work_inputs = [t.clone() for t in (x, key, value, weight)]
                work_mask = None if mask is None else mask.clone()
                expected = golden(x, key, value, weight, mask)
                actual = engram_gate(*work_inputs, work_mask, blocks=blocks)
                matched, max_error = verify_case_result(
                    x, key, value, weight, work_inputs, mask, work_mask, actual, expected
                )
                row = {
                    "case": case,
                    "blocks": blocks,
                    "mask": kind,
                    "precision": "passed",
                    "matched_ratio": matched,
                    "max_abs_error": max_error,
                    "atol": 2**-6,
                    "rtol": 2**-6,
                    "required_matched_ratio": 0.99,
                    "max_abs_error_limit": 1.0,
                }
                rows.append(row)
                print(json.dumps(row), flush=True)
                (out_dir / args.report).write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")

    if args.extended:
        extended_specs = [
            ("tail_dim_non_resident", (19, 3, 211), 10, "partial"),
            ("chunked_huge_dim", (4, 4, 10240), 16, "partial"),
            ("chunked_huge_dim_tail", (3, 2, 10275), 6, "none"),
        ]
        for label, (t_dim, hc_dim, d_dim), blocks, kind in extended_specs:
            g = torch.Generator().manual_seed(20261227)
            x = torch.randn((t_dim, hc_dim, d_dim), generator=g).bfloat16()
            key = torch.randn((t_dim, hc_dim, d_dim), generator=g).bfloat16()
            value = torch.randn((t_dim, d_dim), generator=g).bfloat16()
            weight = torch.randn((hc_dim, d_dim), generator=g)
            mask = None if kind == "none" else (torch.arange(t_dim) % 2 == 0)
            work_inputs = [t.clone() for t in (x, key, value, weight)]
            work_mask = None if mask is None else mask.clone()
            expected = golden(x, key, value, weight, mask)
            actual = engram_gate(*work_inputs, work_mask, blocks=blocks)
            matched, max_error = verify_case_result(
                x, key, value, weight, work_inputs, mask, work_mask, actual, expected
            )
            row = {
                "case": label,
                "shape": [t_dim, hc_dim, d_dim],
                "blocks": blocks,
                "mask": kind,
                "precision": "passed",
                "matched_ratio": matched,
                "max_abs_error": max_error,
            }
            rows.append(row)
            print(json.dumps(row), flush=True)
            (out_dir / args.report).write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
