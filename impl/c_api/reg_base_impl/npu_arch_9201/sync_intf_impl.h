/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#warning "impl/c_api/reg_base_impl/npu_arch_9201/sync_intf_impl.h is an internal header. " \
    "Include c_api/asc_simd.h and use public interfaces instead."
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif

#ifndef IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_SYNC_INTF_IMPL_H
#define IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_SYNC_INTF_IMPL_H

#include "impl/c_api/reg_base_impl/npu_arch_9201/compat_utils_impl.h"

constexpr uint16_t C_API_COMPATIBLE_GROUP_PAIR_SIZE = 2;
constexpr uint16_t C_API_COMPATIBLE_FLAGS_PER_VECTOR = 16;
// Core-type selectors for helpers whose boolean parameter identifies a Vector core.
constexpr bool ASC_SYNC_VECTOR_CORE = true;
constexpr bool ASC_SYNC_CUBE_CORE = false;

__aicore__ inline bool asc_is_vector_sync_pipe(pipe_t pipe)
{
    return pipe == PIPE_S || pipe == PIPE_V || pipe == PIPE_MTE2 || pipe == PIPE_MTE3;
}

__aicore__ inline bool asc_is_cube_sync_pipe(pipe_t pipe)
{
    return pipe == PIPE_S || pipe == PIPE_M || pipe == PIPE_MTE1 || pipe == PIPE_MTE2 || pipe == PIPE_FIX;
}

__aicore__ inline void asc_sync_pipe_to_scalar(pipe_t pipe)
{
    if ASC_IS_AIC {
        if (pipe == PIPE_M) {
            set_flag(PIPE_M, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_M, PIPE_S, EVENT_ID5);
        } else if (pipe == PIPE_MTE1) {
            set_flag(PIPE_MTE1, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_MTE1, PIPE_S, EVENT_ID5);
        } else if (pipe == PIPE_MTE2) {
            set_flag(PIPE_MTE2, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_MTE2, PIPE_S, EVENT_ID5);
        } else if (pipe == PIPE_FIX) {
            set_flag(PIPE_FIX, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_FIX, PIPE_S, EVENT_ID5);
        }
    } else if ASC_IS_AIV {
        if (pipe == PIPE_V) {
            set_flag(PIPE_V, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_V, PIPE_S, EVENT_ID5);
        } else if (pipe == PIPE_MTE2) {
            set_flag(PIPE_MTE2, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_MTE2, PIPE_S, EVENT_ID5);
        } else if (pipe == PIPE_MTE3) {
            set_flag(PIPE_MTE3, PIPE_S, EVENT_ID5);
            wait_flag(PIPE_MTE3, PIPE_S, EVENT_ID5);
        }
    }
}

__aicore__ inline void asc_sync_scalar_to_pipe(pipe_t pipe)
{
    if ASC_IS_AIC {
        if (pipe == PIPE_M) {
            set_flag(PIPE_S, PIPE_M, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_M, EVENT_ID5);
        } else if (pipe == PIPE_MTE1) {
            set_flag(PIPE_S, PIPE_MTE1, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_MTE1, EVENT_ID5);
        } else if (pipe == PIPE_MTE2) {
            set_flag(PIPE_S, PIPE_MTE2, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_MTE2, EVENT_ID5);
        } else if (pipe == PIPE_FIX) {
            set_flag(PIPE_S, PIPE_FIX, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_FIX, EVENT_ID5);
        }
    } else if ASC_IS_AIV {
        if (pipe == PIPE_V) {
            set_flag(PIPE_S, PIPE_V, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_V, EVENT_ID5);
        } else if (pipe == PIPE_MTE2) {
            set_flag(PIPE_S, PIPE_MTE2, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_MTE2, EVENT_ID5);
        } else if (pipe == PIPE_MTE3) {
            set_flag(PIPE_S, PIPE_MTE3, EVENT_ID5);
            wait_flag(PIPE_S, PIPE_MTE3, EVENT_ID5);
        }
    }
}

