/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCLV2_CCU_TEMP_ALL_TO_ALL_V_MESH_1D_2DIE_H_
#define HCCLV2_CCU_TEMP_ALL_TO_ALL_V_MESH_1D_2DIE_H_

#include <array>
#include <set>
#include "utils.h"
#include "ccu_alg_template_base.h"

namespace mc2_ops_hccl {

using RankId = u32;
using RankGroup = std::vector<RankId>;

// A2AV MultiLink（CcuSchedAllToAllVSoleMeshMultiLink）模板壳，迁自 hccl
// ccu_temp_all_to_all_v_mesh1d_2Die.{h,cc}（hccl 拷贝派生态，两件间 Base 化留 §8 微重构；
// A2A 版为等长 slice 数据面，本件为 per-peer 变长数据面）。
// hccl 版的 Mesh2DieCacheCtx/SaveCacheCtx/LoadCacheCtx 缓存件不迁：其服务 host 直发链的
// FastLaunch 恢复（rankGroup 经 engine ctx 反序列化）；MC2 的 CCU 走 KFC server 常驻模型，
// rankGroup 在资源期随 kernelArg 继承进 server（CcuTempKfcServer 改写），缓存件无消费方。
// 同因不迁：KernelRun/FastLaunch 直发体、SetA2ASendRecvInfo 注入链（per-peer 变长信息
// 改由 AIV prepare 写 msgExt、kernel 直址读）。
//
// MultiLink 语义 = "每对 rank 间可用物理并行通道全部参与搬运"（承诺结果、不承诺机制）。
// 本模板按链路供给分两种形态，在 [die 分桶段] 内按 level0 形态分派（与 A2A 版同构）：
//  形态①（多层 MESH_1D，如 PC16）：每对端单通道，SplitChannelsByDie → PartitionChannelsFor2Die
//    → 对称重排；FULLMESH 槽位（含自拷贝）+ CLOS_MAJOR 槽位。
//  形态②（单层 CLOS 双 die，如大禹纯 CLOS）：对 DIE0/DIE1 各建一次链，每对端在两个 die 上各
//    一条通道；按通道所在 die 归两桶（不进 SplitChannelsByDie/is2Plus6 判定），同一对端可同时
//    出现在两个 kernel 的 rankGroup。AIV prepare 为两个 die 生成不重叠的 per-peer msgExt 表，
//    自拷贝与远端 payload 使用同一带宽比例切分，两个 kernel 都保留本 rank 槽位。
class CcuTempAlltoAllVMesh1D2Die : public CcuAlgTemplateBase {
public:
    CcuTempAlltoAllVMesh1D2Die() = default;
    explicit CcuTempAlltoAllVMesh1D2Die(
        const OpParam& param, RankId rankId, const std::vector<std::vector<u32>>& subCommRanks);
    ~CcuTempAlltoAllVMesh1D2Die() override;

    std::string Describe() const override
    {
        return StringFormat("Template of alltoallv ccu mesh 1D 2Die with rankSize[%u]", templateRankSize_);
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;

private:
    // 形态①（多层 MESH_1D）：SplitChannelsByDie → PartitionChannelsFor2Die → 对称重排
    HcclResult PartitionChannels(
        HcclComm comm, const std::vector<HcclChannelDesc>& channelDescs,
        std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc);
    // 形态②（单层 CLOS 双 die）：按通道所在 die 归桶；channelDescs 须为 DIE0 组后接 DIE1 组
    HcclResult PartitionChannelsByChannelDie(
        const std::vector<HcclChannelDesc>& channelDescs, uint32_t die0ChannelCount);

    bool is2Plus6_ = false;
    bool splitByDie_ = false;
    uint32_t kernelCount_ = 2;
    uint32_t fullmeshDieId_ = 0;
    double dieSplitRatio_ = 1.0;

    std::array<std::vector<HcclChannelDesc>, MAX_KERNEL_NUM_2DIE> kernelChannels_;
    std::array<RankGroup, MAX_KERNEL_NUM_2DIE> kernelRankGroup_;
    std::array<bool, MAX_KERNEL_NUM_2DIE> kernelWithMyRank_ = {true, false, false};
    std::map<uint32_t, std::vector<HcclChannelDesc>> rankIdToChannelDesc_;
    std::set<RankId> closPeers_;
};

} // namespace mc2_ops_hccl
#endif // HCCLV2_CCU_TEMP_ALL_TO_ALL_V_MESH_1D_2DIE_H_
