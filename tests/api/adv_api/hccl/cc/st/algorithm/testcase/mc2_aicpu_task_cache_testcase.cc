/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <array>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "alg_env_config.h"
#include "hcomm_primitives_dl.h"
#include "open_res_ctx_cache.h"
#include "task_cache/mc2_aicpu_task_cache.h"
#include "task_cache/mc2_aicpu_task_cache_runner.h"
#include "task_cache_test_stub.h"

namespace {
using namespace mc2_ops_hccl;

int32_t TaskCacheLookupStub(const char*, bool* isHit)
{
    auto& state = GetMc2TaskCacheTestStubState();
    ++state.lookupCalls;
    *isHit = state.lookupHit;
    return state.lookupRet;
}

int32_t TaskCacheStartStub(const char*, void**, uint64_t*, uint64_t)
{
    auto& state = GetMc2TaskCacheTestStubState();
    ++state.cacheStartCalls;
    return state.cacheStartRet;
}

int32_t TaskCacheEndStub(const char*)
{
    auto& state = GetMc2TaskCacheTestStubState();
    ++state.cacheEndCalls;
    return state.cacheEndRet;
}

int32_t TaskCacheExecuteStub(const char*, void**, uint64_t*, uint64_t)
{
    auto& state = GetMc2TaskCacheTestStubState();
    ++state.executeCalls;
    return state.executeRet;
}

int32_t TaskCacheClearStub(const char*)
{
    auto& state = GetMc2TaskCacheTestStubState();
    ++state.clearCalls;
    return state.clearRet;
}

// takeover 退役函数桩：记录每次传入的句柄，可注入若干次失败。
int32_t g_takeoverRetireCalls = 0;
int32_t g_takeoverRetireFailures = 0;
std::vector<ThreadHandle> g_takeoverRetireHandles;

int32_t TakeoverRetireStub(ThreadHandle* threads, uint32_t threadNum)
{
    ++g_takeoverRetireCalls;
    g_takeoverRetireHandles.assign(threads, threads + threadNum);
    if (g_takeoverRetireFailures > 0) {
        --g_takeoverRetireFailures;
        return 1; // 非 HCCL_SUCCESS，模拟 asc-comm 退役失败
    }
    return 0;
}

struct TaskCacheInputs {
    OpParam param{};
    AlgResourceCtxSerializable resCtx{};
    std::array<uint64_t, 8> sendCounts{};
    std::array<uint64_t, 8> recvCounts{};
    std::array<uint64_t, 8> sendDispls{};
    std::array<uint64_t, 8> recvDispls{};

