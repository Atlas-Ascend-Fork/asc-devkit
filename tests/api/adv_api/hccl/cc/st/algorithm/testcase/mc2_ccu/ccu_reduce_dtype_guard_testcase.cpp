/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ccu_kernel_alg_base.h"
#include "ccu_kernel_utils.h"

#include <gtest/gtest.h>

namespace {
using namespace mc2_ops_hccl;
// INT8+SUM 在 CCU mesh 规约 kernel 的升格路径上会挂死（hccl 081b9e62 同款防御）：入口直接返回参数错误
TEST(CcuReduceDataTypeGuard, RejectsInt8SumOnly)
{
    EXPECT_EQ(CheckCcuReduceDataType(HCCL_DATA_TYPE_INT8, HCCL_REDUCE_SUM), CcuResult::CCU_E_PARA);
    EXPECT_EQ(CheckCcuReduceDataType(HCCL_DATA_TYPE_INT8, HCCL_REDUCE_MAX), CcuResult::CCU_SUCCESS);
    EXPECT_EQ(CheckCcuReduceDataType(HCCL_DATA_TYPE_INT8, HCCL_REDUCE_MIN), CcuResult::CCU_SUCCESS);
    EXPECT_EQ(CheckCcuReduceDataType(HCCL_DATA_TYPE_FP16, HCCL_REDUCE_SUM), CcuResult::CCU_SUCCESS);
    EXPECT_EQ(CheckCcuReduceDataType(HCCL_DATA_TYPE_INT32, HCCL_REDUCE_SUM), CcuResult::CCU_SUCCESS);
}
} // namespace
