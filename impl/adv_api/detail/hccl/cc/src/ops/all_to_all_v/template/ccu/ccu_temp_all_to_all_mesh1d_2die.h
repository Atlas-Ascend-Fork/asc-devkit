/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCLV2_CCU_TEMP_ALL_TO_ALL_MESH_1D_2DIE_H_
#define HCCLV2_CCU_TEMP_ALL_TO_ALL_MESH_1D_2DIE_H_

#include <array>
#include "utils.h"
#include "ccu_alg_template_base.h"

namespace mc2_ops_hccl {

using RankId = u32;
using RankGroup = std::vector<RankId>;

// A2A MultiLink（CcuSchedAllToAllSoleMeshMultiLink）模板壳，迁自 hccl
// ccu_temp_all_to_all_mesh1d_2Die.{h,cc}（hccl 拷贝派生态，两件间 Base 化留 §8 微重构；
// A2AV 版变长数据面不同，本件数据面为等长 slice）。
// sole executor 喂一个全域域表（TopoMatch1D 扁平结构），跨框拆分在模板内 die 分桶完成，
// 非 executor 域编排。
//
// MultiLink 语义 = "每对 rank 间可用物理并行通道全部参与搬运"（承诺结果、不承诺机制）。
// 本模板按链路供给分两种形态，在 [die 分桶段] 内按 level0 形态分派：
//  形态①（多层 MESH_1D，如 PC16）：每对端单通道，SplitChannelsByDie → PartitionChannelsFor2Die
//    → 对称重排；FULLMESH 槽位（含自拷贝）+ CLOS_MAJOR 槽位。
//  形态②（单层 CLOS 双 die，如大禹纯 CLOS）：对 DIE0/DIE1 各建一次链，每对端在两个 die 上各
//    一条通道；按通道所在 die 归两桶（不进 SplitChannelsByDie/is2Plus6 判定），同一对端可同时
//    出现在两个 kernel 的 rankGroup。两个 kernel 通过共享帧中的 die-specific slice 参数处理
//    不重叠的数据段；两个 kernel 都保留本 rank 槽位执行各自的 self-copy 分片。
class CcuTempAllToAllMesh1D2Die : public CcuAlgTemplateBase {
public:
    CcuTempAllToAllMesh1D2Die() = default;
    explicit CcuTempAllToAllMesh1D2Die(
        const OpParam& param, RankId rankId, const std::vector<std::vector<u32>>& subCommRanks);
    ~CcuTempAllToAllMesh1D2Die() override;

    std::string Describe() const override
    {
        return StringFormat("Template of alltoall ccu mesh 2Die with rankSize[%u]", templateRankSize_);
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;

private:
    // 形态①（多层 MESH_1D）：SplitChannelsByDie → PartitionChannelsFor2Die → 对称重排
    HcclResult PartitionChannels(HcclComm comm, std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc);
    // 形态②（单层 CLOS 双 die）：按通道所在 die 归桶；channelDescs 须为 DIE0 组后接 DIE1 组
    HcclResult PartitionChannelsByChannelDie(
        HcclComm comm, const std::vector<HcclChannelDesc>& channelDescs, uint32_t die0ChannelCount);

    bool is2Plus6_ = false;
    bool splitByDie_ = false;
    uint32_t kernelCount_ = 2;
    uint32_t fullmeshDieId_ = 0;
    double dieSplitRatio_ = 1.0;
    std::array<bool, MAX_KERNEL_NUM_2DIE> kernelWithMyRank_ = {true, false, false};
    std::array<std::vector<HcclChannelDesc>, MAX_KERNEL_NUM_2DIE> kernelChannels_;
    std::array<std::vector<RankId>, MAX_KERNEL_NUM_2DIE> kernelRankGroup_;
    std::map<u32, std::vector<HcclChannelDesc>> rankIdToChannelDesc_;
};

} // namespace mc2_ops_hccl
#endif // HCCLV2_CCU_TEMP_ALL_TO_ALL_MESH_1D_2DIE_H_
