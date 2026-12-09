/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include "utils/std/cmath.h"

namespace FlashAttention {

constexpr uint32_t HEAD_DIM = 128;

constexpr uint32_t CV_PIPELINE_SLOT_NUM = 5;

constexpr uint32_t DB_SLOT_NUM = 2;

constexpr uint32_t L0C_QUEUE_DEPTH = 4;

struct SRAMLayoutAIC {
    uint32_t pL1Addr;
    uint32_t pL1Elems;
    uint32_t qL1Addr;
    uint32_t qL1Elems;
    uint32_t kL1Addr;
    uint32_t kL1Elems;
    uint32_t vL1Addr;
    uint32_t vL1Elems;
    uint32_t aL0AAddr;
    uint32_t aL0AElems;
    uint32_t bL0BAddr;
    uint32_t bL0BElems;
    uint32_t cL0CAddr;
    uint32_t cL0CElems;
};

struct SRAMLayoutAIV {
    uint32_t sUBAddr;
    uint32_t sUBElems;
    uint32_t oDeltaUBAddr;
    uint32_t oDeltaUBElems;
    uint32_t oAccUBAddr;
    uint32_t oAccUBElems;
    uint32_t pWorkUBAddr;
    uint32_t pWorkUBElems;
    uint32_t mUBAddr;
    uint32_t lUBAddr;
    uint32_t alphaUBAddr;
    uint32_t rowStatsUBElems;
};

struct FlashAttentionTilingData {
    uint32_t batchHeadNum;
    uint32_t seqLen;
    float scale;
    uint32_t br;
    uint32_t bc;
    uint32_t tr;
    uint32_t useAicNum;
    uint32_t numTasks;

    SRAMLayoutAIC layoutAIC;
    SRAMLayoutAIV layoutAIV;
};

} // namespace FlashAttention

