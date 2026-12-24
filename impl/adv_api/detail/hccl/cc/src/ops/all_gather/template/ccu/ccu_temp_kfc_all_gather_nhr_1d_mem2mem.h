/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MEM2MEM_H
#define HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MEM2MEM_H

#include "utils.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem_base.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {

// CcuSchedAllGatherSequenceMeshNHR 的 sequence 子类型（KFC dispatch 消费；Parallel=4）。
// 段序：mission 0 inter（lane NHR）先跑并置帧内 nhr 相位完成旗标，mission 1 intra（框内
// Mesh 散布）轮询该旗标后开跑——两级接力由旗标保证，非 mission 并发。
constexpr uint32_t KFC_SEQUENCE_ALL_GATHER_SUB_TYPE = 5U;

// 只在 Host 上构建两阶段 CCU 程序时读取。运行时地址/长度仍从 XN 队列读取。
// 两级 rank 布局（矩形 row-major，executor CalcRes 侧校验）：inter 段的 lane 步进/通道信息
// 仍由 NHR 源 kernelArg（stepInfoVector/rank2ChannelIdx）继承，本结构只补 Mesh 段所需的层级量。
struct KfcSequenceAllGatherArg {
    uint32_t rankSizeLevel0 = 0;
    uint32_t rankIdxLevel0 = 0;
    uint32_t rankSizeLevel1 = 0;
    uint32_t rankIdxLevel1 = 0;
};

// CcuSchedAllGatherSoleNHR / CcuSchedAllGatherParallelMeshNHR（缺口②，PC16 两层 Mesh plain 档）
// 的 inter 槽位 KFC template。kernelFuncName 占位符由 CcuTempKfcServer::CalcRes
// 替换为 CcuKernelKfcServer；stepInfoVector/rank2ChannelIdx 经 algArg 透明传递机制下发。
struct CcuKernelArgKfcAllGatherNHR1DMem2Mem : CcuKernelArgBase {
    uint64_t rankSize = 0;
    uint32_t rankId = 0;
    // D4 双 die：die 维编号/总数（双 die 时每 die 一份 kernelInfo，axisId 区分实例）
    uint32_t axisId = 0;
    uint32_t axisSize = 1;
    OpParam opParam;
    std::vector<KfcNhrStepInfo> stepInfoVector;
    std::map<uint32_t, uint32_t> rank2ChannelIdx;
    std::vector<std::vector<uint32_t>> subCommRanks;
};

// plain 薄类（每对端 1 条链路、双 die 探测拆 kernel）：建链注入 CalcChannelRequestNhr，
// override KernelNumFromDie/PartitionChannelsByDie 声明多 die 支持（grep 二值判定）
class CcuTempKfcAllGatherNHR1DMem2Mem : public CcuTempKfcAllGatherNHR1DMem2MemBase {
public:
    CcuTempKfcAllGatherNHR1DMem2Mem() = default;
    CcuTempKfcAllGatherNHR1DMem2Mem(
        const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks);
    ~CcuTempKfcAllGatherNHR1DMem2Mem() override = default;

    std::string Describe() const override
    {
        return StringFormat("Template of KFC AllGather NHR1D Mem2Mem with tempRankSize [%u].", subCommRanks_[0].size());
    }

    // 双注册 executor（AICPU+CCU 共用 InsV2AllGatherSequenceExecutorAicpu 模板实例化）的通道
    // 注入接口占位：CCU-KFC 路径 kernel 自持通道、不走 host 侧 channel map，此空实现仅为满足
    // 模板实例化（MultiJetty/Kfc RS 系模板同款）；CCU 路径运行时不会调到（isCcu 分支跳过）。
    HcclResult SetchannelsPerRank(const std::map<u32, std::vector<ChannelInfo>>& channels) const
    {
        (void)channels;
        return HCCL_SUCCESS;
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;

protected:
    // die 声明位（注入点2 override）：从 channelDesc 探测 die 数（RS SoleNHR 2Die 先例）并校验
    HcclResult KernelNumFromDie(
        HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32& dieNum,
        u32& enableDieId) const override;

    // 注入点3 override：按 step 序列逐个选 from/to 的 channel（单 die 用 enableDieId 的链路；
    // 双 die 加两个 die 的链路，供跨框 die0 连 die1 场景两条链路并存）——RS 2die 同构
    HcclResult PartitionChannelsByDie(
        HcclComm comm, std::vector<KfcNhrStepInfo>& stepInfoVector, std::map<u32, u32>& rank2ChannelIdx, u32 dieNum,
        u32 enableDieId, std::vector<std::vector<HcclChannelDesc>>& channelsPerDie) const override;

    // 通信对象口径（override）：toRank/fromRank 是建链侧与 kernel 侧的共同查找键
    // （SelectChannelToVec 的 rankIdToChannelDesc 查表、rank2ChannelIdx 的键、kernel 的
    // rank2ChannelIdx->at(toRank) 三者同键空间），须为通信域真实 rankid——对齐 hccl
    // GetStepInfo 末行的"虚拟 rankid → 真实 rankid"换算；基类的虚拟 rankid 口径仅供
    // rank2ChannelIdx 以 sub-rank 为键的 MultiJetty 形态使用，勿混
    HcclResult GetStepInfo(u32 step, u32 stepNum, KfcNhrStepInfo& stepInfo) const override;

private:
    // 对端 rank -> 通道描述列表（RestoreChannelMap 填充，PartitionChannelsByDie 消费；与 hccl/RS 2die 模板同构）
    std::map<u32, std::vector<HcclChannelDesc>> rankIdToChannelDesc_;
};

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MEM2MEM_H
