/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_fixture.h"

#include "alg_param.h"
#include <cstring>
#include <memory>
#include <vector>
#include "gtest/gtest.h"
#include "ccu_resource_test_stub.h"
#include "dlhcomm_function.h"
#include "op_common.h"
#include "kfc_server_protocol.h"
#include "sim_communicator.h"
#include "sim_world.h"

using namespace HcclSim::CcuSt;

// CCU Host resource allocation, stream capture and reuse regression cases.
namespace mc2_ops_hccl {
extern bool g_rejectDirectAclrtMemcpy;
extern uint32_t g_aclrtMemcpyCallCount;
void ResetCcuDynResStub();
} // namespace mc2_ops_hccl

namespace {
using namespace mc2_ops_hccl;
using namespace HcclSim;

class CcuResourceTest : public testing::Test {
protected:
    void SetUp() override
    {
        ResetCcuResourceTestStubState();
        ResetCcuDynResStub();
        const TopoMeta topo{{{0U}}};
        SimWorld::Global()->Init(topo, DevType::DEV_TYPE_950);
        ASSERT_EQ(aclrtSetDevice(0), ACL_SUCCESS);
        ASSERT_EQ(Sim_HcclCommInitClusterInfo(topo, 0U, &comm_), HCCL_SUCCESS);
        g_aclrtMemcpyCallCount = 0U;
        g_rejectDirectAclrtMemcpy = true;
        GetCcuResourceTestStubState().enabled = true;
    }

    void TearDown() override
    {
        ResetCcuResourceTestStubState();
        g_rejectDirectAclrtMemcpy = false;
        if (comm_ != nullptr) {
            EXPECT_EQ(HcclCommDestroy(comm_), HCCL_SUCCESS);
        }
        SimWorld::Global()->Deinit();
        ResetCcuDynResStub();
        g_aclrtMemcpyCallCount = 0U;
    }

    void PrepareCapture()
    {
        auto& state = GetCcuResourceTestStubState();
        state.captureInfo[mainStream_] = {ACL_SUCCESS, ACL_MODEL_RI_CAPTURE_STATUS_ACTIVE, model_};
        state.threadResQuery = [this](HcclComm comm, ThreadHandle thread, void*, uint32_t len, void** stream) {
            EXPECT_EQ(comm, comm_);
            EXPECT_EQ(len, sizeof(void*));
            queriedThreads_.push_back(thread);
            *stream = reinterpret_cast<aclrtStream>(static_cast<uintptr_t>(thread + 0x100U));
            return HCCL_SUCCESS;
        };
    }

    void PutCachedResources(AlgResourceCtxSerializable& resources, const char* tag, void** ctx)
    {
        const auto seq = resources.Serialize();
        ASSERT_EQ(GetOrCreateCcuHostCtx(comm_, tag, seq.size(), ctx), HCCL_SUCCESS);
        std::memcpy(*ctx, seq.data(), seq.size());
    }