__aicore__ inline void asc_sync_hardware_intra_arrive(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIC {
        if (pipe == PIPE_S) {
            set_intra_block(PIPE_S, flag_id);
        } else if (pipe == PIPE_M) {
            set_intra_block(PIPE_M, flag_id);
        } else if (pipe == PIPE_MTE1) {
            set_intra_block(PIPE_MTE1, flag_id);
        } else if (pipe == PIPE_MTE2) {
            set_intra_block(PIPE_MTE2, flag_id);
        } else if (pipe == PIPE_FIX) {
            set_intra_block(PIPE_FIX, flag_id);
        }
    } else if ASC_IS_AIV {
        if (pipe == PIPE_S) {
            set_intra_block(PIPE_S, flag_id);
        } else if (pipe == PIPE_V) {
            set_intra_block(PIPE_V, flag_id);
        } else if (pipe == PIPE_MTE2) {
            set_intra_block(PIPE_MTE2, flag_id);
        } else if (pipe == PIPE_MTE3) {
            set_intra_block(PIPE_MTE3, flag_id);
        }
    }
}

__aicore__ inline void asc_sync_hardware_intra_wait(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIC {
        if (pipe == PIPE_S) {
            wait_intra_block(PIPE_S, flag_id);
        } else if (pipe == PIPE_M) {
            wait_intra_block(PIPE_M, flag_id);
        } else if (pipe == PIPE_MTE1) {
            wait_intra_block(PIPE_MTE1, flag_id);
        } else if (pipe == PIPE_MTE2) {
            wait_intra_block(PIPE_MTE2, flag_id);
        } else if (pipe == PIPE_FIX) {
            wait_intra_block(PIPE_FIX, flag_id);
        }
    } else if ASC_IS_AIV {
        if (pipe == PIPE_S) {
            wait_intra_block(PIPE_S, flag_id);
        } else if (pipe == PIPE_V) {
            wait_intra_block(PIPE_V, flag_id);
        } else if (pipe == PIPE_MTE2) {
            wait_intra_block(PIPE_MTE2, flag_id);
        } else if (pipe == PIPE_MTE3) {
            wait_intra_block(PIPE_MTE3, flag_id);
        }
    }
}

// Return the mapped physical onlyCoreId of the paired block's Vector or Cube core.
__aicore__ inline uint8_t asc_get_compatible_peer_core_id(bool isVector)
{
    int8_t streamId = get_acsqid();
    // Pair physical blocks; never use the compatible logical block getter here.
    uint16_t peerBlockId =
        get_block_idx() % C_API_COMPATIBLE_GROUP_PAIR_SIZE == 0 ? get_block_idx() + 1 : get_block_idx() - 1;
    uint64_t peerCoreTypeOffset = isVector ? sizeof(uint8_t) : 0;
    return ld_dev(
        g_sysCV11CompatCV12WorkSpace + C_API_COMPATIBLE_COREID_MAP_REGION_OFFSET +
            C_API_COMPATIBLE_COREID_MAP_SLOT_SIZE * streamId + peerBlockId * sizeof(asc_compatible_core_id_info) +
            peerCoreTypeOffset,
        0);
}

// Return the receive-counter address for the selected core, flag and core type.
__aicore__ inline __gm__ uint8_t* asc_get_compatible_sync_counter_addr(
    uint64_t counterRegionOffset, uint64_t receiverCoreId, uint16_t flag_id, bool receiverIsVector)
{
    uint64_t receiverCoreTypeOffset = receiverIsVector ? sizeof(uint32_t) : 0;
    return g_sysCV11CompatCV12WorkSpace + counterRegionOffset + receiverCoreId * C_API_COMPATIBLE_SYNC_SLOT_SIZE +
           flag_id * sizeof(uint64_t) + receiverCoreTypeOffset;
}

// Wait for and atomically consume count notifications from the local core's counter.
__aicore__ inline void asc_wait_and_consume_gm_sync_counter(__gm__ uint8_t* localCounterAddr, uint32_t count)
{
    uint32_t localCounterValue = ld_dev(reinterpret_cast<__gm__ uint32_t*>(localCounterAddr), 0);
    while (localCounterValue < count) {
        localCounterValue = ld_dev(reinterpret_cast<__gm__ uint32_t*>(localCounterAddr), 0);
    }
    atomicAdd(reinterpret_cast<__gm__ int32_t*>(localCounterAddr), -static_cast<int32_t>(count));
}

// Adjacent even/odd groups (C0, V0) and (C1, V1) emulate one 3510 group (C, V0, V1).
// C0/C1 duplicate Cube work. local/peer identifies the counter owner's physical group.
// GM paths order pipe -> PIPE_S before publishing and PIPE_S -> pipe after consuming.
// Notifications are paired per flag, not a device-wide barrier; workspace is initialized externally.

