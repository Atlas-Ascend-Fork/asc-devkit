/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/* !
 * \file inter_core_sync.h
 * \brief asc_sync_*核间同步样例的设备侧实现。
 */
#ifndef ASC_DEVKIT_C_API_INTER_CORE_SYNC_H
#define ASC_DEVKIT_C_API_INTER_CORE_SYNC_H

#include <cstdint>

#include "c_api/asc_simd.h"

namespace inter_core_sync {

// 矩阵乘的M、N、K维度，以及参与计算的逻辑block数。
constexpr uint32_t M = 32;
constexpr uint32_t N = 64;
constexpr uint32_t K = 32;
constexpr uint32_t NUM_BLOCKS = 8;
constexpr uint32_t FUSED_NUM_BLOCKS = SCENARIO_NUM == 3 ? 1 : NUM_BLOCKS;
constexpr uint32_t AIC_K = K / FUSED_NUM_BLOCKS;
// 每个分形沿K方向包含16个元素；向上取整，保证不足一个分形的K分块仍有完整存储空间。
constexpr uint32_t AIC_K_FRACTALS = (AIC_K + 15U) / 16U;
// 每个block负责的A、B矩阵长度，以及每个AIV负责的C矩阵长度。
constexpr uint32_t A_BLOCKS_LENGTH = M * AIC_K;
constexpr uint32_t B_BLOCKS_LENGTH = AIC_K * N;
// 完整C矩阵沿M方向均分给每个AI Core的两个AIV，每个AIV处理M/(block数*2)行、每行N个元素。
constexpr uint32_t C_AIV_BLOCKS_LENGTH = M / (FUSED_NUM_BLOCKS * 2) * N;
// L1和L0空间大小，单位为元素个数。
constexpr uint32_t A1_SIZE = 2 * AIC_K_FRACTALS * 256;
constexpr uint32_t B1_SIZE = AIC_K_FRACTALS * 4 * 256;
constexpr uint32_t C0_SIZE = 2 * 4 * 256;
constexpr uint32_t VECTOR_LENGTH = 32;
constexpr float LEAKY_ALPHA = 0.001F;

constexpr uint16_t SYNC_AIC_FLAG = 11;
// 模式0：AIC全核同步使用的flagId。
// 模式2：AIC等待AIV转换完成、AIV等待AIC矩阵计算完成的flagId。
constexpr uint16_t SYNC_AIV_AIC_FLAG = 12;
constexpr uint16_t SYNC_AIC_AIV_FLAG = 13;
// 模式4：AIC和AIV之间用于输入转换、输出就绪通知的flagId。
constexpr uint16_t SYNC_MODE4_INPUT_FLAG = 14;
constexpr uint16_t SYNC_MODE4_OUTPUT_FLAG = 15;
// 模式4中，AIV1的flagId映射到AIC时需要加16。
constexpr uint16_t SYNC_MODE4_AIV1_OFFSET = 16;

// 矢量整寄存器加载只能读取已分配且初始化的UB字节。
constexpr uint32_t VECTOR_BYTES = 256;
constexpr uint32_t VECTOR_FLOAT_ELEMENTS = VECTOR_BYTES / sizeof(float);

__simd_vf__ inline void initialize_ub_bytes(__ubuf__ uint8_t* data, uint32_t count)
{
    const uint32_t width = asc_get_vf_len();
    vector_uint8_t zero;
    asc_duplicate_scalar(zero, static_cast<uint8_t>(0));
    for (uint32_t offset = 0; offset < count; offset += width) {
        uint32_t remaining = count - offset;
        vector_bool mask = asc_update_mask_b8(remaining);
        asc_storealign(data + offset, zero, mask);
    }
}

__simd_vf__ inline void convert_u8_to_half(
    __ubuf__ half* dst, __ubuf__ uint8_t* src, uint32_t count, uint16_t repeat_time)
{
    constexpr uint32_t INPUTS_PER_REPEAT = 256;
    uint32_t remaining = count;
    for (uint16_t repeat = 0; repeat < repeat_time; ++repeat) {
        const uint32_t src_offset = repeat * INPUTS_PER_REPEAT;
        const uint32_t dst_offset = repeat * INPUTS_PER_REPEAT;
        const uint32_t output_count = remaining < INPUTS_PER_REPEAT ? remaining : INPUTS_PER_REPEAT;
        uint32_t mask_count = output_count;
        vector_bool mask = asc_update_mask_b8(mask_count);
        vector_uint8_t src_reg;
        vector_half even_reg;
        vector_half odd_reg;
        asc_loadalign(src_reg, src + src_offset);
        asc_uint82half(even_reg, src_reg, mask, ASC_POSITION_EVEN);
        asc_uint82half(odd_reg, src_reg, mask, ASC_POSITION_ODD);
        asc_storealign_intlv(dst + dst_offset, even_reg, odd_reg);
        remaining -= output_count;
    }
}

__simd_vf__ inline void scale_float(__ubuf__ float* data, uint32_t count, float scale)
{
    // 矢量长度以字节为单位，除以sizeof(float)得到每轮元素数，再向上取整计算轮数。
    const uint16_t one_rep_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(float));
    const uint16_t repeat_time = static_cast<uint16_t>((count + one_rep_size - 1U) / one_rep_size);
    uint32_t remaining = count;
    for (uint16_t repeat = 0; repeat < repeat_time; ++repeat) {
        const uint32_t offset = repeat * one_rep_size;
        vector_bool mask = asc_update_mask_b32(remaining);
        vector_float reg;
        asc_loadalign(reg, data + offset);
        asc_mul_scalar(reg, reg, scale, mask);
        asc_storealign(data + offset, reg, mask);
    }
}

