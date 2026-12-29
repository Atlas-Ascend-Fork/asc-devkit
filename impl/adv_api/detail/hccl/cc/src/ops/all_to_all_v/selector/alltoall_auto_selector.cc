/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "alltoall_auto_selector.h"
#include "selector_registry.h"

namespace mc2_ops_hccl {

constexpr uint32_t CONCURRENT_RANK_LIMIT = 4;
constexpr uint64_t CONCURRENT_COUNT_LIMIT = 512;
constexpr uint64_t BIG_DATA_SIZE_LIMIT = 512;
constexpr u32 TOPO_LEVEL_NUM_3 = 3;
constexpr uint64_t SMALL_COUNT_16M = 16 * 1024 * 1024;
constexpr uint32_t CCU_MESH1D_MAX_RANK_SIZE = 16; // uint16_t event mask 最多支持 16 rank
// 大禹纯 CLOS 单层 CCU 上限：event mask 已按 16 rank 一组拆分（ccu_kernel_all_to_all_mesh1d.cc），
// 通道数组受 CcuKernelArgBase::channels[CCU_MAX_RANK_SIZE] 限制（CCU_MAX_RANK_SIZE=64）
constexpr uint32_t CCU_CLOS_MAX_RANK_SIZE = 64;
// 多级 level0 MESH_1D 的 CCU 上限（MultiLink 2Die 壳）：与 A2AV 版 A2AV_CCU_MAX_RANK_SIZE、
// hccl A2A_CCU_MAX_RANK_SIZE 同值；TopoPattern 的 SetRankSize 上界须同步
constexpr uint32_t A2A_CCU_MAX_RANK_SIZE = 64;

namespace {
bool IsDevType960() { return false; } // 960设备类型检测待实现
} // namespace

uint64_t AlltoAllAutoSelector::CalcDataSize(const OpParam& opParam, const TopoInfoWithNetLayerDetails* topoInfo) const
{
    uint32_t dataTypeSize = DATATYPE_SIZE_TABLE[opParam.all2AllDataDes.sendType];
    uint64_t* sendCountPtr = reinterpret_cast<uint64_t*>(opParam.all2AllVDataDes.sendCounts);
    if (sendCountPtr == nullptr) {
        return 0;
    }
    return *sendCountPtr * dataTypeSize * topoInfo->userRankSize;
}

SelectorStatus AlltoAllAutoSelector::SelectMultiLevelAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, std::string& selectAlgName) const
{
    if (topoInfo->level0Topo == Level0Shape::MESH_1D) {
        // 多级 MESH_1D → MultiLink（已注册：CcuTempAllToAllMesh1D2Die 2Die 壳）。CCU 路径无回退，
        // 模板处理不了的拓扑须在选择期拒绝，而非落到资源阶段报错（rank 上限 / 2Die / pcieMix
        // 三条与 A2AV 版多级分支逐条对齐；int8 为 A2AV 专属门，A2A 现役件与 hccl attrs 均无此口径）
        if (topoInfo->userRankSize > A2A_CCU_MAX_RANK_SIZE) {
            HCCL_WARNING(
                "[AlltoAllAutoSelector][%s] rankSize[%u] exceeds A2A_CCU_MAX_RANK_SIZE[%u] in multi-level "
                "topo.",
                __func__, topoInfo->userRankSize, A2A_CCU_MAX_RANK_SIZE);
            return SelectorStatus::NOT_MATCH;
        }
        // 2Die 形态：每对端跨两 die 各一条链路时被判为 2Plus6（三 kernel），超 KFC 双 mission 上限；
        // level0 meshType 为 TWO_DIE_* 的拓扑不在本算法支持面内，与 A2AV 版契约一致
        if (topoInfo->level0MeshType == Level0MeshType::TWO_DIE_REGULAR ||
            topoInfo->level0MeshType == Level0MeshType::TWO_DIE_NOT_REGULAR) {
            HCCL_WARNING(
                "[AlltoAllAutoSelector][%s] 2-die level0 mesh is not supported by SoleMesh in multi-level "
                "topo.",
                __func__);
            return SelectorStatus::NOT_MATCH;
        }
        if (topoInfo->level0PcieMix && !IsLayerAllConnetedWithTopo(topoInfo, 0, CommTopo::COMM_TOPO_1DMESH)) {
            HCCL_WARNING("[AlltoAllAutoSelector] pcie mixed topo is not fully connected with 1dmesh in multi-level "
                         "topo.");
            return SelectorStatus::NOT_MATCH;
        }
        selectAlgName = "CcuSchedAllToAllSoleMeshMultiLink";
        HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match [%s].", __func__, selectAlgName.c_str());
        return SelectorStatus::MATCH;
    }
    if (topoInfo->level0Topo == Level0Shape::CLOS) {
        // 多 server 纯 CLOS：L0 每框一个 CLOS 实例（多实例时 topoInstNum!=1 落到
        // CalcLevel0TopoShape 的默认 CLOS 兜底），L1 为覆盖通信域的单个跨框 CLOS 实例，
        // 故 topoLevelNums>1 与 level0Topo==CLOS 并存。
        // 建链层由模板侧的连通性探测决定（首个能到达全部对端的层，多 server 时为 L1）；
        // 解析到的层次为两实例（各覆盖半数 rank），L0 上跨框对端无路径。
        // 通道仍按 DIE1-only 建（单 kernel 全 channel 须同 die），选单 kernel 的 SoleMesh；
        // MultiLink 按双 die 建两次链，本形态用不上。
        // AICPU 侧同形态走 AicpuAllToAllSoleMesh（本文件 SelectAicpuAlgo 的
        // MESH_1D||CLOS 分支不判层数），两引擎口径一致。
        if (topoInfo->userRankSize > CCU_CLOS_MAX_RANK_SIZE) {
            HCCL_WARNING(
                "[AlltoAllAutoSelector][%s] rankSize[%u] exceeds CCU_CLOS_MAX_RANK_SIZE[%u] in multi-level clos.",
                __func__, topoInfo->userRankSize, CCU_CLOS_MAX_RANK_SIZE);
            return SelectorStatus::NOT_MATCH;
        }
        if (topoInfo->level0PcieMix) {
            // L0 混 PCIe 时 netLayer0 上无 UBC_CTP/UBC_TP 链路，OnDie 建链必失败且 CCU 无回退
            HCCL_WARNING(
                "[AlltoAllAutoSelector][%s] pcie mixed multi-level clos is not supported for ccu schedule mode.",
                __func__);
            return SelectorStatus::NOT_MATCH;
        }
        selectAlgName = "CcuSchedAllToAllSoleMesh";
        HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match [%s].", __func__, selectAlgName.c_str());
        return SelectorStatus::MATCH;
    }
    HCCL_WARNING("[AlltoAllAutoSelector] levelNum > 1 is not supported yet for 2d schedule mode.");
    return SelectorStatus::NOT_MATCH;
}

