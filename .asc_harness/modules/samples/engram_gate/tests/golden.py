# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Higher precision CPU truth, independent of the generated kernel implementation."""

import torch


def golden(x, key, value, weight, image_mask=None, eps=1e-6, clamp_value=1e-6):
    is_2d = x.ndim == 2
    if is_2d:
        x = x.unsqueeze(-2)
        key = key.unsqueeze(-2)
    xh, kh, vh, wh = (t.double() for t in (x, key, value, weight))
    rstd = torch.rsqrt(xh.square().mean(-1) + eps) * torch.rsqrt(kh.square().mean(-1) + eps)
    dot = (xh * wh * kh).sum(-1) * rstd * x.shape[-1] ** -0.5
    gate = torch.sigmoid(torch.copysign(dot.abs().clamp_min(clamp_value).sqrt(), dot))
    y = xh + gate.unsqueeze(-1) * vh.unsqueeze(-2)
    if image_mask is not None:
        y[image_mask] = xh[image_mask]
    return y.squeeze(-2) if is_2d else y
