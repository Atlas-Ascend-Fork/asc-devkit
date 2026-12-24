/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MEM2MEM_BASE_H
#define HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MEM2MEM_BASE_H

#include <algorithm>
#include <map>
#include <vector>

#include "ccu_alg_template_base.h"
#include "kfc_server_protocol.h"
#include "log.h"

namespace mc2_ops_hccl {

// AG NHR1D KFC 模板族基类（Base+建链策略注入形态）：
// 沉淀 plain（CcuTempKfcAllGatherNHR1DMem2Mem，每对端 1 条链路、按 die 探测拆 kernel）与
// MultiJetty（CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem，每端口对称物理链路 1 条、单 kernel）
// 两个薄类的共同逻辑：NHR 步进公式（GetStepInfo 两版逐字同源）、步进展开（CalcNhrInfo）、
// sub-rank 换算、KFC 空壳 KernelRun 与资源口径（slaveThreadNum=0/notify=0/单线程）。
// 差异按三个注入点收敛：
//   1. 建链入口：ChannelRequestFn 构造期注入（plain=CalcChannelRequestNhr /
//      jetty=CalcChannelRequestNhrMultiJetty 封装），运行时分派降为注册期选择；
//   2. kernel 数：KernelNumFromDie 虚钩子（plain 探测 dieNum(1-2) 并校验；jetty 用基类默认 1）；
//   3. die 分桶：PartitionChannelsByDie 虚钩子（plain override 按 step 选每 die 链路；
//      jetty 走基类空实现）。
// die 声明判定（P4 前身形态）：grep 薄类出现 KernelNumFromDie/PartitionChannelsByDie override
// 即声明多 die 支持，无 override 即默认单 die/单 kernel。
class CcuTempKfcAllGatherNHR1DMem2MemBase : public CcuAlgTemplateBase {
public:
    // 建链策略签名：与 channel.cc 的 CalcChannelRequestNhr / CalcChannelRequestNhrMultiJetty 入参一致
    using ChannelRequestFn = HcclResult (*)(
        HcclComm, const OpParam&, const TopoInfoWithNetLayerDetails*, const std::vector<std::vector<u32>>&,
        std::vector<HcclChannelDesc>&);

    CcuTempKfcAllGatherNHR1DMem2MemBase() = default;
    CcuTempKfcAllGatherNHR1DMem2MemBase(
        const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks,
        ChannelRequestFn chRequest);
    ~CcuTempKfcAllGatherNHR1DMem2MemBase() override = default;

    // KFC：每轮参数由 AIV 侧 prepare 写入 xnData 队列，模板 KernelRun 不下发 kernel
    HcclResult KernelRun(
        const OpParam& param, const TemplateDataParams& templateDataParams,
        TemplateResource& templateResource) override;

    HcclResult GetRes(AlgResourceRequest& resourceRequest) const override;
    u64 GetThreadNum() const override;
    u64 CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType) override;

    // 通用 parallel executor 含 AICPU-only 运行时分支（AICPU_TS 才消费 channel map）；
    // CCU 不消费，保留空实现让共享 executor 无改动实例化。
    HcclResult SetchannelsPerRank(const std::map<u32, std::vector<ChannelInfo>>& channels) const
    {
        (void)channels;
        return HCCL_SUCCESS;
    }

protected:
    // 注入点1：构造期注入的建链策略入口（chRequest_ 为空即注册形态不合法，fail-fast）
    HcclResult RequestChannels(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        std::vector<HcclChannelDesc>& channelDescs) const;

    // 步进数：rankSize 二进制位宽（两薄类原实现逐字同源）
    u32 GetStepNum() const;

    // 步进公式（两薄类逐字同源）：deltaRank=1<<(n-1-step)、to/from=(r±delta)%size、
    // nSlices=(size-1+delta)/deltaSlice、tx 从本 rank 起、rx 从 fromRank 起，按 deltaSlice 递减
    HcclResult CalcNhrInfo(std::vector<KfcNhrStepInfo>& stepInfoVector) const;
    virtual HcclResult GetStepInfo(u32 step, u32 stepNum, KfcNhrStepInfo& stepInfo) const;
    uint32_t RemoteRankIdToSubRank(uint32_t remoteRankId) const;

    // 注入点2（die 声明位）：默认单 die/单 kernel（jetty 形态）；plain 薄类 override 探测
    // dieNum(1-2) 并校验——override 出现即声明多 die 支持
    virtual HcclResult KernelNumFromDie(
        HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32& dieNum,
        u32& enableDieId) const;

    // 注入点3：默认空实现（jetty 无 die 分桶）；plain 薄类 override 按 step 序列将 from/to
    // 对端的每 die 链路选进 channelsPerDie（SelectChannelToVec，双 die 分路）
    virtual HcclResult PartitionChannelsByDie(
        HcclComm comm, std::vector<KfcNhrStepInfo>& stepInfoVector, std::map<u32, u32>& rank2ChannelIdx, u32 dieNum,
        u32 enableDieId, std::vector<std::vector<HcclChannelDesc>>& channelsPerDie) const;

    ChannelRequestFn chRequest_ = nullptr;
    uint32_t mySubCommRank_ = 0;
    uint32_t tempRankSize_ = 0;
};