    HcclComm comm_ = nullptr;
    aclrtStream mainStream_ = reinterpret_cast<aclrtStream>(0x1000U);
    aclmdlRI model_ = reinterpret_cast<aclmdlRI>(0x2000U);
    std::vector<ThreadHandle> queriedThreads_;
};

TEST_F(CcuResourceTest, HostContextCreationReuseAndEngineIsolation)
{
    void* first = nullptr;
    ASSERT_EQ(GetOrCreateCcuHostCtx(comm_, "ccu_host_ctx", 64U, &first), HCCL_SUCCESS);
    ASSERT_NE(first, nullptr);
    static_cast<char*>(first)[0] = 42;
    void* second = nullptr;
    ASSERT_EQ(GetOrCreateCcuHostCtx(comm_, "ccu_host_ctx", 32U, &second), HCCL_SUCCESS);
    EXPECT_EQ(second, first);
    EXPECT_EQ(static_cast<char*>(second)[0], 42);
    void* queried = nullptr;
    uint64_t size = 0U;
    ASSERT_EQ(HcclEngineCtxGet(comm_, "ccu_host_ctx", COMM_ENGINE_CPU, &queried, &size), HCCL_SUCCESS);
    EXPECT_EQ(queried, first);
    EXPECT_EQ(size, 64U);
    EXPECT_NE(HcclEngineCtxGet(comm_, "ccu_host_ctx", COMM_ENGINE_AIV, &queried, &size), HCCL_SUCCESS);
    EXPECT_EQ(g_aclrtMemcpyCallCount, 0U);
}

TEST_F(CcuResourceTest, HostContextRejectsUndersizedCache)
{
    void* ctx = nullptr;
    ASSERT_EQ(GetOrCreateCcuHostCtx(comm_, "small_host_ctx", 1U, &ctx), HCCL_SUCCESS);
    EXPECT_EQ(GetOrCreateCcuHostCtx(comm_, "small_host_ctx", 2U, &ctx), HCCL_E_INTERNAL);
}

TEST_F(CcuResourceTest, HostContextPropagatesCreationFailureAndRejectsNullAllocation)
{
    auto& state = GetCcuResourceTestStubState();
    void* ctx = nullptr;
    state.createContextResult = HCCL_E_UNAVAIL;
    EXPECT_EQ(GetOrCreateCcuHostCtx(comm_, "failed_host_ctx", 8U, &ctx), HCCL_E_UNAVAIL);
    state.createContextResult = HCCL_SUCCESS;
    state.nullCreatedContext = true;
    EXPECT_EQ(GetOrCreateCcuHostCtx(comm_, "null_host_ctx", 8U, &ctx), HCCL_E_PTR);
}

TEST_F(CcuResourceTest, KfcThreadsReserveNotifyZeroForEveryMission)
{
    OpParam param{};
    param.engine = COMM_ENGINE_CCU;
    param.isKfc = true;
    for (uint32_t missionNum : {1U, 2U}) {
        for (uint32_t scenario = 0U; scenario < 3U; ++scenario) {
            SCOPED_TRACE(::testing::Message() << missionNum << "/" << scenario);
            AlgResourceRequest request{};
            request.slaveThreadNum = missionNum - 1U;
            request.notifyNumOnMainThread = scenario == 1U ? 4U : 0U;
            request.notifyNumPerThread = scenario == 2U ? std::vector<u32>{2U, 5U} : std::vector<u32>{0U};
            auto resources = std::make_unique<AlgResourceCtxSerializable>();
            ASSERT_EQ(HcclGetThread(comm_, param, request, resources), HCCL_SUCCESS);
            ASSERT_EQ(resources->threads.size(), missionNum);
            const uint32_t expected = scenario == 0U ? 1U : (scenario == 1U ? 4U : 5U);
            for (const auto thread : resources->threads) {
                uint32_t notifyNum = 0U;
                ASSERT_EQ(
                    static_cast<SimCommunicator*>(comm_)->independentOpThreadMgr_->CommGetNotifyNumInThread(
                        thread, &notifyNum),
                    HCCL_SUCCESS);
                EXPECT_EQ(notifyNum, expected);
            }
            if (missionNum == 2U) {
                EXPECT_NE(resources->threads[0], resources->threads[1]);
            }
        }
    }
}

TEST_F(CcuResourceTest, CcuResourceReuseRefreshesEveryMissionInHostMemory)
{
    AlgResourceCtxSerializable cached;
    cached.threads = {11U, 12U};
    cached.ccuKernels = {21U, 22U};
    cached.kfcServerArgSize = KFC_SERVER_ARG_NUM;
    cached.kfcServerArgs = {1U, 2U, 2U, 2U, 0U, 0U, 1U, 2U, 2U, 2U, 1U, 0U};
    void* cachedCtx = nullptr;
    PutCachedResources(cached, "reuse_ccu_host", &cachedCtx);
    ASSERT_NE(cachedCtx, nullptr);
    // An AIV context with the same tag must not be selected as the serialized host resource.
    void* decoy = nullptr;
    ASSERT_EQ(HcclEngineCtxCreate(comm_, "reuse_ccu_host", COMM_ENGINE_AIV, 1U, &decoy), HCCL_SUCCESS);
    OpParam param{};
    param.engine = COMM_ENGINE_CCU;
    param.opMode = OpMode::OPBASE;
    param.opType = HcclCMDType::HCCL_CMD_ALLGATHER;
    auto resources = std::make_unique<AlgResourceCtxSerializable>();
    resources->kfcServerArgs = {101U, 102U, 1U, 1U, 0U, 0U};
    TopoInfoWithNetLayerDetails topo;
    std::unique_ptr<InsCollAlgBase> executor;
    bool reused = false;
    void* result = nullptr;
    ASSERT_EQ(
        HcclGetAlgRes(comm_, param, executor, &topo, resources, &result, reused, nullptr, "reuse_ccu_host"),
        HCCL_SUCCESS);
    EXPECT_TRUE(reused);
    EXPECT_EQ(result, cachedCtx);
    const auto* bytes = static_cast<const char*>(result);
    AlgResourceCtxSerializable updated;
    std::vector<char> seq(bytes, bytes + param.ctxSize);
    updated.DeSerialize(seq);
    EXPECT_EQ(updated.threads, cached.threads);
    EXPECT_EQ(updated.ccuKernels, cached.ccuKernels);
    void* cclBuffer = nullptr;
    uint64_t cclSize = 0U;
    ASSERT_EQ(HcclGetHcclBuffer(comm_, &cclBuffer, &cclSize), HCCL_SUCCESS);
    ASSERT_NE(cclBuffer, nullptr);
    const uint64_t token = reinterpret_cast<uint64_t>(cclBuffer) + 0x1234U;
    EXPECT_EQ(
        updated.kfcServerArgs, (std::vector<uint64_t>{101U, 102U, 2U, 2U, 0U, token, 101U, 102U, 2U, 2U, 1U, token}));
    EXPECT_EQ(resources->kfcServerArgs, updated.kfcServerArgs);
    EXPECT_EQ(g_aclrtMemcpyCallCount, 0U);
}

// 复用缓存的上下文时，并行 AllGather 的数据切分千分比要恢复到 host 侧上下文，
// 否则第二次调用起都按 1/2 切分
TEST_F(CcuResourceTest, CcuResourceReuseRestoresParallelDataSplitRatio)
{
    constexpr u32 permille = 625U;
    AlgResourceCtxSerializable cached;
    cached.dieSplitRatio = 0.5;
    cached.parallelDataSplitRatioPermille = permille;
    void* cachedCtx = nullptr;
    PutCachedResources(cached, "reuse_ccu_split_ratio", &cachedCtx);
    ASSERT_NE(cachedCtx, nullptr);
    OpParam param{};
    param.engine = COMM_ENGINE_CCU;
    param.opMode = OpMode::OPBASE;
    param.opType = HcclCMDType::HCCL_CMD_ALLGATHER;
    TopoInfoWithNetLayerDetails topo;
    std::unique_ptr<InsCollAlgBase> executor;
    auto resources = std::make_unique<AlgResourceCtxSerializable>();
    bool reused = false;
    void* result = nullptr;
    ASSERT_EQ(
        HcclGetAlgRes(comm_, param, executor, &topo, resources, &result, reused, nullptr, "reuse_ccu_split_ratio"),
        HCCL_SUCCESS);
    EXPECT_TRUE(reused);
    EXPECT_EQ(resources->dieSplitRatio, 0.5);
    EXPECT_EQ(resources->parallelDataSplitRatioPermille, permille);
}

TEST_F(CcuResourceTest, CcuResourceReuseKeepsHostCacheWhenBufferQueryFails)
{
    AlgResourceCtxSerializable cached;
    cached.kfcServerArgSize = KFC_SERVER_ARG_NUM;
    cached.kfcServerArgs = {1U, 2U, 1U, 1U, 0U, 55U};
    const auto original = cached.Serialize();
    void* cachedCtx = nullptr;
    PutCachedResources(cached, "reuse_ccu_without_buffer", &cachedCtx);
    ASSERT_NE(cachedCtx, nullptr);
    OpParam param{};
    param.engine = COMM_ENGINE_CCU;
    param.opMode = OpMode::OPBASE;
    param.opType = HcclCMDType::HCCL_CMD_ALLGATHER;
    TopoInfoWithNetLayerDetails topo;
    std::unique_ptr<InsCollAlgBase> executor;
    auto resources = std::make_unique<AlgResourceCtxSerializable>();
    bool reused = false;
    void* result = nullptr;
    GetCcuResourceTestStubState().getBufferResult = HCCL_E_INTERNAL;
    EXPECT_EQ(
        HcclGetAlgRes(comm_, param, executor, &topo, resources, &result, reused, nullptr, "reuse_ccu_without_buffer"),
        HCCL_SUCCESS);
    EXPECT_TRUE(reused);
    EXPECT_EQ(result, cachedCtx);
    EXPECT_EQ(std::memcmp(result, original.data(), original.size()), 0);
    EXPECT_EQ(g_aclrtMemcpyCallCount, 0U);
}

TEST_F(CcuResourceTest, CaptureSkipsSlaveAlreadyInTheSameModel)
{
    PrepareCapture();
    auto& state = GetCcuResourceTestStubState();
    const auto slave = reinterpret_cast<aclrtStream>(0x102U);
    state.captureInfo[slave] = {ACL_SUCCESS, ACL_MODEL_RI_CAPTURE_STATUS_ACTIVE, model_};
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_SUCCESS);
    EXPECT_EQ(queriedThreads_, (std::vector<ThreadHandle>{2U}));
    EXPECT_TRUE(state.addedStreams.empty());
}

