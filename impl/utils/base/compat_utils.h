/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the License).
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__) && !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#warning "impl/utils/base/compat_utils.h is an internal header file and must not be used directly. " \
    "Functions or variables defined in this file maybe removed in the future. "
#endif

#ifndef IMPL_UTILS_BASE_COMPAT_UTILS_H
#define IMPL_UTILS_BASE_COMPAT_UTILS_H

#if !defined(ASCENDC_CPU_DEBUG)
#include "utils/debug/asc_assert.h"
#endif

inline __gm__ uint8_t* g_sysCV11CompatCV12WorkSpace = nullptr;

namespace AscendC {
// const variables
constexpr uint32_t COMPATIBLE_MAX_PHY_CORE_NUM = 70;
constexpr uint32_t COMPATIBLE_MAX_SQ_NUM = 128;
constexpr uint32_t COMPATIBLE_WORKSPACE_SIZE = 64 * 1024 * 1024;

struct CompatibleCoreIdInfo {
    uint8_t cubeCoreId;
    uint8_t vectorCoreId;
}; // 2B

struct CompatibleSQCoreIdMap {
    CompatibleCoreIdInfo coreId[65536]; // 65536 * 2B = 128k
}; // 128k

struct CompatibleMetaDataHeadTailInfo {
    uint32_t head;
    uint32_t tail;
    uint32_t reserved[14];
}; // 64B

struct CompatibleMetaDataMessage {
    uint64_t srcGmAddr;
    uint64_t dstL1Addr;
    uint32_t flag;
    uint32_t srcBlockId;
    uint32_t dstBlockId;
    uint16_t blockCount;
    uint16_t blockLen;
    uint16_t srcGap;
    uint16_t dstGap;
    uint32_t reserved[7];
}; // 64B

struct PeerCounterStruct {
    uint32_t cube0Counter;
    uint32_t vec0Counter;
    uint32_t cube1Counter;
    uint32_t vec1Counter;
}; // 16B
struct BlockPeerSyncCounter {
    PeerCounterStruct matchSyncCounter[COMPATIBLE_MAX_PHY_CORE_NUM]; // 70 * 16B = 1120B
    uint32_t reserved[8];
}; // 1152B

// ssbuf: 3K * 70 = 210k
// coreid-map: 128k * 128 = 16384KB
// L1: 512K * 70 = 35840K
// metadata head slot: 64B * 70 = 4.375K
// metadata queue: 64B * 64 * 70 = 280K
// sync counter: 8 * 16 * 70 = 8.75K
// mode 4 sync counter: 8 * 16 * 70 = 8.75K
// Block Peer sync: 1152B * 128 = 144K
// fixpipe even: 64B * 70 = 4.375K
// total: 52884.25K
constexpr uint64_t COMPATIBLE_SSBUF_REGION_OFFSET = 0;
constexpr uint64_t COMPATIBLE_SSBUF_SLOT_SIZE = 3 * 1024;

constexpr uint64_t COMPATIBLE_COREID_MAP_REGION_OFFSET =
    COMPATIBLE_SSBUF_REGION_OFFSET + COMPATIBLE_SSBUF_SLOT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;
constexpr uint32_t COMPATIBLE_COREID_MAP_SLOT_SIZE = 128 * 1024;

constexpr uint64_t COMPATIBLE_L1_REGION_OFFSET =
    COMPATIBLE_COREID_MAP_REGION_OFFSET + COMPATIBLE_COREID_MAP_SLOT_SIZE * COMPATIBLE_MAX_SQ_NUM;
constexpr uint64_t COMPATIBLE_L1_SLOT_SIZE = 512 * 1024;

constexpr uint64_t COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET =
    COMPATIBLE_L1_REGION_OFFSET + COMPATIBLE_L1_SLOT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;
constexpr uint32_t COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE = 64;

constexpr uint64_t COMPATIBLE_METADATA_QUEUE_REGION_OFFSET =
    COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET + COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;
constexpr uint32_t COMPATIBLE_METADATA_QUEUE_DEPTH = 64;
constexpr uint32_t COMPATIBLE_METADATA_MSG_STRUCT_SIZE = 64;

constexpr uint64_t COMPATIBLE_SYNC_COUNTER_REGION_OFFSET =
    COMPATIBLE_METADATA_QUEUE_REGION_OFFSET +
    COMPATIBLE_METADATA_QUEUE_DEPTH * COMPATIBLE_METADATA_MSG_STRUCT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;
constexpr uint32_t COMPATIBLE_SYNC_SLOT_SIZE = 8 * 16;

constexpr uint64_t COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET =
    COMPATIBLE_SYNC_COUNTER_REGION_OFFSET + COMPATIBLE_SYNC_SLOT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;

constexpr uint64_t COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_REGION_OFFSET =
    COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET + COMPATIBLE_SYNC_SLOT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;
constexpr uint32_t COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_SLOT_SIZE = 1152;

constexpr uint64_t COMPATIBLE_FIXPIPE_ODD_REGION_OFFSET =
    COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_REGION_OFFSET +
    COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_SLOT_SIZE * COMPATIBLE_MAX_SQ_NUM;
constexpr uint32_t COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE = 64;

constexpr uint64_t COMPATIBLE_CUBE_GROUP_SYNC_COUNTER_REGION_OFFSET =
    COMPATIBLE_FIXPIPE_ODD_REGION_OFFSET + COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE * COMPATIBLE_MAX_PHY_CORE_NUM;
constexpr uint32_t COMPATIBLE_CUBE_GROUP_SYNC_COUNTER_SLOT_SIZE = 1152;

// used to init compatible workspace
// cube and vec must be separately init and inject into the beginning of every kernel
// every core only init own region, no need to init the whole workspace

__aicore__ constexpr inline int32_t CompatibleCeilDivision(int32_t num1, int32_t num2)
{
    if (num2 == 0) {
        return 0;
    }
#if defined(ASCENDC_CPU_DEBUG) && ASCENDC_CPU_DEBUG == 1 || !defined(SPLIT_CORE_VEC)
    return (num1 + num2 - 1) / num2;
#else
    return get_repeat_ceiling(num1, num2);
#endif
}

// same as AscendC::DuplicateImpl<uint32_t>(dstLocal, scalarValue, calCount)
__simd_vf__ inline void CompatibleDuplicateU32(
    __ubuf__ uint32_t* dstLocal, const uint32_t scalarValue, const int32_t calCount)
{
    constexpr uint32_t vectorRegWidth = 256;
    vector_u32 dstReg;
    vector_bool mask;
    uint32_t sreg = static_cast<uint32_t>(calCount);
    constexpr uint32_t repeatStride = vectorRegWidth / sizeof(uint32_t);
    const uint16_t repeatTime = static_cast<uint16_t>(CompatibleCeilDivision(calCount, repeatStride));
    vector_bool maskFull = pset_b32(PAT_ALL);
    vdup(dstReg, scalarValue, maskFull, MODE_ZEROING);
    for (uint16_t i = 0; i < repeatTime; ++i) {
        mask = plt_b32(sreg, POST_UPDATE);
        vsts(dstReg, dstLocal + i * repeatStride, 0, NORM_B32, mask);
    }
}

extern "C" __aicore__ inline void InitCompatibleWorkSpace()
{
    if ASCEND_IS_AIC {
        // check workspace ptr
#if !defined(ASCENDC_CPU_DEBUG)
        ascendc_assert(
            g_sysCV11CompatCV12WorkSpace != nullptr,
            "Compatible Workspace is nullptr! Try set environment variable ASCEND_OP_COMPATIBILITY_MODE=1 and retry");
#endif

        // core info
        uint8_t streamId = get_acsqid();
        uint16_t onlyCoreId = get_only_coreid(); // only_coreid used for index
        uint16_t blockIdx = get_block_idx();

        // init cordId-blockId map region
        __gm__ uint8_t* coreIdMapWriteAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_COREID_MAP_REGION_OFFSET +
                                             COMPATIBLE_COREID_MAP_SLOT_SIZE * streamId +
                                             blockIdx * sizeof(CompatibleCoreIdInfo);
        __gm__ uint8_t* dcciBaseAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_COREID_MAP_REGION_OFFSET +
                                       COMPATIBLE_COREID_MAP_SLOT_SIZE * streamId +
                                       (blockIdx / 32) * sizeof(CompatibleCoreIdInfo);

        dcci(
            reinterpret_cast<__gm__ int64_t*>(dcciBaseAddr), cache_line_t::SINGLE_CACHE_LINE,
            dcci_dst_t::CACHELINE_OUT);
        dsb(mem_dsb_t::DSB_DDR);
        st_dev(onlyCoreId, coreIdMapWriteAddr, 0); // first one is the cube slot

        // Sync peer core
        uint16_t writeCounterBlockId = (blockIdx % COMPATIBLE_MAX_PHY_CORE_NUM) / 2;
        __gm__ uint8_t* writeCounterAddr =
            g_sysCV11CompatCV12WorkSpace + COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_REGION_OFFSET +
            COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_SLOT_SIZE * streamId + writeCounterBlockId * sizeof(PeerCounterStruct);

        atomicAdd((__gm__ uint32_t*)writeCounterAddr, (uint32_t)(1));
        atomicAdd((__gm__ uint32_t*)writeCounterAddr + 1, (uint32_t)(1));
        atomicAdd((__gm__ uint32_t*)writeCounterAddr + 2, (uint32_t)(1));
        atomicAdd((__gm__ uint32_t*)writeCounterAddr + 3, (uint32_t)(1));
        uint8_t readCounterOffset = blockIdx % 2 == 0 ? 0 : 2;
        uint32_t counterValue = ld_dev((__gm__ uint32_t*)(writeCounterAddr) + readCounterOffset, 0);

        while (counterValue < 4) {
            counterValue = ld_dev((__gm__ uint32_t*)(writeCounterAddr) + readCounterOffset, 0);
        }
        atomicAdd((__gm__ int32_t*)writeCounterAddr + readCounterOffset, (int32_t)(-4));
    } else {
        // check workspace ptr
#if !defined(ASCENDC_CPU_DEBUG)
        ascendc_assert(
            g_sysCV11CompatCV12WorkSpace != nullptr,
            "Compatible Workspace is nullptr! Try set environment variable ASCEND_OP_COMPATIBILITY_MODE=1 and retry");
#endif

        // core info
        uint8_t streamId = get_acsqid();
        uint16_t onlyCoreId = get_only_coreid(); // only_coreid used for index
        uint16_t blockIdx = get_block_idx();
        uint8_t fractalNum = 8; // fractal num to init L1 soft region
        uint32_t resetZeroNum = COMPATIBLE_L1_SLOT_SIZE / fractalNum / sizeof(uint32_t); // 64K each fractal
        __gm__ uint8_t* resetAddr = nullptr;

        // init cordId-blockId map region
        __gm__ uint8_t* coreIdMapWriteAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_COREID_MAP_REGION_OFFSET +
                                             COMPATIBLE_COREID_MAP_SLOT_SIZE * streamId +
                                             blockIdx * sizeof(CompatibleCoreIdInfo);
        __gm__ uint8_t* dcciBaseAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_COREID_MAP_REGION_OFFSET +
                                       COMPATIBLE_COREID_MAP_SLOT_SIZE * streamId +
                                       (blockIdx / 32) * sizeof(CompatibleCoreIdInfo);

        dcci(
            reinterpret_cast<__gm__ int64_t*>(dcciBaseAddr), cache_line_t::SINGLE_CACHE_LINE,
            dcci_dst_t::CACHELINE_OUT);
        dsb(mem_dsb_t::DSB_DDR);
        st_dev(onlyCoreId, coreIdMapWriteAddr + 1, 0); // later one is the vec slot

        // init UB zero data
        CompatibleDuplicateU32((__ubuf__ uint32_t*)0, 0u, resetZeroNum);
        set_flag(PIPE_V, PIPE_MTE3, event_t::EVENT_ID5);
        wait_flag(PIPE_V, PIPE_MTE3, event_t::EVENT_ID5);

        // reset SSBUF region
        resetAddr =
            g_sysCV11CompatCV12WorkSpace + COMPATIBLE_SSBUF_REGION_OFFSET + onlyCoreId * COMPATIBLE_SSBUF_SLOT_SIZE;
        copy_ubuf_to_gm_align_v2(
            (__gm__ void*)resetAddr, (__ubuf__ void*)0, 0, 1, COMPATIBLE_SSBUF_SLOT_SIZE, false, false, 0, 0, 0, 0,
            false);

        // reset L1 region
        resetAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_L1_REGION_OFFSET + onlyCoreId * COMPATIBLE_L1_SLOT_SIZE;
        copy_ubuf_to_gm_align_v2(
            (__gm__ void*)resetAddr, (__ubuf__ void*)0, 0, fractalNum, COMPATIBLE_L1_SLOT_SIZE / fractalNum, false,
            false, 0, 0, COMPATIBLE_L1_SLOT_SIZE / fractalNum, 0, false);

        // reset MetaData head tail region
        resetAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET +
                    onlyCoreId * COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE;
        copy_ubuf_to_gm_align_v2(
            (__gm__ void*)resetAddr, (__ubuf__ void*)0, 0, 1, COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE, false, false, 0,
            0, 0, 0, false);

        // reset MetaDataQueue region
        resetAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_METADATA_QUEUE_REGION_OFFSET +
                    onlyCoreId * COMPATIBLE_METADATA_QUEUE_DEPTH * COMPATIBLE_METADATA_MSG_STRUCT_SIZE;
        copy_ubuf_to_gm_align_v2(
            (__gm__ void*)resetAddr, (__ubuf__ void*)0, 0, 1,
            COMPATIBLE_METADATA_QUEUE_DEPTH * COMPATIBLE_METADATA_MSG_STRUCT_SIZE, false, false, 0, 0, 0, 0, false);

        // reset SyncCounter region
        resetAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_SYNC_COUNTER_REGION_OFFSET +
                    onlyCoreId * COMPATIBLE_SYNC_SLOT_SIZE;
        copy_ubuf_to_gm_align_v2(
            (__gm__ void*)resetAddr, (__ubuf__ void*)0, 0, 1, COMPATIBLE_SYNC_SLOT_SIZE, false, false, 0, 0, 0, 0,
            false);

        // reset SyncCounter region
        resetAddr = g_sysCV11CompatCV12WorkSpace + COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET +
                    onlyCoreId * COMPATIBLE_SYNC_SLOT_SIZE;
        copy_ubuf_to_gm_align_v2(
            (__gm__ void*)resetAddr, (__ubuf__ void*)0, 0, 1, COMPATIBLE_SYNC_SLOT_SIZE, false, false, 0, 0, 0, 0,
            false);

        // Sync peer core
        set_flag(PIPE_MTE3, PIPE_S, event_t::EVENT_ID5);
        wait_flag(PIPE_MTE3, PIPE_S, event_t::EVENT_ID5);
        uint16_t writeCounterBlockId = (blockIdx % COMPATIBLE_MAX_PHY_CORE_NUM) / 2;
        __gm__ uint8_t* writeCounterAddr =
            g_sysCV11CompatCV12WorkSpace + COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_REGION_OFFSET +
            COMPATIBLE_BLOCK_PEER_SYNC_COUNTER_SLOT_SIZE * streamId + writeCounterBlockId * sizeof(PeerCounterStruct);
        atomicAdd((__gm__ uint32_t*)writeCounterAddr, (uint32_t)(1));
        atomicAdd((__gm__ uint32_t*)writeCounterAddr + 1, (uint32_t)(1));
        atomicAdd((__gm__ uint32_t*)writeCounterAddr + 2, (uint32_t)(1));
        atomicAdd((__gm__ uint32_t*)writeCounterAddr + 3, (uint32_t)(1));
        uint8_t readCounterOffset = blockIdx % 2 == 0 ? 1 : 3;
        uint32_t counterValue = ld_dev((__gm__ uint32_t*)(writeCounterAddr) + readCounterOffset, 0);
        while (counterValue < 4) {
            counterValue = ld_dev((__gm__ uint32_t*)(writeCounterAddr) + readCounterOffset, 0);
        }
        atomicAdd((__gm__ int32_t*)writeCounterAddr + readCounterOffset, (int32_t)(-4));
    }
}

} // namespace AscendC

#endif // IMPL_UTILS_BASE_COMPAT_UTILS_H
