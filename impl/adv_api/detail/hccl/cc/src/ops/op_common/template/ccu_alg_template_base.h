/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_CCU_ALG_TEMPLATE_BASE
#define HCCL_CCU_ALG_TEMPLATE_BASE

#include <algorithm>
#include <array>
#include <set>
#include <string>

#include "template_utils.h"
#include "alg_param.h"

namespace mc2_ops_hccl {

constexpr uint32_t CCU_DIE_NUM_MAX_2 = 2;
// A2A/A2AV MultiLink（2Die 壳）的三 kernel 槽位与槽位上限，迁自 hccl ccu_alg_template_base.h
constexpr uint32_t MAX_KERNEL_NUM_2DIE = 3;
constexpr uint32_t KERNEL_FULLMESH = 0;
constexpr uint32_t KERNEL_CLOS_MAJOR = 1;
constexpr uint32_t KERNEL_CLOS_MINOR = 2;

class CcuAlgTemplateBase {
public:
    explicit CcuAlgTemplateBase();
    explicit CcuAlgTemplateBase(
        const OpParam& param, const u32 rankId, // 传通信域的rankId，userRank
        const std::vector<std::vector<u32>>& subCommRanks);

    virtual ~CcuAlgTemplateBase();

    virtual std::string Describe() const = 0;

    virtual HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest);
    virtual HcclResult KernelRun(
        const OpParam& param, const TemplateDataParams& templateDataParams, TemplateResource& templateResource);
    virtual HcclResult FastLaunch(const OpParam& param, const TemplateFastLaunchCtx& tempFastLaunchCtx);

    virtual HcclResult GetRes(AlgResourceRequest& resourceRequest) const;
    virtual u64 GetThreadNum() const;

    virtual u64 CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType);

    uint64_t PointerToAddr(const void* pointer) const;

    HcclResult GetToken(const BuffInfo& buffinfo, uint64_t& token) const;

    HcclResult GetChannelDieId(
        HcclComm comm, uint32_t rankId, const HcclChannelDesc& channelDesc, uint32_t& dieId) const;

    // 查询 channel 本端 endpoint 的带宽系数（2die 场景按带宽比切分数据，SoleNHR 用）
    HcclResult GetChannelBwCoeff(
        HcclComm comm, uint32_t rankId, const HcclChannelDesc& channelDesc, uint32_t& bwCoeff) const;

    // 跨框 die0 连 die1 场景下，将出框端口数多的 die 的 channel 组放在前面，避免建链失败
    HcclResult ReverseChannelPerDieIfNeed(
        const HcclComm comm, const u32 myRankId, std::vector<std::vector<HcclChannelDesc>>& channelsPerDie) const;

protected:
    OpMode opMode_ = OpMode::OPBASE;
    u32 myRank_ = INVALID_VALUE_RANKID;
    u32 root_ = 0;
    u32 templateRankSize_ = 0;
    uint64_t scratchBufferSize_ = 0;
    HcclDataType dataType_ = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclReduceOp reduceOp_ = HcclReduceOp::HCCL_REDUCE_RESERVED;
    BuffInfo buffInfo_{};
    std::vector<std::vector<u32>> subCommRanks_;

    /*
     * 查询 targetRankId 在 subCommRanks[0](0级子通信域rank表)中的下标;
     * 未找到时返回 fallback, 等价于原"if (it != ranks.end()) { xxx_ = distance; }"
     * 找到才赋值的语义(调用方传成员自身当前值作 fallback)。
     */
    static u32 CalcRankIdxInSubComm(u32 targetRankId, const std::vector<std::vector<u32>>& subCommRanks, u32 fallback)
    {
        const std::vector<u32>& ranks = subCommRanks[0];
        auto it = std::find(ranks.begin(), ranks.end(), targetRankId);
        return (it != ranks.end()) ? static_cast<u32>(std::distance(ranks.begin(), it)) : fallback;
    }

    HcclResult RestoreChannelMap(
        const std::vector<HcclChannelDesc>& channelDescs,
        std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc) const;

    HcclResult SelectChannelToVec(
        const HcclComm comm, const u32 myRankId, const u32 rmtRankId,
        const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, const u32 dieId,
        std::map<u32, u32>& rank2ChannelIdx, std::vector<HcclChannelDesc>& channels) const;

    HcclResult GetDieInfoFromChannelDescs(
        const HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32 myRankId,
        uint32_t& dieNum, uint32_t& dieId) const;