    void RefreshAllToAllPointers()
    {
        param.all2AllVDataDes.sendCounts = sendCounts.data();
        param.all2AllVDataDes.recvCounts = recvCounts.data();
        param.all2AllVDataDes.sdispls = sendDispls.data();
        param.all2AllVDataDes.rdispls = recvDispls.data();
    }
};

TaskCacheInputs MakeTaskCacheInputs(HcclCMDType opType)
{
    TaskCacheInputs inputs;
    inputs.param.hcclComm = reinterpret_cast<void*>(0x1000U);
    inputs.param.inputPtr = reinterpret_cast<void*>(0x100000U);
    inputs.param.outputPtr = reinterpret_cast<void*>(0x100000000ULL);
    inputs.param.opMode = OpMode::OPBASE;
    // 缓存路径的合法引擎只剩 CCU（AICPU_TS 数据面不经过 hcomm 捕获钩子，见 plan bypass）。
    inputs.param.engine = CommEngine::COMM_ENGINE_CCU;
    inputs.param.opType = opType;
    inputs.param.DataDes.count = 871U;
    inputs.param.DataDes.dataType = HCCL_DATA_TYPE_FP32;
    inputs.param.DataDes.outputType = HCCL_DATA_TYPE_FP32;
    inputs.param.DataDes.strideCount = 6269244U;
    std::strncpy(inputs.param.algName, "InsTestExecutor", sizeof(inputs.param.algName) - 1U);
    std::strncpy(inputs.param.algTag, "mc2-task-cache-ut", sizeof(inputs.param.algTag) - 1U);
    std::strncpy(inputs.param.commName, "comm-ut", sizeof(inputs.param.commName) - 1U);

    inputs.resCtx.topoInfo.userRank = 0U;
    inputs.resCtx.topoInfo.userRankSize = 8U;
    inputs.resCtx.threads.push_back(static_cast<ThreadHandle>(1U));
    inputs.resCtx.cclMem.addr = reinterpret_cast<void*>(0x200000000ULL);
    inputs.resCtx.cclMem.size = 1024U * 1024U;
    ChannelInfo channel;
    channel.isValid = true;
    channel.remoteRank = 1U;
    channel.protocol = CommProtocol::COMM_PROTOCOL_UBC_CTP;
    channel.handle = static_cast<ChannelHandle>(2U);
    channel.remoteCclMem.addr = reinterpret_cast<void*>(0x300000000ULL);
    channel.remoteCclMem.size = 1024U * 1024U;
    inputs.resCtx.channels = {{channel}};

    if (opType == HCCL_CMD_ALLTOALL || opType == HCCL_CMD_ALLTOALLV) {
        for (uint32_t rank = 0U; rank < inputs.resCtx.topoInfo.userRankSize; ++rank) {
            inputs.sendCounts[rank] = rank + 1U;
            inputs.recvCounts[rank] = rank + 2U;
            inputs.sendDispls[rank] = rank * 16U;
            inputs.recvDispls[rank] = rank * 32U;
        }
        inputs.param.all2AllVDataDes.sendType = HCCL_DATA_TYPE_FP32;
        inputs.param.all2AllVDataDes.recvType = HCCL_DATA_TYPE_FP32;
        inputs.RefreshAllToAllPointers();
    }
    return inputs;
}

class Mc2AicpuTaskCacheTest : public testing::Test {
protected:
    void SetUp() override
    {
        ResetAlgEnvConfigInitState();
        ResetMc2TaskCacheTestStubState();
        Mc2HcommAicpuTsTaskCacheSetTestFunctions(
            TaskCacheLookupStub, TaskCacheStartStub, TaskCacheEndStub, TaskCacheExecuteStub, TaskCacheClearStub);
    }

    void TearDown() override { Mc2HcommAicpuTsTaskCacheResetTestFunctions(); }
};

TEST_F(Mc2AicpuTaskCacheTest, MissingDynamicSymbolsReturnNotSupport)
{
    Mc2HcommAicpuTsTaskCacheResetTestFunctions();
    bool isHit = false;
    void* addrs[2] = {nullptr, nullptr};
    uint64_t sizes[2] = {0U, 0U};
    EXPECT_FALSE(Mc2HcommIsSupportAicpuTsTaskCache());
    EXPECT_EQ(Mc2HcommAicpuTsTaskCacheLookup("tag", &isHit), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(Mc2HcommAicpuTsTaskCacheStart("tag", addrs, sizes, 2U), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(Mc2HcommAicpuTsTaskCacheEnd("tag"), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(Mc2HcommAicpuTsTaskCacheExecute("tag", addrs, sizes, 2U), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(Mc2HcommAicpuTsTaskCacheClear("tag"), HCCL_E_NOT_SUPPORT);
}

TEST_F(Mc2AicpuTaskCacheTest, CapabilityAndWrappersUseTheSamePrivateFunctionTable)
{
    Mc2HcommAicpuTsTaskCacheSetTestFunctions(TaskCacheLookupStub, nullptr, nullptr, nullptr, nullptr);
    EXPECT_FALSE(Mc2HcommIsSupportAicpuTsTaskCache());

    Mc2HcommAicpuTsTaskCacheSetTestFunctions(
        TaskCacheLookupStub, TaskCacheStartStub, TaskCacheEndStub, TaskCacheExecuteStub, TaskCacheClearStub);
    EXPECT_TRUE(Mc2HcommIsSupportAicpuTsTaskCache());
    bool isHit = false;
    EXPECT_EQ(Mc2HcommAicpuTsTaskCacheLookup("tag", &isHit), HCCL_SUCCESS);
    EXPECT_EQ(GetMc2TaskCacheTestStubState().lookupCalls, 1U);
}

TEST_F(Mc2AicpuTaskCacheTest, BuildsPlansForAllSupportedOperations)
{
    const HcclCMDType opTypes[] = {
        HCCL_CMD_ALLGATHER, HCCL_CMD_REDUCE_SCATTER, HCCL_CMD_ALLREDUCE, HCCL_CMD_ALLTOALL, HCCL_CMD_ALLTOALLV};
    for (HcclCMDType opType : opTypes) {
        auto inputs = MakeTaskCacheInputs(opType);
        if (opType == HCCL_CMD_ALLTOALL || opType == HCCL_CMD_ALLTOALLV) {
            inputs.RefreshAllToAllPointers();
        }
        Mc2AicpuTaskCachePlan plan;
        ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, plan), HCCL_SUCCESS);
        EXPECT_TRUE(plan.enabled);
        EXPECT_EQ(plan.tag.find("mc2tc:v1:"), 0U);
    }
}

TEST_F(Mc2AicpuTaskCacheTest, ShapeAndAllToAllVArraysChangeTheTag)
{
    auto regular = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCachePlan first;
    Mc2AicpuTaskCachePlan second;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(regular.param, regular.resCtx, first), HCCL_SUCCESS);
    regular.param.DataDes.strideCount += 1U;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(regular.param, regular.resCtx, second), HCCL_SUCCESS);
    EXPECT_NE(first.tag, second.tag);

    auto allToAllV = MakeTaskCacheInputs(HCCL_CMD_ALLTOALLV);
    allToAllV.RefreshAllToAllPointers();
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(allToAllV.param, allToAllV.resCtx, first), HCCL_SUCCESS);
    allToAllV.recvCounts[3] += 1U;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(allToAllV.param, allToAllV.resCtx, second), HCCL_SUCCESS);
    EXPECT_NE(first.tag, second.tag);
}

