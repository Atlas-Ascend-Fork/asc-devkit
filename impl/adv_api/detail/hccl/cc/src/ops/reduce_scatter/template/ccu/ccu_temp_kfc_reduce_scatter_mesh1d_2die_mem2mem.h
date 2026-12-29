/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_MESH_1D_2DIE_MEM2MEM_H
#define HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_MESH_1D_2DIE_MEM2MEM_H

#include "utils.h"
#include "ccu_alg_template_base.h"
#include "kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"

namespace mc2_ops_hccl {

// SoleMesh2Die（成员划分双 mission）的注册期 kernelArg：subRankGroup 为本 die 组成员表（meshDie 组
// 含自己、closDie 组不含，两组并集恰覆盖全通信域一次）。kernel 职责由两个独立布尔量决定：
// isReduceToOutput 按中段槽归属赋值，只决定部分和写到哪（组内含 rankSize/2 成员的一侧=false 写中段槽，
// 另一侧=true 写 output）；isMerger 按 die 赋值（meshDie 一侧=true），决定谁等旗标后合并、谁置旗标。
// 两者在 frame-1 的 rank 上取值相反：meshDie 一侧写中段槽并合并，closDie 一侧写 output 并置旗标。
struct CcuKernelArgKfcReduceScatterMesh1D2Die : CcuKernelArgBase {
    u32 rankSize = 0; // 全通信域规模（scratch 槽号与中段槽 rankSize/2 按全局 rank 编号）
    u32 rankId = 0;   // 本卡全局 rank
    bool isReduceToOutput = false; // 中段槽组=false（写中段槽），另一组=true（写 output）
    bool isMerger = false;         // meshDie 一侧=true（等旗标后合并），另一侧=false（置旗标）
    std::vector<u32> subRankGroup; // 本 die 组成员表（meshDie 组含自己，追加在组尾）
    OpParam opParam{};
    std::vector<std::vector<u32>> subCommRanks;
};

// KFC 版 ReduceScatter Mesh 1D 2Die Mem2Mem 模板（CcuSchedReduceScatterSoleMesh2Die）：
// CalcRes 与 hccl CcuTempReduceScatterMeshMem2Mem1D2Die 终版对照（Mesh1D 建链、按本端 endpoint dieId
// 分桶、meshDieId 判定、{meshDieId, closDieId} 顺序双 kernelInfo）；Per-round 参数由 AIV prepare 写入
// HBM xnData、KFC server dispatch 逐槽转发，KernelRun 保持空实现（KFC 铁律）。
class CcuTempKfcReduceScatterMesh1D2DieMem2Mem : public CcuAlgTemplateBase {
public:
    CcuTempKfcReduceScatterMesh1D2DieMem2Mem() = default;
    explicit CcuTempKfcReduceScatterMesh1D2DieMem2Mem(
        const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks);
    ~CcuTempKfcReduceScatterMesh1D2DieMem2Mem() override = default;

    std::string Describe() const override
    {
        return StringFormat("Template of KFC ReduceScatter Mesh1D 2Die Mem2Mem with tempRankSize [%u].", tempRankSize_);
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;
    HcclResult KernelRun(
        const OpParam& param, const TemplateDataParams& templateDataParams,
        TemplateResource& templateResource) override;
    HcclResult GetRes(AlgResourceRequest& resourceRequest) const override;
    u64 GetThreadNum() const override;
    u64 CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType) override;

private:
    // 与 hccl ClassifyChannelsByDie 对照：按对端链路总数分单链/多链，链路 dieId 取本端 endpoint
    HcclResult ClassifyChannelsByDie(
        HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc,
        std::map<u32, std::vector<HcclChannelDesc>>& singleChByDie,
        std::map<u32, std::vector<HcclChannelDesc>>& multiChByDie, bool& hasMultiChannel) const;
    // mesh1d+clos 二级拓扑：mesh 单链路给 meshDieId，clos 多链路对端的链路只给非 meshDieId 桶
    HcclResult PartitionByMesh1dClos(
        const std::map<u32, std::vector<HcclChannelDesc>>& singleChByDie,
        const std::map<u32, std::vector<HcclChannelDesc>>& multiChByDie, u32& meshDieId,
        std::vector<std::vector<HcclChannelDesc>>& channelsPerDie,
        std::vector<std::vector<u32>>& rankGroupPerDie) const;
    // two_die_regular 拓扑：两桶均单链路，链路数少的桶为 meshDieId（7 mesh < 8 clos）
    HcclResult PartitionByTwoDieRegular(
        const std::map<u32, std::vector<HcclChannelDesc>>& singleChByDie, u32& meshDieId,
        std::vector<std::vector<HcclChannelDesc>>& channelsPerDie,
        std::vector<std::vector<u32>>& rankGroupPerDie) const;
    // 源 kernelInfo 组装：注册期常量放进 kernelArg，通道取该 die 的桶
    HcclResult BuildKernelInfo(
        bool isReduceToOutput, bool isMerger, const std::vector<u32>& rankGroup,
        const std::vector<HcclChannelDesc>& channels, const OpParam& param, CcuKernelInfo& kernelInfo) const;
    // 分桶后校验：成员不重不漏、每桶通道数等于非自身成员数、组人数不超过 kernel 单次归约路数
    HcclResult ValidateGroups(
        const std::vector<std::vector<HcclChannelDesc>>& channelsPerDie,
        const std::vector<std::vector<u32>>& rankGroupPerDie) const;
    // 分桶入口：两桶非空校验（SINGLE_DIE 不放行）、myRank_ 追加 meshDie 组尾、组成员不重不漏校验
    HcclResult PartitionChannels(
        HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32& meshDieId,
        std::vector<std::vector<HcclChannelDesc>>& channelsPerDie,
        std::vector<std::vector<u32>>& rankGroupPerDie) const;

    uint32_t tempRankSize_ = 0;
};

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_MESH_1D_2DIE_MEM2MEM_H