protected:
    // ========================================================================
    // 以下五件为 A2A/A2AV MultiLink 迁移补齐（迁自 hccl ccu_alg_template_base.{h,cc}，
    // 两壳共用；§8 微重构 S2 的 CalcDieOrganizedKernels 是对这批函数的再归一，
    // 届时本段顺势改挂，迁移期保持 hccl 原形态直迁）
    // ========================================================================

    // 按 dieSplitRatio(bwCoeff 带宽比)计算两个有效 DIE 通道组的劈分比
    static HcclResult CalcDieSplitRatio(
        HcclComm comm, uint32_t myRank, bool is2Plus6, const std::vector<HcclChannelDesc>& majorChs,
        const std::vector<HcclChannelDesc>& minorChs, double& ratio);

    // 按 dieId 将 channel 分类：单 channel 的归入 singleChByDie（框内 mesh 链路），
    // 多 channel 的归入 multiChByDie（CLOS 跨框链路）。若任一远端 rank 有多 channel，
    // 则判定为 2Plus6 拓扑。closPeers(可选)收集所有 CLOS 远端 rank
    static HcclResult SplitChannelsByDie(
        HcclComm comm, uint32_t myRank, std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc,
        std::map<uint32_t, std::vector<HcclChannelDesc>>& singleChByDie,
        std::map<uint32_t, std::vector<HcclChannelDesc>>& multiChByDie, bool& is2Plus6,
        std::set<u32>* closPeers = nullptr);

    // 将 SplitChannelsByDie 的结果分配到具体 kernel 槽位（FULLMESH/CLOS_MAJOR/CLOS_MINOR），
    // FULLMESH 恒含 myRank 用于本地拷贝
    static HcclResult PartitionChannelsFor2Die(
        HcclComm comm, const std::map<uint32_t, std::vector<HcclChannelDesc>>& singleChByDie,
        const std::map<uint32_t, std::vector<HcclChannelDesc>>& multiChByDie, bool is2Plus6, uint32_t myRank,
        uint32_t& kernelCount, uint32_t& fullmeshDieId,
        std::array<std::vector<HcclChannelDesc>, MAX_KERNEL_NUM_2DIE>& kernelChannels,
        std::array<std::vector<u32>, MAX_KERNEL_NUM_2DIE>& kernelRankGroup, const std::string& tag);

    // 查询 myRank 与 remoteRank 在 net layer 0 上是否有链路
    static HcclResult HasLinkOnNetLayer0(HcclComm comm, uint32_t myRank, uint32_t remoteRank, bool& hasLink);

    // 对所有 CLOS kernel 执行对称重排（以 myRank 为中心按距离从近到远，A→B 与 B→A
    // 落同一 batch 保证双向对称）并打印 rankGroup 日志；FULLMESH kernel 不重排仅打印
    static HcclResult ReorderAndLogKernelGroups(
        uint32_t myRank, uint32_t rankSize, bool is2Plus6, uint32_t kernelCount,
        std::array<std::vector<HcclChannelDesc>, MAX_KERNEL_NUM_2DIE>& kernelChannels,
        std::array<std::vector<u32>, MAX_KERNEL_NUM_2DIE>& kernelRankGroup, const std::string& tag);

    // Pure CLOS dual-die has two CLOS kernels and no FULLMESH slot. Reorder both
    // groups before appending the local self-copy rank.
    static HcclResult ReorderPureClosKernelGroups(
        uint32_t myRank, uint32_t rankSize, uint32_t kernelCount,
        std::array<std::vector<HcclChannelDesc>, MAX_KERNEL_NUM_2DIE>& kernelChannels,
        std::array<std::vector<u32>, MAX_KERNEL_NUM_2DIE>& kernelRankGroup, const std::string& tag);
};
} // namespace mc2_ops_hccl
#endif // HCCLV2_CCU_ALG_TEMPLATE_BASE
