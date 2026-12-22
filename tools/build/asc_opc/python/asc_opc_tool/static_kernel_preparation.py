#!/usr/bin/env python3
# -*- coding: UTF-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""OPC frontend results consumed by static specialization backends."""

from typing import TYPE_CHECKING, NamedTuple, Optional

if TYPE_CHECKING:
    from asc_op_compile_base.asc_op_compiler.static_kernel_stub import StaticKernelStub


class StaticKernelPreparation(NamedTuple):
    """Matching metadata owns its data; a stub is present only when requested."""

    stub: Optional["StaticKernelStub"]
    support_info: dict
