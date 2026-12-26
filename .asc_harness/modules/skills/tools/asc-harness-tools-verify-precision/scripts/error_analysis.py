#!/usr/bin/env python3
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------
"""精度调试 - 误差分析工具

分析算子输出与期望值之间的误差，提供详细的误差统计报告。
"""

import argparse
import sys


def _require_numpy():
    try:
        import numpy as np

        return np
    except ModuleNotFoundError:
        print(
            "错误: 当前 Python 缺少 numpy。请使用已安装 numpy 的 Python 3.10+ 解释器"
            "（例如目标执行环境的 torch/numpy venv 或配置了 numpy 的运行时环境）。",
            file=sys.stderr,
        )
        return None


def analyze_error(pred_file, truth_file, rtol=None, atol=None):
    """分析预测值与真值之间的误差

    Args:
        pred_file: 预测结果文件路径 (.npy)
        truth_file: 真值文件路径 (.npy)
        rtol: 相对误差容差
        atol: 绝对误差容差

    Returns:
        bool: 是否完成误差分析。精度结论由正式校验器提供。
    """
    np = _require_numpy()
    if np is None:
        return False
    try:
        pred = np.load(pred_file)
        truth = np.load(truth_file)
    except Exception as e:
        print(f"错误: 无法加载文件 - {e}")
        return False

    # 检查形状
    if pred.shape != truth.shape:
        print(f"错误: 形状不匹配 - pred={pred.shape}, truth={truth.shape}")
        return False

    if rtol is None or atol is None:
        raise ValueError("rtol and atol must be supplied by the caller")

    if not pred.size or not all(np.isfinite(v) and v >= 0 for v in (rtol, atol)):
        print("需要非空输入和有限非负容差", file=sys.stderr)
        return False
    pred, truth = pred.astype(np.float64), truth.astype(np.float64)
    abs_error = np.abs(pred - truth)
    rel_error = abs_error / np.maximum(np.abs(truth), np.finfo(float).tiny)

    print("=" * 60)
    print("误差分析报告")
    print("=" * 60)
    print(f"预测文件: {pred_file}")
    print(f"真值文件: {truth_file}")
    print(f"数据形状: {pred.shape}")
    print()

    pred_nan = int(np.isnan(pred).sum())
    pred_inf = int(np.isinf(pred).sum())
    truth_nan = int(np.isnan(truth).sum())
    truth_inf = int(np.isinf(truth).sum())
    nonfinite_err = ~np.isfinite(abs_error)
    nonfinite_count = int(nonfinite_err.sum())
    finite_abs = abs_error[~nonfinite_err]
    rel_finite_mask = np.isfinite(rel_error)
    rel_nonfinite_count = int((~rel_finite_mask).sum())
    finite_rel = rel_error[rel_finite_mask]

    if pred_nan or pred_inf or truth_nan or truth_inf:
        print("【非有限值统计】")
        print(f"  预测值 NaN: {pred_nan}, Inf: {pred_inf}")
        print(f"  真值   NaN: {truth_nan}, Inf: {truth_inf}")
        print(f"  非有限误差元素: {nonfinite_count}/{abs_error.size}")
        print()

    # 绝对误差统计（仅对有限误差元素统计，避免单个 NaN 污染全部指标）
    print("【绝对误差统计（有限值）】" if nonfinite_count else "【绝对误差统计】")
    if finite_abs.size:
        print(f"  最大值: {finite_abs.max():.6e}")
        print(f"  平均值: {finite_abs.mean():.6e}")
        print(f"  中位数: {np.median(finite_abs):.6e}")
        print(f"  标准差: {finite_abs.std():.6e}")
    else:
        print("  无有限误差元素")
    print()

    # 相对误差统计（单独统计非有限相对误差，避免真值为 0 导致除法溢出时被静默过滤）
    print(
        f"【相对误差统计（有限值，已排除 {rel_nonfinite_count}/{rel_error.size} 项非有限相对误差）】"
        if rel_nonfinite_count
        else "【相对误差统计】"
    )
    if finite_rel.size:
        print(f"  最大值: {finite_rel.max():.6e}")
        print(f"  平均值: {finite_rel.mean():.6e}")
        print(f"  中位数: {np.median(finite_rel):.6e}")
        print(f"  95分位: {np.percentile(finite_rel, 95):.6e}")
        print(f"  99分位: {np.percentile(finite_rel, 99):.6e}")
    else:
        print("  无有限相对误差元素")
    print()

    outliers = ~np.isclose(pred, truth, rtol=rtol, atol=atol, equal_nan=True)
    print(f"超差: {outliers.sum()}/{outliers.size}（仅供定位，正式结论由校验器提供）")
    print(f"容差: rtol={rtol:.0e}, atol={atol:.0e}")

    # 误差分布
    print("【误差分布】")
    if nonfinite_count:
        print(f"  非有限误差 (NaN/Inf): {nonfinite_count:6d} ({nonfinite_count / abs_error.size * 100:5.2f}%)")
    for threshold in [1e-3, 1e-4, 1e-5, 1e-6]:
        count = int((finite_abs > threshold).sum())
        rate = count / abs_error.size * 100
        print(f"  有限误差 > {threshold:.0e}: {count:6d} ({rate:5.2f}%)")
    print()

    # 最差样本
    if nonfinite_count:
        first_nf = tuple(map(int, np.argwhere(nonfinite_err)[0]))
        print("【首个非有限误差样本】")
        print(f"  位置: {first_nf}")
        print(f"  预测值: {pred[first_nf]:.6f}")
        print(f"  真值: {truth[first_nf]:.6f}")
        print()
    if finite_abs.size:
        safe_abs = np.where(nonfinite_err, -1.0, abs_error)
        worst_idx = int(np.argmax(safe_abs))
        worst_pos = tuple(map(int, np.unravel_index(worst_idx, pred.shape)))
        print("【最差有限样本】" if nonfinite_count else "【最差样本】")
        print(f"  位置: {worst_pos}")
        print(f"  预测值: {pred[worst_pos]:.6f}")
        print(f"  真值: {truth[worst_pos]:.6f}")
        print(f"  绝对误差: {abs_error[worst_pos]:.6e}")
        print(f"  相对误差: {rel_error[worst_pos]:.6e}")
        print()

    for position in np.argwhere(outliers)[:10]:
        idx = tuple(map(int, position))
        print(f"  @{idx}: 预测={pred[idx]:.6f}, 期望={truth[idx]:.6f}")
    return True


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="精度调试误差分析工具：统计实测与参考张量的逐位置误差分布（无默认容差，rtol/atol 必须显式传入）。",
        epilog="示例:\n"
        "  python3 error_analysis.py --actual out.npy --golden ref.npy --rtol 1e-4 --atol 1e-5\n"
        "  python3 error_analysis.py out.npy ref.npy 1e-4 1e-5",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    ap.add_argument("pos_actual", nargs="?", help="预测结果文件路径 (.npy)")
    ap.add_argument("pos_golden", nargs="?", help="参考真值文件路径 (.npy)")
    ap.add_argument("pos_rtol", nargs="?", type=float, help="相对误差容差")
    ap.add_argument("pos_atol", nargs="?", type=float, help="绝对误差容差")
    ap.add_argument("--actual", dest="opt_actual", help="预测结果文件路径 (.npy)")
    ap.add_argument("--golden", dest="opt_golden", help="参考真值文件路径 (.npy)")
    ap.add_argument("--rtol", dest="opt_rtol", type=float, help="相对误差容差（调用方显式提供）")
    ap.add_argument("--atol", dest="opt_atol", type=float, help="绝对误差容差（调用方显式提供）")
    args = ap.parse_args(argv)

    pred_file = args.opt_actual or args.pos_actual
    truth_file = args.opt_golden or args.pos_golden
    rtol = args.opt_rtol if args.opt_rtol is not None else args.pos_rtol
    atol = args.opt_atol if args.opt_atol is not None else args.pos_atol

    if not pred_file or not truth_file:
        ap.error("需要提供实测文件与参考文件（--actual/--golden 或前两个位置参数）")
    if rtol is None or atol is None:
        print("rtol 和 atol 必须由调用方显式提供", file=sys.stderr)
        return 2

    success = analyze_error(pred_file, truth_file, rtol, atol)
    return 0 if success else 2


if __name__ == "__main__":
    sys.exit(main())
