/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "alg_type.h"

namespace mc2_ops_hccl {

template <typename keyType>
std::string GetAlgoString(const std::map<keyType, std::string>& levelMap, keyType key)
{
    auto iter = levelMap.find(key);
    if (iter == levelMap.end()) {
        return "invalid algo type";
    } else {
        return iter->second;
    }
}

std::string TransferAlgType(AlgType algType)
{
    std::string algTypeStr;
    auto level0Iter = HCCL_ALGO_LEVEL0_NAME_MAP.find(algType.algoLevel0);
    auto level1Iter = HCCL_ALGO_LEVEL1_NAME_MAP.find(algType.algoLevel1);
    auto level2Iter = HCCL_ALGO_LEVEL2_NAME_MAP.find(algType.algoLevel2);
    if (level0Iter == HCCL_ALGO_LEVEL0_NAME_MAP.end() || level1Iter == HCCL_ALGO_LEVEL1_NAME_MAP.end() ||
        level2Iter == HCCL_ALGO_LEVEL2_NAME_MAP.end()) {
        algTypeStr = "not found";
    } else {
        // 将枚举值转换为整数进行拼接
        algTypeStr.append(static_cast<std::string>(level0Iter->second))
            .append("-")
            .append(static_cast<std::string>(level1Iter->second))
            .append("-")
            .append(static_cast<std::string>(level2Iter->second));
    }
    return algTypeStr;
}
} // namespace mc2_ops_hccl
