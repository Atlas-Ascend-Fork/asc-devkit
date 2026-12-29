/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_temp_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"
#include "kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"
#include "kernel/ccu_kernel_kfc_server.h"
#include "kfc_server_protocol.h"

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
// 注册链内部函数（无公共头声明），前向声明直测
HcclResult InheritKfcServerKernelArg(
    const CcuKernelInfo& srcKernel, CcuKernelInfo& dstKernel, const OpParam& param, uint32_t rankId,
    const std::vector<std::vector<u32>>& subCommRanks, uint32_t missionIndex);
} // namespace mc2_ops_hccl

namespace {
using namespace mc2_ops_hccl;
using namespace HcclSim::CcuSt;

class KfcMesh2DieHandshakeTestcase {
public:
    KfcMesh2DieHandshakeTestcase()
    {
        HcclSim::SimWorld::Global()->Init(TopoMeta{{{{0, 1}}}}, DevType::DEV_TYPE_950);
        (void)aclrtSetDevice(0);
    }
    ~KfcMesh2DieHandshakeTestcase() { HcclSim::SimWorld::Global()->Deinit(); }
};

OpParam MakeMesh2DieParam()
{
    OpParam param{};
    param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    (void)snprintf(param.algName, sizeof(param.algName), "%s", KFC_RS_SOLE_MESH_2DIE_ALG_NAME);
    param.DataDes.dataType = HCCL_DATA_TYPE_FP16;
    param.DataDes.outputType = HCCL_DATA_TYPE_FP16;
    param.reduceType = HCCL_REDUCE_SUM;
    return param;
}

CcuKernelInfo MakeSrcKernel(bool isMerger, const OpParam& param)
{
    auto kernelArg = std::make_shared<CcuKernelArgKfcReduceScatterMesh1D2Die>();
    kernelArg->rankSize = 2U;
    kernelArg->rankId = 0U;
    kernelArg->isReduceToOutput = isMerger;
    kernelArg->isMerger = isMerger;
    kernelArg->subRankGroup = isMerger ? std::vector<u32>{0U, 1U} : std::vector<u32>{1U};
    kernelArg->opParam = param;
    CcuKernelInfo srcKernel{};
    (void)snprintf(
        srcKernel.kernelFuncName, sizeof(srcKernel.kernelFuncName), "%s", "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem");
    srcKernel.setKernelArg(std::move(kernelArg));
    return srcKernel;
}

const std::vector<std::vector<u32>> kSubCommRanks{};

struct TagOp {
    OpCode code;
    std::string tag;
};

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

std::vector<TagOp> CollectRs2DieTagOps(const Program& program)
{
    std::vector<TagOp> tagOps;
    for (const auto& op : program.operations) {
        if (op.code != OpCode::NOTIFY_RECORD && op.code != OpCode::NOTIFY_WAIT) {
            continue;
        }
        if (op.channel != 0U) {
            continue; // tag 事件的 channel 为 0，immediate 为 tag 字符串地址
        }
        const char* tag = reinterpret_cast<const char*>(op.immediate);
        if (std::strncmp(tag, "Rs2Die", 6) == 0) {
            tagOps.push_back({op.code, tag});
        }
    }
    return tagOps;
}

CcuKernelArgKfcServer MakeServerArg(bool isMerger, uint32_t missionIndex, const OpParam& param)
{
    CcuKernelInfo srcKernel = MakeSrcKernel(isMerger, param);
    CcuKernelInfo dstKernel{};
    EXPECT_EQ(InheritKfcServerKernelArg(srcKernel, dstKernel, param, 0U, kSubCommRanks, missionIndex), HCCL_SUCCESS);
    auto* kfcArg = static_cast<CcuKernelArgKfcServer*>(dstKernel.kernelArg);
    EXPECT_NE(kfcArg, nullptr);
    kfcArg->channels[0] = 1U;
    kfcArg->channelCount = 1U;
    kfcArg->tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(*kfcArg));
    return *kfcArg;
}
} // namespace

// 双向相位标签每轮成对：合并侧在 kernel 内等置位侧、合并后立即 record；
// 置位侧在 kernel 内 record、在 server 的 PostSync 等合并完成。两个 program 等待的标签不得重名
TEST(KfcMesh2DieHandshake, PhaseTagsArePairedPerTurn)
{
    KfcMesh2DieHandshakeTestcase env;
    OpParam param = MakeMesh2DieParam();

    CcuKernelArgKfcServer mergerArg = MakeServerArg(true, 0U, param);
    EXPECT_EQ(mergerArg.role, KfcServerRole::REDUCE_SCATTER_SOLE_MESH_2DIE);
    EXPECT_TRUE(mergerArg.rsMesh2DieIsMerger);
    const Program mergerProgram = CaptureServerProgram(mergerArg, 0U, 2U, {1U});
    const std::vector<TagOp> mergerTags = CollectRs2DieTagOps(mergerProgram);
    ASSERT_EQ(mergerTags.size(), 2U);
    EXPECT_EQ(mergerTags[0].code, OpCode::NOTIFY_WAIT);
    EXPECT_EQ(mergerTags[0].tag, RS_2DIE_SET_DONE_TAG);
    EXPECT_EQ(mergerTags[1].code, OpCode::NOTIFY_RECORD);
    EXPECT_EQ(mergerTags[1].tag, RS_2DIE_MERGE_DONE_TAG);

    CcuKernelArgKfcServer setterArg = MakeServerArg(false, 1U, param);
    EXPECT_EQ(setterArg.role, KfcServerRole::REDUCE_SCATTER_SOLE_MESH_2DIE);
    EXPECT_FALSE(setterArg.rsMesh2DieIsMerger);
    const Program setterProgram = CaptureServerProgram(setterArg, 0U, 2U, {1U});
    const std::vector<TagOp> setterTags = CollectRs2DieTagOps(setterProgram);
    ASSERT_EQ(setterTags.size(), 2U);
    EXPECT_EQ(setterTags[0].code, OpCode::NOTIFY_RECORD);
    EXPECT_EQ(setterTags[0].tag, RS_2DIE_SET_DONE_TAG);
    EXPECT_EQ(setterTags[1].code, OpCode::NOTIFY_WAIT);
    EXPECT_EQ(setterTags[1].tag, RS_2DIE_MERGE_DONE_TAG);

    // 同一轮注册里每个标签只能有一个等待方
    std::vector<std::string> waitTags;
    for (const auto& op : mergerTags) {
        if (op.code == OpCode::NOTIFY_WAIT) {
            waitTags.push_back(op.tag);
        }
    }
    for (const auto& op : setterTags) {
        if (op.code == OpCode::NOTIFY_WAIT) {
            waitTags.push_back(op.tag);
        }
    }
    ASSERT_EQ(waitTags.size(), 2U);
    EXPECT_NE(waitTags[0], waitTags[1]);
}