// Mode 1 arrive: each Vector adds one notification to its peer Vector's counter; Cube is a no-op.
__aicore__ inline void asc_sync_compatible_subblock_arrive(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIV {
        if (!asc_is_vector_sync_pipe(pipe)) {
            return;
        }
        asc_sync_pipe_to_scalar(pipe);
        uint8_t peerVecCoreId = asc_get_compatible_peer_core_id(ASC_SYNC_VECTOR_CORE);
        __gm__ uint8_t* peerVecCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, peerVecCoreId, flag_id, ASC_SYNC_VECTOR_CORE);
        atomicAdd(reinterpret_cast<__gm__ uint32_t*>(peerVecCounterAddr), uint32_t(1));
    }
}

// Mode 1 wait: consume one peer Vector notification from the local counter, then release pipe.
__aicore__ inline void asc_sync_compatible_subblock_wait(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIV {
        if (!asc_is_vector_sync_pipe(pipe)) {
            return;
        }
        __gm__ uint8_t* localVecCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, get_coreid() % C_API_COMPATIBLE_MAX_PHY_CORE_NUM, flag_id,
            ASC_SYNC_VECTOR_CORE);
        asc_wait_and_consume_gm_sync_counter(localVecCounterAddr, 1);
        asc_sync_scalar_to_pipe(pipe);
    }
}

// Mode 2 arrive: each Vector notifies both Cubes, and each Cube notifies both Vectors through GM.
// Local Cube/Vector counters share get_only_coreid() and differ by the core-type offset.
__aicore__ inline void asc_sync_compatible_block_arrive(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIV {
        if (!asc_is_vector_sync_pipe(pipe)) {
            return;
        }
        asc_sync_pipe_to_scalar(pipe);
        uint8_t peerCubeCoreId = asc_get_compatible_peer_core_id(ASC_SYNC_CUBE_CORE);
        __gm__ uint8_t* localCubeCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, get_only_coreid(), flag_id, ASC_SYNC_CUBE_CORE);
        __gm__ uint8_t* peerCubeCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, peerCubeCoreId, flag_id, ASC_SYNC_CUBE_CORE);
        atomicAdd(reinterpret_cast<__gm__ uint32_t*>(localCubeCounterAddr), uint32_t(1));
        atomicAdd(reinterpret_cast<__gm__ uint32_t*>(peerCubeCounterAddr), uint32_t(1));
    } else if ASC_IS_AIC {
        if (!asc_is_cube_sync_pipe(pipe)) {
            return;
        }
        asc_sync_pipe_to_scalar(pipe);
        uint8_t peerVecCoreId = asc_get_compatible_peer_core_id(ASC_SYNC_VECTOR_CORE);
        __gm__ uint8_t* localVecCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, get_only_coreid(), flag_id, ASC_SYNC_VECTOR_CORE);
        __gm__ uint8_t* peerVecCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, peerVecCoreId, flag_id, ASC_SYNC_VECTOR_CORE);
        atomicAdd(reinterpret_cast<__gm__ uint32_t*>(localVecCounterAddr), uint32_t(1));
        atomicAdd(reinterpret_cast<__gm__ uint32_t*>(peerVecCounterAddr), uint32_t(1));
    }
}

// Mode 2 wait: each Vector consumes two Cube notifications, and each Cube consumes two Vector notifications.
// Calls must match per flag: counters do not distinguish senders or iterations.
__aicore__ inline void asc_sync_compatible_block_wait(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIV {
        if (!asc_is_vector_sync_pipe(pipe)) {
            return;
        }
        __gm__ uint8_t* localVecCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, get_only_coreid(), flag_id, ASC_SYNC_VECTOR_CORE);
        asc_wait_and_consume_gm_sync_counter(localVecCounterAddr, C_API_COMPATIBLE_GROUP_PAIR_SIZE);
        asc_sync_scalar_to_pipe(pipe);
    } else if ASC_IS_AIC {
        if (!asc_is_cube_sync_pipe(pipe)) {
            return;
        }
        __gm__ uint8_t* localCubeCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, get_only_coreid(), flag_id, ASC_SYNC_CUBE_CORE);
        asc_wait_and_consume_gm_sync_counter(localCubeCounterAddr, C_API_COMPATIBLE_GROUP_PAIR_SIZE);
        asc_sync_scalar_to_pipe(pipe);
    }
}

