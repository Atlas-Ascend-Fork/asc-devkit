/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_types.h"
#include "hccl_ccu_res.h"
#include "ccu/ccu_api/ccu_launch.h"
#include "ccu_dynamic_res_stub.h"
#include "stub/ccu_launch_test_stub.h"
#include <vector>
#include <string>

// 与 cc/st 侧同因（CI run#8502）：本 TU 是 ccu_dynamic_res_stub.h 唯一包含者，
// __attribute__((used)) 锚函数强制发射 inline 函数 ResetCcuDynResStub 的外部符号，
// 供 test_ccu_mc2.cpp（仅声明、不包含该头，避免 run#8503 的 multiple definition）链接。
namespace mc2_ops_hccl {
__attribute__((used)) void EmitAnchorResetCcuDynResStub() { ResetCcuDynResStub(); }
} // namespace mc2_ops_hccl

namespace asc {
namespace ccu_rep {

extern "C" CcuResult HcommCcuGetMemToken(uint64_t srcVa, uint64_t size, uint64_t* tokenInfo)
{
    // 返回基于buffer地址的动态token，匹配测试预期
    if (tokenInfo == nullptr) {
        return CCU_E_PTR;
    }
    *tokenInfo = (srcVa != 0 && size != 0) ? (srcVa + 0x1234) : 0;
    return CCU_SUCCESS;
}

} // namespace ccu_rep
} // namespace asc

namespace mc2_ops_hccl {
size_t g_stubFailMallocSize = 0U;
bool g_stubAsccommCcuKernelLaunchFail = false;
uint32_t g_stubAsccommCcuKernelLaunchCallCount = 0U;
std::vector<std::vector<uint64_t>> g_stubAsccommCcuKernelLaunchArgs;
} // namespace mc2_ops_hccl

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void* __real_malloc(size_t size);

void* __wrap_malloc(size_t size)
{
    if (mc2_ops_hccl::g_stubFailMallocSize != 0U && size == mc2_ops_hccl::g_stubFailMallocSize) {
        mc2_ops_hccl::g_stubFailMallocSize = 0U;
        return nullptr;
    }
    return __real_malloc(size);
}

HcclResult HcclCommQueryCcuIns(HcclComm comm, CcuInsHandle* insHandles, uint32_t* insNum) { return HCCL_SUCCESS; }

// asc-comm 数据面注册链桩（ccu UT 桩世界无 sim RegisterManager/capture registry——那是
// st/algorithm 系的编译器桩世界；本目标用例只断言注册链被走到与 launch 计数，退化为计数成功桩）
static uint32_t g_asccommRegisterStartCount = 0U;
static uint32_t g_asccommRegisterCount = 0U;
static uint32_t g_asccommRegisterEndCount = 0U;
extern ccu_result asccomm_ccu_kernel_register_start(CcuInsHandle ins_handle)
{
    (void)ins_handle;
    ++g_asccommRegisterStartCount;
    return ccu_result::CCU_SUCCESS;
}
extern ccu_result asccomm_ccu_kernel_register(
    CcuInsHandle ins_handle, uint32_t die_id, const char* kernel_func_name, const void* kernel_func,
    const void** kernel_args, uint32_t arg_num, ccu_kernel_handle* kernel_handle)
{
    (void)ins_handle;
    (void)die_id;
    (void)kernel_func_name;
    (void)kernel_func;
    (void)kernel_args;
    (void)arg_num;
    if (kernel_handle == nullptr) {
        return ccu_result::CCU_E_PTR;
    }
    ++g_asccommRegisterCount;
    *kernel_handle = static_cast<ccu_kernel_handle>(g_asccommRegisterCount);
    return ccu_result::CCU_SUCCESS;
}
extern ccu_result asccomm_ccu_kernel_register_end(CcuInsHandle ins_handle)
{
    (void)ins_handle;
    ++g_asccommRegisterEndCount;
    return ccu_result::CCU_SUCCESS;
}
extern ccu_result asccomm_ccu_kernel_launch(
    ccu_launch_stream stream, ccu_kernel_handle kernel_handle, const void* task_args, uint32_t arg_num)
{
    auto& state = mc2_ops_hccl::GetCcuLaunchTestStubState();
    state.asccommStreams.push_back(reinterpret_cast<aclrtStream>(stream));
    state.kernelHandles.push_back(kernel_handle);
    (void)stream;
    (void)kernel_handle;
    (void)task_args;
    (void)arg_num;
    ++mc2_ops_hccl::g_stubAsccommCcuKernelLaunchCallCount;
    const auto* args = static_cast<const uint64_t*>(task_args);
    mc2_ops_hccl::g_stubAsccommCcuKernelLaunchArgs.emplace_back(args, args + arg_num);
    if (mc2_ops_hccl::g_stubAsccommCcuKernelLaunchFail) {
        return ccu_result::CCU_E_INTERNAL;
    }
    return ccu_result::CCU_SUCCESS;
}
#ifdef __cplusplus
}
#endif // __cplusplus