TEST_F(CcuResourceTest, CaptureAddsInactiveSlaveOnlyOnce)
{
    PrepareCapture();
    auto& state = GetCcuResourceTestStubState();
    const auto slave = reinterpret_cast<aclrtStream>(0x102U);
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_SUCCESS);
    ASSERT_EQ(state.addedStreams.size(), 1U);
    EXPECT_EQ(state.addedStreams[0], std::make_pair(slave, model_));
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_SUCCESS);
    EXPECT_EQ(state.addedStreams.size(), 1U);
}

TEST_F(CcuResourceTest, CaptureDoesNotSkipSlaveInDifferentModelOrWithFailedQuery)
{
    PrepareCapture();
    auto& state = GetCcuResourceTestStubState();
    const auto otherModel = reinterpret_cast<aclmdlRI>(0x3000U);
    state.captureInfo[reinterpret_cast<aclrtStream>(0x102U)] = {
        ACL_SUCCESS, ACL_MODEL_RI_CAPTURE_STATUS_ACTIVE, otherModel};
    state.captureInfo[reinterpret_cast<aclrtStream>(0x103U)].result = ACL_ERROR_INTERNAL_ERROR;
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U, 3U}), HCCL_SUCCESS);
    ASSERT_EQ(state.addedStreams.size(), 2U);
    EXPECT_EQ(state.addedStreams[0].second, model_);
    EXPECT_EQ(state.addedStreams[1].second, model_);
}