__simd_vf__ inline void leakyrelu_float(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
{
    // 每轮处理一个矢量寄存器的float元素，向上取整覆盖尾部，尾轮由掩码控制有效元素。
    const uint16_t one_rep_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(float));
    const uint16_t repeat_time = static_cast<uint16_t>((count + one_rep_size - 1U) / one_rep_size);
    uint32_t remaining = count;
    for (uint16_t repeat = 0; repeat < repeat_time; ++repeat) {
        const uint32_t offset = repeat * one_rep_size;
        vector_bool mask = asc_update_mask_b32(remaining);
        vector_float src_reg;
        vector_float dst_reg;
        asc_loadalign(src_reg, src + offset);
        asc_leakyrelu(dst_reg, src_reg, LEAKY_ALPHA, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}

// 输入缓冲区保留完整向量宽度的初始化，避免掩码外字节未初始化。
__aicore__ inline void AccumulateVector(
    __gm__ uint8_t* a, __gm__ uint8_t* b, __ubuf__ float* input_local, uint32_t aiv_index)
{
    asc_vf_call<initialize_ub_bytes>(reinterpret_cast<__ubuf__ uint8_t*>(input_local), VECTOR_BYTES);
    asc_sync_notify(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_sync_wait(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_copy_gm2ub_align(input_local, reinterpret_cast<__gm__ float*>(a), VECTOR_LENGTH * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_vf_call<scale_float>(input_local, VECTOR_LENGTH, static_cast<float>(aiv_index));
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_set_atomic_add_float();
    asc_copy_ub2gm_align(reinterpret_cast<__gm__ float*>(b), input_local, VECTOR_LENGTH * sizeof(float));
    asc_disable_dma_atomic();
}

__aicore__ inline void ReadBackVector(__gm__ uint8_t* b, __ubuf__ float* result_local)
{
    asc_copy_gm2ub_align(result_local, reinterpret_cast<__gm__ float*>(b), VECTOR_LENGTH * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID1);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID1);
    asc_copy_ub2gm_align(reinterpret_cast<__gm__ float*>(b), result_local, VECTOR_LENGTH * sizeof(float));
}

__aicore__ inline void ProcessMode0(__gm__ uint8_t* a, __gm__ uint8_t* b)
{
    const uint32_t aiv_index = static_cast<uint32_t>(block_idx) * 2U + asc_get_sub_block_id();
    // 两个数组同时存活，输入搬入和最终结果回读使用互不重叠的UB区域。
    __ubuf__ float input_local[VECTOR_FLOAT_ELEMENTS];
    __ubuf__ float result_local[VECTOR_FLOAT_ELEMENTS];
    AccumulateVector(a, b, input_local, aiv_index);
    asc_sync_inter_arrive(PIPE_MTE3, 0);
    asc_sync_inter_wait(PIPE_MTE2, 0);
    if (aiv_index == 0U) {
        ReadBackVector(b, result_local);
    }
    // 本函数拥有局部缓冲区，返回前等待所有流水完成，保证缓冲区生命周期。
    asc_sync_pipe(PIPE_ALL);
}

__aicore__ inline void ProcessMode1(__gm__ uint8_t* a, __gm__ uint8_t* b)
{
    const uint32_t aiv_index = static_cast<uint32_t>(block_idx) * 2U + asc_get_sub_block_id();
    if (aiv_index != 2U && aiv_index != 3U) {
        return;
    }
    __ubuf__ float input_local[VECTOR_FLOAT_ELEMENTS];
    __ubuf__ float result_local[VECTOR_FLOAT_ELEMENTS];
    AccumulateVector(a, b, input_local, aiv_index);
    asc_sync_subblock_arrive(PIPE_MTE3, 0);
    asc_sync_subblock_wait(PIPE_MTE2, 0);
    if (aiv_index == 2U) {
        ReadBackVector(b, result_local);
    }
    asc_sync_pipe(PIPE_ALL);
}

// 仅封装本核的数据转换；核间通知和等待由各模式的Process函数负责。
__aicore__ inline void ConvertInput(
    __gm__ uint8_t* input_gm, __gm__ half* output_gm, uint32_t element_count, __ubuf__ uint8_t* input_local,
    __ubuf__ half* cast_local)
{
    // 整寄存器加载会读取256字节，先初始化尾部填充，避免读取未初始化的数据。
    asc_vf_call<initialize_ub_bytes>(input_local, B_BLOCKS_LENGTH);
    asc_sync_notify(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_sync_wait(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_copy_gm2ub_align(input_local, input_gm, element_count * sizeof(uint8_t));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    // uint8_t每次加载256个元素，转换次数为ceil(element_count/256)，向上取整覆盖尾块。
    // 每轮分别转换偶数、奇数位置，再交织存储为连续的half元素。
    const uint16_t repeat_time = static_cast<uint16_t>((element_count + 255U) / 256U);
    asc_vf_call<convert_u8_to_half>(cast_local, input_local, element_count, repeat_time);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output_gm, cast_local, element_count * sizeof(half));
}

__aicore__ inline void PostProcess(__gm__ float* c, __ubuf__ float* result_local, uint32_t result_offset)
{
    asc_copy_gm2ub_align(result_local, c + result_offset, C_AIV_BLOCKS_LENGTH * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID1);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID1);
    asc_vf_call<leakyrelu_float>(result_local, result_local, C_AIV_BLOCKS_LENGTH);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID1);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID1);
    asc_copy_ub2gm_align(c + result_offset, result_local, C_AIV_BLOCKS_LENGTH * sizeof(float));
}

__aicore__ inline void ProcessMode2AIV(
    __gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ half* a_half, __gm__ half* b_half, __gm__ float* c)
{
    __ubuf__ uint8_t input_local[B_BLOCKS_LENGTH];
    __ubuf__ half cast_local[B_BLOCKS_LENGTH];
    __ubuf__ float result_local[C_AIV_BLOCKS_LENGTH];
    const uint32_t block = static_cast<uint32_t>(block_idx);
    if (asc_get_sub_block_id() == 0U) {
        ConvertInput(
            a + block * A_BLOCKS_LENGTH, a_half + block * A_BLOCKS_LENGTH, A_BLOCKS_LENGTH, input_local, cast_local);
    } else {
        ConvertInput(
            b + block * B_BLOCKS_LENGTH, b_half + block * B_BLOCKS_LENGTH, B_BLOCKS_LENGTH, input_local, cast_local);
    }
    asc_sync_block_arrive(PIPE_MTE3, SYNC_AIV_AIC_FLAG);
    asc_sync_block_wait(PIPE_MTE2, SYNC_AIC_AIV_FLAG);
    // Mix(1,2)中block_idx是组合索引，全局AIV索引为block_idx*2+组合内AIV索引。
    const uint32_t aiv_index = static_cast<uint32_t>(block_idx) * 2U + asc_get_sub_block_id();
    // 每个AIV偏移一个C分块长度，确保各AIV写回互不重叠的行区间。
    PostProcess(c, result_local, aiv_index * C_AIV_BLOCKS_LENGTH);
    asc_sync_pipe(PIPE_ALL);
}

__aicore__ inline void ProcessMode4AIV(
    __gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ half* a_half, __gm__ half* b_half, __gm__ float* c)
{
    __ubuf__ uint8_t input_local[B_BLOCKS_LENGTH];
    __ubuf__ half cast_local[B_BLOCKS_LENGTH];
    __ubuf__ float result_local[C_AIV_BLOCKS_LENGTH];
    const uint32_t block = static_cast<uint32_t>(block_idx);
    if (asc_get_sub_block_id() == 0U) {
        ConvertInput(
            a + block * A_BLOCKS_LENGTH, a_half + block * A_BLOCKS_LENGTH, A_BLOCKS_LENGTH, input_local, cast_local);
    } else {
        ConvertInput(
            b + block * B_BLOCKS_LENGTH, b_half + block * B_BLOCKS_LENGTH, B_BLOCKS_LENGTH, input_local, cast_local);
    }
    asc_sync_intra_arrive(PIPE_MTE3, SYNC_MODE4_INPUT_FLAG);
    asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_OUTPUT_FLAG);
    // 模式4只有一个AI Core，AIV0和AIV1分别处理C矩阵的前半行和后半行。
    PostProcess(c, result_local, asc_get_sub_block_id() * C_AIV_BLOCKS_LENGTH);
    asc_sync_pipe(PIPE_ALL);
}

__aicore__ inline void ComputeMatrices(__gm__ half* a_half, __gm__ half* b_half, __cc__ float* c_local)
{
    const uint32_t block = static_cast<uint32_t>(block_idx);
    __gm__ half* a_block = a_half + block * A_BLOCKS_LENGTH;
    __gm__ half* b_block = b_half + block * B_BLOCKS_LENGTH;
    __cbuf__ half a1_local[A1_SIZE];
    __cbuf__ half b1_local[B1_SIZE];
    __ca__ half a2_local[A1_SIZE];
    __cb__ half b2_local[B1_SIZE];
    // AIC将A、B矩阵从GM搬入L1，再分别搬入L0A和L0B供矩阵乘使用。
    // A矩阵为32行，NZ布局每行16个half占32字节，相邻Z分形的步长为32个32字节单元。
    asc_set_gm2l1_nz_para(1, 1, 32, 0);
    asc_copy_gm2l1_nd2nz(
        a1_local, a_block, AIC_K * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, AIC_K, 0, false);
    // B矩阵行数AIC_K对齐到16，Z分形步长为AIC_K_FRACTALS*16个32字节单元。
    asc_set_gm2l1_nz_para(1, 1, AIC_K_FRACTALS * 16, 0);
    asc_copy_gm2l1_nd2nz(
        b1_local, b_block, N * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, AIC_K, N, 0, false);
    // 等待GM到L1的数据搬运完成后，再启动L1到L0的数据搬运。
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_copy_l12l0a(a2_local, a1_local, 0, 0, 2, AIC_K_FRACTALS, 2, 2);
    asc_copy_l12l0b_transpose(b2_local, b1_local, 0, 0, AIC_K_FRACTALS, 4, AIC_K_FRACTALS, 4);
    // 等待A、B矩阵进入L0后再执行矩阵乘。
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_mmad(c_local, a2_local, b2_local, M, AIC_K, N, asc_unit_flag_mode::DISABLE, false, false, true);
    // 矩阵乘完成后，等待结果写入L0C再搬出。
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_set_l0c_copy_nz_para(1, 0, 0);
    // M到FIX的等待已保证矩阵乘完成，L1/L0A/L0B缓冲区此时可结束生命周期。
}

__aicore__ inline void CopyMatrixResult(__gm__ float* c, __cc__ float* c_local)
{
    // 搬出M行N列并开启NZ到ND转换；GM行步长为N个元素。
    // L0C相邻Z分形跨M行，每行16个float占64字节，源步长为M个64字节单元。
    asc_copy_l0c2gm(
        c, c_local, N, M, N, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, asc_unit_flag_mode::DISABLE,
        QuantMode_t::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
}

__aicore__ inline void ProcessMode2AIC(__gm__ half* a_half, __gm__ half* b_half, __gm__ float* c)
{
    __cc__ float c_local[C0_SIZE];
    asc_sync_block_wait(PIPE_MTE2, SYNC_AIV_AIC_FLAG);
    ComputeMatrices(a_half, b_half, c_local);
    asc_set_atomic_add_float();
    CopyMatrixResult(c, c_local);
    asc_disable_dma_atomic();
    // 模式0在FIX流水上汇合全部AIC，再通过模式2通知各自的AIV。
    asc_sync_inter_arrive(PIPE_FIX, SYNC_AIC_FLAG);
    asc_sync_inter_wait(PIPE_FIX, SYNC_AIC_FLAG);
    asc_sync_block_arrive(PIPE_FIX, SYNC_AIC_AIV_FLAG);
    asc_sync_pipe(PIPE_ALL);
}

__aicore__ inline void ProcessMode4AIC(__gm__ half* a_half, __gm__ half* b_half, __gm__ float* c)
{
    __cc__ float c_local[C0_SIZE];
    asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_INPUT_FLAG);
    asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_INPUT_FLAG + SYNC_MODE4_AIV1_OFFSET);
    ComputeMatrices(a_half, b_half, c_local);
    CopyMatrixResult(c, c_local);
    asc_sync_intra_arrive(PIPE_FIX, SYNC_MODE4_OUTPUT_FLAG);
    asc_sync_intra_arrive(PIPE_FIX, SYNC_MODE4_OUTPUT_FLAG + SYNC_MODE4_AIV1_OFFSET);
    asc_sync_pipe(PIPE_ALL);
}

// 核间同步接口必须以Mix方式启动，纯Vector场景也保持Mix入口。
__global__ __mix__(1, 2) void inter_core_sync_custom(
    __gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ half* a_half, __gm__ half* b_half, __gm__ float* c)
{
    asc_init();
    if ASC_IS_AIV {
        if constexpr (SCENARIO_NUM == 0) {
            ProcessMode0(a, b);
        } else if constexpr (SCENARIO_NUM == 1) {
            ProcessMode1(a, b);
        } else if constexpr (SCENARIO_NUM == 2) {
            ProcessMode2AIV(a, b, a_half, b_half, c);
        } else {
            ProcessMode4AIV(a, b, a_half, b_half, c);
        }
    }
    if ASC_IS_AIC {
        if constexpr (SCENARIO_NUM == 2) {
            ProcessMode2AIC(a_half, b_half, c);
        } else if constexpr (SCENARIO_NUM == 3) {
            ProcessMode4AIC(a_half, b_half, c);
        }
    }
    asc_sync_pipe(PIPE_ALL);
}

} // namespace inter_core_sync

#endif // ASC_DEVKIT_C_API_INTER_CORE_SYNC_H