TEST_F(Mc2AicpuTaskCacheTest, MissingDynamicSymbolsBypassPlan)
{
    Mc2HcommAicpuTsTaskCacheResetTestFunctions();
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCachePlan plan;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, plan), HCCL_SUCCESS);
    EXPECT_FALSE(plan.enabled);
}

TEST_F(Mc2AicpuTaskCacheTest, AicpuTsEngineBypassesPlan)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    inputs.param.engine = CommEngine::COMM_ENGINE_AICPU_TS;
    Mc2AicpuTaskCachePlan plan;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, plan), HCCL_SUCCESS);
    EXPECT_FALSE(plan.enabled);
}

TEST_F(Mc2AicpuTaskCacheTest, ComputesAllGatherAndReduceScatterStridedSpans)
{
    auto allGather = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCachePlan allGatherPlan;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(allGather.param, allGather.resCtx, allGatherPlan), HCCL_SUCCESS);
    EXPECT_EQ(allGatherPlan.sizes[0], 871U * sizeof(float));
    EXPECT_EQ(allGatherPlan.sizes[1], (7U * 6269244U + 871U) * sizeof(float));

    auto reduceScatter = MakeTaskCacheInputs(HCCL_CMD_REDUCE_SCATTER);
    Mc2AicpuTaskCachePlan reduceScatterPlan;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(reduceScatter.param, reduceScatter.resCtx, reduceScatterPlan), HCCL_SUCCESS);
    EXPECT_EQ(reduceScatterPlan.sizes[0], (7U * 6269244U + 871U) * sizeof(float));
    EXPECT_EQ(reduceScatterPlan.sizes[1], 871U * sizeof(float));
}

TEST_F(Mc2AicpuTaskCacheTest, MeshChunkStrideChangesShapeButNewUserAddressesRemainRelocatable)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_REDUCE_SCATTER);
    std::strncpy(inputs.param.algName, "AicpuReduceScatterSoleMeshChunk", sizeof(inputs.param.algName) - 1U);
    Mc2AicpuTaskCachePlan first, moved, strided;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, first), HCCL_SUCCESS);
    ASSERT_TRUE(first.enabled);
    inputs.param.inputPtr = reinterpret_cast<void*>(0x400000000ULL);
    inputs.param.outputPtr = reinterpret_cast<void*>(0x500000000ULL);
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, moved), HCCL_SUCCESS);
    EXPECT_TRUE(moved.enabled);
    EXPECT_EQ(first.tag, moved.tag);
    EXPECT_NE(first.addrs[0], moved.addrs[0]);
    EXPECT_NE(first.addrs[1], moved.addrs[1]);
    ++inputs.param.DataDes.strideCount;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, strided), HCCL_SUCCESS);
    EXPECT_TRUE(strided.enabled);
    EXPECT_NE(moved.tag, strided.tag);
    EXPECT_EQ(strided.sizes[0], moved.sizes[0] + 7 * sizeof(float));
}

