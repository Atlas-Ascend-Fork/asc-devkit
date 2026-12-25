/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "all_gather_auto_selector.h"
#include "selector_registry.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {
constexpr u64 AG_2D_SMALL_DATA_SIZE = 1024 * 1024;
constexpr u32 MAX_RANK_NUM_FOR_CONCURRENT_ALGO = 4;
constexpr u32 PCIE_BASIC_RS_MAX_DATA_SIZE = 4 * 1024 * 1024;
constexpr u64 OMNI_UBX_AG_DATA_SIZE = 16 * 1024 * 1024;
// 与 hccl all_gather_auto_selector.cc 的常量取值一致（CcuSchedAllGatherSoleNHR 选择链路）。
constexpr u32 TOPO_LEVEL_NUM_2 = 2;
constexpr u32 TOPO_LEVEL_NUM_3 = 3;
constexpr u32 MAX_RANK_NUM_FOR_SEQ_ALGO = 8;
constexpr u64 AG_CCU_CLOS_SMALL_DATA_SIZE = 1 * 1024 * 1024;
// CLOS 单层组网下 Mesh/NHR 选路阈值
constexpr u64 AG_CCU_CLOS_MESH_SMALL_DATA_SIZE = 2 * 1024 * 1024;
constexpr u64 AG_FLATTEN_MAX_DATA_SIZE = 128 * 1024;
constexpr u64 AG_CCU_SEQUENCE_MAX_DATA_SIZE = 4 * 1024 * 1024;
constexpr u32 AG_CCU_MAX_RANK_SIZE = 64;
constexpr u32 AG_CCU_RANK_SIZE = 32;
constexpr u64 AG_AICPU_SMALL_DATA_SIZE = 1 * 1024 * 1024;
constexpr u64 AG_AICPU_SEQUENCE_DATA_SIZE = 4ULL * 1024 * 1024 * 1024;
constexpr u64 AG_AICPU_1D_TWO_LEVEL_DATA_SIZE_THRESHOLD = 1ULL * 1024 * 1024 * 1024;
constexpr u64 AG_2P_DETOUR_DATA_SIZE = 4 * 1024 * 1024;

