/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCU_ST_FIXTURE_H
#define CCU_ST_FIXTURE_H

#include <gtest/gtest.h>
#include <functional>
#include "ccu_kernel_proxy.h"
#include "ccu_scenario.h"
#include "ccu_checker.h"
#include "ccu_dag_checker.h"
#include "ccu_runtime_checker.h"
#include "ccu_sim_world.h"
#include "sim_common.h"
#include "hccl_alloc_ctx_res.h"

extern "C" void SetTestLogLevel(uint32_t level);

namespace mc2_ops_hccl {
// ccu_dynamic_res_stub.h（经 hcomm_ccu_stub.cc 链入本目标）的桩态复位：清理 desc 句柄/
// assignedInsByComm 跨用例陈旧状态，消除并行注册的句柄碰撞与 comm 地址复用引入的 Reuse 分支。
void ResetCcuDynResStub();
} // namespace mc2_ops_hccl

namespace HcclSim {
namespace CcuSt {

class CcuStFixture : public ::testing::Test {
protected:
    void SetUp() override
    {
        RegisterManager::Global().Reset();
        mc2_ops_hccl::ResetCcuDynResStub();
    }

    void TearDown() override { RegisterManager::Global().Reset(); }

    void VerifyScenario(const CcuStScenario& scenario);

    void EnableLog(uint32_t level = 0) { SetTestLogLevel(level); }
    void DisableLog() { SetTestLogLevel(0x03); }

    // ===== 子类必须实现的虚函数 =====

    virtual ScenarioData BuildScenarioData(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles) = 0;

    virtual void PrepareOpParam(OpParam& opParam, uint32_t rankSize, const CcuStScenario& scenario) = 0;

public:
    static Mc2CcTilingInner BuildTiling(HcclCMDType opType, HcclDataType dataType, const std::string& algConfig);
    static uint32_t CountRanks(const TopoMeta& topoMeta);
    // 场景级附加校验：builder 构造 ScenarioData 时注册，两组 launch 与输出校验都通过后调用一次，随后清空
    using ExtraCheckFn = std::function<CheckResult(const ScenarioData&)>;
    static void SetExtraCheck(ExtraCheckFn check);
    // 每 rank 的全部注册 handle（双 mission 算法为 2 个：mission0/mission1）；VerifyScenario 期间填充，
    // 双 mission builder 经此取第二 mission 的 handle（形参 handles 仅含尾 handle）
    static const std::vector<std::vector<KernelHandle>>& LastHandleGroups();

protected:
    static void CleanupHostEnv(HcclComm& comm);
    KernelHandle RegisterKernelForRank(
        uint32_t rank, uint32_t rankSize, const CcuStScenario& scenario, const TopoMeta& topoMeta,
        const Mc2CcTilingInner& tiling);

private:
    static std::vector<std::vector<KernelHandle>> lastHandleGroups_;
    static ExtraCheckFn extraCheck_;
};

} // namespace CcuSt
} // namespace HcclSim

#endif // CCU_ST_FIXTURE_H