TEST_F(Mc2AicpuTaskCacheTest, InvalidAndOverlappingRangesBypassCache)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    inputs.param.outputPtr = inputs.param.inputPtr;
    Mc2AicpuTaskCachePlan plan;
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, plan), HCCL_SUCCESS);
    EXPECT_FALSE(plan.enabled);

    inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    inputs.param.DataDes.count = std::numeric_limits<uint64_t>::max();
    ASSERT_EQ(BuildMc2AicpuTaskCachePlan(inputs.param, inputs.resCtx, plan), HCCL_SUCCESS);
    EXPECT_FALSE(plan.enabled);
}

TEST_F(Mc2AicpuTaskCacheTest, ManagerEnforcesCountAndByteLimits)
{
    void* comm = reinterpret_cast<void*>(0x1000U);
    Mc2AicpuTaskCacheManager countManager(1U, 1024U);
    EXPECT_EQ(countManager.TryReserve(comm, "tag0"), Mc2TaskCacheReserveResult::RESERVED);
    EXPECT_EQ(countManager.TryReserve(comm, "tag0"), Mc2TaskCacheReserveResult::EXISTING);
    EXPECT_EQ(countManager.TryReserve(comm, "tag1"), Mc2TaskCacheReserveResult::FULL);
    countManager.Unregister(comm, "tag0");
    EXPECT_EQ(countManager.TryReserve(comm, "tag1"), Mc2TaskCacheReserveResult::RESERVED);

    Mc2AicpuTaskCacheManager byteManager(8U, 5U);
    EXPECT_EQ(byteManager.TryReserve(comm, "1234"), Mc2TaskCacheReserveResult::RESERVED);
    EXPECT_EQ(byteManager.TryReserve(comm, "56"), Mc2TaskCacheReserveResult::FULL);
}

TEST_F(Mc2AicpuTaskCacheTest, EvictRetainsTagsUntilClearSucceeds)
{
    void* comm = reinterpret_cast<void*>(0x1000U);
    Mc2AicpuTaskCacheManager manager(2U, 1024U);
    ASSERT_EQ(manager.TryReserve(comm, "tag0"), Mc2TaskCacheReserveResult::RESERVED);
    GetMc2TaskCacheTestStubState().clearRet = HCCL_E_PARA;
    EXPECT_EQ(manager.Evict(comm), HCCL_E_PARA);
    EXPECT_EQ(manager.TryReserve(comm, "tag0"), Mc2TaskCacheReserveResult::EXISTING);

    GetMc2TaskCacheTestStubState().clearRet = HCCL_SUCCESS;
    EXPECT_EQ(manager.Evict(comm), HCCL_SUCCESS);
    EXPECT_EQ(manager.TryReserve(comm, "tag0"), Mc2TaskCacheReserveResult::RESERVED);
}

// 清理 kernel 在 takeover 退役失败时保留线程登记，重试使用同一批句柄，成功后才移除登记。
TEST_F(Mc2AicpuTaskCacheTest, ClearKernelKeepsThreadsUntilTakeoverRetireSucceeds)
{
    Mc2SetTakeoverRetireForTest(&TakeoverRetireStub);
    void* comm = reinterpret_cast<void*>(0x5000U);
    const std::vector<ThreadHandle> threads = {static_cast<ThreadHandle>(0x11U), static_cast<ThreadHandle>(0x22U)};
    Mc2AicpuTaskCacheManager::Instance().TrackThreads(comm, threads);

    g_takeoverRetireFailures = 1;
    g_takeoverRetireCalls = 0;
    EXPECT_NE(Mc2AicpuTaskCacheClearKernel(&comm), static_cast<uint32_t>(HCCL_SUCCESS));
    EXPECT_EQ(Mc2AicpuTaskCacheManager::Instance().GetThreads(comm), threads);

    EXPECT_EQ(Mc2AicpuTaskCacheClearKernel(&comm), static_cast<uint32_t>(HCCL_SUCCESS));
    EXPECT_EQ(g_takeoverRetireCalls, 2);
    EXPECT_EQ(g_takeoverRetireHandles, threads);
    EXPECT_TRUE(Mc2AicpuTaskCacheManager::Instance().GetThreads(comm).empty());
    Mc2SetTakeoverRetireForTest(nullptr);
}