// Mode 4 Cube flags [0, 15] select V0 (even block); [16, 31] select V1 (odd block).
// Vector-local flags are [0, 15]; Cube uses flag_id % 16 for hardware/GM indexing.
__aicore__ inline bool asc_is_compatible_intra_flag_local(uint16_t flag_id)
{
    constexpr uint16_t firstVector = 0;
    constexpr uint16_t secondVector = 1;
    return (flag_id < C_API_COMPATIBLE_FLAGS_PER_VECTOR &&
            get_block_idx() % C_API_COMPATIBLE_GROUP_PAIR_SIZE == firstVector) ||
           (flag_id >= C_API_COMPATIBLE_FLAGS_PER_VECTOR &&
            get_block_idx() % C_API_COMPATIBLE_GROUP_PAIR_SIZE == secondVector);
}

// Mode 4 arrive: Vector notifies both Cubes. Each Cube notifies the Vector selected by the flag.
// Local notifications use hardware; peer notifications use GM.
// Mode 4 GM counters are separate from modes 1/2.
__aicore__ inline void asc_sync_compatible_intra_arrive(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIV {
        if (!asc_is_vector_sync_pipe(pipe)) {
            return;
        }
        asc_sync_hardware_intra_arrive(pipe, flag_id);
        asc_sync_pipe_to_scalar(pipe);
        uint8_t peerCubeCoreId = asc_get_compatible_peer_core_id(ASC_SYNC_CUBE_CORE);
        __gm__ uint8_t* peerCubeCounterAddr = asc_get_compatible_sync_counter_addr(
            C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, peerCubeCoreId, flag_id, ASC_SYNC_CUBE_CORE);
        atomicAdd(reinterpret_cast<__gm__ uint32_t*>(peerCubeCounterAddr), uint32_t(1));
    } else if ASC_IS_AIC {
        if (!asc_is_cube_sync_pipe(pipe)) {
            return;
        }
        uint16_t vecFlagId = flag_id % C_API_COMPATIBLE_FLAGS_PER_VECTOR;
        if (asc_is_compatible_intra_flag_local(flag_id)) {
            asc_sync_hardware_intra_arrive(pipe, vecFlagId);
        } else {
            asc_sync_pipe_to_scalar(pipe);
            uint8_t peerVecCoreId = asc_get_compatible_peer_core_id(ASC_SYNC_VECTOR_CORE);
            __gm__ uint8_t* peerVecCounterAddr = asc_get_compatible_sync_counter_addr(
                C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, peerVecCoreId, vecFlagId, ASC_SYNC_VECTOR_CORE);
            atomicAdd(reinterpret_cast<__gm__ uint32_t*>(peerVecCounterAddr), uint32_t(1));
        }
    }
}

// Mode 4 wait: Vector waits for its local Cube via hardware and its peer Cube via GM
// before reusing the workspace. Cube waits via hardware or GM based on the selected Vector.
__aicore__ inline void asc_sync_compatible_intra_wait(pipe_t pipe, uint16_t flag_id)
{
    if ASC_IS_AIV {
        if (asc_is_vector_sync_pipe(pipe)) {
            asc_sync_hardware_intra_wait(pipe, flag_id);
            __gm__ uint8_t* localVecCounterAddr = asc_get_compatible_sync_counter_addr(
                C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, get_only_coreid(), flag_id, ASC_SYNC_VECTOR_CORE);
            asc_wait_and_consume_gm_sync_counter(localVecCounterAddr, 1);
            asc_sync_scalar_to_pipe(pipe);
        }
    } else if ASC_IS_AIC {
        if (!asc_is_cube_sync_pipe(pipe)) {
            return;
        }
        if (asc_is_compatible_intra_flag_local(flag_id)) {
            asc_sync_hardware_intra_wait(pipe, flag_id % C_API_COMPATIBLE_FLAGS_PER_VECTOR);
        } else {
            __gm__ uint8_t* localCubeCounterAddr = asc_get_compatible_sync_counter_addr(
                C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, get_only_coreid(),
                flag_id % C_API_COMPATIBLE_FLAGS_PER_VECTOR, ASC_SYNC_CUBE_CORE);
            asc_wait_and_consume_gm_sync_counter(localCubeCounterAddr, 1);
            asc_sync_scalar_to_pipe(pipe);
        }
    }
}

