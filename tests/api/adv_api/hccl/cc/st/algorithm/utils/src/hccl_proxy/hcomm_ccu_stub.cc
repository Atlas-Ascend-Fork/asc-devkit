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
#include "ccu_kernel_proxy.h"
#include "ccu/ccu_api/ccu_launch.h"
#include "ccu_dynamic_res_stub.h"
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <functional>

extern "C" CcuResult HcommCcuGetMemToken(uint64_t srcVa, uint64_t size, uint64_t* tokenInfo)
{
    if (tokenInfo == nullptr) {
        return CCU_E_PTR;
    }
    *tokenInfo = (srcVa != 0U && size != 0U) ? (srcVa + 0x1234U) : 0U;
    return CCU_SUCCESS;
}

// 未被 odr-use 的 inline 函数不保证发射符号（CI 链接失败），用 __attribute__((used)) 锚函数强制发射。
namespace mc2_ops_hccl {
__attribute__((used)) void EmitAnchorResetCcuDynResStub() { ResetCcuDynResStub(); }
} // namespace mc2_ops_hccl

struct CaptureEntry {
    HcclSim::CcuSt::RegisterManager::KernelFunction capture;
    HcclSim::CcuSt::ArgConverter convert;
    HcclSim::CcuSt::ArgDeleter deleter;
};

// 同名 kernel 允许多个 adapter 注册（如 CcuKernelKfcServer 由 AllGather 与 AR Sequence 两家
// capture 共享）。注册期逐条尝试 convert，首个返回非空的条目获本轮注册权；convert 按自身
// kernelArg 形态判收/退（返回 nullptr），路由与静态初始化顺序无关。
static std::map<std::string, std::vector<CaptureEntry>>& GetCaptureRegistry()
{
    static std::map<std::string, std::vector<CaptureEntry>> registry;
    return registry;
}

void HcclSim::CcuSt::RegisterCaptureFunction(
    const std::string& name, const RegisterManager::KernelFunction& capture, const ArgConverter& convert,
    const ArgDeleter& deleter)
{
    CaptureEntry entry;
    entry.capture = capture;
    entry.convert = convert;
    entry.deleter = deleter;
    GetCaptureRegistry()[name].push_back(entry);
}

static bool ClaimCaptureEntry(
    const std::string& kernelFuncName, const void** kernelArgs, uint32_t argNum, void*& stArg, CaptureEntry*& matched)
{
    auto& registry = GetCaptureRegistry();
    auto it = registry.find(kernelFuncName);
    if (it == registry.end() || it->second.empty()) {
        return false;
    }
    stArg = nullptr;
    for (auto& entry : it->second) {
        stArg = entry.convert(kernelArgs[0], argNum);
        if (stArg != nullptr) {
            matched = &entry;
            break;
        }
    }
    return matched != nullptr;
}

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

static uint32_t g_ccuKernelRegisterCount = 0;

void ResetCcuKernelRegisterCount() { g_ccuKernelRegisterCount = 0; }

uint32_t GetCcuKernelRegisterCount() { return g_ccuKernelRegisterCount; }

CcuKernelHandle RecordCcuKernelRegistrationForTest()
{
    ++g_ccuKernelRegisterCount;
    return g_ccuKernelRegisterCount;
}

