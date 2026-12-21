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
// Host-side Matmul registrations share the TSCM synchronization budget.
inline int32_t g_matmulCount = 0;
namespace AscendC {
using ::fp8_e6m2_t;
}

namespace llt {
inline thread_local uint64_t ipcReg[8]{};
inline thread_local uint64_t ipcScb[16]{};
} // namespace llt

#define ASC_LLT_IPC_ACCESSOR(name, array, index)                             \
    inline uint64_t get_ipc_##name##_##index() { return llt::array[index]; } \
    inline void set_ipc_##name##_##index(uint64_t value) { llt::array[index] = value; }

ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 0)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 1)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 2)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 3)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 4)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 5)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 6)
ASC_LLT_IPC_ACCESSOR(reg, ipcReg, 7)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 0)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 1)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 2)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 3)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 4)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 5)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 6)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 7)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 8)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 9)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 10)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 11)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 12)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 13)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 14)
ASC_LLT_IPC_ACCESSOR(scb, ipcScb, 15)

#undef ASC_LLT_IPC_ACCESSOR

// Use the host block as the physical core unless a test mocks the mapping.
inline int64_t get_only_coreid() { return block_idx; }
// KFC notifications use signed decrements and unsigned increments on shared counters.
inline uint32_t atomicAdd(uint32_t* address, uint32_t value)
{
    return __atomic_fetch_add(address, value, __ATOMIC_SEQ_CST);
}
inline int32_t atomicAdd(int32_t* address, int32_t value)
{
    return __atomic_fetch_add(address, value, __ATOMIC_SEQ_CST);
}
inline int64_t get_acsqid() { return 0; }
#if defined(ASCEND_OP_COMPATIBILITY_MODE) && ASCEND_OP_COMPATIBILITY_MODE == 1
inline uint64_t __get_mix_vector_num() { return 2; }
#endif
inline uint64_t get_arch_ver() { return uint64_t{9201} << 32; }
inline void __prefetch_stop() { llt::Record("__prefetch_stop"); }
inline void __wait_ast_scb(uint8_t index, uint16_t value, pipe_t)
{
    llt::Record("__wait_ast_scb");
    if (index >= 16 || llt::ipcScb[index] != value) {
        AscendC::KernelRaise::GetInstance().Raise(SIGABRT);
    }
}

__attribute__((noinline)) inline void copy_ubuf_to_gm_align_v2(
    void* dst, void* src, uint8_t, uint32_t count, uint32_t bytes, bool, bool, uint8_t, uint8_t, uint64_t dstPitch,
    uint32_t srcPitch, bool)
{
    llt::CopyRows(dst, src, count, bytes, srcPitch, dstPitch);
}

#define ASC_LLT_TRACE_9201(name) \
    template <class... Args>     \
    inline void name(Args&&...)  \
    {                            \
        llt::Record(#name);      \
    }

ASC_LLT_TRACE_9201(mad)
ASC_LLT_TRACE_9201(mad_bf16s4)
ASC_LLT_TRACE_9201(mad_f16s4)
ASC_LLT_TRACE_9201(vcgaddv2)
ASC_LLT_TRACE_9201(vcgmaxv2)
ASC_LLT_TRACE_9201(vcgminv2)
ASC_LLT_TRACE_9201(vcvt_bf162e8m0)
ASC_LLT_TRACE_9201(vcvt_e8m02bf16)
ASC_LLT_TRACE_9201(vfma)
ASC_LLT_TRACE_9201(vfms)
ASC_LLT_TRACE_9201(vfnma)
ASC_LLT_TRACE_9201(vfnms)
ASC_LLT_TRACE_9201(vpackv2)
ASC_LLT_TRACE_9201(vselrv2)
ASC_LLT_TRACE_9201(nddma_out_to_ub_b8)
ASC_LLT_TRACE_9201(nddma_out_to_ub_b16)
ASC_LLT_TRACE_9201(nddma_out_to_ub_b32)
ASC_LLT_TRACE_9201(vshl)
ASC_LLT_TRACE_9201(vshr)
ASC_LLT_TRACE_9201(pdintlvv2_b16)
ASC_LLT_TRACE_9201(pdintlvv2_b32)
ASC_LLT_TRACE_9201(pdintlvv2_b8)
ASC_LLT_TRACE_9201(pintlvv2_b16)
ASC_LLT_TRACE_9201(pintlvv2_b32)
ASC_LLT_TRACE_9201(pintlvv2_b8)
ASC_LLT_TRACE_9201(vcvt_bf162e6m2)
ASC_LLT_TRACE_9201(vcvt_e6m22bf16)
ASC_LLT_TRACE_9201(vcvt_rcpe6m22bf16)
ASC_LLT_TRACE_9201(vdintlvv2)
ASC_LLT_TRACE_9201(vintlvv2)
ASC_LLT_TRACE_9201(vmsub)
ASC_LLT_TRACE_9201(vnmadd)
ASC_LLT_TRACE_9201(vnmsub)
#undef ASC_LLT_TRACE_9201
