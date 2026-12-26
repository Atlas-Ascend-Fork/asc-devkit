/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_temp_kfc_reduce_scatter_sequence_intra.h"
#include "ccu_temp_kfc_reduce_scatter_sequence_inter.h"
#include "kfc_server_protocol.h"
#include "kernel/ccu_kernel_kfc_server.h"

#include "alg_param.h"
#include "ccu_primitives_stub.h"
#include "hccl_types.h"
#include "sim_communicator.h"
#include "sim_world.h"

#include <gtest/gtest.h>

#include <cstring>
#include <memory>
#include <vector>

namespace mc2_ops_hccl {
// 注册链内部函数（无公共头声明），前向声明直测：ST 直调模式绕过 Inherit，专用名判据只有本用例覆盖
HcclResult InheritKfcServerKernelArg(
    const CcuKernelInfo& srcKernel, CcuKernelInfo& dstKernel, const OpParam& param, uint32_t rankId,
    const std::vector<std::vector<u32>>& subCommRanks, uint32_t missionIndex);
} // namespace mc2_ops_hccl

namespace {
using namespace mc2_ops_hccl;
using namespace HcclSim::CcuSt;

// Inherit 内部经 GetCcuVersion 读当前设备类型，需最小 sim world（950 单 rank）
class KfcSequenceRegistrationTestcase {
public:
    KfcSequenceRegistrationTestcase()
    {
        HcclSim::SimWorld::Global()->Init(TopoMeta{{{{0}}}}, DevType::DEV_TYPE_950);
        (void)aclrtSetDevice(0);
    }
    ~KfcSequenceRegistrationTestcase() { HcclSim::SimWorld::Global()->Deinit(); }
};

OpParam MakeSeqParam()
{
    OpParam param{};
    param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    (void)snprintf(param.algName, sizeof(param.algName), "%s", KFC_RS_SEQUENCE_ALG_NAME);
    return param;
}

CcuKernelInfo MakeSrcKernel(const char* kernelName, std::shared_ptr<CcuKernelArgBase> kernelArg)
{
    CcuKernelInfo srcKernel{};
    (void)snprintf(srcKernel.kernelFuncName, sizeof(srcKernel.kernelFuncName), "%s", kernelName);
    srcKernel.setKernelArg(std::move(kernelArg));
    return srcKernel;
}

const std::vector<std::vector<u32>> kSubCommRanks{};

Program CaptureServerProgram(
    CcuKernelArgKfcServer& arg, uint32_t rankId, uint32_t rankSize, const std::vector<ChannelHandle>& channels)
{
    Program program;
    CompilerContext compiler(program);
    CompilerContext::SetCurrent(&compiler);
    compiler.ConfigureProgram(rankId, rankSize, channels);
    const CcuResult ret = mc2_ops_hccl::CcuKfcServerKernel(&arg);
    CompilerContext::SetCurrent(nullptr);
    EXPECT_EQ(ret, CCU_SUCCESS);
    return program;
}

struct RsSeqTagOp {
    OpCode code;
    std::string tag;
    int depth;
};

std::vector<RsSeqTagOp> CollectRsSeqTagOps(const Program& program)
{
    std::vector<RsSeqTagOp> tagOps;
    int depth = 0;
    for (const auto& op : program.operations) {
        if (op.code == OpCode::IF_BEGIN || op.code == OpCode::WHILE_BEGIN || op.code == OpCode::ELSE_BEGIN) {
            ++depth;
            continue;
        }
        if (op.code == OpCode::IF_END || op.code == OpCode::WHILE_END) {
            --depth;
            continue;
        }
        if ((op.code != OpCode::NOTIFY_RECORD && op.code != OpCode::NOTIFY_WAIT) || op.immediate == 0) {
            continue;
        }
        const char* tag = reinterpret_cast<const char*>(op.immediate);
        if (std::strcmp(tag, "RsSeqMeshDone") == 0 || std::strcmp(tag, "RsSeqNhrDone") == 0) {
            tagOps.push_back({op.code, tag, depth});
        }
    }
    return tagOps;
}

OpParam MakeSeqParamWithDataType()
{
    OpParam param = MakeSeqParam();
    param.DataDes.dataType = HCCL_DATA_TYPE_FP16;
    param.DataDes.outputType = HCCL_DATA_TYPE_FP16;
    param.reduceType = HCCL_REDUCE_SUM;
    return param;
}
} // namespace

TEST(KfcSequenceRegistration, InheritMatchesDedicatedIntraName)
{
    KfcSequenceRegistrationTestcase env;
    OpParam param = MakeSeqParam();
    auto kernelArg = std::make_shared<CcuKernelArgKfcRsSequenceMesh1DMem2Mem>();
    kernelArg->rankSizeLevel0 = 2U;
    kernelArg->rankIdxLevel0 = 1U;
    kernelArg->rankSizeLevel1 = 2U;
    CcuKernelInfo srcKernel = MakeSrcKernel(KFC_RS_SEQUENCE_INTRA_KERNEL_NAME, kernelArg);

    CcuKernelInfo dstKernel{};
    ASSERT_EQ(InheritKfcServerKernelArg(srcKernel, dstKernel, param, 0U, kSubCommRanks, 0U), HCCL_SUCCESS);
    ASSERT_NE(dstKernel.kernelArg, nullptr);
    const auto* kfcArg = static_cast<const CcuKernelArgKfcServer*>(dstKernel.kernelArg);
    EXPECT_EQ(kfcArg->role, KfcServerRole::REDUCE_SCATTER_SEQ_MESH);
    EXPECT_NE(kfcArg->algArg, nullptr);
    // rankSize/rankId 与兄弟分支同口径（框内组内对），真实两级维度经 algArg 透传
    EXPECT_EQ(kfcArg->rankSize, 2U);
    EXPECT_EQ(kfcArg->rankId, 1U);
}