extern ccu_result asccomm_ccu_kernel_register_start(CcuInsHandle ins_handle)
{
    HcclSim::CcuSt::Result r = HcclSim::CcuSt::RegisterManager::Global().RegisterStart(
        reinterpret_cast<HcclSim::CcuSt::InstanceHandle>(ins_handle));
    return r == HcclSim::CcuSt::Result::SUCCESS ? ccu_result::CCU_SUCCESS : ccu_result::CCU_E_INTERNAL;
}
extern ccu_result asccomm_ccu_kernel_register(
    CcuInsHandle ins_handle, uint32_t die_id, const char* kernel_func_name, const void* kernel_func,
    const void** kernel_args, uint32_t arg_num, ccu_kernel_handle* kernel_handle)
{
    (void)die_id;
    (void)kernel_func;
    if (kernel_handle == nullptr) {
        return ccu_result::CCU_E_PTR;
    }
    if (arg_num != 0U && kernel_args == nullptr) {
        return ccu_result::CCU_E_PTR;
    }
    void* stArg = nullptr;
    CaptureEntry* matched = nullptr;
    if (!ClaimCaptureEntry(kernel_func_name, kernel_args, arg_num, stArg, matched)) {
        *kernel_handle = RecordCcuKernelRegistrationForTest();
        return ccu_result::CCU_SUCCESS;
    }
    HcclSim::CcuSt::KernelHandle handle = 0;
    HcclSim::CcuSt::Result result = HcclSim::CcuSt::RegisterManager::Global().Register(
        reinterpret_cast<HcclSim::CcuSt::InstanceHandle>(ins_handle), kernel_func_name, matched->capture, stArg,
        handle);
    if (matched->deleter) {
        matched->deleter(stArg);
    }
    if (result != HcclSim::CcuSt::Result::SUCCESS) {
        return ccu_result::CCU_E_INTERNAL;
    }
    *kernel_handle = static_cast<ccu_kernel_handle>(handle);
    return ccu_result::CCU_SUCCESS;
}
extern ccu_result asccomm_ccu_kernel_register_end(CcuInsHandle ins_handle)
{
    HcclSim::CcuSt::Result r = HcclSim::CcuSt::RegisterManager::Global().RegisterEnd(
        reinterpret_cast<HcclSim::CcuSt::InstanceHandle>(ins_handle));
    return r == HcclSim::CcuSt::Result::SUCCESS ? ccu_result::CCU_SUCCESS : ccu_result::CCU_E_INTERNAL;
}
// query 桩的版本兼容：asc-devkit 引用的 asc-comm tag（FetchContent 3dd6e71d）尚未包含
// asccomm_ccu_res_desc 与 query 接口（该接口随 asc-comm 查询 PR 进入更新的 tag，本地源码树已含）。
// 两种环境都要能编：tag 版头无该类型 → 本地前向声明一个等大小 POD；新版头已声明该类型与
// 函数原型 → 桩定义必须用真类型签名（C++ 视同名不同参为重载冲突，不能写 void* 版）。
// 按真接口的参数布局（CcuInsHandle/uint32_t/指针均 ABI 等宽），用宏统一两版签名。
#ifndef ASCCOMM_CCU_RES_DESC_TYPE_COUNT
#define ASCCOMM_CCU_RES_DESC_TYPE_COUNT 7U
typedef struct asccomm_ccu_res_desc_tag_stub {
    unsigned int dieId;
    unsigned int resNum[ASCCOMM_CCU_RES_DESC_TYPE_COUNT];
} asccomm_ccu_res_desc;
#endif
extern ccu_result asccomm_ccu_kernel_query_res_req(
    CcuInsHandle ins_handle, uint32_t die_id, const void* kernel_func, const void** kernel_args, uint32_t arg_num,
    asccomm_ccu_res_desc* res_desc)
{
    (void)ins_handle;
    (void)die_id;
    (void)kernel_func;
    (void)kernel_args;
    (void)arg_num;
    if (res_desc != nullptr) {
        *res_desc = asccomm_ccu_res_desc{};
    }
    return ccu_result::CCU_SUCCESS;
}
extern ccu_result asccomm_ccu_kernel_launch(
    ccu_launch_stream stream, ccu_kernel_handle kernel_handle, const void* task_args, uint32_t arg_num)
{
    (void)stream;
    (void)kernel_handle;
    (void)task_args;
    (void)arg_num;
    return ccu_result::CCU_SUCCESS;
}

#ifdef __cplusplus
}
#endif // __cplusplus