TEST_F(CcuResourceTest, CapturePropagatesAddStreamFailure)
{
    PrepareCapture();
    auto& state = GetCcuResourceTestStubState();
    state.addStreamResult = static_cast<rtError_t>(1);
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_E_RUNTIME);
    EXPECT_EQ(state.addedStreams.size(), 1U);
}

TEST_F(CcuResourceTest, CapturePropagatesThreadLookupFailure)
{
    PrepareCapture();
    auto& state = GetCcuResourceTestStubState();
    state.threadResQuery = [](HcclComm, ThreadHandle, void*, uint32_t, void**) { return HCCL_E_INTERNAL; };
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_E_INTERNAL);
    EXPECT_TRUE(state.addedStreams.empty());
}

TEST_F(CcuResourceTest, CapturePreservesMainStreamAndUnavailableFeatureHandling)
{
    PrepareCapture();
    auto& state = GetCcuResourceTestStubState();
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {}), HCCL_SUCCESS);
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U}), HCCL_SUCCESS);
    state.captureInfo[mainStream_].result = ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_SUCCESS);
    state.captureInfo[mainStream_] = {};
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_SUCCESS);
    state.captureInfo[mainStream_].result = ACL_ERROR_INTERNAL_ERROR;
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_E_RUNTIME);
    EXPECT_TRUE(queriedThreads_.empty());
    EXPECT_TRUE(state.addedStreams.empty());
}

TEST_F(CcuResourceTest, CaptureReportsMissingThreadQuerySupport)
{
    PrepareCapture();
    GetCcuResourceTestStubState().threadResQuery = nullptr;
    EXPECT_EQ(CaptureSlaveStreams(comm_, mainStream_, {1U, 2U}), HCCL_E_NOT_SUPPORT);
}

} // namespace