inline CcuTempKfcAllGatherNHR1DMem2MemBase::CcuTempKfcAllGatherNHR1DMem2MemBase(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks,
    ChannelRequestFn chRequest)
    : CcuAlgTemplateBase(param, rankId, subCommRanks), chRequest_(chRequest)
{
    const auto& ranks = subCommRanks_[0];
    const auto it = std::find(ranks.begin(), ranks.end(), rankId);
    if (it != ranks.end()) {
        mySubCommRank_ = static_cast<uint32_t>(std::distance(ranks.begin(), it));
    }
    tempRankSize_ = static_cast<uint32_t>(ranks.size());
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::RequestChannels(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    std::vector<HcclChannelDesc>& channelDescs) const
{
    if (chRequest_ == nullptr) {
        HCCL_ERROR("[CcuTempKfcAllGatherNHR1DMem2MemBase] channel request strategy is not injected");
        return HcclResult::HCCL_E_INTERNAL;
    }
    return chRequest_(comm, param, topoInfo, subCommRanks_, channelDescs);
}

inline u32 CcuTempKfcAllGatherNHR1DMem2MemBase::GetStepNum() const
{
    u32 stepNum = 0;
    for (u32 ranks = tempRankSize_ - 1U; ranks != 0U; ranks >>= 1U) {
        ++stepNum;
    }
    return stepNum;
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::CalcNhrInfo(std::vector<KfcNhrStepInfo>& stepInfoVector) const
{
    const u32 stepNum = GetStepNum();
    for (u32 step = 0; step < stepNum; ++step) {
        KfcNhrStepInfo stepInfo;
        CHK_RET(GetStepInfo(step, stepNum, stepInfo));
        stepInfoVector.push_back(stepInfo);
    }
    return HCCL_SUCCESS;
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::GetStepInfo(
    u32 step, u32 stepNum, KfcNhrStepInfo& stepInfo) const
{
    const u32 deltaRank = 1U << (stepNum - 1U - step);
    const u32 deltaSlice = 1U << (stepNum - step);
    stepInfo.step = step;
    stepInfo.myRank = mySubCommRank_;
    stepInfo.toRank = (mySubCommRank_ + deltaRank) % tempRankSize_;
    stepInfo.fromRank = (mySubCommRank_ + tempRankSize_ - deltaRank) % tempRankSize_;
    stepInfo.nSlices = (tempRankSize_ - 1U + deltaRank) / deltaSlice;
    u32 txSlice = mySubCommRank_;
    u32 rxSlice = stepInfo.fromRank;
    for (u32 i = 0; i < stepInfo.nSlices; ++i) {
        stepInfo.txSliceIdxs.push_back(txSlice);
        stepInfo.rxSliceIdxs.push_back(rxSlice);
        txSlice = (txSlice + tempRankSize_ - deltaSlice) % tempRankSize_;
        rxSlice = (rxSlice + tempRankSize_ - deltaSlice) % tempRankSize_;
    }
    return HCCL_SUCCESS;
}

inline uint32_t CcuTempKfcAllGatherNHR1DMem2MemBase::RemoteRankIdToSubRank(uint32_t remoteRankId) const
{
    const auto& ranks = subCommRanks_[0];
    const auto it = std::find(ranks.begin(), ranks.end(), remoteRankId);
    return it == ranks.end() ? 0U : static_cast<uint32_t>(std::distance(ranks.begin(), it));
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::KernelNumFromDie(
    HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32& dieNum,
    u32& enableDieId) const
{
    (void)comm;
    (void)rankIdToChannelDesc;
    dieNum = 1U;
    enableDieId = 0;
    return HCCL_SUCCESS;
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::PartitionChannelsByDie(
    HcclComm comm, std::vector<KfcNhrStepInfo>& stepInfoVector, std::map<u32, u32>& rank2ChannelIdx, u32 dieNum,
    u32 enableDieId, std::vector<std::vector<HcclChannelDesc>>& channelsPerDie) const
{
    (void)comm;
    (void)stepInfoVector;
    (void)rank2ChannelIdx;
    (void)dieNum;
    (void)enableDieId;
    (void)channelsPerDie;
    return HCCL_SUCCESS;
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::KernelRun(
    const OpParam& param, const TemplateDataParams& templateDataParams, TemplateResource& templateResource)
{
    // 每轮参数由 AIV 侧 prepare 写入 xnData 队列，由 KFC server 消费。
    (void)param;
    (void)templateDataParams;
    (void)templateResource;
    return HCCL_SUCCESS;
}

inline HcclResult CcuTempKfcAllGatherNHR1DMem2MemBase::GetRes(AlgResourceRequest& resourceRequest) const
{
    resourceRequest.slaveThreadNum = 0;
    resourceRequest.notifyNumOnMainThread = 0;
    resourceRequest.notifyNumPerThread.assign(resourceRequest.slaveThreadNum, 1);
    return HCCL_SUCCESS;
}

inline u64 CcuTempKfcAllGatherNHR1DMem2MemBase::GetThreadNum() const { return 1; }

inline u64 CcuTempKfcAllGatherNHR1DMem2MemBase::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    (void)inBuffType;
    (void)outBuffType;
    return 0;
}

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MEM2MEM_BASE_H
