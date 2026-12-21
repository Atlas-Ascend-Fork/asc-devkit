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
#include <cassert>
#include <cmath>
#include <iostream>

// Host declarations shared by syntax checks and kernel LLTs.
#define ASC_LLT_HEADER_CHECK
struct half {
    _Float16 value;
    half() = default;
    constexpr half(float f) : value(f) {}
    constexpr operator float() const { return value; }
    constexpr float ToFloat() const { return value; }
    half& operator++()
    {
        ++value;
        return *this;
    }
    half& operator--()
    {
        --value;
        return *this;
    }
    half operator++(int)
    {
        auto old = *this;
        ++*this;
        return old;
    }
    half operator--(int)
    {
        auto old = *this;
        --*this;
        return old;
    }
};
#include "stub_def.h"
#include "simt_round.h"

#define __BLOCK_LOCAL__ thread_local
#define __VEC_SCOPE__
#define __simd_vf__
extern int block_idx, block_num, sub_block_idx, g_taskRation;
enum class KernelMode { MIX_MODE, AIC_MODE, AIV_MODE };
extern KernelMode g_kernelMode;
#if __NPU_ARCH__ != 2201
enum pad_t { PAD_NONE };
using addr_cal_mode_t = Literal;
constexpr Literal dec = static_cast<Literal>(1);
#else
#include "stub_fun.h"
constexpr addr_cal_mode_t dec = static_cast<addr_cal_mode_t>(1);
#endif
enum class mem_t {};
enum class Bin {};
enum class CpuMode {};
enum class Dist {};
enum class DistVST {};
enum class HiloPart {};
enum class Order {};
enum class Part {};
enum class Part_T {};
enum class Pat {};
enum class Pos {};
enum class Post {};
enum class Spr {};
enum class StoreMode {};

void* GmAlloc(size_t);
void GmFree(void*);
void set_mask_count();
void trap();
int64_t get_rsvd_cnt();
template <class... Args>
vector_address VagCpuSim(size_t, Args...);
template <class... Args>
void sprsts(Args...);
template <class Event>
void hset_flag(pipe_t, pipe_t, Event, mem_t, bool);
template <class Event>
void hwait_flag(pipe_t, pipe_t, Event, mem_t, bool);
#define __global__
int64_t get_block_num();
int64_t get_pc();
void dsb(mem_dsb_t);
void mem_bar(Literal);
template <class Mode>
void get_buf(pipe_t, uint32_t, Mode);
template <class Mode>
void rls_buf(pipe_t, uint32_t, Mode);
vector_bool pset_b32(Literal);
vector_bool pset_b8(Literal);
vector_bool pset_b32(Pat);
vector_bool pset_b16(Pat);
template <class R, class M>
void vexp(R&, R&, M&, CpuMode);
template <class R, class M>
void vadd(R&, R&, R&, M&, CpuMode);
template <class R, class M>
void vmax(R&, R&, R&, M&, CpuMode);
template <class R, class M>
void vmin(R&, R&, R&, M&, CpuMode);
template <class R, class T, class M>
void vshl(R&, R&, T&, M&, CpuMode);
template <class R, class T, class M>
void vshr(R&, R&, T&, M&, CpuMode);
template <class R, class T, class M>
void vshls(R&, R&, T, M&, CpuMode);
template <class R, class T, class M>
void vshrs(R&, R&, T, M&, CpuMode);

#define __in_pipe__(pipe)
#define __out_pipe__(...)
#define __inout_pipe__(pipe)
#define __check_sync_alias__
#define __sync_noalias__
#define __no_simd_vf_fusion__
#define __disable_kernel_type_autoinfer__
namespace bfloat16 {
bfloat16_t Bf16T(fp4x2_e1m2_t);
bfloat16_t Bf16T(fp4x2_e2m1_t);
} // namespace bfloat16
struct float1 {
    float x;
};
struct int1 {
    int x;
};
struct long1 {
    long x;
};
bfloat16_t& operator+=(bfloat16_t&, float);
bfloat16_t& operator-=(bfloat16_t&, float);
namespace AscendC {
extern bool g_isVdeq;
extern uint64_t g_fixpipeNdNzParam;
} // namespace AscendC
vector_bool pset_b8(Pat);
void ldva(ub_addr8_t, uint64_t, bool);
int64_t get_acc_val();
void set_aipp_spr_9(uint64_t);
void set_mte2_src_para(uint64_t);
void set_pcie_rd_ctrl(uint64_t);
template <class... Args>
void AscendCBufAbsAddr(Args...);
template <class... Args>
void AscendCBufAlloc(Args...);
template <class... Args>
void AscendCBufDeque(Args...);
template <class... Args>
void AscendCBufEnque(Args...);
template <class... Args>
void AscendCBufFree(Args...);
template <class... Args>
void AscendCBufGet(Args...);
template <class... Args>
void AscendCBufInit(Args...);
template <class... Args>
void AscendCQueCreate(Args...);
template <class... Args>
void AscendCRecordPoolHierarchy(Args...);
template <class... Args>
void AscendCTBufPoolInit(Args...);
template <class... Args>
void AscendCTBufPoolResetCheck(Args...);
template <class... Args>
void AscendCUpdateTbufPoolStatus(Args...);
template <class... Args>
void copy_cbuf_to_ubuf(Args...);
template <class... Args>
void copy_ubuf_to_gm(Args...);
#ifndef ASC_LLT_REG_RUNTIME
template <class... Args>
void copy_ubuf_to_gm_align_v2(Args...);
#endif
#define __sync_alias__
int64_t get_block_idx();
void set_fix_clip_relu(uint64_t);
void set_mte2_qtable0(uint64_t);
void set_mte2_qtable1(uint64_t);
void set_pad_val_outtoub(uint64_t);
template <class... Args>
void copy_gm_to_cbuf_align_v2(Args...);
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz(Args...);
template <class... Args>
void load_gm_to_cbuf_2dv2(Args...);
template <class... Args>
void load_gm_to_cbuf_2dv2_s4(Args...);
template <class... Args>
void copy_gm_to_ubuf_align_v2(Args...);
template <class... Args>
void copy_ubuf_to_ubuf(Args...);
template <class... Args>
void wait_flag_dev(Args...);