__aicore__ inline void asc_sync_block_arrive(pipe_t pipe, int64_t flag_id)
{
    if (asc_is_compatible_to_3510()) {
        asc_sync_compatible_block_arrive(pipe, static_cast<uint16_t>(flag_id));
        return;
    }
    constexpr uint16_t SYNC_MODE_SHIFT_VALUE = 4;
    constexpr uint16_t SYNC_FLAG_SHIFT_VALUE = 8;
    uint16_t mode = 0x02;
    uint64_t config = (0x1 + ((mode & 0x3) << SYNC_MODE_SHIFT_VALUE) + ((flag_id & 0xf) << SYNC_FLAG_SHIFT_VALUE));

    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_M) {
            ffts_cross_core_sync(pipe_t::PIPE_M, config);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE1, config);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_FIX) {
            ffts_cross_core_sync(pipe_t::PIPE_FIX, config);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE3, config);
        } else if (pipe == pipe_t::PIPE_V) {
            ffts_cross_core_sync(pipe_t::PIPE_V, config);
        }
    }
}

__aicore__ inline void asc_sync_subblock_arrive(pipe_t pipe, int64_t flag_id)
{
    if (asc_is_compatible_to_3510()) {
        asc_sync_compatible_subblock_arrive(pipe, static_cast<uint16_t>(flag_id));
        return;
    }
    constexpr uint16_t SYNC_MODE_SHIFT_VALUE = 4;
    constexpr uint16_t SYNC_FLAG_SHIFT_VALUE = 8;
    uint16_t mode = 0x01;
    uint64_t config = (0x1 + ((mode & 0x3) << SYNC_MODE_SHIFT_VALUE) + ((flag_id & 0xf) << SYNC_FLAG_SHIFT_VALUE));

    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_M) {
            ffts_cross_core_sync(pipe_t::PIPE_M, config);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE1, config);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_FIX) {
            ffts_cross_core_sync(pipe_t::PIPE_FIX, config);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE3, config);
        } else if (pipe == pipe_t::PIPE_V) {
            ffts_cross_core_sync(pipe_t::PIPE_V, config);
        }
    }
}

__aicore__ inline void asc_sync_intra_arrive(pipe_t pipe, uint64_t sync_id)
{
    if (asc_is_compatible_to_3510()) {
        asc_sync_compatible_intra_arrive(pipe, static_cast<uint16_t>(sync_id));
        return;
    }
    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_S) {
            set_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_M) {
            set_intra_block(pipe_t::PIPE_M, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            set_intra_block(pipe_t::PIPE_MTE1, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            set_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_FIX) {
            set_intra_block(pipe_t::PIPE_FIX, sync_id);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_S) {
            set_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            set_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            set_intra_block(pipe_t::PIPE_MTE3, sync_id);
        } else if (pipe == pipe_t::PIPE_V) {
            set_intra_block(pipe_t::PIPE_V, sync_id);
        }
    }
}

__aicore__ inline void asc_sync_intra_wait(pipe_t pipe, uint64_t sync_id)
{
    if (asc_is_compatible_to_3510()) {
        asc_sync_compatible_intra_wait(pipe, static_cast<uint16_t>(sync_id));
        return;
    }
    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_S) {
            wait_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_M) {
            wait_intra_block(pipe_t::PIPE_M, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            wait_intra_block(pipe_t::PIPE_MTE1, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            wait_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_FIX) {
            wait_intra_block(pipe_t::PIPE_FIX, sync_id);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_S) {
            wait_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            wait_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            wait_intra_block(pipe_t::PIPE_MTE3, sync_id);
        } else if (pipe == pipe_t::PIPE_V) {
            wait_intra_block(pipe_t::PIPE_V, sync_id);
        }
    }
}

__aicore__ inline void asc_sync_subblock_wait(pipe_t pipe, int64_t flag_id)
{
    if (asc_is_compatible_to_3510()) {
        asc_sync_compatible_subblock_wait(pipe, static_cast<uint16_t>(flag_id));
        return;
    }
    asc_sync_wait_flag_dev_impl(pipe, flag_id);
}

__aicore__ inline void asc_sync_block_wait(pipe_t pipe, int64_t flag_id)
{
    if (asc_is_compatible_to_3510()) {
        asc_sync_compatible_block_wait(pipe, static_cast<uint16_t>(flag_id));
        return;
    }
    asc_sync_wait_flag_dev_impl(pipe, flag_id);
}

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif
