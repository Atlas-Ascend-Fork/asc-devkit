/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ccu_kernel_alg_base.h"
#include "ccu_kernel_utils.h"

namespace mc2_ops_hccl {

std::vector<uint64_t> CalGoSize(uint64_t size)
{
    LoopGroupConfig config{};
    config.msInterleave = CCU_MS_INTERLEAVE;
    config.loopCount = CCU_MS_DEFAULT_LOOP_COUNT;
    config.memSlice = CCU_MS_SIZE;
    return CalGoSize(size, config);
}

std::vector<uint64_t> CalGoSize(uint64_t size, CcuVersion ccuVersion)
{
    LoopGroupConfig config{};
    config.msInterleave = CCU_MS_INTERLEAVE;
    config.loopCount = CCU_MS_DEFAULT_LOOP_COUNT;
    config.memSlice = CCU_MS_SIZE;
    return CalGoSize(size, config, ccuVersion);
}

CcuResult AllocGoResource(
    LoopGroupConfig& config, LoopGroupResource& res, bool& allocated, uint32_t parallelDim, uint32_t msPerLoop,
    uint32_t ckeNum)
{
    if (allocated) {
        return CCU_SUCCESS;
    }

    config.msInterleave = CCU_MS_INTERLEAVE;
    config.loopCount = parallelDim;
    config.memSlice = msPerLoop * CCU_MS_SIZE;

    // V2算子通过index*ckeNum+offset索引event, 每次loop克隆偏移ckeNum个event, 故需loopCount*ckeNum个event
    res.eventCount = config.loopCount * ckeNum;
    res.completedEvent = ccu::array<ccu::event>(res.eventCount);

    res.bufCount = config.loopCount * config.msInterleave;
    res.ccuBuf = ccu::array<ccu::ccu_buffer>(res.bufCount);

    allocated = true;
    return CCU_SUCCESS;
}

std::vector<uint64_t> CalGoSize(uint64_t size, const LoopGroupConfig& config, CcuVersion ccuVersion)
{
    uint64_t loopSize = config.loopCount * config.memSlice;
    uint64_t maxSize = loopSize * (GetMaxLoopIterNum() + 1);

    uint64_t m = size / loopSize;
    uint64_t n = (size - m * loopSize) / config.memSlice;
    uint64_t p = size - m * loopSize - n * config.memSlice;

    if (size == maxSize) {
        m = GetMaxLoopIterNum();
        n = config.loopCount - 1;
        p = config.memSlice;
    }

    HCCL_DEBUG(
        "[CcuKernelAlgBase][CalGoSize] slice split, m[%llu], n[%llu], p[%llu]", static_cast<unsigned long long>(m),
        static_cast<unsigned long long>(n), static_cast<unsigned long long>(p));

    uint64_t offset = config.memSlice * config.loopCount * m;
    uint64_t loopIterNum = m;

    uint64_t loopExtendNum = 0;
    uint64_t tailSize = 0;
    uint64_t LoopNumTwo = 2;
    if (n == 0 && p == 0) {
        loopExtendNum = 0;
        tailSize = 0;
    } else if (n != 0 && p == 0) {
        loopExtendNum = GetParallelParam(n - 1, 0, 1, ccuVersion);
        tailSize = config.memSlice;
    } else if (n == 0 && p != 0) {
        loopExtendNum = GetParallelParam(0, 0, 1, ccuVersion);
        tailSize = p;
    } else {
        loopExtendNum = GetParallelParam(n - 1, 1, LoopNumTwo, ccuVersion);
        tailSize = p;
    }

    HCCL_DEBUG(
        "[CcuKernelAlgBase][CalGoSize] offset[%lu], loopIterNum[%lu], loopExtendNum[%lu], tailSize[%lu]", offset,
        loopIterNum, loopExtendNum, tailSize);

    return {offset, loopIterNum, loopExtendNum, tailSize};
}

CcuResult CreateMultiOpReduceV1(
    CcuKernelCtxBase& ctx, GroupReduceVar& var, const size_t channels[], uint32_t channelCount, HcclDataType dataType,
    HcclDataType outputDataType, HcclReduceOp opType)
{
    AllocGoResource(ctx.moConfig, ctx.moRes, ctx.resourceAllocated);

    if (ctx.IsLoopEntityRegistered("reduce")) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity("reduce");
    auto& loops = ctx.loopMap["reduce"];

    uint32_t channelSize = channelCount;
    uint32_t size = channelSize + 1;
    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    uint32_t usedBufNum = size > expansionNum ? size : expansionNum;
    uint32_t loopNum = 2;

    for (int32_t index = 0; index < loopNum; index++) {
        var.loopRemoteSrc[index].resize(size - 1);

        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt = ctx.moRes.completedEvent[index];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt, channelSize, size, channels, dataType,
                                               outputDataType, opType, &var]() {
            for (uint32_t i = 0; i < channelSize; i++) {
                ccu::read(
                    channels[i], ctx.moRes.ccuBuf[bufBase + i], var.loopRemoteSrc[index][i], var.loopLen[index],
                    loopEvt, 1 << i);
            }

            ccu::local_copy(
                ctx.moRes.ccuBuf[bufBase + channelSize], var.loopLocalSrc[index], var.loopLen[index], loopEvt,
                1 << channelSize);
            ccu::event_wait(loopEvt, (1 << size) - 1);

            if (size > 1) {
                ccu::local_reduce(
                    &ctx.moRes.ccuBuf[bufBase], size, dataType, outputDataType, opType, var.loopLen[index], loopEvt, 1);
                ccu::event_wait(loopEvt);
            }

            ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLenExp[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], *loops.body[index]));
    }

    return CCU_SUCCESS;
}

CcuResult CreateMultiOpReduceV2(
    CcuKernelCtxBase& ctx, GroupReduceVar& var, const size_t channels[], uint32_t channelCount, HcclDataType dataType,
    HcclDataType outputDataType, HcclReduceOp opType)
{
    AllocGoResource(
        ctx.moConfig, ctx.moRes, ctx.resourceAllocated, CCU_MS_DEFAULT_LOOP_COUNT, 1, CCU_LOOP_CKE_NUM_REDUCE_V2);

    if (ctx.IsLoopEntityRegistered("reduce")) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity("reduce");
    auto& loops = ctx.loopMap["reduce"];

    uint32_t channelSize = channelCount;
    uint32_t size = channelSize + 1;
    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    uint32_t usedBufNum = size > expansionNum ? size : expansionNum;
    uint32_t loopNum = 2;

    for (int32_t index = 0; index < loopNum; index++) {
        var.loopRemoteSrc[index].resize(size - 1);

        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt0 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_REDUCE_V2 + 0];
        ccu::event loopEvt1 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_REDUCE_V2 + 1];
        ccu::event loopEvt2 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_REDUCE_V2 + 2];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt0, loopEvt1, loopEvt2, channelSize, size,
                                               channels, dataType, outputDataType, opType, &var]() {
            for (uint32_t i = 0; i < channelSize; i++) {
                ccu::read(
                    channels[i], ctx.moRes.ccuBuf[bufBase + i], var.loopRemoteSrc[index][i], var.loopLen[index],
                    loopEvt0, 1 << i);
            }

            ccu::local_copy(
                ctx.moRes.ccuBuf[bufBase + channelSize], var.loopLocalSrc[index], var.loopLen[index], loopEvt0,
                1 << channelSize);
            ccu::event_wait(loopEvt0, (1 << size) - 1);

            if (size > 1) {
                ccu::local_reduce(
                    &ctx.moRes.ccuBuf[bufBase], size, dataType, outputDataType, opType, var.loopLen[index], loopEvt1,
                    1);
                ccu::event_wait(loopEvt1);
            }

            ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLenExp[index], loopEvt2, 1);
            ccu::event_wait(loopEvt2, 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], loops.addr_offset[index], *loops.body[index]));
    }
    return CCU_SUCCESS;
}

CcuResult GroupReduce(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr dst,
    std::vector<ccu::remote_addr> src, ccu::local_addr localSrc, GroupOpSizeVars goSize, HcclDataType dataType,
    HcclDataType outputDataType, HcclReduceOp opType, CcuVersion ccuVersion)
{
    if (ccuVersion == CcuVersion::CCU_V1) {
        HCCL_INFO("select GroupReduceV1");
        return GroupReduceV1(ctx, channels, channelCount, dst, src, localSrc, goSize, dataType, outputDataType, opType);
    } else {
        HCCL_INFO("select GroupReduceV2");
        return GroupReduceV2(ctx, channels, channelCount, dst, src, localSrc, goSize, dataType, outputDataType, opType);
    }
}

CcuResult GroupReduceV1(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr dst,
    std::vector<ccu::remote_addr> src, ccu::local_addr localSrc, GroupOpSizeVars goSize, HcclDataType dataType,
    HcclDataType outputDataType, HcclReduceOp opType)
{
    GroupReduceVar var;
    ccu::variable tmp;
    ccu::variable loopParam;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable loopCfg0;
    ccu::variable loopCfg1;
    CCU_CHK_RET(CreateMultiOpReduceV1(ctx, var, channels, channelCount, dataType, outputDataType, opType));
    auto& loops = ctx.loopMap["reduce"];

    uint32_t size = channelCount + 1;
    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    ccu::variable sliceSizeExpansion;

    if (expansionNum != 1) {
        tmp = GetExpansionParam(expansionNum);
        dst.token = dst.token + tmp;
    }

    CCU_IF(goSize.addr_offset != 0)
    {
        loopParam = GetLoopParam(0, ctx.moConfig.memSlice * ctx.moConfig.loopCount, 0);
        loopParam = loopParam + goSize.loop_param;
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size - 1; ++i) {
            var.loopRemoteSrc[0][i].addr = src[i].addr;
            var.loopRemoteSrc[0][i].token = src[i].token;
        }
        var.loopLocalSrc[0].addr = localSrc.addr;
        var.loopLocalSrc[0].token = localSrc.token;
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = sliceSize;
        var.loopLenExp[0] = sliceSizeExpansion;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);
        loops.loop_param[0] = loopParam;
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        ccu::loop_group group(paraCfg, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        for (uint32_t i = 0; i < size - 1; i++) {
            src[i].addr += goSize.addr_offset;
        }
        localSrc.addr += goSize.addr_offset;
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.addr_offset;
        }

        sliceSizeExpansion = 0;
        for (uint32_t i = 0; i < expansionNum; i++) {
            sliceSizeExpansion = sliceSizeExpansion + goSize.residual;
        }
        for (uint32_t i = 0; i < size - 1; ++i) {
            var.loopRemoteSrc[0][i].addr = src[i].addr;
            var.loopRemoteSrc[0][i].token = src[i].token;
        }
        var.loopLocalSrc[0].addr = localSrc.addr;
        var.loopLocalSrc[0].token = localSrc.token;
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = goSize.residual;
        var.loopLenExp[0] = sliceSizeExpansion;

        for (uint32_t i = 0; i < size - 1; i++) {
            src[i].addr += goSize.residual;
        }
        localSrc.addr += goSize.residual;
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size - 1; ++i) {
            var.loopRemoteSrc[1][i].addr = src[i].addr;
            var.loopRemoteSrc[1][i].token = src[i].token;
        }
        var.loopLocalSrc[1].addr = localSrc.addr;
        var.loopLocalSrc[1].token = localSrc.token;
        var.loopDst[1].addr = dst.addr;
        var.loopDst[1].token = dst.token;
        var.loopLen[1] = sliceSize;
        var.loopLenExp[1] = sliceSizeExpansion;
        loopCfg0 = GetLoopParam(0, 0, 1);
        loopCfg1 = GetLoopParam(0, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);
        loops.loop_param[0] = loopCfg0;
        loops.loop_param[1] = loopCfg1;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        ccu::loop_group group(goSize.parallel_param, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult GroupReduceV2(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr dst,
    std::vector<ccu::remote_addr> src, ccu::local_addr localSrc, GroupOpSizeVars goSize, HcclDataType dataType,
    HcclDataType outputDataType, HcclReduceOp opType)
{
    GroupReduceVar var;
    ccu::variable tmp;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable xnOffsetCfg;
    CCU_CHK_RET(CreateMultiOpReduceV2(ctx, var, channels, channelCount, dataType, outputDataType, opType));
    auto& loops = ctx.loopMap["reduce"];

    uint32_t size = channelCount + 1;
    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    ccu::variable sliceSizeExpansion;

    if (expansionNum != 1) {
        tmp = GetExpansionParam(expansionNum);
        dst.token = dst.token + tmp;
    }

    CCU_IF(goSize.addr_offset != 0)
    {
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size - 1; ++i) {
            var.loopRemoteSrc[0][i].addr = src[i].addr;
            var.loopRemoteSrc[0][i].token = src[i].token;
        }
        var.loopLocalSrc[0].addr = localSrc.addr;
        var.loopLocalSrc[0].token = localSrc.token;
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = sliceSize;
        var.loopLenExp[0] = sliceSizeExpansion;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V2);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_REDUCE_V2);
        loops.loop_param[0] = goSize.loop_param;
        loops.addr_offset[0] = GetLoopGsaOffset(ctx.moConfig.memSlice * ctx.moConfig.loopCount);
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        xnOffsetCfg = 0;
        ccu::loop_group group(paraCfg, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        for (uint32_t i = 0; i < size - 1; i++) {
            src[i].addr += goSize.addr_offset;
        }
        localSrc.addr += goSize.addr_offset;
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.addr_offset;
        }
        ccu::variable tmpExp;
        tmpExp = expansionNum;
        sliceSizeExpansion = tmpExp * goSize.residual;

        for (uint32_t i = 0; i < size - 1; ++i) {
            var.loopRemoteSrc[0][i].addr = src[i].addr;
            var.loopRemoteSrc[0][i].token = src[i].token;
        }
        var.loopLocalSrc[0].addr = localSrc.addr;
        var.loopLocalSrc[0].token = localSrc.token;
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = goSize.residual;
        var.loopLenExp[0] = sliceSizeExpansion;

        for (uint32_t i = 0; i < size - 1; i++) {
            src[i].addr += goSize.residual;
        }
        localSrc.addr += goSize.residual;
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size - 1; ++i) {
            var.loopRemoteSrc[1][i].addr = src[i].addr;
            var.loopRemoteSrc[1][i].token = src[i].token;
        }
        var.loopLocalSrc[1].addr = localSrc.addr;
        var.loopLocalSrc[1].token = localSrc.token;
        var.loopDst[1].addr = dst.addr;
        var.loopDst[1].token = dst.token;
        var.loopLen[1] = sliceSize;
        var.loopLenExp[1] = sliceSizeExpansion;

        loops.loop_param[0] = 1;
        loops.loop_param[1] = 1;
        loops.addr_offset[0] = 0;
        loops.addr_offset[1] = 0;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};

        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_REDUCE_V2);
        xnOffsetCfg = 0;
        ccu::loop_group group(goSize.parallel_param, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult CreateMultiOpBroadcastV1(
    CcuKernelCtxBase& ctx, GroupBroadcastVar& var, const size_t channels[], uint32_t channelCount)
{
    AllocGoResource(ctx.moConfig, ctx.moRes, ctx.resourceAllocated);

    if (ctx.IsLoopEntityRegistered("broadcast")) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity("broadcast");
    auto& loops = ctx.loopMap["broadcast"];

    uint32_t channelSize = channelCount;
    uint32_t loopNum = 2;
    for (int32_t index = 0; index < loopNum; index++) {
        var.loopRemoteDst[index].resize(channelSize);

        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt = ctx.moRes.completedEvent[index];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt, channelSize, channels, &var]() {
            ccu::local_copy(ctx.moRes.ccuBuf[bufBase], var.loopSrc[index], var.loopLen[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);

            for (uint32_t i = 0; i < channelSize; i++) {
                ccu::write(
                    channels[i], var.loopRemoteDst[index][i], ctx.moRes.ccuBuf[bufBase], var.loopLen[index], loopEvt,
                    1 << i);
            }

            ccu::local_copy(
                var.loopLocalDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLen[index], loopEvt, 1 << channelSize);

            ccu::event_wait(loopEvt, (1 << (channelSize + 1)) - 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], *loops.body[index]));
    }

    return CCU_SUCCESS;
}

CcuResult CreateMultiOpBroadcastV2(
    CcuKernelCtxBase& ctx, GroupBroadcastVar& var, const size_t channels[], uint32_t channelCount)
{
    AllocGoResource(
        ctx.moConfig, ctx.moRes, ctx.resourceAllocated, CCU_MS_DEFAULT_LOOP_COUNT, 1, CCU_LOOP_CKE_NUM_BCAST_V2);

    if (ctx.IsLoopEntityRegistered("broadcast")) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity("broadcast");
    auto& loops = ctx.loopMap["broadcast"];

    uint32_t channelSize = channelCount;
    uint32_t loopNum = 2;
    for (int32_t index = 0; index < loopNum; index++) {
        var.loopRemoteDst[index].resize(channelSize);

        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt0 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_BCAST_V2 + 0];
        ccu::event loopEvt1 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_BCAST_V2 + 1];

        loops.body[index].reset(
            new ccu::func([&ctx, index, bufBase, loopEvt0, loopEvt1, channelSize, channels, &var]() {
                ccu::local_copy(ctx.moRes.ccuBuf[bufBase], var.loopSrc[index], var.loopLen[index], loopEvt0, 1);
                ccu::event_wait(loopEvt0, 1);

                for (uint32_t i = 0; i < channelSize; i++) {
                    ccu::write(
                        channels[i], var.loopRemoteDst[index][i], ctx.moRes.ccuBuf[bufBase], var.loopLen[index],
                        loopEvt1, 1 << i);
                }

                ccu::local_copy(
                    var.loopLocalDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLen[index], loopEvt1, 1 << channelSize);

                ccu::event_wait(loopEvt1, (1 << (channelSize + 1)) - 1);
            }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], loops.addr_offset[index], *loops.body[index]));
    }
    return CCU_SUCCESS;
}

CcuResult GroupBroadcast(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr localDst,
    std::vector<ccu::remote_addr> dst, ccu::local_addr src, GroupOpSizeVars goSize, CcuVersion ccuVersion)
{
    if (ccuVersion == CcuVersion::CCU_V1) {
        HCCL_INFO("select GroupBroadcastV1");
        return GroupBroadcastV1(ctx, channels, channelCount, localDst, dst, src, goSize);
    } else {
        HCCL_INFO("select GroupBroadcastV2");
        return GroupBroadcastV2(ctx, channels, channelCount, localDst, dst, src, goSize);
    }
}

CcuResult GroupBroadcastV1(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr localDst,
    std::vector<ccu::remote_addr> dst, ccu::local_addr src, GroupOpSizeVars goSize)
{
    GroupBroadcastVar var;
    ccu::variable loopCfg0;
    ccu::variable loopCfg1;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable loopParam;
    ccu::variable sliceSize;
    CCU_CHK_RET(CreateMultiOpBroadcastV1(ctx, var, channels, channelCount));
    auto& loops = ctx.loopMap["broadcast"];

    CCU_IF(goSize.loop_param != 0)
    {
        loopParam = GetLoopParam(0, ctx.moConfig.memSlice * ctx.moConfig.loopCount, 0);
        loopParam = loopParam + goSize.loop_param;
        sliceSize = ctx.moConfig.memSlice;
        var.loopSrc[0].addr = src.addr;
        var.loopSrc[0].token = src.token;
        var.loopLocalDst[0].addr = localDst.addr;
        var.loopLocalDst[0].token = localDst.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[0][i].addr = dst[i].addr;
            var.loopRemoteDst[0][i].token = dst[i].token;
        }
        var.loopLen[0] = sliceSize;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopParam;
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        ccu::loop_group group(paraCfg, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        src.addr += goSize.addr_offset;
        localDst.addr += goSize.addr_offset;
        for (uint32_t i = 0; i < channelCount; i++) {
            dst[i].addr += goSize.addr_offset;
        }
        var.loopSrc[0].addr = src.addr;
        var.loopSrc[0].token = src.token;
        var.loopLocalDst[0].addr = localDst.addr;
        var.loopLocalDst[0].token = localDst.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[0][i].addr = dst[i].addr;
            var.loopRemoteDst[0][i].token = dst[i].token;
        }
        var.loopLen[0] = goSize.residual;

        src.addr += goSize.residual;
        localDst.addr += goSize.residual;
        for (uint32_t i = 0; i < channelCount; i++) {
            dst[i].addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        var.loopSrc[1].addr = src.addr;
        var.loopSrc[1].token = src.token;
        var.loopLocalDst[1].addr = localDst.addr;
        var.loopLocalDst[1].token = localDst.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[1][i].addr = dst[i].addr;
            var.loopRemoteDst[1][i].token = dst[i].token;
        }
        var.loopLen[1] = sliceSize;
        loopCfg0 = GetLoopParam(0, 0, 1);
        loopCfg1 = GetLoopParam(0, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);
        loops.loop_param[0] = loopCfg0;
        loops.loop_param[1] = loopCfg1;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        ccu::loop_group group(goSize.parallel_param, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult GroupBroadcastV2(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr localDst,
    std::vector<ccu::remote_addr> dst, ccu::local_addr src, GroupOpSizeVars goSize)
{
    GroupBroadcastVar var;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable xnOffsetCfg;
    CCU_CHK_RET(CreateMultiOpBroadcastV2(ctx, var, channels, channelCount));
    auto& loops = ctx.loopMap["broadcast"];

    CCU_IF(goSize.loop_param != 0)
    {
        sliceSize = ctx.moConfig.memSlice;
        var.loopSrc[0].addr = src.addr;
        var.loopSrc[0].token = src.token;
        var.loopLocalDst[0].addr = localDst.addr;
        var.loopLocalDst[0].token = localDst.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[0][i].addr = dst[i].addr;
            var.loopRemoteDst[0][i].token = dst[i].token;
        }
        var.loopLen[0] = sliceSize;

        loops.loop_param[0] = goSize.loop_param;
        loops.addr_offset[0] = GetLoopGsaOffset(ctx.moConfig.memSlice * ctx.moConfig.loopCount);
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};

        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V2);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_BCAST_V2);
        xnOffsetCfg = 0;
        ccu::loop_group group(paraCfg, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        src.addr += goSize.addr_offset;
        localDst.addr += goSize.addr_offset;
        for (uint32_t i = 0; i < channelCount; i++) {
            dst[i].addr += goSize.addr_offset;
        }
        var.loopSrc[0].addr = src.addr;
        var.loopSrc[0].token = src.token;
        var.loopLocalDst[0].addr = localDst.addr;
        var.loopLocalDst[0].token = localDst.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[0][i].addr = dst[i].addr;
            var.loopRemoteDst[0][i].token = dst[i].token;
        }
        var.loopLen[0] = goSize.residual;

        src.addr += goSize.residual;
        localDst.addr += goSize.residual;
        for (uint32_t i = 0; i < channelCount; i++) {
            dst[i].addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        var.loopSrc[1].addr = src.addr;
        var.loopSrc[1].token = src.token;
        var.loopLocalDst[1].addr = localDst.addr;
        var.loopLocalDst[1].token = localDst.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[1][i].addr = dst[i].addr;
            var.loopRemoteDst[1][i].token = dst[i].token;
        }
        var.loopLen[1] = sliceSize;

        loops.loop_param[0] = 1;
        loops.loop_param[1] = 1;
        loops.addr_offset[0] = 0;
        loops.addr_offset[1] = 0;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};

        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_BCAST_V2);
        xnOffsetCfg = 0;
        ccu::loop_group group(goSize.parallel_param, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult CreateMultiOpBroadcastWithoutMyRank(
    CcuKernelCtxBase& ctx, GroupBroadcastVar& var, const size_t channels[], uint32_t channelCount)
{
    AllocGoResource(ctx.moConfig, ctx.moRes, ctx.resourceAllocated);

    std::string loopType = "broadcast_without_my_rank";
    if (ctx.IsLoopEntityRegistered(loopType)) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity(loopType);
    auto& loops = ctx.loopMap[loopType];

    uint32_t channelSize = channelCount;
    uint32_t loopNum = 2;
    for (int32_t index = 0; index < loopNum; index++) {
        var.loopRemoteDst[index].resize(channelSize);

        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt = ctx.moRes.completedEvent[index];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt, channelSize, channels, &var]() {
            ccu::local_copy(ctx.moRes.ccuBuf[bufBase], var.loopSrc[index], var.loopLen[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);

            for (uint32_t i = 0; i < channelSize; i++) {
                ccu::write(
                    channels[i], var.loopRemoteDst[index][i], ctx.moRes.ccuBuf[bufBase], var.loopLen[index], loopEvt,
                    1 << i);
            }

            ccu::event_wait(loopEvt, (1 << channelSize) - 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], *loops.body[index]));
    }

    return CCU_SUCCESS;
}

CcuResult GroupBroadcastWithoutMyRank(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, std::vector<ccu::remote_addr> dst,
    ccu::local_addr src, GroupOpSizeVars goSize)
{
    GroupBroadcastVar var;
    ccu::variable loopParam;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable loopCfg0;
    ccu::variable loopCfg1;
    CCU_CHK_RET(CreateMultiOpBroadcastWithoutMyRank(ctx, var, channels, channelCount));
    auto& loops = ctx.loopMap["broadcast_without_my_rank"];

    CCU_IF(goSize.addr_offset != 0)
    {
        loopParam = GetLoopParam(0, ctx.moConfig.memSlice * ctx.moConfig.loopCount, 0);
        loopParam = loopParam + goSize.loop_param;
        sliceSize = ctx.moConfig.memSlice;

        var.loopSrc[0].addr = src.addr;
        var.loopSrc[0].token = src.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[0][i].addr = dst[i].addr;
            var.loopRemoteDst[0][i].token = dst[i].token;
        }
        var.loopLen[0] = sliceSize;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopParam;
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        ccu::loop_group group(paraCfg, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        src.addr += goSize.addr_offset;
        for (uint32_t i = 0; i < channelCount; i++) {
            dst[i].addr += goSize.addr_offset;
        }

        var.loopSrc[0].addr = src.addr;
        var.loopSrc[0].token = src.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[0][i].addr = dst[i].addr;
            var.loopRemoteDst[0][i].token = dst[i].token;
        }
        var.loopLen[0] = goSize.residual;

        src.addr += goSize.residual;
        for (uint32_t i = 0; i < channelCount; i++) {
            dst[i].addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;

        var.loopSrc[1].addr = src.addr;
        var.loopSrc[1].token = src.token;
        for (uint32_t i = 0; i < channelCount; ++i) {
            var.loopRemoteDst[1][i].addr = dst[i].addr;
            var.loopRemoteDst[1][i].token = dst[i].token;
        }
        var.loopLen[1] = sliceSize;
        loopCfg0 = GetLoopParam(0, 0, 1);
        loopCfg1 = GetLoopParam(0, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopCfg0;
        loops.loop_param[1] = loopCfg1;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        ccu::loop_group group(goSize.parallel_param, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult CreateMultiOpReduceWithoutMyRank(
    CcuKernelCtxBase& ctx, GroupReduceVar& var, const size_t channels[], uint32_t channelCount, HcclDataType dataType,
    HcclDataType outputDataType, HcclReduceOp opType)
{
    AllocGoResource(ctx.moConfig, ctx.moRes, ctx.resourceAllocated);

    std::string loopType = "reduce_without_my_rank";
    if (ctx.IsLoopEntityRegistered(loopType)) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity(loopType);
    auto& loops = ctx.loopMap[loopType];

    uint32_t channelSize = channelCount;
    uint32_t size = channelSize;
    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    uint32_t usedBufNum = size > expansionNum ? size : expansionNum;
    uint32_t loopNum = 2;
    for (int32_t index = 0; index < loopNum; index++) {
        var.loopRemoteSrc[index].resize(size);

        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt = ctx.moRes.completedEvent[index];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt, channelSize, size, channels, dataType,
                                               outputDataType, opType, &var]() {
            for (uint32_t i = 0; i < channelSize; i++) {
                ccu::read(
                    channels[i], ctx.moRes.ccuBuf[bufBase + i], var.loopRemoteSrc[index][i], var.loopLen[index],
                    loopEvt, 1 << i);
            }
            ccu::event_wait(loopEvt, (1 << size) - 1);

            if (size > 1) {
                ccu::local_reduce(
                    &ctx.moRes.ccuBuf[bufBase], size, dataType, outputDataType, opType, var.loopLen[index], loopEvt, 1);
                ccu::event_wait(loopEvt);
            }

            ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLenExp[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], *loops.body[index]));
    }

    return CCU_SUCCESS;
}

CcuResult GroupReduceWithoutMyRank(
    CcuKernelCtxBase& ctx, const size_t channels[], uint32_t channelCount, ccu::local_addr dst,
    std::vector<ccu::remote_addr> src, GroupOpSizeVars goSize, HcclDataType dataType, HcclDataType outputDataType,
    HcclReduceOp opType)
{
    GroupReduceVar var;
    ccu::variable tmp;
    ccu::variable loopParam;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable loopCfg0;
    ccu::variable loopCfg1;
    CCU_CHK_RET(CreateMultiOpReduceWithoutMyRank(ctx, var, channels, channelCount, dataType, outputDataType, opType));
    auto& loops = ctx.loopMap["reduce_without_my_rank"];

    uint32_t size = channelCount;
    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    ccu::variable sliceSizeExpansion;

    if (expansionNum != 1) {
        tmp = GetExpansionParam(expansionNum);
        dst.token = dst.token + tmp;
    }

    CCU_IF(goSize.loop_param != 0)
    {
        loopParam = GetLoopParam(0, ctx.moConfig.memSlice * ctx.moConfig.loopCount, 0);
        loopParam = loopParam + goSize.loop_param;
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size; ++i) {
            var.loopRemoteSrc[0][i].addr = src[i].addr;
            var.loopRemoteSrc[0][i].token = src[i].token;
        }
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = sliceSize;
        var.loopLenExp[0] = sliceSizeExpansion;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopParam;
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        ccu::loop_group group(paraCfg, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        for (uint32_t i = 0; i < size; i++) {
            src[i].addr += goSize.addr_offset;
        }
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.addr_offset;
        }

        sliceSizeExpansion = 0;
        for (uint32_t i = 0; i < expansionNum; i++) {
            sliceSizeExpansion = sliceSizeExpansion + goSize.residual;
        }
        for (uint32_t i = 0; i < size; ++i) {
            var.loopRemoteSrc[0][i].addr = src[i].addr;
            var.loopRemoteSrc[0][i].token = src[i].token;
        }
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = goSize.residual;
        var.loopLenExp[0] = sliceSizeExpansion;

        for (uint32_t i = 0; i < size; i++) {
            src[i].addr += goSize.residual;
        }
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size; ++i) {
            var.loopRemoteSrc[1][i].addr = src[i].addr;
            var.loopRemoteSrc[1][i].token = src[i].token;
        }
        var.loopDst[1].addr = dst.addr;
        var.loopDst[1].token = dst.token;
        var.loopLen[1] = sliceSize;
        var.loopLenExp[1] = sliceSizeExpansion;
        loopCfg0 = GetLoopParam(0, 0, 1);
        loopCfg1 = GetLoopParam(0, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopCfg0;
        loops.loop_param[1] = loopCfg1;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        ccu::loop_group group(goSize.parallel_param, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult CreateMultiOpCopyV1(CcuKernelCtxBase& ctx, GroupCopyVar& var)
{
    AllocGoResource(
        ctx.moConfig, ctx.moRes, ctx.resourceAllocated, CCU_MS_LOCAL_COPY_LOOP_COUNT, LOCAL_COPY_MS_PER_LOOP);

    std::string loopType = "localcopy";
    if (ctx.IsLoopEntityRegistered(loopType)) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity(loopType);
    auto& loops = ctx.loopMap[loopType];

    uint32_t usedBufNum = ctx.moConfig.memSlice / CCU_MS_SIZE;
    uint32_t loopNum = 2;
    for (uint32_t index = 0; index < loopNum; index++) {
        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt = ctx.moRes.completedEvent[index];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt, usedBufNum, &var]() {
            ccu::local_copy(ctx.moRes.ccuBuf[bufBase], var.loopSrc[index], var.loopLen[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);
            ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLen[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], *loops.body[index]));
    }

    return CCU_SUCCESS;
}

CcuResult CreateMultiOpCopyV2(CcuKernelCtxBase& ctx, GroupCopyVar& var)
{
    AllocGoResource(
        ctx.moConfig, ctx.moRes, ctx.resourceAllocated, CCU_MS_LOCAL_COPY_LOOP_COUNT, LOCAL_COPY_MS_PER_LOOP,
        CCU_LOOP_CKE_NUM_COPY_V2);

    std::string loopType = "localcopy";
    if (ctx.IsLoopEntityRegistered(loopType)) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity(loopType);
    auto& loops = ctx.loopMap[loopType];

    uint32_t usedBufNum = ctx.moConfig.memSlice / CCU_MS_SIZE;
    uint32_t loopNum = 2;
    for (uint32_t index = 0; index < loopNum; index++) {
        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt0 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_COPY_V2 + 0];
        ccu::event loopEvt1 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_COPY_V2 + 1];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt0, loopEvt1, usedBufNum, &var]() {
            ccu::local_copy(ctx.moRes.ccuBuf[bufBase], var.loopSrc[index], var.loopLen[index], loopEvt0, 1);
            ccu::event_wait(loopEvt0, 1);
            ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLen[index], loopEvt1, 1);
            ccu::event_wait(loopEvt1, 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], loops.addr_offset[index], *loops.body[index]));
    }
    return CCU_SUCCESS;
}

static void SetupLoopAddress(
    GroupCopyVar& var, ccu::local_addr& src, ccu::local_addr& dst, int index, ccu::variable size)
{
    var.loopSrc[index].addr = src.addr;
    var.loopSrc[index].token = src.token;
    var.loopDst[index].addr = dst.addr;
    var.loopDst[index].token = dst.token;
    var.loopLen[index] = size;
}

CcuResult GroupCopy(
    CcuKernelCtxBase& ctx, ccu::local_addr dst, ccu::local_addr src, GroupOpSizeVars goSize, CcuVersion ccuVersion)
{
    if (ccuVersion == CcuVersion::CCU_V1) {
        HCCL_INFO("select GroupCopyV1");
        return GroupCopyV1(ctx, dst, src, goSize);
    } else {
        HCCL_INFO("select GroupCopyV2");
        return GroupCopyV2(ctx, dst, src, goSize);
    }
}

CcuResult GroupCopyV1(CcuKernelCtxBase& ctx, ccu::local_addr dst, ccu::local_addr src, GroupOpSizeVars goSize)
{
    GroupCopyVar& var = ctx.GetGcVar();
    ccu::variable loopParam;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable loopCfg0;
    ccu::variable loopCfg1;
    CCU_CHK_RET(CreateMultiOpCopyV1(ctx, var));
    auto& loops = ctx.loopMap["localcopy"];

    CCU_IF(goSize.addr_offset != 0)
    {
        loopParam = GetLoopParam(0, ctx.moConfig.memSlice * ctx.moConfig.loopCount, 0);
        loopParam += goSize.loop_param;
        sliceSize = ctx.moConfig.memSlice;

        SetupLoopAddress(var, src, dst, 0, sliceSize);

        loops.loop_param[0] = loopParam;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        ccu::loop_group group(paraCfg, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        src.addr += goSize.addr_offset;
        dst.addr += goSize.addr_offset;

        SetupLoopAddress(var, src, dst, 0, goSize.residual);

        src.addr += goSize.residual;
        dst.addr += goSize.residual;
        sliceSize = ctx.moConfig.memSlice;

        SetupLoopAddress(var, src, dst, 1, sliceSize);

        loopCfg0 = GetLoopParam(0, 0, 1);
        loopCfg1 = GetLoopParam(0, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopCfg0;
        loops.loop_param[1] = loopCfg1;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        ccu::loop_group group(goSize.parallel_param, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult GroupCopyV2(CcuKernelCtxBase& ctx, ccu::local_addr dst, ccu::local_addr src, GroupOpSizeVars goSize)
{
    GroupCopyVar& var = ctx.GetGcVar();
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable xnOffsetCfg;
    CCU_CHK_RET(CreateMultiOpCopyV2(ctx, var));
    auto& loops = ctx.loopMap["localcopy"];

    CCU_IF(goSize.addr_offset != 0)
    {
        sliceSize = ctx.moConfig.memSlice;

        SetupLoopAddress(var, src, dst, 0, sliceSize);

        loops.loop_param[0] = goSize.loop_param;
        loops.addr_offset[0] = GetLoopGsaOffset(ctx.moConfig.memSlice * ctx.moConfig.loopCount);
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};

        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V2);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_COPY_V2);
        xnOffsetCfg = 0;
        ccu::loop_group group(paraCfg, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        ccu::variable loopIterNum0;
        ccu::variable loopGsaStride0;
        ccu::variable loopContextId0;
        ccu::variable loopIterNum1;
        ccu::variable loopGsaStride1;
        ccu::variable loopContextId1;
        loopIterNum0 = 1;
        loopGsaStride0 = 0;
        loopContextId0 = 0;
        loopIterNum1 = 1;
        loopGsaStride1 = 0;
        loopContextId1 = 0;
        src.addr += goSize.addr_offset;
        dst.addr += goSize.addr_offset;

        SetupLoopAddress(var, src, dst, 0, goSize.residual);

        src.addr += goSize.residual;
        dst.addr += goSize.residual;
        sliceSize = ctx.moConfig.memSlice;

        SetupLoopAddress(var, src, dst, 1, sliceSize);

        loops.loop_param[0] = 1;
        loops.loop_param[1] = 1;
        loops.addr_offset[0] = 0;
        loops.addr_offset[1] = 0;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};

        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_COPY_V2);
        xnOffsetCfg = 0;
        ccu::loop_group group(goSize.parallel_param, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult CreateReduceLoop(
    CcuKernelCtxBase& ctx, GroupLocalReduceVar& var, uint32_t size, HcclDataType dataType, HcclDataType outputDataType,
    HcclReduceOp opType)
{
    AllocGoResource(ctx.moConfig, ctx.moRes, ctx.resourceAllocated, CCU_M2M_LOCAL_COPY_LOOP_COUNT);

    const std::string loopType = "local_reduce";
    if (ctx.IsLoopEntityRegistered(loopType)) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity(loopType);
    auto& loops = ctx.loopMap[loopType];

    constexpr uint32_t loopNum = 2;
    for (uint32_t index = 0; index < loopNum; index++) {
        var.loopScratch[index].resize(size);
        const uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event loopEvt = ctx.moRes.completedEvent[index];

        loops.body[index].reset(new ccu::func([&ctx, index, bufBase, loopEvt, size, dataType, outputDataType, opType,
                                               &var]() {
            for (uint32_t i = 0; i < size; i++) {
                ccu::local_copy(
                    ctx.moRes.ccuBuf[bufBase + i], var.loopScratch[index][i], var.loopLen[index], loopEvt, 1U << i);
            }
            ccu::event_wait(loopEvt, static_cast<uint16_t>((1U << size) - 1U));

            if (size > 1) {
                ccu::local_reduce(
                    &ctx.moRes.ccuBuf[bufBase], size, dataType, outputDataType, opType, var.loopLen[index], loopEvt, 1);
                ccu::event_wait(loopEvt, 1);
            }

            ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLenExp[index], loopEvt, 1);
            ccu::event_wait(loopEvt, 1);
        }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], *loops.body[index]));
    }

    return CCU_SUCCESS;
}

CcuResult CreateReduceLoopV2(
    CcuKernelCtxBase& ctx, GroupLocalReduceVar& var, uint32_t size, HcclDataType dataType, HcclDataType outputDataType,
    HcclReduceOp opType)
{
    constexpr uint32_t LOOP_NUM = 16;
    AllocGoResource(ctx.moConfig, ctx.moRes, ctx.resourceAllocated, LOOP_NUM, 1, CCU_LOOP_CKE_NUM_REDUCE_LOOP_V2);
    if (ctx.IsLoopEntityRegistered("reduce_mesh1d_mem2mem")) {
        return CCU_SUCCESS;
    }
    ctx.CreateLoopEntity("reduce_mesh1d_mem2mem");
    auto& loops = ctx.loopMap["reduce_mesh1d_mem2mem"];

    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    uint32_t usedBufNum = size > expansionNum ? size : expansionNum;
    uint32_t loopNum = 2;

    for (int32_t index = 0; index < loopNum; index++) { // 需要实例化2个Loop
        var.loopScratch[index].resize(size);
        uint32_t bufBase = index * ctx.moConfig.msInterleave;
        ccu::event e0 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_REDUCE_LOOP_V2 + 0];
        ccu::event e1 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_REDUCE_LOOP_V2 + 1];
        ccu::event e2 = ctx.moRes.completedEvent[index * CCU_LOOP_CKE_NUM_REDUCE_LOOP_V2 + 2];
        loops.body[index].reset(
            new ccu::func([&ctx, index, bufBase, e0, e1, e2, size, &var, dataType, outputDataType, opType]() {
                for (uint32_t i = 0; i < size; i++) {
                    ccu::local_copy(
                        ctx.moRes.ccuBuf[bufBase + i], var.loopScratch[index][i], var.loopLen[index], e0, 1 << i);
                }
                ccu::event_wait(e0, (1 << size) - 1);
                if (size > 1) {
                    ccu::local_reduce(
                        &ctx.moRes.ccuBuf[bufBase], size, dataType, outputDataType, opType, var.loopLen[index], e1, 1);
                    ccu::event_wait(e1, 1);
                }

                ccu::local_copy(var.loopDst[index], ctx.moRes.ccuBuf[bufBase], var.loopLenExp[index], e2, 1);
                ccu::event_wait(e2, 1);
            }));

        loops.loops[index].reset(new ccu::loop(loops.loop_param[index], loops.addr_offset[index], *loops.body[index]));
    }
    return CCU_SUCCESS;
}

CcuResult GroupLocalReduce(
    CcuKernelCtxBase& ctx, ccu::local_addr outDstOrg, std::vector<ccu::local_addr>& scratchOrg, GroupOpSizeVars goSize,
    HcclDataType dataType, HcclDataType outputDataType, HcclReduceOp opType, CcuVersion ccuVersion)
{
    if (ccuVersion == CcuVersion::CCU_V1) {
        HCCL_INFO("select ReduceLoopGroupV1");
        return GroupLocalReduceV1(ctx, outDstOrg, scratchOrg, goSize, dataType, outputDataType, opType);
    } else {
        HCCL_INFO("select ReduceLoopGroupV2");
        return GroupLocalReduceV2(ctx, outDstOrg, scratchOrg, goSize, dataType, outputDataType, opType);
    }
}

CcuResult GroupLocalReduceV1(
    CcuKernelCtxBase& ctx, ccu::local_addr outDstOrg, std::vector<ccu::local_addr>& scratchOrg, GroupOpSizeVars goSize,
    HcclDataType dataType, HcclDataType outputDataType, HcclReduceOp opType)
{
    CCU_CHK_RET(CheckCcuReduceDataType(dataType, opType));
    const uint32_t size = scratchOrg.size();

    // var 由 ctx 持有：loop body lambda 捕获 &var，函数局部 var 析构后图内 handle 悬垂
    GroupLocalReduceVar& var = ctx.GetGlrVar();
    ccu::variable tmp;
    ccu::variable loopParam;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable loopCfg0;
    ccu::variable loopCfg1;
    CCU_CHK_RET(CreateReduceLoop(ctx, var, size, dataType, outputDataType, opType));
    auto& loops = ctx.loopMap["local_reduce"];

    const uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    ccu::variable sliceSizeExpansion;

    // 对齐 hccl ReduceLoopGroupV1：LocalAddr 拷贝构造即句柄别名，dst/scratch 须用新寄存器隔离
    // （每窗口 MOV 重灌），段内推进只打隔离寄存器——直推调用方寄存器会逐窗口累进致多窗口漂移
    ccu::local_addr dst;
    dst.addr = outDstOrg.addr;
    dst.token = outDstOrg.token;

    std::vector<ccu::local_addr> scratch;
    for (uint32_t idx = 0; idx < size; idx++) {
        ccu::local_addr scratchAddr;
        scratchAddr.addr = scratchOrg[idx].addr;
        scratchAddr.token = scratchOrg[idx].token;
        scratch.push_back(scratchAddr);
    }
    if (expansionNum != 1) {
        tmp = GetExpansionParam(expansionNum);
        dst.token = dst.token + tmp;
    }

    CCU_IF(goSize.loop_param != 0)
    {
        loopParam = GetLoopParam(0, ctx.moConfig.memSlice * ctx.moConfig.loopCount, 0);
        loopParam += goSize.loop_param;
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size; ++i) {
            var.loopScratch[0][i].addr = scratch[i].addr;
            var.loopScratch[0][i].token = scratch[i].token;
        }
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = sliceSize;
        var.loopLenExp[0] = sliceSizeExpansion;
        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopParam;
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        ccu::loop_group group(paraCfg, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0)
    {
        for (uint32_t i = 0; i < size; i++) {
            scratch[i].addr += goSize.addr_offset;
        }
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.addr_offset;
        }

        sliceSizeExpansion = 0;
        for (uint32_t i = 0; i < expansionNum; i++) {
            sliceSizeExpansion += goSize.residual;
        }

        for (uint32_t i = 0; i < size; ++i) {
            var.loopScratch[0][i].addr = scratch[i].addr;
            var.loopScratch[0][i].token = scratch[i].token;
        }
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = goSize.residual;
        var.loopLenExp[0] = sliceSizeExpansion;

        for (uint32_t i = 0; i < size; i++) {
            scratch[i].addr += goSize.residual;
        }
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size; ++i) {
            var.loopScratch[1][i].addr = scratch[i].addr;
            var.loopScratch[1][i].token = scratch[i].token;
        }
        var.loopDst[1].addr = dst.addr;
        var.loopDst[1].token = dst.token;
        var.loopLen[1] = sliceSize;
        var.loopLenExp[1] = sliceSizeExpansion;
        loopCfg0 = GetLoopParam(0, 0, 1);
        loopCfg1 = GetLoopParam(0, 0, 1);
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, 1);

        loops.loop_param[0] = loopCfg0;
        loops.loop_param[1] = loopCfg1;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        ccu::loop_group group(goSize.parallel_param, offsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

CcuResult GroupLocalReduceV2(
    CcuKernelCtxBase& ctx, ccu::local_addr outDstOrg, std::vector<ccu::local_addr>& scratchOrg, GroupOpSizeVars goSize,
    HcclDataType dataType, HcclDataType outputDataType, HcclReduceOp opType)
{
    const uint32_t size = scratchOrg.size();

    GroupLocalReduceVar var;
    ccu::variable tmp;
    ccu::variable sliceSize;
    ccu::variable paraCfg;
    ccu::variable offsetCfg;
    ccu::variable xnOffsetCfg;
    CCU_CHK_RET(CreateReduceLoopV2(ctx, var, size, dataType, outputDataType, opType));
    auto& loops = ctx.loopMap["reduce_mesh1d_mem2mem"];

    uint32_t expansionNum = GetReduceExpansionNum(opType, dataType, outputDataType);
    ccu::variable sliceSizeExpansion;

    ccu::local_addr dst = outDstOrg;
    if (expansionNum != 1) {
        tmp = GetExpansionParam(expansionNum);
        dst.token = dst.token + tmp;
    }

    // m部分
    CCU_IF(goSize.loop_param != 0) // goSize1
    {
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size; ++i) {
            var.loopScratch[0][i].addr = scratchOrg[i].addr;
            var.loopScratch[0][i].token = scratchOrg[i].token;
        }
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = sliceSize;
        var.loopLenExp[0] = sliceSizeExpansion;

        paraCfg = GetParallelParam(ctx.moConfig.loopCount - 1, 0, 1, CcuVersion::CCU_V2);

        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_REDUCE_LOOP_V2);

        loops.loop_param[0] = goSize.loop_param;
        loops.addr_offset[0] = GetLoopGsaOffset(ctx.moConfig.memSlice * ctx.moConfig.loopCount);
        std::vector<ccu::loop> grpLoops{*loops.loops[0]};
        xnOffsetCfg = 0;
        ccu::loop_group group(paraCfg, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }

    CCU_IF(goSize.parallel_param != 0) // goSize2
    {
        for (uint32_t i = 0; i < size; i++) {
            scratchOrg[i].addr += goSize.addr_offset;
        }

        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.addr_offset;
        }

        sliceSizeExpansion = 0;
        for (uint32_t i = 0; i < expansionNum; i++) {
            sliceSizeExpansion += goSize.residual; // goSize3
        }

        for (uint32_t i = 0; i < size; ++i) {
            var.loopScratch[0][i].addr = scratchOrg[i].addr;
            var.loopScratch[0][i].token = scratchOrg[i].token;
        }
        var.loopDst[0].addr = dst.addr;
        var.loopDst[0].token = dst.token;
        var.loopLen[0] = goSize.residual;
        var.loopLenExp[0] = sliceSizeExpansion;

        for (uint32_t i = 0; i < size; i++) {
            scratchOrg[i].addr += goSize.residual;
        }
        for (uint32_t i = 0; i < expansionNum; i++) {
            dst.addr += goSize.residual;
        }
        sliceSize = ctx.moConfig.memSlice;
        sliceSizeExpansion = ctx.moConfig.memSlice * expansionNum;

        for (uint32_t i = 0; i < size; ++i) {
            var.loopScratch[1][i].addr = scratchOrg[i].addr;
            var.loopScratch[1][i].token = scratchOrg[i].token;
        }
        var.loopDst[1].addr = dst.addr;
        var.loopDst[1].token = dst.token;
        var.loopLen[1] = sliceSize;
        var.loopLenExp[1] = sliceSizeExpansion;
        offsetCfg = GetOffsetParam(ctx.moConfig.memSlice, ctx.moConfig.msInterleave, CCU_LOOP_CKE_NUM_REDUCE_LOOP_V2);

        loops.loop_param[0] = 1;
        loops.loop_param[1] = 1;
        loops.addr_offset[0] = 0;
        loops.addr_offset[1] = 0;
        std::vector<ccu::loop> grpLoops{*loops.loops[0], *loops.loops[1]};
        xnOffsetCfg = 0;
        ccu::loop_group group(goSize.parallel_param, offsetCfg, xnOffsetCfg, ctx.moConfig.loopCount, grpLoops);
    }
    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