SelectorStatus AlltoAllAutoSelector::SelectMesh1DClosAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam, std::string& selectAlgName) const
{
    if (topoInfo->level0PcieMix) {
        if (IsLayerAllConnetedWithTopo(topoInfo, 0, CommTopo::COMM_TOPO_1DMESH)) {
            // 与单级 MESH_1D 分支命中同一算法/模板，rank 上限契约一致，超限前置拒绝（V 版同款）
            if (topoInfo->userRankSize > CCU_MESH1D_MAX_RANK_SIZE) {
                HCCL_WARNING(
                    "[AlltoAllAutoSelector][%s] rankSize[%u] exceeds CCU_MESH1D_MAX_RANK_SIZE[%u] under pcieMix.",
                    __func__, topoInfo->userRankSize, CCU_MESH1D_MAX_RANK_SIZE);
                return SelectorStatus::NOT_MATCH;
            }
            selectAlgName = "CcuSchedAllToAllSoleMesh";
            HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match[%s].", __func__, selectAlgName.c_str());
            return SelectorStatus::MATCH;
        }
        HCCL_WARNING("[AlltoAllAutoSelector] pcie mixed topo is not supported yet for ccu schedule mode.");
        return SelectorStatus::NOT_MATCH;
    }
    uint32_t dataTypeSize = DATATYPE_SIZE_TABLE[opParam.all2AllVDataDes.sendType];
    // 选择期（tiling）无真实计数，sendCounts 为 nullptr 时按 0 处理，统一走最小数据量路径；
    // AllToAll（非 AllToAllV）场景下各 rank 的 sendCount 相同，取 sendCounts[0] 作为代表
    const u64* sendCounts = static_cast<const u64*>(opParam.all2AllVDataDes.sendCounts);
    const uint64_t dataSize = (sendCounts == nullptr) ? 0U : sendCounts[0] * dataTypeSize;
    bool isMeshNumEqualToClosNum = false;
    CHK_PRT_RET(
        CheckMeshNumEqualToClosNum(topoInfo, isMeshNumEqualToClosNum) != HCCL_SUCCESS,
        HCCL_WARNING("[AlltoAllAutoSelector] CheckMeshNumEqualToClosNum failed."), SelectorStatus::NOT_MATCH);
    if ((isMeshNumEqualToClosNum == true) && (topoInfo->userRankSize <= CONCURRENT_RANK_LIMIT) &&
        (dataSize > BIG_DATA_SIZE_LIMIT)) {
        selectAlgName = "CcuSchedAllToAllSoleMeshConcurrent";
        HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match[%s].", __func__, selectAlgName.c_str());
    } else {
        selectAlgName = "CcuSchedAllToAllSoleMeshMultiJetty";
        HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match[%s].", __func__, selectAlgName.c_str());
    }
    return SelectorStatus::MATCH;
}

