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
 * \file kernel_operator_determine_compute_sync_intf_impl.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message( \
    "impl/basic_api/kernel_operator_determine_compute_sync_intf_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file may be removed in the future. Please use \"#include \"basic_api/kernel_operator_determine_compute_sync_intf.h\"\" and use public functions or variables defined in interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_DETERMINE_COMPUTE_SYNC_INTF_IMPL_H__
#endif

#ifndef ASCENDC_MODULE_OPERATOR_DETERMINE_COMPUTE_SYNC_INTF_IMPL_H
#define ASCENDC_MODULE_OPERATOR_DETERMINE_COMPUTE_SYNC_INTF_IMPL_H

#include "../../include/basic_api/kernel_tensor.h"
#include "../../include/basic_api/kernel_tpipe.h"
#include "../../include/basic_api/kernel_operator_block_sync_intf.h"
#include "../../include/basic_api/kernel_operator_data_copy_intf.h"
#include "../../include/basic_api/kernel_operator_vec_duplicate_intf.h"
#include "../../include/basic_api/kernel_operator_sys_var_intf.h"
#include "utils/kernel_utils_constants.h"

#if __NPU_ARCH__ == 1001
#include "dav_c100/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 2002
#include "dav_m200/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 2201
#include "dav_c220/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 3002
#include "dav_m300/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 3102
#include "dav_m310/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 3510
#include "dav_3510/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 9201
#include "dav_9201/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 9202
#include "dav_9202/kernel_operator_determine_compute_sync_impl.h"
#elif (__NPU_ARCH__ == 5102)
#include "dav_m510/kernel_operator_determine_compute_sync_impl.h"
#elif (__NPU_ARCH__ == 5162)
#include "dav_5162/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 3003
#include "dav_l300/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 3103
#include "dav_l310/kernel_operator_determine_compute_sync_impl.h"
#elif __NPU_ARCH__ == 3113
#include "dav_l311/kernel_operator_determine_compute_sync_impl.h"
#endif

namespace AscendC {
/*
 * @ingroup WaitPreBlock
 * @brief wait previous compute to finish
 * @param [in] global memory workspace
 */
__aicore__ inline void InitDetermineComputeWorkspace(
    GlobalTensor<int32_t>& gmWorkspace, LocalTensor<int32_t>& ubWorkspace)
{
    InitDetermineComputeWorkspaceCalc(gmWorkspace, ubWorkspace);
}

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
#if !defined(ASCENDC_CPU_DEBUG) || ASCENDC_CPU_DEBUG != 1
__aicore__ inline void InitDetermineComputeWorkspace(__gm__ int32_t* gmWorkspace, __ubuf__ int32_t* ubWorkspace)
{
#if (__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 9201) || (__NPU_ARCH__ == 9202)
    if ASCEND_IS_AIC {
        return;
    }
#endif
    PipeBarrier<PIPE_ALL>();
    event_t eventID;
    auto blockNum = GetBlockNum();
    if (GetBlockIdx() == 0) {
        DuplicateImpl(ubWorkspace, 0, B32_DATA_NUM_PER_BLOCK * blockNum);
        eventID = static_cast<event_t>(GetTPipePtr()->FetchEventID(HardEvent::V_MTE3));
        SetFlag<HardEvent::V_MTE3>(eventID);
        WaitFlag<HardEvent::V_MTE3>(eventID);
        struct DataCopyParams repeatParams;
        DataCopyCheck<int32_t>(B32_DATA_NUM_PER_BLOCK * blockNum, repeatParams);
#if (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 5162) || (__NPU_ARCH__ == 9201) || \
    (__NPU_ARCH__ == 9202)
        DataCopyUB2GMImpl(gmWorkspace, ubWorkspace, repeatParams, ExtractCacheMode(gmWorkspace));
#else
        DataCopyUB2GMImpl(gmWorkspace, ubWorkspace, repeatParams);
#endif
    }
    ubWorkspace[blockNum * B32_DATA_NUM_PER_BLOCK] = 1;
    PipeBarrier<PIPE_ALL>();
}
#endif

__aicore__ inline bool CheckUBWorkspace(__ubuf__ int32_t* ubWorkspace, int64_t blockIdx, int64_t blockNum)
{
    int32_t repeatTime = ubWorkspace[blockNum * B32_DATA_NUM_PER_BLOCK];
    int64_t offset = 0;
    for (; offset < blockIdx * B32_DATA_NUM_PER_BLOCK; offset += B32_DATA_NUM_PER_BLOCK) {
        if (ubWorkspace[offset] != repeatTime) {
            return false;
        }
    }
    for (; offset < blockNum * B32_DATA_NUM_PER_BLOCK; offset += B32_DATA_NUM_PER_BLOCK) {
        if (ubWorkspace[offset] != 0) {
            return false;
        }
    }
    return true;
}
#endif
/*
 * @ingroup WaitPreBlock
 * @brief wait previous compute to finish
 * @param [in] global memory workspace
 */
__aicore__ inline void WaitPreBlock(GlobalTensor<int32_t>& gmWorkspace, LocalTensor<int32_t>& ubWorkspace)
{
    WaitPreBlockCalc(gmWorkspace, ubWorkspace);
}

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
#if !defined(ASCENDC_CPU_DEBUG) || ASCENDC_CPU_DEBUG != 1
__aicore__ inline void WaitPreBlock(__gm__ int32_t* gmWorkspace, __ubuf__ int32_t* ubWorkspace)
{
#if (__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 9201) || (__NPU_ARCH__ == 9202)
    if ASCEND_IS_AIC {
        return;
    }
#endif
    PipeBarrier<PIPE_ALL>();
    event_t eventID;
    auto blockIdx = GetBlockIdx();
    auto blockNum = GetBlockNum();
    bool matchFlag;
    do {
        struct DataCopyParams repeatParams;
        DataCopyCheck<int32_t>(blockNum * B32_DATA_NUM_PER_BLOCK, repeatParams);
#if (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 5162) || (__NPU_ARCH__ == 9201) || \
    (__NPU_ARCH__ == 9202)
        DataCopyGM2UBImpl(ubWorkspace, gmWorkspace, repeatParams, ExtractCacheMode(gmWorkspace));
#else
        DataCopyGM2UBImpl(ubWorkspace, gmWorkspace, repeatParams);
#endif
        eventID = static_cast<event_t>(GetTPipePtr()->FetchEventID(HardEvent::MTE2_S));
        SetFlag<HardEvent::MTE2_S>(eventID);
        WaitFlag<HardEvent::MTE2_S>(eventID);
        matchFlag = CheckUBWorkspace(ubWorkspace, blockIdx, blockNum);
        eventID = static_cast<event_t>(GetTPipePtr()->FetchEventID(HardEvent::S_MTE2));
        SetFlag<HardEvent::S_MTE2>(eventID);
        WaitFlag<HardEvent::S_MTE2>(eventID);
    } while (!matchFlag);
    PipeBarrier<PIPE_ALL>();
}
#endif
#endif

/*
 * @ingroup NotifyNextBlock
 * @brief wait previous compute to finish
 * @param [in] global memory workspace
 */
__aicore__ inline void NotifyNextBlock(GlobalTensor<int32_t>& gmWorkspace, LocalTensor<int32_t>& ubWorkspace)
{
    NotifyNextBlockCalc(gmWorkspace, ubWorkspace);
}

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
#if !defined(ASCENDC_CPU_DEBUG) || ASCENDC_CPU_DEBUG != 1
__aicore__ inline void NotifyNextBlock(__gm__ int32_t* gmWorkspace, __ubuf__ int32_t* ubWorkspace)
{
    if ASCEND_IS_AIV {
        PipeBarrier<PIPE_ALL>();
        event_t eventID;
        auto blockIdx = GetBlockIdx();
        auto blockNum = GetBlockNum();
        int32_t repeatTime = ubWorkspace[blockNum * B32_DATA_NUM_PER_BLOCK];
        if (blockIdx + 1 == blockNum) {
            DuplicateImpl(ubWorkspace, 0, blockNum * B32_DATA_NUM_PER_BLOCK);
            eventID = static_cast<event_t>(GetTPipePtr()->FetchEventID(HardEvent::V_MTE3));
            SetFlag<HardEvent::V_MTE3>(eventID);
            WaitFlag<HardEvent::V_MTE3>(eventID);
            struct DataCopyParams repeatParams;
            DataCopyCheck<int32_t>(blockNum * B32_DATA_NUM_PER_BLOCK, repeatParams);
#if (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 5162) || (__NPU_ARCH__ == 9201) || \
    (__NPU_ARCH__ == 9202)
            DataCopyUB2GMImpl(gmWorkspace, ubWorkspace, repeatParams, ExtractCacheMode(gmWorkspace));
#else
            DataCopyUB2GMImpl(gmWorkspace, ubWorkspace, repeatParams);
#endif
        } else {
            auto offset = blockIdx * B32_DATA_NUM_PER_BLOCK;
            eventID = static_cast<event_t>(GetTPipePtr()->FetchEventID(HardEvent::S_V));
            SetFlag<HardEvent::S_V>(eventID);
            WaitFlag<HardEvent::S_V>(eventID);
            DuplicateImpl(ubWorkspace + offset, repeatTime, B32_DATA_NUM_PER_BLOCK);
            eventID = static_cast<event_t>(GetTPipePtr()->FetchEventID(HardEvent::V_MTE3));
            SetFlag<HardEvent::V_MTE3>(eventID);
            WaitFlag<HardEvent::V_MTE3>(eventID);
            struct DataCopyParams repeatParams;
            DataCopyCheck<int32_t>(B32_DATA_NUM_PER_BLOCK, repeatParams);
#if (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 5162) || (__NPU_ARCH__ == 9201) || \
    (__NPU_ARCH__ == 9202)
            DataCopyUB2GMImpl(
                gmWorkspace + offset, ubWorkspace + offset, repeatParams, ExtractCacheMode(gmWorkspace + offset));
#else
            DataCopyUB2GMImpl(gmWorkspace + offset, ubWorkspace + offset, repeatParams);
#endif
        }
        ubWorkspace[blockNum * B32_DATA_NUM_PER_BLOCK] = repeatTime + 1;
        PipeBarrier<PIPE_ALL>();
    }
}
#endif
#endif
} // namespace AscendC
#endif // ASCENDC_MODULE_OPERATOR_DETERMINE_COMPUTE_SYNC_INTF_IMPL_H
#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_DETERMINE_COMPUTE_SYNC_INTF_IMPL_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_DETERMINE_COMPUTE_SYNC_INTF_IMPL_H__
#endif
