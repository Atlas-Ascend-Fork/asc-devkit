/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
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
    HcclResult PartitionChannels(
        HcclComm comm, const std::vector<HcclChannelDesc>& channelDescs,
        std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc);

    bool is2Plus6_ = false;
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