SelectorStatus AlltoAllAutoSelector::SelectSingleLevelAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam, std::string& selectAlgName) const
{
    if (topoInfo->level0Topo == Level0Shape::MESH_1D && topoInfo->userRankSize <= CCU_MESH1D_MAX_RANK_SIZE) {
        if (topoInfo->level0MeshType == Level0MeshType::TWO_DIE_REGULAR) {
            selectAlgName = "CcuSchedAllToAllSoleMesh2Die";
            HCCL_WARNING(
                "[AlltoAllAutoSelector][%s] algo[%s] not registered, not supported.", __func__, selectAlgName.c_str());
            return SelectorStatus::NOT_MATCH;
        }
        if (topoInfo->level0MeshType == Level0MeshType::TWO_DIE_NOT_REGULAR) {
            HCCL_WARNING("[AlltoAllAutoSelector][%s] unsupported mesh type TWO_DIE_NOT_REGULAR", __func__);
            return SelectorStatus::NOT_MATCH;
        }
        uint64_t dataSize = CalcDataSize(opParam, topoInfo);
        if (IsDevType960() && dataSize > SMALL_COUNT_16M && IsTwoLevelNetLayer(topoInfo)) {
            selectAlgName = "CcuSchedAllToAllSoleMeshConcur";
            HCCL_WARNING(
                "[AlltoAllAutoSelector][%s] algo[%s] not registered, not supported.", __func__, selectAlgName.c_str());
            return SelectorStatus::NOT_MATCH;
        } else {
            selectAlgName = "CcuSchedAllToAllSoleMesh";
        }
        return SelectorStatus::MATCH;
    }
    if (topoInfo->level0Topo == Level0Shape::MESH_1D_CLOS) {
        return SelectMesh1DClosAlgo(topoInfo, opParam, selectAlgName);
    }
    if (topoInfo->level0Topo == Level0Shape::CLOS && topoInfo->userRankSize <= CCU_CLOS_MAX_RANK_SIZE) {
        // 纯 CLOS 单层优先使用 MultiLink。模板按实际可用 DIE 建链，单 DIE 场景退化为单 kernel，
        // 双 DIE 场景按带宽比例切分每个对端的数据。
        // 仅 DIE1 8 口的 CcuSchedAllToAllSoleMesh 仍保留注册，可经 algConfig 强制指定。
        selectAlgName = "CcuSchedAllToAllSoleMeshMultiLink";
        HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match[%s].", __func__, selectAlgName.c_str());
        return SelectorStatus::MATCH;
    }
    HCCL_WARNING("[Algo][AlltoAllAutoSelector] algo is not supported yet for ccu_schedule mode, reset to default.");
    return SelectorStatus::NOT_MATCH;
}