TEST_F(Mc2AicpuTaskCacheTest, CacheMissCapturesAndCacheHitSkipsExecutor)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(4U, 1024U);
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_SUCCESS);
    auto& state = GetMc2TaskCacheTestStubState();
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.lookupCalls, 1U);
    EXPECT_EQ(state.cacheStartCalls, 1U);
    EXPECT_EQ(state.cacheEndCalls, 1U);

    ResetMc2TaskCacheTestStubState();
    state.lookupHit = true;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_SUCCESS);
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.executeCalls, 1U);
    EXPECT_EQ(state.cacheStartCalls, 0U);
}

TEST_F(Mc2AicpuTaskCacheTest, CapacityFullBypassesAllHcommCacheCalls)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(1U, 1024U);
    ASSERT_EQ(manager.TryReserve(reinterpret_cast<void*>(0x2000U), "existing"), Mc2TaskCacheReserveResult::RESERVED);
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_SUCCESS);
    const auto& state = GetMc2TaskCacheTestStubState();
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.lookupCalls, 0U);
    EXPECT_EQ(state.cacheStartCalls, 0U);
    EXPECT_EQ(state.cacheEndCalls, 0U);
    EXPECT_EQ(state.executeCalls, 0U);
    EXPECT_EQ(state.clearCalls, 0U);
}

TEST_F(Mc2AicpuTaskCacheTest, ExecuteFailureClearsWithoutFallingBack)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(2U, 1024U);
    auto& state = GetMc2TaskCacheTestStubState();
    state.lookupHit = true;
    state.executeRet = HCCL_E_PARA;
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_E_PARA);
    EXPECT_EQ(executorCalls, 0U);
    EXPECT_EQ(state.executeCalls, 1U);
    EXPECT_EQ(state.clearCalls, 1U);
}

TEST_F(Mc2AicpuTaskCacheTest, LookupFailureClearsThenFallsBack)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(2U, 1024U);
    GetMc2TaskCacheTestStubState().lookupRet = HCCL_E_PARA;
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_SUCCESS);
    const auto& state = GetMc2TaskCacheTestStubState();
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.clearCalls, 1U);
    EXPECT_EQ(manager.TryReserve(inputs.param.hcclComm, "replacement"), Mc2TaskCacheReserveResult::RESERVED);
}

TEST_F(Mc2AicpuTaskCacheTest, StartFailureClearsThenFallsBack)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(2U, 1024U);
    GetMc2TaskCacheTestStubState().cacheStartRet = HCCL_E_PARA;
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_SUCCESS);
    const auto& state = GetMc2TaskCacheTestStubState();
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.cacheStartCalls, 1U);
    EXPECT_EQ(state.clearCalls, 1U);
}

TEST_F(Mc2AicpuTaskCacheTest, ExecutorFailureClearsOnceAndReturnsError)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(2U, 1024U);
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_E_PARA;
            },
            manager),
        HCCL_E_PARA);
    const auto& state = GetMc2TaskCacheTestStubState();
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.cacheStartCalls, 1U);
    EXPECT_EQ(state.cacheEndCalls, 0U);
    EXPECT_EQ(state.clearCalls, 1U);
}

TEST_F(Mc2AicpuTaskCacheTest, CacheEndFailureClearsAndReturnsError)
{
    auto inputs = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER);
    Mc2AicpuTaskCacheManager manager(2U, 1024U);
    GetMc2TaskCacheTestStubState().cacheEndRet = HCCL_E_PARA;
    uint32_t executorCalls = 0U;
    EXPECT_EQ(
        RunWithMc2TaskCache(
            inputs.param, inputs.resCtx,
            [&executorCalls]() {
                ++executorCalls;
                return HCCL_SUCCESS;
            },
            manager),
        HCCL_E_PARA);
    const auto& state = GetMc2TaskCacheTestStubState();
    EXPECT_EQ(executorCalls, 1U);
    EXPECT_EQ(state.cacheEndCalls, 1U);
    EXPECT_EQ(state.clearCalls, 1U);
}

} // namespace