namespace FlashAttention {

constexpr uint32_t L1_CAPACITY_BYTES = 512 * 1024;
constexpr uint32_t L0A_CAPACITY_BYTES = 64 * 1024;
constexpr uint32_t L0B_CAPACITY_BYTES = 64 * 1024;
constexpr uint32_t L0C_CAPACITY_BYTES = 256 * 1024;
constexpr uint32_t UB_CAPACITY_BYTES = 248 * 1024;

inline const char* MakeTiling(
    uint32_t batchSize, uint32_t headNum, uint32_t seqLen, float scale, uint32_t aicoreNum,
    FlashAttention::FlashAttentionTilingData& data)
{
    data = {};
    data.br = 128;
    data.bc = 128;
    if (batchSize == 0) {
        return "B 必须大于 0";
    }
    if (headNum == 0) {
        return "N 必须大于 0";
    }
    if (seqLen == 0) {
        return "S 必须大于 0";
    }
    if (scale == 0.0f || !std::isfinite(scale)) {
        return "scale 必须非 0 且为有限值";
    }
    if (aicoreNum == 0) {
        return "可用 AIC 核数必须大于 0";
    }
    const uint64_t batchHeadNum = static_cast<uint64_t>(batchSize) * headNum;
    if (batchHeadNum > std::numeric_limits<uint32_t>::max()) {
        return "B*N 超出 uint32_t 表示范围";
    }
    if (batchHeadNum > 131072 || batchHeadNum * seqLen > 131072) {
        return "B*N*S must not exceed 131072";
    }
    data.batchHeadNum = static_cast<uint32_t>(batchHeadNum);
    data.seqLen = seqLen;
    data.scale = scale;
    data.tr = AscendC::Std::ceil_div(seqLen, data.br);
    const uint64_t numTasks = batchHeadNum * data.tr;
    if (numTasks > std::numeric_limits<uint32_t>::max()) {
        return "任务数 B*N*ceil(S/128) 超出 uint32_t 表示范围";
    }
    data.numTasks = static_cast<uint32_t>(numTasks);
    data.useAicNum = data.numTasks < aicoreNum ? data.numTasks : aicoreNum;

    auto& aic = data.layoutAIC;

    aic.pL1Addr = 0;
    aic.pL1Elems = FlashAttention::CV_PIPELINE_SLOT_NUM * data.br * data.bc;
    aic.kL1Addr = aic.pL1Addr + aic.pL1Elems * sizeof(uint16_t);
    aic.kL1Elems = FlashAttention::DB_SLOT_NUM * data.bc * FlashAttention::HEAD_DIM;
    aic.qL1Addr = aic.kL1Addr + aic.kL1Elems * sizeof(uint16_t);
    aic.qL1Elems = FlashAttention::DB_SLOT_NUM * data.br * FlashAttention::HEAD_DIM;
    aic.vL1Addr = aic.qL1Addr + aic.qL1Elems * sizeof(uint16_t);
    aic.vL1Elems = FlashAttention::CV_PIPELINE_SLOT_NUM * data.bc * FlashAttention::HEAD_DIM;

    aic.aL0AAddr = 0;
    aic.aL0AElems = FlashAttention::DB_SLOT_NUM * data.bc *
                    (data.br > FlashAttention::HEAD_DIM ? data.br : FlashAttention::HEAD_DIM);
    aic.bL0BAddr = 0;
    aic.bL0BElems = FlashAttention::DB_SLOT_NUM * FlashAttention::HEAD_DIM * (data.br > data.bc ? data.br : data.bc);
    aic.cL0CAddr = 0;
    aic.cL0CElems = FlashAttention::L0C_QUEUE_DEPTH * data.br *
                    (data.bc > FlashAttention::HEAD_DIM ? data.bc : FlashAttention::HEAD_DIM);

    auto& aiv = data.layoutAIV;
    const uint32_t halfBr = data.br / 2;
    aiv.sUBAddr = 0;
    aiv.sUBElems = FlashAttention::DB_SLOT_NUM * halfBr * data.bc;
    aiv.oDeltaUBAddr = aiv.sUBAddr + aiv.sUBElems * sizeof(float);
    aiv.oDeltaUBElems = FlashAttention::DB_SLOT_NUM * halfBr * FlashAttention::HEAD_DIM;
    aiv.oAccUBAddr = aiv.oDeltaUBAddr + aiv.oDeltaUBElems * sizeof(float);
    aiv.oAccUBElems = FlashAttention::DB_SLOT_NUM * halfBr * FlashAttention::HEAD_DIM;
    aiv.pWorkUBAddr = aiv.oAccUBAddr + aiv.oAccUBElems * sizeof(float);

    aiv.pWorkUBElems = FlashAttention::DB_SLOT_NUM * halfBr * (data.bc + 1);
    aiv.mUBAddr = aiv.pWorkUBAddr + aiv.pWorkUBElems * sizeof(uint16_t);
    aiv.rowStatsUBElems = halfBr;
    aiv.lUBAddr = aiv.mUBAddr + aiv.rowStatsUBElems * sizeof(float);
    aiv.alphaUBAddr = aiv.lUBAddr + aiv.rowStatsUBElems * sizeof(float);

    if (aic.vL1Addr + aic.vL1Elems * sizeof(uint16_t) > L1_CAPACITY_BYTES ||
        aic.aL0AElems * sizeof(uint16_t) > L0A_CAPACITY_BYTES ||
        aic.bL0BElems * sizeof(uint16_t) > L0B_CAPACITY_BYTES || aic.cL0CElems * sizeof(float) > L0C_CAPACITY_BYTES ||
        aiv.alphaUBAddr + FlashAttention::CV_PIPELINE_SLOT_NUM * aiv.rowStatsUBElems * sizeof(float) >
            UB_CAPACITY_BYTES) {
        return "SRAM 布局超过片上空间容量";
    }
    return nullptr;
}

} // namespace FlashAttention