SelectorStatus AlltoAllAutoSelector::SelectAicpuAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    (void)configAlgMap;
    CHK_PRT_RET(
        topoInfo == nullptr, HCCL_ERROR("[AlltoAllAutoSelector] topoInfo is nullptr."), SelectorStatus::NOT_MATCH);
    if (topoInfo->userRankSize <= 1U) {
        HCCL_WARNING(
            "[AlltoAllAutoSelector] rankSize[%u] is not supported by local AICPU AllToAll.", topoInfo->userRankSize);
        return SelectorStatus::NOT_MATCH;
    }
    if (topoInfo->level0Topo == Level0Shape::MESH_1D || topoInfo->level0Topo == Level0Shape::CLOS) {
        // Host tiling has no runtime count. Select the multi-channel token to allocate a resource upper bound.
        selectAlgName = "AicpuAllToAllSoleMesh";
        HCCL_INFO("[AlltoAllAutoSelector] Algo match[%s].", selectAlgName.c_str());
        return SelectorStatus::MATCH;
    } else if (topoInfo->level0Topo == Level0Shape::MESH_1D_CLOS) {
        // PCIE-SW定制机型，使用mesh1d算法
        if (topoInfo->level0PcieMix) {
            selectAlgName = "AicpuAllToAllSoleMesh";
            HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
            return SelectorStatus::MATCH;
        }
        // 注：多级 MESH_1D_CLOS 对齐 hccl 走 SoleMesh 被 executor 的双实例 hierarchy 契约阻塞
        // （TopoMatch1D 为扁平结构），保持既有行为：落入下方单级 Concurrent/UBX 判断
    }
    if (topoInfo->level0Topo != Level0Shape::MESH_1D_CLOS || topoInfo->level0PcieMix) {
        HCCL_WARNING(
            "[AlltoAllAutoSelector] rankSize[%u], level0Topo[%u] is not supported by local AICPU AllToAll.",
            topoInfo->userRankSize, static_cast<u32>(topoInfo->level0Topo));
        return SelectorStatus::NOT_MATCH;
    }
    bool isMeshNumEqualToClosNum = false;
    const HcclResult meshClosRet = CheckMeshNumEqualToClosNum(topoInfo, isMeshNumEqualToClosNum);
    CHK_PRT_RET(
        meshClosRet != HCCL_SUCCESS,
        HCCL_ERROR(
            "[AlltoAllAutoSelector] failed to compare Mesh/CLOS rank counts, ret[%d], level0Topo[%u], "
            "topoLevelNums[%u].",
            static_cast<int>(meshClosRet), static_cast<u32>(topoInfo->level0Topo), topoInfo->topoLevelNums),
        SelectorStatus::NOT_MATCH);
    // 选择期（tiling）无真实计数，sendCounts 为 nullptr 时按 0 处理，统一走最小数据量路径
    const auto* sendCounts = static_cast<const u64*>(opParam.all2AllVDataDes.sendCounts);
    const u64 sendCount0 = (sendCounts == nullptr) ? 0U : sendCounts[0];
    const bool concurrentCondition = isMeshNumEqualToClosNum && topoInfo->userRankSize <= CONCURRENT_RANK_LIMIT &&
                                     sendCount0 > CONCURRENT_COUNT_LIMIT;
    selectAlgName = concurrentCondition ? "AicpuAllToAllSoleMeshConcurrent" : "AicpuAllToAllSoleMeshMultiJetty";
    HCCL_INFO("[AlltoAllAutoSelector] Algo match[%s].", selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AlltoAllAutoSelector::SelectCcuScheduleAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    (void)configAlgMap;
    HCCL_DEBUG("[AlltoAllAutoSelector][%s] start, topoInfo levelNum[%u]", __func__, topoInfo->topoLevelNums);
    if (topoInfo->level2UbRtp) {
        HCCL_WARNING(
            "[AlltoAllAutoSelector][%s] ccu schedule is not supported with level2UbRtp, reset to default.", __func__);
        return SelectorStatus::NOT_MATCH;
    }
    if (topoInfo->topoLevelNums >= TOPO_LEVEL_NUM_3) {
        HCCL_WARNING(
            "[AlltoAllAutoSelector][%s] ccu schedule is not supported when topoLevelNums >= 3(levelNum[%u]), reset to "
            "default.",
            __func__, topoInfo->topoLevelNums);
        return SelectorStatus::NOT_MATCH;
    }
    CHK_PRT_RET(
        IsInputOutputOverlap(opParam) == true,
        HCCL_WARNING("[Algo][AlltoAllAutoSelector] ccu schedule does not support inplace alltoall."),
        SelectorStatus::NOT_MATCH);

    SelectorStatus status = (topoInfo->topoLevelNums > 1) ? SelectMultiLevelAlgo(topoInfo, selectAlgName) :
                                                            SelectSingleLevelAlgo(topoInfo, opParam, selectAlgName);
    if (status == SelectorStatus::MATCH) {
        HCCL_INFO("[AlltoAllAutoSelector][%s] Algo match [%s]", __func__, selectAlgName.c_str());
    }
    return status;
}

REGISTER_SELECTOR_BY_OPTYPE(HcclCMDType::HCCL_CMD_ALLTOALL, 18, AlltoAllAutoSelector);
} // namespace mc2_ops_hccl