namespace {
class OpenResCtxCacheTest : public testing::Test {
protected:
    void TearDown() override
    {
        void* comm = reinterpret_cast<void*>(0x1000U);
        mc2_open::InvalidateOpenResCtxByComm(comm);
        mc2_open::InvalidateOpenResCtxByComm(reinterpret_cast<void*>(0x2000U));
    }
};

mc2_ops_hccl::AlgResourceCtxSerializable MakeCachedResCtx()
{
    mc2_ops_hccl::AlgResourceCtxSerializable resCtx{};
    resCtx.commInfoPtr = reinterpret_cast<void*>(0x1000U);
    resCtx.threads.push_back(1U);
    resCtx.topoInfo.userRank = 0U;
    resCtx.topoInfo.userRankSize = 2U;
    return resCtx;
}

TEST_F(OpenResCtxCacheTest, ClearKernelInvalidatesOnlyEntriesForComm)
{
    auto comm = reinterpret_cast<void*>(0x1000U);
    auto otherComm = reinterpret_cast<void*>(0x2000U);

    mc2_ops_hccl::OpParam firstParam = MakeTaskCacheInputs(HCCL_CMD_ALLGATHER).param;
    auto firstCtx = MakeCachedResCtx();
    auto firstSeq = firstCtx.Serialize();
    firstParam.resCtx = firstSeq.data();
    firstParam.ctxSize = firstSeq.size();
    firstParam.cacheValid = false;
    firstParam.hcclComm = comm;
    std::strncpy(firstParam.commName, "comm-ut", sizeof(firstParam.commName) - 1U);

    mc2_ops_hccl::OpParam otherParam = firstParam;
    otherParam.hcclComm = otherComm;
    auto otherCtx = MakeCachedResCtx();
    otherCtx.commInfoPtr = otherComm;
    auto otherSeq = otherCtx.Serialize();
    otherParam.resCtx = otherSeq.data();
    otherParam.ctxSize = otherSeq.size();

    mc2_open::OpenResCtxHolder firstHolder;
    mc2_open::OpenResCtxHolder otherHolder;
    ASSERT_EQ(
        mc2_open::AcquireOpenResCtx(reinterpret_cast<uint64_t>(&firstParam), firstParam, firstHolder), HCCL_SUCCESS);
    ASSERT_EQ(
        mc2_open::AcquireOpenResCtx(reinterpret_cast<uint64_t>(&otherParam), otherParam, otherHolder), HCCL_SUCCESS);
    ASSERT_NE(firstHolder, nullptr);
    ASSERT_NE(otherHolder, nullptr);

    void* kernelComm = comm;
    EXPECT_EQ(Mc2AicpuTaskCacheClearKernel(&kernelComm), static_cast<uint32_t>(HCCL_SUCCESS));

    mc2_ops_hccl::OpParam reacquireFirst = firstParam;
    auto reacquireCtx = MakeCachedResCtx();
    auto reacquireSeq = reacquireCtx.Serialize();
    reacquireFirst.resCtx = reacquireSeq.data();
    reacquireFirst.ctxSize = reacquireSeq.size();
    reacquireFirst.cacheValid = true;
    mc2_open::OpenResCtxHolder firstAfterInvalidate;
    ASSERT_EQ(
        mc2_open::AcquireOpenResCtx(reinterpret_cast<uint64_t>(&reacquireFirst), reacquireFirst, firstAfterInvalidate),
        HCCL_SUCCESS);
    ASSERT_NE(firstAfterInvalidate, nullptr);

    mc2_ops_hccl::OpParam reacquireOther = otherParam;
    auto reacquireOtherCtx = MakeCachedResCtx();
    reacquireOtherCtx.commInfoPtr = otherComm;
    auto reacquireOtherSeq = reacquireOtherCtx.Serialize();
    reacquireOther.resCtx = reacquireOtherSeq.data();
    reacquireOther.ctxSize = reacquireOtherSeq.size();
    reacquireOther.cacheValid = true;
    mc2_open::OpenResCtxHolder otherAfterInvalidate;
    ASSERT_EQ(
        mc2_open::AcquireOpenResCtx(reinterpret_cast<uint64_t>(&reacquireOther), reacquireOther, otherAfterInvalidate),
        HCCL_SUCCESS);
    ASSERT_NE(otherAfterInvalidate, nullptr);
}
} // namespace
