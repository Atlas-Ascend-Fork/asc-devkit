/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file hccl_ccu_xn_utils.h
 * \brief
 */
#ifndef IMPL_HCCL_CCU_XN_UTILS_H
#define IMPL_HCCL_CCU_XN_UTILS_H

#include "../common/hccl_inner_def.h"
#include "../common/hccl_utils.h"

namespace AscendC {

constexpr uint64_t ALGO_TYPE_MASK = 0x7f;
constexpr uint64_t OUT_DATA_TYPE_MASK = 0x7f;
constexpr uint64_t REDUCE_TYPE_MASK = 0x7f;
constexpr uint64_t DATA_TYPE_MASK = 0x7f;
constexpr uint64_t COMM_TYPE_MASK = 0x7f;

constexpr uint64_t ALGO_TYPE_SHIFT = 32;
constexpr uint64_t OUT_DATA_TYPE_SHIFT = 24;
constexpr uint64_t REDUCE_TYPE_SHIFT = 16;
constexpr uint64_t DATA_TYPE_SHIFT = 8;
constexpr uint64_t COMM_TYPE_SHIFT = 0;

constexpr int CCU_PARAM_INDEX = 2;

constexpr uint64_t V1_REPEAT_NUM_SHIFT = 55U;
constexpr uint64_t V1_REPEAT_LOOP_INDEX_SHIFT = 48U;
constexpr uint64_t V1_TOTAL_LOOP_NUM_SHIFT = 41U;
constexpr uint64_t V1_PARALLEL_PARAM_MASK = 0x7fU;

constexpr uint64_t V2_REPEAT_NUM_SHIFT = 19U;
constexpr uint64_t V2_REPEAT_LOOP_INDEX_SHIFT = 10U;
constexpr uint64_t V2_TOTAL_LOOP_NUM_SHIFT = 0U;
constexpr uint64_t V2_REPEAT_NUM_MASK = 0x1ffU;
constexpr uint64_t V2_REPEAT_LOOP_INDEX_MASK = 0x1ffU;
constexpr uint64_t V2_TOTAL_LOOP_NUM_MASK = 0x3ffU;

__aicore__ inline uint64_t GetOpId(__gm__ CommonPrepareParamCcu* commParam)
{
    if (commParam->commType.msgType == ControlMsgType::HCCL_CMD_FINALIZE) {
        return 0xffffffffffffffff;
    }

    uint64_t algoType = 0U;
    uint64_t commType = static_cast<uint64_t>(commParam->commType.prepareType);
    uint64_t dataType = static_cast<uint64_t>(commParam->dataType);
    uint64_t outDataType = static_cast<uint64_t>(commParam->dstDataType);

    bool isReduceType = (commParam->commType.prepareType == HcclCMDType::HCCL_CMD_REDUCE) ||
                        (commParam->commType.prepareType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER) ||
                        (commParam->commType.prepareType == HcclCMDType::HCCL_CMD_ALLREDUCE);

    uint64_t reduceType = isReduceType ? static_cast<uint64_t>(commParam->op) : 0U;

    KERNEL_LOG(
        KERNEL_INFO, "ApiClient GetOpId algoType:%llu outDataType:%llu, reduceType:%llu, dataType:%llu, commType:%llu",
        algoType, outDataType, reduceType, dataType, commType);

    return ((algoType & ALGO_TYPE_MASK) << ALGO_TYPE_SHIFT) |
           ((outDataType & OUT_DATA_TYPE_MASK) << OUT_DATA_TYPE_SHIFT) |
           ((reduceType & REDUCE_TYPE_MASK) << REDUCE_TYPE_SHIFT) | ((dataType & DATA_TYPE_MASK) << DATA_TYPE_SHIFT) |
           (commType & COMM_TYPE_MASK);
}

// 双 DIE 按元素粒度就近取整，数据不足一个元素时整块走 DIE0。
__aicore__ inline uint64_t CalcCcu2Die0SliceSize(uint64_t fullSize, uint64_t permille, uint64_t elementBytes)
{
    if (fullSize == 0U || elementBytes == 0U || permille >= 1000U) {
        return fullSize;
    }
    const uint64_t elementCount = fullSize / elementBytes;
    if (elementCount == 0U) {
        return fullSize;
    }
    uint64_t die0ElementCount = (elementCount * permille + 500U) / 1000U;
    if (die0ElementCount == 0U) {
        die0ElementCount = 1U;
    }
    if (die0ElementCount > elementCount) {
        die0ElementCount = elementCount;
    }
    return die0ElementCount * elementBytes;
}

// msgExt 表布局（双 die 切分）：die0 表在 ccuMsgExt 基址，die1 表紧随其后（各 rankNum 条、
// 每条 CCUMsgExt 32B）；非切分（permille=1000）时 die0 表即全量条目、die1 表尺寸为 0。
// plain A2AV 只读基址表（die0 表），因此与原有单表 ABI 等价。
__aicore__ inline void AssembleHcclMsgExtForCCU(
    CcuPrepareParam& ccuParam, __gm__ CommonPrepareParamCcu* commParam, __gm__ AlltoAllVParamCcu* allToAllVParam)
{
    if (!IsValidCcuRankNum(ccuParam.rankNum)) {
        KERNEL_LOG(
            KERNEL_ERROR, "Assemble CCU AlltoAllV message failed, rank num %u is outside the supported range [1, %u].",
            ccuParam.rankNum, HCCL_CCU_MAX_RANK_NUM);
        return;
    }
    __gm__ CCUMsgExt* die0MsgExt = reinterpret_cast<__gm__ CCUMsgExt*>(
        reinterpret_cast<uint64_t>(ccuParam.ccuMsgExt) + CCU_MSG_EXT_RANK_OFFSET * ccuParam.alltoallvCnt);
    __gm__ CCUMsgExt* die1MsgExt = die0MsgExt + ccuParam.rankNum;
    FlushDataCache(die0MsgExt);
    const uint64_t sendTypeBytes = GetHcclDataTypeSize(commParam->dataType);
    const uint64_t recvTypeBytes = GetHcclDataTypeSize(commParam->dstDataType);
    const uint64_t elementBytes = sendTypeBytes > recvTypeBytes ? sendTypeBytes : recvTypeBytes;

    KERNEL_LOG(
        KERNEL_INFO, "ApiClient AssembleHcclMsgExtForCCU ccuParam.ccuMsgExt:0x%llx, ccuMsgExt:0x%llx",
        reinterpret_cast<uint64_t>(ccuParam.ccuMsgExt), reinterpret_cast<uint64_t>(die0MsgExt));

    for (uint32_t i = 0U; i < ccuParam.rankNum; ++i) {
        const uint64_t sendSize = allToAllVParam->sendCounts[i] * sendTypeBytes;
        const uint64_t recvSize = allToAllVParam->recvCounts[i] * recvTypeBytes;
        KERNEL_LOG(
            KERNEL_DEBUG,
            "ApiClient A2AV rank:%u, sendCounts:%llu, sdispls:%llu, recvCounts:%llu, rdispls:%llu, sendSizeBytes:%llu",
            i, (unsigned long long)allToAllVParam->sendCounts[i], (unsigned long long)allToAllVParam->sdispls[i],
            (unsigned long long)allToAllVParam->recvCounts[i], (unsigned long long)allToAllVParam->rdispls[i],
            (unsigned long long)sendSize);
        const uint64_t send0 = CalcCcu2Die0SliceSize(sendSize, ccuParam.dieSplitRatioPermille, elementBytes);
        const uint64_t send1 = sendSize - send0;
        const uint64_t recv0 = CalcCcu2Die0SliceSize(recvSize, ccuParam.dieSplitRatioPermille, elementBytes);
        const uint64_t sendOffset = allToAllVParam->sdispls[i] * sendTypeBytes + sendSize * ccuParam.repeatIndex;
        const uint64_t recvOffset = allToAllVParam->rdispls[i] * recvTypeBytes + recvSize * ccuParam.repeatIndex;
        die0MsgExt[i].tailSize = send0 % CCU_MAX_COMM_DATA;
        die0MsgExt[i].loopNum = UINT64_MAX - 1U - send0 / CCU_MAX_COMM_DATA;
        die0MsgExt[i].sendOffset = sendOffset;
        die0MsgExt[i].recvOffset = recvOffset;
        die1MsgExt[i].tailSize = send1 % CCU_MAX_COMM_DATA;
        die1MsgExt[i].loopNum = UINT64_MAX - 1U - send1 / CCU_MAX_COMM_DATA;
        die1MsgExt[i].sendOffset = sendOffset + send0;
        die1MsgExt[i].recvOffset = recvOffset + recv0;
        KERNEL_LOG(
            KERNEL_DEBUG,
            "ApiClient ccuMsgExt rankIndex:%u, die0(tail:%llu,loop:%llu,so:%llu,ro:%llu), "
            "die1(tail:%llu,loop:%llu,so:%llu,ro:%llu)",
            i, (unsigned long long)die0MsgExt[i].tailSize, (unsigned long long)die0MsgExt[i].loopNum,
            (unsigned long long)die0MsgExt[i].sendOffset, (unsigned long long)die0MsgExt[i].recvOffset,
            (unsigned long long)die1MsgExt[i].tailSize, (unsigned long long)die1MsgExt[i].loopNum,
            (unsigned long long)die1MsgExt[i].sendOffset, (unsigned long long)die1MsgExt[i].recvOffset);
    }

    uint32_t tmpCnt = (sizeof(CCUMsgExt) * ccuParam.rankNum * 2U) / MAX_DCCI_CNT;
    uint32_t copyCnt = (sizeof(CCUMsgExt) * ccuParam.rankNum * 2U) % MAX_DCCI_CNT ? tmpCnt + 1 : tmpCnt;
    KERNEL_LOG(KERNEL_INFO, "ApiClient AssembleHcclMsgExtForCCU tmpCnt:%d, copyCnt:%d", tmpCnt, copyCnt);

    GlobalTensor<int64_t> globalHcclMsgArea;
    uint64_t tmpSize = 0;
    for (uint32_t i = 0U; i < copyCnt; ++i) {
        FlushDataCache(globalHcclMsgArea, (GM_ADDR)(reinterpret_cast<uint64_t>(die0MsgExt) + tmpSize));
        tmpSize += MAX_DCCI_CNT;
    }
}

__aicore__ inline uint64_t GetParallelParameters(
    uint64_t repeatNum, uint64_t repeatLoopIndex, uint64_t totalLoopNum, CcuProtocolVersion ccuVersion)
{
    if (ccuVersion == CcuProtocolVersion::CCU_V1) {
        return ((repeatNum & V1_PARALLEL_PARAM_MASK) << V1_REPEAT_NUM_SHIFT) |
               ((repeatLoopIndex & V1_PARALLEL_PARAM_MASK) << V1_REPEAT_LOOP_INDEX_SHIFT) |
               ((totalLoopNum & V1_PARALLEL_PARAM_MASK) << V1_TOTAL_LOOP_NUM_SHIFT);
    }
    if (ccuVersion == CcuProtocolVersion::CCU_V2) {
        return ((repeatNum & V2_REPEAT_NUM_MASK) << V2_REPEAT_NUM_SHIFT) |
               ((repeatLoopIndex & V2_REPEAT_LOOP_INDEX_MASK) << V2_REPEAT_LOOP_INDEX_SHIFT) |
               ((totalLoopNum & V2_TOTAL_LOOP_NUM_MASK) << V2_TOTAL_LOOP_NUM_SHIFT);
    }
    KERNEL_LOG(
        KERNEL_ERROR,
        "ApiClient GetParallelParameters invalid CCU protocol version[%u], expected CCU_V1[%u] or CCU_V2[%u]",
        static_cast<uint32_t>(ccuVersion), static_cast<uint32_t>(CcuProtocolVersion::CCU_V1),
        static_cast<uint32_t>(CcuProtocolVersion::CCU_V2));
    return 0U;
}

__aicore__ inline void CalcLoopGroupParam(
    uint64_t* xnData, uint64_t m, uint64_t n, uint64_t p, CcuProtocolVersion ccuVersion)
{
    if (n == 0 && p == 0) {
        // 数据量为loopSize的整数倍，跳过LoopGroup1
        xnData[6] = 0; // ccu xn6
        xnData[7] = 0; // ccu xn7
    } else if (n != 0 && p == 0) {
        // 数据量为256K * m + CCU_MEMSLICE_SIZE * n
        xnData[6] = GetParallelParameters(n - 1, 0, 1, ccuVersion); // ccu xn6
        xnData[7] = CCU_MEMSLICE_SIZE;                              // ccu xn7
    } else if (n == 0 && p != 0) {
        // 数据量为loopSize * m + p
        xnData[6] = GetParallelParameters(0, 0, 1, ccuVersion); // ccu xn6
        xnData[7] = p;                                          // ccu xn7
    } else {
        // 数据量为loopSize * m + CCU_MEMSLICE_SIZE * n + p
        xnData[6] = GetParallelParameters(n - 1, 1, CCU_PARAM_INDEX, ccuVersion); // ccu xn6
        xnData[7] = p;                                                            // ccu xn7
    }
}

__aicore__ inline void CalcGoSize(
    uint64_t sliceSize, uint64_t loopCount, uint64_t ccuMemsliceSize, uint64_t* goSize, CcuProtocolVersion ccuVersion)
{
    uint64_t loopSize = loopCount * ccuMemsliceSize;
    uint64_t m = sliceSize / loopSize;
    uint64_t n = (sliceSize - m * loopSize) / ccuMemsliceSize;
    uint64_t p = sliceSize - m * loopSize - n * ccuMemsliceSize;
    KERNEL_LOG(KERNEL_INFO, "ApiClient CalcGoSize loopSize:%llu, m:%llu, n:%llu, p:%llu", loopSize, m, n, p);

    goSize[0] = loopSize * m;
    goSize[1] = m;
    if (n == 0 && p == 0) {
        // 数据量为loopSize的整数倍，跳过LoopGroup1
        goSize[2] = 0;
        goSize[3] = 0;
    } else if (n != 0 && p == 0) {
        // 数据量为256K * m + ccuMemsliceSize * n
        goSize[2] = GetParallelParameters(n - 1, 0, 1, ccuVersion);
        goSize[3] = ccuMemsliceSize;
    } else if (n == 0 && p != 0) {
        // 数据量为loopSize * m + p
        goSize[2] = GetParallelParameters(0, 0, 1, ccuVersion);
        goSize[3] = p;
    } else {
        // 数据量为loopSize * m + ccuMemsliceSize * n + p
        goSize[2] = GetParallelParameters(n - 1, 1, CCU_PARAM_INDEX, ccuVersion);
        goSize[3] = p;
    }
}

// AR Sequence level-0 域末块（向下取整，余数归最后一个 rank）；门禁与 prepare 共用
__aicore__ inline uint64_t ArSeqTailCount(uint64_t count, uint64_t rankSizeLevel0)
{
    return count / rankSizeLevel0 + count % rankSizeLevel0;
}

// OpResCtx.res 槽位：host 打包的两级组大小，低 32 位 L0、高 32 位 L1
constexpr uint32_t KFC_AR_SEQ_RES_IDX_LEVEL_SIZE = 6U;
// cclBuff 分前后两区：前半 RS 规约区，后半 AG 接收区，两区都存放本 rank 的块
constexpr uint64_t KFC_AR_SEQ_CCL_BUFF_REGIONS = 2U;

__aicore__ inline void ArSeqDecodeLevelSize(uint64_t packedLevelSize, uint64_t& levelSize0, uint64_t& levelSize1)
{
    levelSize0 = static_cast<uint32_t>(packedLevelSize);
    levelSize1 = static_cast<uint32_t>(packedLevelSize >> 32U);
}
} // namespace AscendC

#endif
