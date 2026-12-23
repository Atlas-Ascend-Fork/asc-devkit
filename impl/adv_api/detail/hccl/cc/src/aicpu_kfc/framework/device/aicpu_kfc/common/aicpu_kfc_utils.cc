/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "aicpu_kfc_utils.h"

#include "common/aicpu_hccl_common.h"
#include "common/aicpu_kfc_def.h"

using namespace HcclApi;
namespace {
#define HCCL_DLOG_DEFAULT 0x10

bool IsLogLevelEnabled(s32 logLevel)
{
    if (logLevel == DLOG_INFO) {
        return HcclCheckLogLevel(HCCL_LOG_INFO);
    }
    if (logLevel == DLOG_ERROR) {
        return IsErrorToWarn() ? HcclCheckLogLevel(HCCL_LOG_WARN, HCCL_LOG_MASK) : HcclCheckLogLevel(HCCL_LOG_ERROR);
    }
    return HcclCheckLogLevel(HCCL_LOG_INFO, HCCL_LOG_MASK);
}

#define HCCL_LOG_BY_LEVEL(level, format, ...)         \
    do {                                              \
        switch (level) {                              \
            case DLOG_INFO:                           \
                HCCL_INFO(format, ##__VA_ARGS__);     \
                break;                                \
            case DLOG_ERROR:                          \
                HCCL_ERROR(format, ##__VA_ARGS__);    \
                break;                                \
            default:                                  \
                HCCL_RUN_INFO(format, ##__VA_ARGS__); \
                break;                                \
        }                                             \
    } while (0)
} // namespace

void AicpuKfcUtils::PrintTilingData(const std::string& desc, const Mc2CcTilingInner& tilingData, bool runFlag)
{
    const s32 logLevel = (runFlag ? HCCL_DLOG_DEFAULT : DLOG_INFO);
    HCCL_LOG_BY_LEVEL(
        logLevel,
        "%s: Mc2CcTilingInner[skipLocalRankCopy %u, skipBufferWindowCopy %u, stepSize %u, "
        "version %u, groupName %s, algConfig %s, opType %d, reduceType %d]",
        desc.c_str(), tilingData.skipLocalRankCopy, tilingData.skipBufferWindowCopy, tilingData.stepSize,
        tilingData.version, std::string(tilingData.groupName).c_str(), std::string(tilingData.algConfig).c_str(),
        tilingData.opType, tilingData.reduceType);
}

void AicpuKfcUtils::PrintMsg(const std::string& desc, const HcclMsg& msg, bool runFlag)
{
    const s32 logLevel = (runFlag ? HCCL_DLOG_DEFAULT : DLOG_INFO);
    const HcclTilingVersion ver = msg.addMsg.v0Msg.version;
    if (ver != HcclTilingVersion::DEPRECATED_TILING_VERSION) {
        HCCL_LOG_BY_LEVEL(
            logLevel,
            "[AICPU_ORDER_DFX][Msg] %s: Msg[version %u, msgType %u, prepareType %u, "
            "opType %u, sendBuffer %p, recvBuffer %p, "
            "dataCnt %lu, strideCount %lu, ccOpTilingData %#llx, valid %u, hcclDataType %u, "
            "repeatCnt %u, selfHandleID %d, seqNum %u, xorCheck %u]",
            desc.c_str(), static_cast<u32>(msg.addMsg.v0Msg.version), static_cast<u32>(msg.commType.msgType),
            static_cast<u32>(msg.commType.prepareType), static_cast<u32>(msg.opType), msg.sendBuffer, msg.recvBuffer,
            msg.dataCnt, msg.strideCount, msg.addMsg.v1Msg.ccOpTilingData, msg.addMsg.v1Msg.valid,
            static_cast<u32>(msg.addMsg.v1Msg.hcclDataType), msg.addMsg.v1Msg.repeatCnt,
            static_cast<s32>(msg.addMsg.v1Msg.selfHandleID), msg.addMsg.v1Msg.seqNum, msg.addMsg.v1Msg.xorCheck);
        if (ver == HcclTilingVersion::NEW_TILING_VERSION && msg.addMsg.v1Msg.ccOpTilingData != 0UL) {
            PrintTilingData(desc, *(reinterpret_cast<Mc2CcTilingInner*>(msg.addMsg.v1Msg.ccOpTilingData)), runFlag);
        }
    } else {
        HCCL_LOG_BY_LEVEL(
            logLevel,
            "[AICPU_ORDER_DFX][Msg] %s: Msg[version %u, msgType %u, prepareType %u, "
            "opType %u, sendBuffer %p, recvBuffer %p, "
            "dataCnt %lu, strideCount %lu, hcclDataType %u, p2pSrcDestRankId %u, valid %u, "
            "repeatCnt %u, everyTurnRsp %u, everyTurnWait %u, commDepGroupID %d, "
            "commDepHandleID %d, selfHandleID %d, seqNum %u, xorCheck %u]",
            desc.c_str(), static_cast<u32>(msg.addMsg.v0Msg.version), static_cast<u32>(msg.commType.msgType),
            static_cast<u32>(msg.commType.prepareType), static_cast<u32>(msg.opType), msg.sendBuffer, msg.recvBuffer,
            msg.dataCnt, msg.strideCount, static_cast<u32>(msg.addMsg.v0Msg.hcclDataType),
            msg.addMsg.v0Msg.p2pSrcDestRankId, msg.addMsg.v0Msg.valid, msg.addMsg.v0Msg.repeatCnt,
            msg.addMsg.v0Msg.everyTurnRsp, msg.addMsg.v0Msg.everyTurnWait, msg.addMsg.v0Msg.commDepGroupID,
            msg.addMsg.v0Msg.commDepHandleID, msg.addMsg.v0Msg.selfHandleID, msg.addMsg.v0Msg.seqNum,
            msg.addMsg.v0Msg.xorCheck);
    }
}

std::string AicpuKfcUtils::GetMsgSimpleStr(const HcclMsg& msg)
{
    const HcclTilingVersion ver = msg.addMsg.v0Msg.version;
    std::stringstream ss;
    ss << "version:" << std::to_string(static_cast<u32>(ver)) << ",";
    ss << "msgType:" << std::to_string(static_cast<u32>(msg.commType.msgType)) << ",";
    ss << "prepareType:" << std::to_string(static_cast<u32>(msg.commType.prepareType)) << ",";
    ss << "opType:" << std::to_string(static_cast<u32>(msg.opType)) << ",";
    ss << "sendBuffer:0x" << std::hex << msg.sendBuffer << ",";
    ss << "recvBuffer:0x" << std::hex << msg.recvBuffer << std::dec << ",";
    ss << "dataCnt:" << std::to_string(msg.dataCnt) << ",";
    ss << "strideCount:" << std::to_string(msg.strideCount) << ",";
    if (ver != HcclTilingVersion::DEPRECATED_TILING_VERSION) {
        ss << "ccOpTilingData:0x" << std::hex << msg.addMsg.v1Msg.ccOpTilingData << ",";
        ss << "valid:0x" << std::hex << msg.addMsg.v1Msg.valid << std::dec << ",";
        ss << "hcclDataType:" << std::to_string(static_cast<u32>(msg.addMsg.v1Msg.hcclDataType)) << ",";
        ss << "repeatCnt:" << std::to_string(msg.addMsg.v1Msg.repeatCnt) << ",";
        ss << "selfHandleID:" << std::to_string(static_cast<s32>(msg.addMsg.v1Msg.selfHandleID)) << ",";
        ss << "seqNum:" << std::to_string(static_cast<u32>(msg.addMsg.v1Msg.seqNum)) << ",";
        ss << "addMsgVersion:" << std::to_string(static_cast<u32>(msg.addMsg.v1Msg.version)) << ",";
        ss << "xorCheck:" << std::to_string(msg.addMsg.v1Msg.xorCheck) << ".";
    } else {
        ss << "hcclDataType:" << std::to_string(static_cast<u32>(msg.addMsg.v0Msg.hcclDataType)) << ",";
        ss << "p2pSrcDestRankId:" << std::to_string(msg.addMsg.v0Msg.p2pSrcDestRankId) << ",";
        ss << "valid:0x" << std::hex << msg.addMsg.v0Msg.valid << std::dec << ",";
        ss << "repeatCnt:" << std::to_string(static_cast<u32>(msg.addMsg.v0Msg.repeatCnt)) << ",";
        ss << "everyTurnRsp:" << std::to_string(static_cast<u32>(msg.addMsg.v0Msg.everyTurnRsp)) << ",";
        ss << "everyTurnWait:" << std::to_string(static_cast<u32>(msg.addMsg.v0Msg.everyTurnWait)) << ",";
        ss << "commDepGroupID:" << std::to_string(static_cast<s32>(msg.addMsg.v0Msg.commDepGroupID)) << ",";
        ss << "commDepHandleID:" << std::to_string(static_cast<s32>(msg.addMsg.v0Msg.commDepHandleID)) << ",";
        ss << "selfHandleID:" << std::to_string(static_cast<s32>(msg.addMsg.v0Msg.selfHandleID)) << ",";
        ss << "seqNum:" << std::to_string(static_cast<u32>(msg.addMsg.v0Msg.seqNum)) << ",";
        ss << "addMsgVersion:" << std::to_string(static_cast<u32>(msg.addMsg.v0Msg.version)) << ",";
        ss << "xorCheck:" << std::to_string(msg.addMsg.v0Msg.xorCheck) << ",";
    }
    return ss.str();
}

std::string AicpuKfcUtils::GetMsgSimpleStr(u32 rankSize, const HcclMsgExt& msg)
{
    if (!IsValidHcclMsgRankSize(rankSize)) {
        HCCL_WARNING(
            "Invalid rank size %u for extended message log, valid range is [1, %u].", rankSize, HCCL_MAX_RANK_NUM_V2);
        return "";
    }
    std::stringstream ss;
    ss << "rankSize:" << rankSize << ",valid:" << msg.valid << ",xorCheck:" << msg.xorCheck << ",sendCounts:";
    for (u32 i = 0; i < rankSize; ++i) {
        ss << msg.sendCounts[i] << ",";
    }
    ss << " sendOffset:";
    for (u32 i = 0; i < rankSize; ++i) {
        ss << msg.sendOffset[i] << ",";
    }
    ss << " recvCounts:";
    for (u32 i = 0; i < rankSize; ++i) {
        ss << msg.recvCounts[i] << ",";
    }
    ss << " recvOffset:";
    for (u32 i = 0; i < rankSize; ++i) {
        ss << msg.recvOffset[i] << ",";
    }
    return ss.str();
}

uint64_t AicpuKfcUtils::GenXor(HcclMsgExt* msg, u32 rankSize)
{
    if (UNLIKELY(rankSize > HCCL_MAX_RANK_NUM_V2)) {
        return 0UL;
    }
    uint64_t xorVal = 0U;
    for (u32 i = 0U; i < rankSize; ++i) {
        xorVal ^= msg->sendCounts[i];
        xorVal ^= msg->sendOffset[i];
        xorVal ^= msg->recvCounts[i];
        xorVal ^= msg->recvOffset[i];
    }
    xorVal ^= msg->valid;
    return xorVal;
}

uint32_t AicpuKfcUtils::GenXor(HcclMsg* msg)
{
    if (msg == nullptr) {
        return UINT32_MAX;
    }
    DataBlock* block = reinterpret_cast<DataBlock*>(msg);
    uint32_t xorVal = 0;
    for (uint32_t i = 0; i < sizeof(DataBlock) / sizeof(u32) - 1U; i++) {
        xorVal ^= block->data[i];
    }
    return xorVal;
}

void AicpuKfcUtils::PrintApiStats(HcclMsgArea* hcclMsgArea, const s32 logLevel)
{
    if (!IsLogLevelEnabled(logLevel)) {
        return;
    }
    const auto& apiStats = hcclMsgArea->apiStats;
    std::stringstream ssCommitStats;
    for (u32 i = 0; i < sizeof(apiStats.commitStats) / sizeof(apiStats.commitStats[0]); ++i) {
        ssCommitStats << apiStats.commitStats[i].cnt << ",";
    }
    HCCL_LOG_BY_LEVEL(logLevel, "apiCommitStats: %s", ssCommitStats.str().c_str());

    std::stringstream ssWaitStats;
    for (u32 i = 0; i < sizeof(apiStats.waitStats) / sizeof(apiStats.waitStats[0]); ++i) {
        ssWaitStats << apiStats.waitStats[i].cnt << ",";
    }
    HCCL_LOG_BY_LEVEL(logLevel, "apiWaitStats: %s", ssWaitStats.str().c_str());

    std::stringstream ssMsgStats;
    for (u32 i = 0; i < sizeof(apiStats.msgStats) / sizeof(apiStats.msgStats[0]); ++i) {
        ssMsgStats << apiStats.msgStats[i].cnt << ",";
    }
    HCCL_LOG_BY_LEVEL(logLevel, "apiMsgStats: %s", ssMsgStats.str().c_str());

    std::stringstream ssSnapshots;
    const u64 cnt = apiStats.snapshots[0].cnt;
    const u64 start = (cnt > HCCL_API_SNAPSHOTS_CNT ? cnt - HCCL_API_SNAPSHOTS_CNT : 0UL);
    for (u64 i = start; i < cnt; ++i) {
        ssSnapshots << apiStats.snapshots[i % HCCL_API_SNAPSHOTS_CNT + 1UL].cnt << ",";
    }
    HCCL_LOG_BY_LEVEL(logLevel, "apiSnapshots(%llu-%llu): %s", start + 1UL, cnt, ssSnapshots.str().c_str());
}

void AicpuKfcUtils::PrintAllHcclMsgArea(HcclMsgArea* hcclMsgArea, u32 rankSize, bool errorFlag)
{
    const s32 logLevel = (errorFlag ? DLOG_ERROR : HCCL_DLOG_DEFAULT);
    HCCL_LOG_BY_LEVEL(logLevel, "********* msgArea %p start print **********", hcclMsgArea);
    const bool logEnabled = IsLogLevelEnabled(logLevel);
    if (hcclMsgArea == nullptr) {
        return;
    }
    if (!logEnabled) {
        return;
    }
    const SingleQueueMsg& msg = hcclMsgArea->commMsg.singleMsg;
    std::stringstream ssSendMsg;
    for (uint32_t i = 0; i < HCCL_MSG_CNT; ++i) {
        HcclCMDType type = static_cast<HcclCMDType>(msg.sendMsgs[i].commType.msgType);
        if (type == HcclCMDType::HCCL_CMD_INVALID || type >= HcclCMDType::HCCL_CMD_MAX) {
            continue;
        }
        ssSendMsg << "SendMsg[" << i << "]: " << GetMsgSimpleStr(msg.sendMsgs[i]) << "; ";
    }
    if (ssSendMsg.tellp() > 0) {
        HCCL_LOG_BY_LEVEL(logLevel, "[AICPU_ORDER_DFX][Msg] %s", ssSendMsg.str().c_str());
    }
    // recvMsgList暂不支持，不处理了
    std::stringstream ssMsgExt;
    for (uint32_t i = 0; i < HCCL_MSG_CNT; ++i) {
        if (static_cast<HcclCMDType>(msg.sendMsgs[i].commType.msgType) != HcclCMDType::HCCL_CMD_ALLTOALLV) {
            continue;
        }
        ssMsgExt << "MsgExt[" << i << "]: " << GetMsgSimpleStr(rankSize, msg.paramExtMsgList[i]) << "; ";
    }
    if (ssMsgExt.tellp() > 0) {
        HCCL_LOG_BY_LEVEL(logLevel, "[AICPU_ORDER_DFX][MsgExt] %s", ssMsgExt.str().c_str());
    }

    std::stringstream ssCommitCnt;
    for (uint32_t i = 0; i < HCCL_MSG_CNT; ++i) {
        ssCommitCnt << msg.commitTurnCnt[i].cnt << ",";
    }
    HCCL_LOG_BY_LEVEL(logLevel, "[AICPU_ORDER_DFX][Counter] commitTurnCnt: %s", ssCommitCnt.str().c_str());

    std::stringstream ssFinishCnt;
    for (uint32_t i = 0; i < HCCL_MSG_CNT; ++i) {
        ssFinishCnt << msg.finishedTurnCnt[i].cnt << ",";
    }
    HCCL_LOG_BY_LEVEL(logLevel, "[AICPU_ORDER_DFX][Counter] finishedTurnCnt: %s", ssFinishCnt.str().c_str());

    PrintApiStats(hcclMsgArea, logLevel);

    HCCL_LOG_BY_LEVEL(logLevel, "********* msgArea %p end print **********", hcclMsgArea);
}

void AicpuKfcUtils::PrintHcclCommParamDesc(const CommKfcParamDesc& desc)
{
    HCCL_INFO("CommKfcParamDesc.version %lu", desc.version);
    HCCL_INFO("CommKfcParamDesc.itemNum %lu", desc.itemNum);
    HCCL_INFO("CommKfcParamDesc.hasFfts %lu", desc.hasFfts);
    HCCL_INFO("CommKfcParamDesc.tilingOff %lu", desc.tilingOff);
    HCCL_INFO("CommKfcParamDesc.isDyn %lu", desc.isDyn);
}

HcclResult AicpuKfcUtils::ReadMsgFromMemory(HcclMsg* src, HcclMsg& dst)
{
#ifdef __aarch64__
    __asm__ __volatile__("dsb ld" : : : "memory");
#endif
#ifdef __amd64__
    __asm__ __volatile__("" : : : "memory");
#endif
    if (src->addMsg.v0Msg.valid != HCCL_MSG_VALID_MASK) {
        return HCCL_E_AGAIN;
    }
    (void)memcpy_s(&dst, sizeof(dst), src, sizeof(HcclMsg));
    const u32 xorVal = GenXor(&dst);
    if (UNLIKELY(xorVal != src->addMsg.v0Msg.xorCheck)) {
        static u32 cnt = 0;
        if (cnt++ % MC2_API_XORCHECK_PRINT_NUM == 0) {
            PrintMsg("Rcv src msg", *src, true);
            PrintMsg("Rcv dst msg", dst, true);
            HCCL_RUN_INFO("Data is modified, modified_xor:%u, origin_xor:%u.", xorVal, src->addMsg.v0Msg.xorCheck);
        }
        return HCCL_E_AGAIN;
    }

    src->addMsg.v0Msg.valid = ~HCCL_MSG_VALID_MASK;
#ifdef __aarch64__
    __asm__ __volatile__("dsb st" : : : "memory");
#endif
    PrintMsg("Read message", dst);
    return HCCL_SUCCESS;
}

HcclResult AicpuKfcUtils::ReadMsgFromMemory(HcclMsgExt* src, u32 rankSize, HcclMsgExt& dst)
{
#ifdef __aarch64__
    __asm__ __volatile__("dsb ld" : : : "memory");
#endif
#ifdef __amd64__
    __asm__ __volatile__("" : : : "memory");
#endif
    if (src->valid != HCCL_MSG_VALID_MASK) {
        return HCCL_E_AGAIN;
    }

    CHK_PRT_RET(
        rankSize > HCCL_MAX_RANK_NUM_V2,
        HCCL_ERROR("Invalid rank size %u, should not exceed %u.", rankSize, HCCL_MAX_RANK_NUM_V2), HCCL_E_PARA);
    (void)memcpy_s(&dst, sizeof(HcclMsgExt), src, sizeof(HcclMsgExt));
    const u64 xorVal = GenXor(&dst, rankSize);
    if (UNLIKELY(xorVal != src->xorCheck)) {
        static u32 cnt = 0;
        if (cnt++ % MC2_API_XORCHECK_PRINT_NUM == 0) {
            HCCL_RUN_INFO("[AICPU_ORDER_DFX][MsgExt] Rcv src ext msg %s", GetMsgSimpleStr(rankSize, *src).c_str());
            HCCL_RUN_INFO("[AICPU_ORDER_DFX][MsgExt] Rcv dst ext msg %s", GetMsgSimpleStr(rankSize, dst).c_str());
            HCCL_RUN_INFO("Extended data is modified, modified_xor:%llu, origin_xor:%llu.", xorVal, src->xorCheck);
        }
        return HCCL_E_AGAIN;
    }
    src->valid = ~HCCL_MSG_VALID_MASK;
#ifdef __aarch64__
    __asm__ __volatile__("dsb st" : : : "memory");
#endif
    HCCL_INFO("[AICPU_ORDER_DFX][MsgExt] Read extended message %s", GetMsgSimpleStr(rankSize, dst).c_str());
    return HCCL_SUCCESS;
}

HcclResult AicpuKfcUtils::ReadCompactExtFromMemory(HcclMsgExt* src, u32 rankSize, const HcclMsg& msg, HcclMsgExt& dst)
{
    if (rankSize > HCCL_MAX_RANK_NUM_V2) {
        return HCCL_E_PARA;
    }

    const u64 ctrlXor = msg.strideCount;
    const u32 ctrl = static_cast<u32>(ctrlXor >> 32U);
    if (ctrl != HCCL_MSG_EXT_COMPACT_CTRL) {
        return HCCL_E_PARA;
    }
    const u32 xorCheck = static_cast<u32>(ctrlXor & 0xFFFFFFFFU);

    u32 actualXor = HCCL_MSG_EXT_COMPACT_CTRL;
    for (u32 i = 0; i < rankSize; ++i) {
        // Compact layout reuses the sendCounts/recvCounts arrays to store the packed 64-bit words.
        const u64 sendValue = src->sendCounts[i];
        const u64 recvValue = src->recvCounts[i];
        dst.sendCounts[i] = sendValue >> 32U;
        dst.sendOffset[i] = sendValue & 0xFFFFFFFFU;
        dst.recvCounts[i] = recvValue >> 32U;
        dst.recvOffset[i] = recvValue & 0xFFFFFFFFU;
        actualXor ^= static_cast<u32>(sendValue >> 32U);
        actualXor ^= static_cast<u32>(sendValue);
        actualXor ^= static_cast<u32>(recvValue >> 32U);
        actualXor ^= static_cast<u32>(recvValue);
    }
    if (UNLIKELY(actualXor != xorCheck)) {
        HCCL_RUN_INFO("Compact extended data is modified, modified_xor:%u, origin_xor:%u.", actualXor, xorCheck);
        return HCCL_E_AGAIN;
    }

    src->valid = ~HCCL_MSG_VALID_MASK;
#ifdef __aarch64__
    __asm__ __volatile__("dsb st" : : : "memory");
#endif
    return HCCL_SUCCESS;
}
