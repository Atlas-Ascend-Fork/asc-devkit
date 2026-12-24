/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// 与 hccl src/ops/all_gather/algorithm/template/ccu/ccu_temp_all_gather_nhr_1D_mem2mem.cc 逐行对照移植。
// hccl -> KFC 适配：
//  1. CalcRes 按 dieNum(1-2) 建 kernelInfo（D4，RS SoleNHR 2Die 先例）：GetDieInfoFromChannelDescs
//     探测 die 数、链路按 die 分组（channelsPerDie，SelectChannelToVec）、GetChannelBwCoeff 带宽比
//     切分（dieSplitRatio）；KFC 下每 kernel 映射一个 mission（CcuTempKfcServer::CalcRes 按尾部
//     源 kernel 数修正 mission 数，op_common.cc 再生 kfcServerArgs）。
//  2. 通道走 CalcChannelRequestNhr（hccl 非 MESH_1D_CLOS 路径，构造期注入）；rank2ChannelIdx 以
//     sub-rank 为键，每 peer 每 die 保留一条链路（SelectChannelToVec，RS 2die 同构）。
//  3. KernelRun 为空壳（基类）：每轮参数由 AIV 侧 CcuPrepareForAllGatherSoleNhrM2M 写入 xnData 队列。
//  4. GetStepInfo 的 toRank/fromRank/nSlices/tx/rx 公式与 hccl 逐行一致（sub-rank 口径，基类承载）。
#include "alg_data_trans_wrapper.h"
#include "channel.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"

