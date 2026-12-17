/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __AICPU_KFC_DEF_H__
#define __AICPU_KFC_DEF_H__

#include <cstdint>
#include <chrono>
#include "common/aicpu_hccl_def.h"
#include "hccl_common.h"
#include "hccl_msg.h"
#include "aicpu_operator_pub.h"

constexpr u64 HCCL_MIN_SLICE_ALIGN = 128;
constexpr u32 AC_SQE_SIZE = 64U;
constexpr int32_t LOCAL = 0;
constexpr uint32_t MC2_API_XORCHECK_PRINT_NUM = 10000;

using HcclHandle = int8_t;

struct DataBlock {
    uint32_t data[16];
};

// HCCL 代码直调时直接传此结构：
struct AivAicpuOpParam {
    HcclCMDType commType; // 32b
    HcclReduceOp opType;  // 32b
    u64 sendBuffer;
    u64 recvBuffer;
    u64 count;
    u64 strideLen;

    // offset 32B
    HcclDataType hcclDataType;

    uint32_t valid;        // 检查消息有效性
    uint8_t isLast;        // 是否最后一个下
    uint8_t funID;         // 功能ID，1地址消息；  2开始工作
    uint8_t sendCnt;       // 发送计数
    uint8_t rcvCnt;        // 执行结束轮次技术
    uint8_t everyTurnRsp;  // 每轮都需要等待执行结束发送响应，再执行下一轮
    uint8_t everyTurnWait; // 每轮都需要等待work消息再执行
    uint8_t totalTurnCnt;  // 总轮次
    uint8_t useBufferType;
    uint64_t winOffset; // 发送数据偏移地址

    HcclOpIdentifier opId;
    uint8_t res[2]; // 整体消息64字节
    void PrintMsg(const std::string& desc)
    {
        HCCL_INFO(
            "%s Msg[commType %u, opType %u, sendBuffer %p, recvBuffer %p, count %lu, strideLen %lu,"
            " hcclDataType %s, valid %u, isLast %u, funID %u, sendCnt %u, rcvCnt %u,"
            " everyTurnRsp %u, everyTurnWait %u, totalTurnCnt %u, winOffset %lu]",
            desc.c_str(), static_cast<uint32_t>(commType), static_cast<uint32_t>(opType), sendBuffer, recvBuffer, count,
            strideLen, GetDataTypeEnumStr(hcclDataType).c_str(), valid, isLast, funID, sendCnt, rcvCnt, everyTurnRsp,
            everyTurnWait, totalTurnCnt, winOffset);
    }
};

#ifndef CCL_LLT
#define ANONYMOUS_NAMESPACE_BEGIN namespace {
#define ANONYMOUS_NAMESPACE_END }
#else
#define ANONYMOUS_NAMESPACE_BEGIN
#define ANONYMOUS_NAMESPACE_END
#endif

#endif