TEST(KfcSequenceRegistration, InheritMatchesDedicatedInterName)
{
    KfcSequenceRegistrationTestcase env;
    OpParam param = MakeSeqParam();
    auto kernelArg = std::make_shared<CcuKernelArgKfcRsSequenceInter>();
    kernelArg->rankSize = 2U;
    kernelArg->rankId = 1U;
    CcuKernelInfo srcKernel = MakeSrcKernel(KFC_RS_SEQUENCE_INTER_KERNEL_NAME, kernelArg);

    CcuKernelInfo dstKernel{};
    ASSERT_EQ(InheritKfcServerKernelArg(srcKernel, dstKernel, param, 0U, kSubCommRanks, 1U), HCCL_SUCCESS);
    ASSERT_NE(dstKernel.kernelArg, nullptr);
    const auto* kfcArg = static_cast<const CcuKernelArgKfcServer*>(dstKernel.kernelArg);
    EXPECT_EQ(kfcArg->role, KfcServerRole::REDUCE_SCATTER_SEQ_NHR);
    EXPECT_NE(kfcArg->algArg, nullptr);
}

TEST(KfcSequenceRegistration, SequencePhaseTagsAreBalancedPerTurn)
{
    KfcSequenceRegistrationTestcase env;
    OpParam param = MakeSeqParamWithDataType();

    auto meshSrcArg = std::make_shared<CcuKernelArgKfcRsSequenceMesh1DMem2Mem>();
    meshSrcArg->rankSizeLevel0 = 2U;
    meshSrcArg->rankIdxLevel0 = 0U;
    meshSrcArg->rankSizeLevel1 = 2U;
    meshSrcArg->opParam = param;
    CcuKernelInfo meshSrc = MakeSrcKernel(KFC_RS_SEQUENCE_INTRA_KERNEL_NAME, meshSrcArg);
    CcuKernelInfo meshDst{};
    ASSERT_EQ(InheritKfcServerKernelArg(meshSrc, meshDst, param, 0U, kSubCommRanks, 0U), HCCL_SUCCESS);
    auto* meshArg = static_cast<CcuKernelArgKfcServer*>(meshDst.kernelArg);
    meshArg->channels[0] = 1U;
    meshArg->channelCount = 1U;
    meshArg->tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(*meshArg));
    const Program meshProgram = CaptureServerProgram(*meshArg, 0U, 2U, {1U});
    const std::vector<RsSeqTagOp> meshTags = CollectRsSeqTagOps(meshProgram);
    ASSERT_EQ(meshTags.size(), 2U);
    EXPECT_EQ(meshTags[0].code, OpCode::NOTIFY_RECORD);
    EXPECT_EQ(meshTags[0].tag, "RsSeqMeshDone");
    EXPECT_EQ(meshTags[1].code, OpCode::NOTIFY_WAIT);
    EXPECT_EQ(meshTags[1].tag, "RsSeqNhrDone");
    EXPECT_EQ(meshTags[0].depth, meshTags[1].depth);

    auto interSrcArg = std::make_shared<CcuKernelArgKfcRsSequenceInter>();
    interSrcArg->rankSize = 2U;
    interSrcArg->rankId = 0U;
    interSrcArg->portNum = 1U;
    interSrcArg->opParam = param;
    interSrcArg->rank2ChannelIdx[1U] = 0U;
    CcuKernelInfo interSrc = MakeSrcKernel(KFC_RS_SEQUENCE_INTER_KERNEL_NAME, interSrcArg);
    CcuKernelInfo interDst{};
    ASSERT_EQ(InheritKfcServerKernelArg(interSrc, interDst, param, 0U, kSubCommRanks, 1U), HCCL_SUCCESS);
    auto* interArg = static_cast<CcuKernelArgKfcServer*>(interDst.kernelArg);
    interArg->channels[0] = 1U;
    interArg->channelCount = 1U;
    interArg->tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(*interArg));
    const Program interProgram = CaptureServerProgram(*interArg, 0U, 2U, {1U});
    const std::vector<RsSeqTagOp> interTags = CollectRsSeqTagOps(interProgram);
    ASSERT_EQ(interTags.size(), 2U);
    EXPECT_EQ(interTags[0].code, OpCode::NOTIFY_WAIT);
    EXPECT_EQ(interTags[0].tag, "RsSeqMeshDone");
    EXPECT_EQ(interTags[1].code, OpCode::NOTIFY_RECORD);
    EXPECT_EQ(interTags[1].tag, "RsSeqNhrDone");
    EXPECT_EQ(interTags[0].depth, interTags[1].depth);
}