SelectorStatus AllGatherAutoSelector::SelectCcuMsAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    HCCL_DEBUG("[AllGatherAutoSelector][%s] start, topoInfo topoLevelNums[%u]", __func__, topoInfo->topoLevelNums);
    (void)configAlgMap;
    // Temporary KFC convergence: only enable single-level Mesh1D Mem2Mem before other CCU paths are verified.
    if (topoInfo->topoLevelNums > 1 || topoInfo->level0Topo != Level0Shape::MESH_1D) {
        HCCL_DEBUG("[AllGatherAutoSelector] only single level MESH_1D is supported for ccu_ms mode.");
        return SelectorStatus::NOT_MATCH;
    }
    if (IsInputOutputOverlap(opParam)) {
        HCCL_WARNING("[Algo][AllGatherAutoSelector] ccu_ms does not support inplace allgather.");
        return SelectorStatus::NOT_MATCH;
    }
    selectAlgName = "CcuSchedAllGatherSoleMesh";
    HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match [%s]", __func__, selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectMeshAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam, std::string& selectAlgName) const
{
    HCCL_DEBUG("[AllGatherAutoSelector][%s] start", __func__);
    // Temporary KFC convergence: keep ccu_ms selection on Mesh1D Mem2Mem only.
    if (topoInfo->level0Topo != Level0Shape::MESH_1D) {
        HCCL_DEBUG(
            "[AllGatherAutoSelector] Level0Topo[%u] is not supported for ccu_ms mode, reset to default.",
            topoInfo->level0Topo);
        return SelectorStatus::NOT_MATCH;
    }
    if (IsInputOutputOverlap(opParam)) {
        HCCL_WARNING("[Algo][AllGatherAutoSelector] ccu_ms does not support inplace allgather.");
        return SelectorStatus::NOT_MATCH;
    }
    selectAlgName = "CcuSchedAllGatherSoleMesh";
    HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectCcuScheduleUBXAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, std::string& selectAlgName, const u64 dataSize) const
{
    if (topoInfo->level0PcieMix) {
        if (IsLayerAllConnetedWithTopo(topoInfo, 0, CommTopo::COMM_TOPO_1DMESH)) {
            selectAlgName = "CcuSchedAllGatherSoleMesh";
            HCCL_INFO(
                "[KFC][AllGather][Select] pcie mix with full-mesh interconnect, algorithm[%s], "
                "level0Topo[%u], userRankSize[%u]",
                selectAlgName.c_str(), static_cast<uint32_t>(topoInfo->level0Topo), topoInfo->userRankSize);
            return SelectorStatus::MATCH;
        }
        HCCL_WARNING("[AllGatherAutoSelector] pcie mixed topo is not supported yet for ccu schedule mode.");
        return SelectorStatus::NOT_MATCH;
    }
    bool meshNumEqualsClosNum = false;
    bool closNumMultipleOfMeshNum = false;
    CHK_PRT_RET(
        CheckMeshNumEqualToClosNum(topoInfo, meshNumEqualsClosNum) != HCCL_SUCCESS,
        HCCL_DEBUG("[AllGatherAutoSelector] CheckMeshNumEqualToClosNum failed."), SelectorStatus::NOT_MATCH);
    CHK_PRT_RET(
        CheckClosNumMultipleOfMeshNum(topoInfo, closNumMultipleOfMeshNum) != HCCL_SUCCESS,
        HCCL_DEBUG("[AllGatherAutoSelector] CheckClosNumMultipleOfMeshNum failed."), SelectorStatus::NOT_MATCH);
    if (dataSize > SMALL_COUNT_512KB) {
        if (meshNumEqualsClosNum && topoInfo->userRankSize <= MAX_RANK_NUM_FOR_CONCURRENT_ALGO) {
            selectAlgName = KFC_CONCURRENT_ALL_GATHER_ALG_NAME;
            return SelectorStatus::MATCH;
        }
        if (closNumMultipleOfMeshNum && dataSize < OMNI_UBX_AG_DATA_SIZE) {
            selectAlgName = KFC_PARALLEL_ALL_GATHER_ALG_NAME;
            return SelectorStatus::MATCH;
        }
        // The upstream selector uses Pipeline or SoleNHR here. Those CCU-KFC
        // algorithms are not present in asc-devkit yet, so fall back instead
        // of silently selecting the wrong Mesh-only implementation.
        return SelectorStatus::NOT_MATCH;
    }
    selectAlgName = "CcuSchedAllGatherSoleMesh";
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectCcuScheduleLevel0Algo(
    const TopoInfoWithNetLayerDetails* topoInfo, std::string& selectAlgName, const u64 dataSize) const
{
    if (topoInfo->level0Topo == Level0Shape::MESH_1D_CLOS) {
        return SelectCcuScheduleUBXAlgo(topoInfo, selectAlgName, dataSize);
    }
    // 单层 CLOS 小数据量（<2MB/卡）且单 CLOS 实例（单 die 平面）时选 SoleMesh，否则回退 SoleNHR
    // （pcie mix 不支持 ccu schedule）
    if (topoInfo->level0Topo == Level0Shape::CLOS) {
        if (topoInfo->level0PcieMix) {
            HCCL_WARNING("[AllGatherAutoSelector] pcie mixed topo is not supported yet for ccu schedule mode.");
            return SelectorStatus::NOT_MATCH;
        }
        if (dataSize < AG_CCU_CLOS_MESH_SMALL_DATA_SIZE && AutoSelectorBase::IsLevel0SingleClosInst(topoInfo)) {
            selectAlgName = "CcuSchedAllGatherSoleMesh";
        } else {
            selectAlgName = "CcuSchedAllGatherSoleNHR";
        }
        HCCL_INFO(
            "[KFC][AllGather][Select] algorithm[%s], dataSize[%llu] bytes, level0Topo[%u]", selectAlgName.c_str(),
            static_cast<unsigned long long>(dataSize), static_cast<uint32_t>(topoInfo->level0Topo));
        return SelectorStatus::MATCH;
    }
    // Temporary KFC convergence: route only regular Mesh1D to the KFC Mem2Mem implementation.
    if (topoInfo->level0Topo != Level0Shape::MESH_1D || topoInfo->level0MeshType != Level0MeshType::SINGLE_DIE) {
        HCCL_DEBUG(
            "[AllGatherAutoSelector] level0Topo[%d], level0MeshType[%d] is not supported for ccu schedule mode.",
            topoInfo->level0Topo, topoInfo->level0MeshType);
        return SelectorStatus::NOT_MATCH;
    }

    selectAlgName = "CcuSchedAllGatherSoleMesh";
    HCCL_INFO(
        "[KFC][AllGather][Select] algorithm[%s], dataSize[%llu] bytes, level0Topo[%u], level0MeshType[%u]",
        selectAlgName.c_str(), static_cast<unsigned long long>(dataSize), static_cast<uint32_t>(topoInfo->level0Topo),
        static_cast<uint32_t>(topoInfo->level0MeshType));
    HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectCcuScheduleAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    HCCL_DEBUG("[AllGatherAutoSelector][%s] start", __func__);
    (void)configAlgMap;
    u64 perDataSize = DATATYPE_SIZE_TABLE[opParam.DataDes.dataType];
    u64 dataSize = opParam.DataDes.count * perDataSize;
    // 与 hccl 一致的前置约束。
    if (topoInfo->level2UbRtp) {
        HCCL_INFO(
            "[AllGatherAutoSelector][%s] ccu schedule is not supported with level2UbRtp, reset to default.", __func__);
        return SelectorStatus::NOT_MATCH;
    }
    if (topoInfo->topoLevelNums >= TOPO_LEVEL_NUM_3) {
        HCCL_INFO(
            "[AllGatherAutoSelector][%s] ccu schedule is not supported when topoLevelNums >= 3(levelNum[%u]), reset "
            "to default.",
            __func__, topoInfo->topoLevelNums);
        return SelectorStatus::NOT_MATCH;
    }
    u32 ccuMaxSize = AG_CCU_MAX_RANK_SIZE;
    u32 ccuSize = AG_CCU_RANK_SIZE;
    u32 frameNum = AutoSelectorBase::CalcFrameNum(topoInfo);
    if (topoInfo->topoLevelNums > 1) {
        if (topoInfo->level0Topo == Level0Shape::MESH_1D) {
            // 与 hccl 一致：ccu_sched 不支持 inplace allgather。
            CHK_PRT_RET(
                IsInputOutputOverlap(opParam) == true,
                HCCL_WARNING("[Algo][AllGatherAutoSelector] ccu_sched does not support inplace allgather."),
                SelectorStatus::NOT_MATCH);
            if (topoInfo->userRankSize > ccuMaxSize) {
                HCCL_INFO(
                    "[AllGatherAutoSelector] userRankSize[%u] exceeds ccuMaxSize[%u], fallback to aicpu mode.",
                    topoInfo->userRankSize, ccuMaxSize);
                return SelectorStatus::NOT_MATCH;
            }
            // Level1Nhr 已在 CalcTopoShape 中设置（GCD==1 时为 true）
            if (topoInfo->Level1Nhr) {
                selectAlgName = "CcuSchedAllGatherSoleNHR";
                HCCL_INFO("[AllGatherAutoSelector] Level1Nhr=true, select [%s]", selectAlgName.c_str());
                return SelectorStatus::MATCH;
            }
            if (topoInfo->is2DieFullMesh) {
                HCCL_DEBUG("[AllGatherAutoSelector] 2DieFullMesh is not supported yet for ccu schedule mode.");
                return SelectorStatus::NOT_MATCH;
            }
            if (topoInfo->netLayerDetails.localNetInsSizeOfLayer[0] == 1) {
                selectAlgName = "CcuSchedAllGatherSoleNHR";
                return SelectorStatus::MATCH;
            }
            if (topoInfo->userRankSize <= MAX_RANK_NUM_FOR_SEQ_ALGO) {
                if (dataSize <= AG_CCU_CLOS_SMALL_DATA_SIZE) {
                    selectAlgName = "CcuSchedAllGatherSoleMesh";
                } else if (frameNum <= MAX_FRAME_NUM_FOR_CCU_ALGO) {
                    selectAlgName = "CcuSchedAllGatherParallelMeshNHR";
                } else {
                    // 框数超过 kernel repeatNum 上限，fallback 到 NHR1DMem2Mem。
                    HCCL_INFO(
                        "[AllGatherAutoSelector] frameNum[%u] > %u, fallback to NHR1DMem2Mem.", frameNum,
                        MAX_FRAME_NUM_FOR_CCU_ALGO);
                    selectAlgName = "CcuSchedAllGatherSoleNHR";
                }
                return SelectorStatus::MATCH;
            }
            if (dataSize < AG_FLATTEN_MAX_DATA_SIZE && topoInfo->userRankSize <= ccuSize) {
                selectAlgName = "CcuSchedAllGatherSoleMesh";
                return SelectorStatus::MATCH;
            }
            if (dataSize < AG_CCU_SEQUENCE_MAX_DATA_SIZE && frameNum <= MAX_FRAME_NUM_FOR_CCU_ALGO) {
                // hccl 原名 CcuSchedAllGatherSequenceMeshMesh（inter 槽位实挂 Mesh 模板）；devkit 按配方
                // sequence[mesh,nhr] 以 CcuSchedAllGatherSequenceMeshNHR 承接（inter 槽位=NHR 模板，
                // PC16 N=2 单步数学等价直发）。两名为同一分档位，双跑对拍经映射表换算。
                selectAlgName = "CcuSchedAllGatherSequenceMeshNHR";
                return SelectorStatus::MATCH;
            }
            if (frameNum <= MAX_FRAME_NUM_FOR_CCU_ALGO) {
                selectAlgName = "CcuSchedAllGatherParallelMeshNHR";
                return SelectorStatus::MATCH;
            }
            // 框数超过 kernel repeatNum 上限，hccl fallback 到 SoleNHR。
            HCCL_INFO(
                "[AllGatherAutoSelector] frameNum[%u] > %u, fallback to NHR1DMem2Mem.", frameNum,
                MAX_FRAME_NUM_FOR_CCU_ALGO);
            selectAlgName = "CcuSchedAllGatherSoleNHR";
            return SelectorStatus::MATCH;
        } else if (topoInfo->level0Topo == Level0Shape::CLOS && (!IsInputOutputOverlap(opParam))) {
            selectAlgName = "CcuSchedAllGatherSoleNHR";
        } else {
            HCCL_DEBUG(
                "[AllGatherAutoSelector] level0Topo[%d] is not supported yet for ccu schedule mode.",
                topoInfo->level0Topo);
            return SelectorStatus::NOT_MATCH;
        }
    } else {
        CHK_PRT_RET(
            IsInputOutputOverlap(opParam) == true,
            HCCL_WARNING("[Algo][AllGatherAutoSelector] ccu_sched does not support inplace allgather."),
            SelectorStatus::NOT_MATCH);
        return SelectCcuScheduleLevel0Algo(topoInfo, selectAlgName, dataSize);
    }
    HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectAicpuAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    HCCL_DEBUG("[AllGatherAutoSelector][%s] start, topoInfo topoLevelNums[%u]", __func__, topoInfo->topoLevelNums);
    (void)configAlgMap;
    u64 perDataSize = DATATYPE_SIZE_TABLE[opParam.DataDes.dataType];
    u64 dataSize = opParam.DataDes.count * perDataSize;
    HCCL_INFO(
        "[AllGatherAutoSelector][SelectAicpuAlgo] topoLevelNums=[%d], deviceNumPerModule=[%d], level0Topo=[%d]",
        topoInfo->topoLevelNums, topoInfo->deviceNumPerModule, topoInfo->level0Topo);
    if (topoInfo->topoLevelNums > 1) {
        if (topoInfo->level0PcieMix) {
            // pcie mixed + 多层topology，不支持
            return SelectorStatus::NOT_MATCH;
        }
        // Level1Nhr 已在 CalcTopoShape 中设置（GCD==1 时为 true）
        if (topoInfo->Level1Nhr) {
            selectAlgName = "AicpuAllGatherSoleNHR";
            HCCL_INFO("[AllGatherAutoSelector] Level1Nhr=true, select [%s]", selectAlgName.c_str());
        } else if (topoInfo->Level0Nhr) {
            selectAlgName = "AicpuAllGatherSoleNHR"; // 预留给NHRNHR
        } else if (topoInfo->netLayerDetails.localNetInsSizeOfLayer[0] == 1) {
            selectAlgName = "AicpuAllGatherSoleNHR";
        } else if (topoInfo->level0Topo == Level0Shape::MESH_1D) {
            constexpr u64 AICPU_MAX_RANKSIZE = 1024;
            constexpr u64 AICPU_2LEVEL_MAX_TOTAL_DATA_SIZE = 1ULL * 1024 * 1024 * 1024;
            if (topoInfo->topoLevelNums >= TOPO_LEVEL_NUM_3) {
                selectAlgName = "AicpuAllGatherSoleNHR";
            } else if (
                dataSize * topoInfo->userRankSize >= AICPU_2LEVEL_MAX_TOTAL_DATA_SIZE &&
                topoInfo->userRankSize >= AICPU_MAX_RANKSIZE) {
                selectAlgName = "AicpuAllGatherParallelMeshNHR";
            } else if (dataSize > AG_AICPU_SMALL_DATA_SIZE) {
                selectAlgName = (dataSize * topoInfo->userRankSize > AG_AICPU_SEQUENCE_DATA_SIZE) ?
                                    "AicpuAllGatherSequenceMeshConcurNHR" :
                                    "AicpuAllGatherParallelMeshNHR";
            } else {
                selectAlgName = "AicpuAllGatherSoleNHR";
            }
        } else if (topoInfo->level0Topo == Level0Shape::CLOS) {
            selectAlgName = "AicpuAllGatherSoleNHRMultiLink";
        } else {
            HCCL_ERROR(
                "[AllGatherAutoSelector] no matching multi-level AICPU algorithm, level0Topo[%u], "
                "topoLevelNums[%u].",
                static_cast<u32>(topoInfo->level0Topo), topoInfo->topoLevelNums);
            return SelectorStatus::NOT_MATCH;
        }
    } else {
        if (topoInfo->level0Topo == Level0Shape::MESH_1D) {
            if (IsTwoLevelNetLayer(topoInfo) &&
                (dataSize * topoInfo->userRankSize > AG_AICPU_1D_TWO_LEVEL_DATA_SIZE_THRESHOLD ||
                 (topoInfo->userRankSize == 2 && dataSize >= AG_2P_DETOUR_DATA_SIZE))) {
                selectAlgName = "AicpuAllGatherSoleMeshZAxisDetour";
                HCCL_INFO(
                    "[AllGatherAutoSelector][SelectAicpuAlgo] two level net layer matched, userRankSize[%u], "
                    "dataSize[%llu], select [%s].",
                    topoInfo->userRankSize, static_cast<unsigned long long>(dataSize), selectAlgName.c_str());
            } else {
                selectAlgName = "AicpuAllGatherSoleMesh";
            }
        } else if (topoInfo->level0Topo == Level0Shape::MESH_1D_CLOS) {
            // PCIE-SW定制机型，Mesh无法链接全卡时，需要跨pcie链路，选择适配算法
            if (topoInfo->level0PcieMix) {
                if (IsLayerAllConnetedWithTopo(topoInfo, 0, CommTopo::COMM_TOPO_1DMESH)) {
                    selectAlgName = "AicpuAllGatherSoleMesh";
                } else {
                    selectAlgName = (dataSize < PCIE_BASIC_RS_MAX_DATA_SIZE) ? "InsAllGatherParallelMesh1DNHRPcie" :
                                                                               "AicpuAllGatherPipeLinePcie";
                }
                HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
                return SelectorStatus::MATCH;
            }
            // UBX机型
            bool isMeshNumEqualToClosNum = false;
            bool isClosNumMultipleOfMeshNum = false;
            CHK_PRT_RET(
                CheckMeshNumEqualToClosNum(topoInfo, isMeshNumEqualToClosNum) != HCCL_SUCCESS,
                HCCL_ERROR("[AllGatherAutoSelector] CheckMeshNumEqualToClosNum failed."), SelectorStatus::NOT_MATCH);
            CHK_PRT_RET(
                CheckClosNumMultipleOfMeshNum(topoInfo, isClosNumMultipleOfMeshNum) != HCCL_SUCCESS,
                HCCL_ERROR("[AllGatherAutoSelector] CheckClosNumMultipleOfMeshNum failed."), SelectorStatus::NOT_MATCH);
            if (isMeshNumEqualToClosNum && (topoInfo->userRankSize <= MAX_RANK_NUM_FOR_CONCURRENT_ALGO)) {
                if (dataSize > SMALL_COUNT_512KB) {
                    selectAlgName = "AicpuAllGatherConcurMeshMesh";
                } else {
                    selectAlgName = "AicpuAllGatherSoleMesh";
                }
            } else if (isClosNumMultipleOfMeshNum && dataSize > SMALL_COUNT_512KB) {
                // 对齐 hccl :394-396: <16MB 走 MultiJetty，≥16MB 走 PipeLineMeshNHR
                selectAlgName = (dataSize < OMNI_UBX_AG_DATA_SIZE) ? "AicpuAllGatherParallelMeshNHRMultiJetty" :
                                                                     "AicpuAllGatherPipeLineMeshNHR";
            } else {
                selectAlgName = "AicpuAllGatherSoleNHR";
            }
        } else if (topoInfo->level0Topo == Level0Shape::CLOS) {
            selectAlgName = "AicpuAllGatherSoleNHRMultiLink";
        } else {
            HCCL_ERROR(
                "[AllGatherAutoSelector] no matching AICPU algorithm, level0Topo[%u], topoLevelNums[%u].",
                static_cast<u32>(topoInfo->level0Topo), topoInfo->topoLevelNums);
            return SelectorStatus::NOT_MATCH;
        }
    }
    HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectAivAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    HCCL_DEBUG("[AllGatherAutoSelector][%s] start, topoInfo topoLevelNums[%u]", __func__, topoInfo->topoLevelNums);
    (void)configAlgMap;
    (void)opParam;

    selectAlgName = "AivAllGatherMesh1D";
    HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
    return SelectorStatus::MATCH;
}

SelectorStatus AllGatherAutoSelector::SelectDPUAlgo(
    const TopoInfoWithNetLayerDetails* topoInfo, const OpParam& opParam,
    const std::map<HcclCMDType, std::vector<HcclAlgoType>>& configAlgMap, std::string& selectAlgName) const
{
    HCCL_DEBUG("[AllGatherAutoSelector][%s] start, topoInfo topoLevelNums[%u]", __func__, topoInfo->topoLevelNums);
    if (topoInfo->topoLevelNums > 1) {
        if ((topoInfo->netLayerDetails.localNetInsSizeOfLayer[0] == 1) ||
            (topoInfo->level0Topo == Level0Shape::MESH_1D)) {
            selectAlgName = "DpuAllGatherSequenceMeshNHR";
            HCCL_DEBUG("[AllGatherAutoSelector][%s] Algo match[%s]", __func__, selectAlgName.c_str());
            return SelectorStatus::MATCH;
        }
    }
    HCCL_DEBUG("[AllGatherAutoSelector][%s] end", __func__);
    return SelectorStatus::NOT_MATCH;
}

REGISTER_SELECTOR_BY_OPTYPE(HcclCMDType::HCCL_CMD_ALLGATHER, 18, AllGatherAutoSelector);

} // namespace mc2_ops_hccl
