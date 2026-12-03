/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "external_alg_resolver.h"

#include <algorithm>

#include "external_alg_rules.h"
#include "log.h"
#include "topo_pattern.h"

namespace mc2_ops_hccl {
namespace {
const char* EngineName(AlgEngine engine)
{
    switch (engine) {
        case AlgEngine::CCU:
            return "CCU";
        case AlgEngine::DPU:
            return "DPU";
        case AlgEngine::AICPU:
        default:
            return "AICPU";
    }
}

// opParam.engine 是请求引擎（CommEngine），与候选引擎（AlgEngine）是两个枚举，分开命名
const char* EngineName(CommEngine engine)
{
    switch (engine) {
        case CommEngine::COMM_ENGINE_CPU:
            return "CPU";
        case CommEngine::COMM_ENGINE_CPU_TS:
            return "CPU_TS";
        case CommEngine::COMM_ENGINE_AICPU:
            return "AICPU";
        case CommEngine::COMM_ENGINE_AICPU_TS:
            return "AICPU_TS";
        case CommEngine::COMM_ENGINE_AIV:
            return "AIV";
        case CommEngine::COMM_ENGINE_CCU:
            return "CCU";
        case CommEngine::COMM_ENGINE_RESERVED:
        default:
            return "RESERVED";
    }
}

// 进程级候选表（首次使用时聚合一次；static-init 已全部完成后才可能被调用）。
// 全量注册构建：外部名候选面 = 注册面（算法选用白名单机制已移除，定名确定性兜底）。
const std::map<ExtAlgKey, std::vector<AlgCandidate>>& CandidateTable()
{
    static const std::map<ExtAlgKey, std::vector<AlgCandidate>> table = [] {
        const std::vector<AlgMetaRow> rows = AlgMetaRegistry::Instance().GetAll();
        HCCL_INFO("[MC2_EXT_ALG] alg candidate table built: %zu registrations.", rows.size());
        return BuildCandidateTable(rows);
    }();
    return table;
}

std::string DescribeCandidates(const std::vector<AlgCandidate>& candidates)
{
    std::string text;
    for (const AlgCandidate& cand : candidates) {
        if (!text.empty()) {
            text += ", ";
        }
        text += cand.registeredName;
        if (cand.patternCount > 0) {
            text += "(" + std::to_string(cand.patternCount) + " patterns)";
        }
        if (cand.variantCondId != -1) {
            text += "(" + std::string(VariantCondName(cand.variantCondId)) + ")";
        }
    }
    return text;
}
} // namespace

std::map<ExtAlgKey, std::vector<AlgCandidate>> BuildCandidateTable(const std::vector<AlgMetaRow>& rows)
{
    std::map<ExtAlgKey, std::vector<AlgCandidate>> table;
    for (const AlgMetaRow& row : rows) {
        table[std::make_pair(row.cmd, std::string(row.meta.externalName))].push_back(AlgCandidate{
            row.registeredName, row.meta.engine, row.meta.variantCondId, row.meta.patterns, row.meta.patternCount,
            row.meta.priority});
    }
    for (auto& entry : table) {
        std::sort(entry.second.begin(), entry.second.end(), [](const AlgCandidate& a, const AlgCandidate& b) {
            const int specA = (a.variantCondId != -1 ? 1 : 0);
            const int specB = (b.variantCondId != -1 ? 1 : 0);
            if (specA != specB) {
                return specA > specB; // 键1: 特异性降序（带变体条件者先试，最特化者胜）
            }
            if (a.priority != b.priority) {
                return a.priority > b.priority; // 键2: priority 降序（同特异性时业务声明谁先；当前全 0）
            }
            return a.registeredName < b.registeredName; // 键3: 名字字典序（确定性兜底）
        });
    }
    return table;
}

const std::vector<AlgCandidate>& GetExternalCandidates(HcclCMDType cmd, const std::string& canonicalExtName)
{
    static const std::vector<AlgCandidate> kEmpty;
    const auto& table = CandidateTable();
    const auto it = table.find(std::make_pair(cmd, canonicalExtName));
    return it == table.end() ? kEmpty : it->second;
}

// 候选定名核心（引擎→拓扑模式→变体条件；拓扑前移短路昂贵谓词 COND_PEER_ONLY 的建链查询，
// AND 交换律保证选名结果不变）：第一个全过的候选胜出，无则 nullptr
const AlgCandidate* SelectCandidate(
    const std::vector<AlgCandidate>& candidates, const OpParam& opParam, const TopoInfoWithNetLayerDetails* topoInfo)
{
    for (const AlgCandidate& cand : candidates) {
        if (!EngineMatch(cand.engine, opParam)) {
            continue;
        }
        // 强制指定算法名不受数据量限制：len 窗传 (0,0) 跳过长度子句；
        // dtype/reduceOp 传真实值参与掩码判定，长度子句仅在查询接口生效
        // A2A 族 union 布局下 DataDes.dataType 与 sendCounts 指针重叠，
        // 须按 opType 取正确成员
        const HcclDataType queryDtype =
            (opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALL || opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALLV ||
             opParam.opType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) ?
                opParam.all2AllVDataDes.sendType :
                opParam.DataDes.dataType;
        // 非归约任务的 reduceType 为占位字段
        const HcclReduceOp queryOp = (opParam.opType == HcclCMDType::HCCL_CMD_ALLREDUCE ||
                                      opParam.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER) ?
                                         opParam.reduceType :
                                         HcclReduceOp::HCCL_REDUCE_SUM;
        if (topoInfo == nullptr ||
            !MatchAnyPattern(cand.patterns, cand.patternCount, *topoInfo, 0U, 0U, queryDtype, queryOp)) {
            continue;
        }
        // 变体条件（必要条件，合取过滤）：下标双边判防注册侧笔误 OOB
        if (cand.variantCondId >= 0 && cand.variantCondId < VARIANT_COND_COUNT &&
            !VARIANT_COND_TABLE[cand.variantCondId](topoInfo, opParam)) {
            continue;
        }
        return &cand;
    }
    return nullptr;
}

ResolveStatus ResolveExternalAlg(
    const OpParam& opParam, const TopoInfoWithNetLayerDetails* topoInfo, const ExternalAlgSpec& spec,
    std::string& algName, std::string& errMsg)
{
    algName.clear();
    errMsg.clear();
    const std::string key = spec.canonical();
    const std::vector<AlgCandidate>& candidates = GetExternalCandidates(opParam.opType, key);

    if (HcclCheckLogLevel(HCCL_LOG_INFO)) {
        const HcclDataType logDtype =
            (opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALL || opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALLV ||
             opParam.opType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) ?
                opParam.all2AllVDataDes.sendType :
                opParam.DataDes.dataType;
        HCCL_INFO(
            "[MC2_EXT_ALG] op[%u] ext[%s] engine[%s] dtype[%u] op[%u] candidates(%zu): [%s]",
            static_cast<u32>(opParam.opType), key.c_str(), EngineName(opParam.engine), static_cast<uint32_t>(logDtype),
            static_cast<uint32_t>(opParam.reduceType), candidates.size(), DescribeCandidates(candidates).c_str());
        if (topoInfo != nullptr) {
            HCCL_INFO(
                "[MC2_EXT_ALG] topo: level[%u], level0[%d], meshType[%d], rankSize[%u], "
                "nhr0[%d], nhr1[%d], pcieMix[%d], bigClos[%d], uboe[%d], ubRtp[%d], "
                "symm0[%d], symm1[%d], 2DieFmc[%d], inst0[%u], devPerMod[%u].",
                topoInfo->topoLevelNums, static_cast<int>(topoInfo->level0Topo),
                static_cast<int>(topoInfo->level0MeshType), topoInfo->userRankSize,
                static_cast<int>(topoInfo->Level0Nhr), static_cast<int>(topoInfo->Level1Nhr),
                static_cast<int>(topoInfo->level0PcieMix), static_cast<int>(topoInfo->level0BigClosRange),
                static_cast<int>(topoInfo->topLevelUboe), static_cast<int>(topoInfo->level2UbRtp),
                static_cast<int>(topoInfo->level0Symmetric), static_cast<int>(topoInfo->level1Symmetric),
                static_cast<int>(topoInfo->is2DieFullMesh),
                topoInfo->netLayerDetails.localNetInsSizeOfLayer.empty() ?
                    0U :
                    topoInfo->netLayerDetails.localNetInsSizeOfLayer[0],
                topoInfo->deviceNumPerModule);
        }
    }

    const AlgCandidate* selected = SelectCandidate(candidates, opParam, topoInfo);
    if (selected != nullptr) {
        algName = selected->registeredName;
        HCCL_INFO("[MC2_EXT_ALG] resolved: %s (engine=%s)", algName.c_str(), EngineName(selected->engine));
        return ResolveStatus::RESOLVED;
    }

    // errMsg 随返回值交调用方打日志（AICPU 链为 WARNING+回退）
    const std::string reason =
        candidates.empty() ?
            "(no candidate registered in this build for engine " + std::string(EngineName(opParam.engine)) + ")" :
            "(all candidates rejected by rules for engine " + std::string(EngineName(opParam.engine)) + ")";
    errMsg = "resolve failed, ext=\"" + key + "\" op=" + std::to_string(static_cast<u32>(opParam.opType)) +
             ", candidates=[" + DescribeCandidates(candidates) + "] " + reason;
    return ResolveStatus::ERROR_INVALID;
}
} // namespace mc2_ops_hccl