namespace mc2_ops_hccl {

namespace {
constexpr u32 DIE_NUM_1 = 1;
constexpr u32 DIE_NUM_2 = 2;
} // namespace

CcuTempKfcAllGatherNHR1DMem2Mem::CcuTempKfcAllGatherNHR1DMem2Mem(
    const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    // 注入点1：plain 建链策略（每对端 1 条链路；非 UBX 的 NhrMultiJetty）
    : CcuTempKfcAllGatherNHR1DMem2MemBase(param, rankId, subCommRanks, CalcChannelRequestNhr)
{}

HcclResult CcuTempKfcAllGatherNHR1DMem2Mem::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_RET(GetRes(resourceRequest));

    // 建链（注入的 plain 策略：两级拓扑 Nhr，每对端 1 条链路）
    std::vector<HcclChannelDesc> channelDescs;
    CHK_RET(RequestChannels(comm, param, topoInfo, channelDescs));
    CHK_RET(RestoreChannelMap(channelDescs, rankIdToChannelDesc_));

    // die 声明位（KernelNumFromDie override）：探测 dieNum(1-2)，双 die 时每个 die 一个 kernel 实例
    // （KFC 下映射为双 mission，由 kfc server 模板继承调度）
    u32 enableDieId = 0;
    u32 kernelNum = 0;
    CHK_RET(KernelNumFromDie(comm, rankIdToChannelDesc_, kernelNum, enableDieId));
    resourceRequest.ccuKernelNum.push_back(kernelNum);

    // 2. 将 channelDescs 分到 die 组（每 step 的 from/to peer 各 die 选一条链路，
    //    rank2ChannelIdx 保持 peer → 该 die 链路组内索引）
    std::vector<std::vector<HcclChannelDesc>> channelsPerDie;
    channelsPerDie.resize(kernelNum);
    std::map<u32, u32> rank2ChannelIdx;
    std::vector<KfcNhrStepInfo> stepInfoVector;
    CHK_RET(PartitionChannelsByDie(comm, stepInfoVector, rank2ChannelIdx, kernelNum, enableDieId, channelsPerDie));
    if (kernelNum > DIE_NUM_1) { // 跨框 die0 连 die1 场景端口序修正
        CHK_RET(ReverseChannelPerDieIfNeed(comm, myRank_, channelsPerDie));
    }

    // 3. 双 die 按通道带宽比切分数据（AIV prepare 消费 dieSplitRatio 计算 die0/die1 尺寸）
    double ratio = 1.0;
    if (kernelNum == DIE_NUM_2) {
        uint32_t p0 = 0;
        uint32_t p1 = 0;
        CHK_RET(GetChannelBwCoeff(comm, myRank_, channelsPerDie[0][0], p0));
        CHK_RET(GetChannelBwCoeff(comm, myRank_, channelsPerDie[1][0], p1));
        if (p0 + p1 > 0) {
            ratio = static_cast<double>(p0) / (p0 + p1);
        }
    }
    resourceRequest.dieSplitRatio = ratio;

    // 4. 构造 kernelInfo：每个 die 一份（axisId 区分），channels 为该 die 的链路组
    for (uint32_t kernelIdx = 0; kernelIdx < kernelNum; kernelIdx++) {
        CcuKernelInfo kernelInfo{};
        CHK_SAFETY_FUNC_RET(strcpy_s(
            kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuKernelKfcAllGatherNHR1DMem2Mem"));
        auto kernelArg = std::make_shared<CcuKernelArgKfcAllGatherNHR1DMem2Mem>();
        kernelArg->rankSize = tempRankSize_;
        kernelArg->rankId = mySubCommRank_;
        kernelArg->axisId = kernelIdx;
        kernelArg->axisSize = kernelNum;
        kernelArg->opParam = param;
        kernelArg->subCommRanks = subCommRanks_;
        kernelArg->stepInfoVector = stepInfoVector;
        kernelArg->rank2ChannelIdx = rank2ChannelIdx;
        kernelInfo.setKernelArg(kernelArg);
        kernelInfo.channels = channelsPerDie[kernelIdx];
        resourceRequest.ccuKernelInfos.push_back(kernelInfo);
    }

    HCCL_INFO(
        "[CcuTempKfcAllGatherNHR1DMem2Mem::CalcRes] channelDescs.size()=%zu, dimsize=%u, dieNum=%u, "
        "dieSplitRatio=%.3f, ccuKernelInfos(contributed)=%u",
        channelDescs.size(), tempRankSize_, kernelNum, ratio, kernelNum);
    return HCCL_SUCCESS;
}

// die 声明位（注入点2）：从 channelDesc 探测 die 数（RS SoleNHR 2Die 先例）
HcclResult CcuTempKfcAllGatherNHR1DMem2Mem::KernelNumFromDie(
    HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32& dieNum,
    u32& enableDieId) const
{
    CHK_RET(GetDieInfoFromChannelDescs(comm, rankIdToChannelDesc, myRank_, dieNum, enableDieId));
    CHK_PRT_RET(
        dieNum < DIE_NUM_1 || dieNum > DIE_NUM_2,
        HCCL_ERROR(
            "[CcuTempKfcAllGatherNHR1DMem2Mem::CalcRes] dieNum[%u] is outside [%u, %u].", dieNum, DIE_NUM_1, DIE_NUM_2),
        HcclResult::HCCL_E_INTERNAL);
    return HCCL_SUCCESS;
}

// 通信对象口径修正（真机 PC16 首个真子域消费者实测定位）：基类 GetStepInfo 按虚拟 rankid
// 产出 toRank/fromRank，而本形态的下游三处消费全部以通信域真实 rankid 为键——
// SelectChannelToVec 的 rankIdToChannelDesc 查表（真机日志"there's no channel from rank[6]
// to rank[1]"，真实键应为 14）、rank2ChannelIdx 的键、kernel 的 rank2ChannelIdx->at(toRank)。
// SoleNHR 全域单层 sub==real 掩盖了该缺口；hccl 原版 GetStepInfo 末行即做此换算
// （"从虚拟rankid转换至通信域真实rankid"，ccu_temp_all_gather_nhr_1D_mem2mem.cc:457-458），
// 本 override 补齐 KFC 移植时省略的换算。slice 编号（tx/rxSliceIdxs）仍为域内口径不受影响。
HcclResult CcuTempKfcAllGatherNHR1DMem2Mem::GetStepInfo(u32 step, u32 stepNum, KfcNhrStepInfo& stepInfo) const
{
    CHK_RET(CcuTempKfcAllGatherNHR1DMem2MemBase::GetStepInfo(step, stepNum, stepInfo));
    const std::vector<u32>& ranks = subCommRanks_[0];
    stepInfo.toRank = ranks[stepInfo.toRank];
    stepInfo.fromRank = ranks[stepInfo.fromRank];
    return HCCL_SUCCESS;
}

// 注入点3：按 step 序列逐个选 from/to 的 channel（单 die 用 enableDieId 的链路；双 die 加两个 die 的
// 链路，供跨框 die0 连 die1 场景两条链路并存）——RS 2die 同构。
HcclResult CcuTempKfcAllGatherNHR1DMem2Mem::PartitionChannelsByDie(
    HcclComm comm, std::vector<KfcNhrStepInfo>& stepInfoVector, std::map<u32, u32>& rank2ChannelIdx, u32 dieNum,
    u32 enableDieId, std::vector<std::vector<HcclChannelDesc>>& channelsPerDie) const
{
    const u32 stepNum = GetStepNum();
    for (u32 step = 0; step < stepNum; ++step) {
        KfcNhrStepInfo stepInfo;
        CHK_RET(GetStepInfo(step, stepNum, stepInfo));
        stepInfoVector.push_back(stepInfo);
        if (dieNum == DIE_NUM_1) {
            CHK_RET(SelectChannelToVec(
                comm, myRank_, stepInfo.fromRank, rankIdToChannelDesc_, enableDieId, rank2ChannelIdx,
                channelsPerDie[0]));
            CHK_RET(SelectChannelToVec(
                comm, myRank_, stepInfo.toRank, rankIdToChannelDesc_, enableDieId, rank2ChannelIdx, channelsPerDie[0]));
        } else if (dieNum == DIE_NUM_2) {
            // 加入 fromRank/toRank 两个 die 的链路
            CHK_RET(SelectChannelToVec(
                comm, myRank_, stepInfo.fromRank, rankIdToChannelDesc_, 0, rank2ChannelIdx, channelsPerDie[0]));
            CHK_RET(SelectChannelToVec(
                comm, myRank_, stepInfo.fromRank, rankIdToChannelDesc_, 1, rank2ChannelIdx, channelsPerDie[1]));
            CHK_RET(SelectChannelToVec(
                comm, myRank_, stepInfo.toRank, rankIdToChannelDesc_, 0, rank2ChannelIdx, channelsPerDie[0]));
            CHK_RET(SelectChannelToVec(
                comm, myRank_, stepInfo.toRank, rankIdToChannelDesc_, 1, rank2ChannelIdx, channelsPerDie[1]));
        }
    }
    return HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
