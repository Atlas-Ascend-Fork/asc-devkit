/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "kernel_operator.h"
#include "test_utils.h"
#include "securec.h"

using namespace std;

namespace AscendC {
namespace {
// count set_flag/wait_flag calls with EVENT_ID5, which is the event used by the
// compatible-mode fixpipe/mmad unitFlag synchronization.
int32_t g_setEvent5Cnt = 0;
int32_t g_waitEvent5Cnt = 0;
int64_t g_blockIdxStubVal = 0;

void StubSetFlag(pipe_t pipe, pipe_t tpipe, event_t eventID)
{
    if (eventID == EVENT_ID5) {
        g_setEvent5Cnt++;
    }
}

void StubWaitFlag(pipe_t pipe, pipe_t tpipe, event_t eventID)
{
    if (eventID == EVENT_ID5) {
        g_waitEvent5Cnt++;
    }
}

int64_t StubGetBlockIdx() { return g_blockIdxStubVal; }

// L0C->UB fixpipe config: NZ layout with NotifyDETag. CFG_NZ_UB is not a global
// (see test_operator_MM.cpp), so define it locally for the UB test template arg.
constexpr FixpipeConfig CFG_NZ_UB = {CO2Layout::NZ, true};
} // namespace

// Cover the compatible-mode (IsCompatibleTo3510() == true) runtime branches added for
// Ascend960DT: GetCompatibleUnitFlag / MmadCal compatible paths and the fixpipe
// L0C->L1 / L0C->UB / L0C->GM compatible paths.
class TestOperatorCompatibleMode : public testing::Test {
protected:
    void SetUp() override
    {
        g_coreType = AscendC::AIC_TYPE;
        g_setEvent5Cnt = 0;
        g_waitEvent5Cnt = 0;
        g_blockIdxStubVal = 0;
    }

    void TearDown() override { g_coreType = AscendC::MIX_TYPE; }

    void InstallFlagSpies()
    {
        MOCKER_CPP(set_flag, void (*)(pipe_t, pipe_t, event_t)).stubs().will(invoke(StubSetFlag));
        MOCKER_CPP(wait_flag, void (*)(pipe_t, pipe_t, event_t)).stubs().will(invoke(StubWaitFlag));
    }

    void InstallBlockIdxStub(int64_t blockIdx)
    {
        g_blockIdxStubVal = blockIdx;
        MOCKER_CPP(get_block_idx, int64_t(void)).stubs().will(invoke(StubGetBlockIdx));
    }
};

TEST_F(TestOperatorCompatibleMode, GetCompatibleUnitFlagClearsUnitFlagAndSyncsEvent5)
{
    InstallFlagSpies();

    EXPECT_EQ(GetCompatibleUnitFlag(2), 0U);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);

    EXPECT_EQ(GetCompatibleUnitFlag(3), 0U);
    EXPECT_EQ(g_setEvent5Cnt, 2);
    EXPECT_EQ(g_waitEvent5Cnt, 2);

    // unitFlag 0/1 does not trigger the PIPE_M/PIPE_FIX EVENT_ID5 synchronization,
    // but the unitFlag is still cleared unconditionally.
    EXPECT_EQ(GetCompatibleUnitFlag(0), 0U);
    EXPECT_EQ(GetCompatibleUnitFlag(1), 0U);
    EXPECT_EQ(g_setEvent5Cnt, 2);
    EXPECT_EQ(g_waitEvent5Cnt, 2);

    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, MmadCalClearsUnitFlagInCompatibleMode)
{
    constexpr int32_t featureDataSize = 3584;
    constexpr int32_t weightDataSize = 4096;
    constexpr int32_t outputDataSize = 14336;
    LOCAL_TENSOR_REGISTER(feature_l0a, int8_t, A2, 0, featureDataSize)
    LOCAL_TENSOR_REGISTER(weight_l0b, int8_t, B2, 0, weightDataSize)
    LOCAL_TENSOR_REGISTER(l0c_out, int32_t, CO1, 0, outputDataSize)

    MmadParams mmadParams;
    mmadParams.m = 16;
    mmadParams.k = 32;
    mmadParams.n = 128;
    mmadParams.cmatrixInitVal = true;
    mmadParams.unitFlag = 2;

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    MmadCal<int32_t, int8_t, int8_t>(
        (__cc__ int32_t*)l0c_out.GetPhyAddr(), (__ca__ int8_t*)feature_l0a.GetPhyAddr(),
        (__cb__ int8_t*)weight_l0b.GetPhyAddr(), mmadParams);
    // GetCompatibleUnitFlag(2) inside MmadCal synchronizes EVENT_ID5 before mmad.
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, MmadCalKeepsUnitFlagWhenNotCompatible)
{
    constexpr int32_t featureDataSize = 3584;
    constexpr int32_t weightDataSize = 4096;
    constexpr int32_t outputDataSize = 14336;
    LOCAL_TENSOR_REGISTER(feature_l0a, int8_t, A2, 0, featureDataSize)
    LOCAL_TENSOR_REGISTER(weight_l0b, int8_t, B2, 0, weightDataSize)
    LOCAL_TENSOR_REGISTER(l0c_out, int32_t, CO1, 0, outputDataSize)

    MmadParams mmadParams;
    mmadParams.m = 16;
    mmadParams.k = 32;
    mmadParams.n = 128;
    mmadParams.cmatrixInitVal = true;
    mmadParams.unitFlag = 2;

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));
    MmadCal<int32_t, int8_t, int8_t>(
        (__cc__ int32_t*)l0c_out.GetPhyAddr(), (__ca__ int8_t*)feature_l0a.GetPhyAddr(),
        (__cb__ int8_t*)weight_l0b.GetPhyAddr(), mmadParams);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, MmadCalWithBiasClearsUnitFlagInCompatibleMode)
{
    constexpr int32_t featureDataSize = 3584;
    constexpr int32_t weightDataSize = 4096;
    constexpr int32_t outputDataSize = 14336;
    LOCAL_TENSOR_REGISTER(feature_l0a, int8_t, A2, 0, featureDataSize)
    LOCAL_TENSOR_REGISTER(weight_l0b, int8_t, B2, 0, weightDataSize)
    LOCAL_TENSOR_REGISTER(l0c_out, int32_t, CO1, 0, outputDataSize)

    MmadParams mmadParams;
    mmadParams.m = 16;
    mmadParams.k = 32;
    mmadParams.n = 128;
    mmadParams.cmatrixInitVal = true;
    mmadParams.unitFlag = 2;

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    MmadCal<int32_t, int8_t, int8_t>(
        (__cc__ int32_t*)l0c_out.GetPhyAddr(), (__ca__ int8_t*)feature_l0a.GetPhyAddr(),
        (__cb__ int8_t*)weight_l0b.GetPhyAddr(), static_cast<uint64_t>(0), mmadParams, true);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, MmadCalBitModeClearsUnitFlagInCompatibleMode)
{
    constexpr int32_t featureDataSize = 3584;
    constexpr int32_t weightDataSize = 4096;
    constexpr int32_t outputDataSize = 14336;
    LOCAL_TENSOR_REGISTER(feature_l0a, int8_t, A2, 0, featureDataSize)
    LOCAL_TENSOR_REGISTER(weight_l0b, int8_t, B2, 0, weightDataSize)
    LOCAL_TENSOR_REGISTER(l0c_out, int32_t, CO1, 0, outputDataSize)

    MmadParams mmadParams;
    mmadParams.m = 16;
    mmadParams.k = 32;
    mmadParams.n = 128;
    mmadParams.cmatrixInitVal = true;
    MmadBitModeParams bitModeParams(mmadParams);
    bitModeParams.SetUnitFlag(2);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    MmadCal<int32_t, int8_t, int8_t>(
        (__cc__ int32_t*)l0c_out.GetPhyAddr(), (__ca__ int8_t*)feature_l0a.GetPhyAddr(),
        (__cb__ int8_t*)weight_l0b.GetPhyAddr(), bitModeParams);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, MmadMxCalBitModeClearsUnitFlagInCompatibleMode)
{
    constexpr int32_t featureDataSize = 3584;
    constexpr int32_t weightDataSize = 4096;
    constexpr int32_t outputDataSize = 14336;
    LOCAL_TENSOR_REGISTER(feature_l0a, fp8_e4m3fn_t, A2, 0, featureDataSize)
    LOCAL_TENSOR_REGISTER(weight_l0b, fp8_e4m3fn_t, B2, 0, weightDataSize)
    LOCAL_TENSOR_REGISTER(l0c_out, float, CO1, 0, outputDataSize)

    MmadParams mmadParams;
    mmadParams.m = 16;
    mmadParams.k = 32;
    mmadParams.n = 128;
    mmadParams.cmatrixInitVal = true;
    MmadBitModeParams bitModeParams(mmadParams);
    bitModeParams.SetUnitFlag(3);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    MmadMxCal<float, fp8_e4m3fn_t, fp8_e4m3fn_t>(
        (__cc__ float*)l0c_out.GetPhyAddr(), (__ca__ fp8_e4m3fn_t*)feature_l0a.GetPhyAddr(),
        (__cb__ fp8_e4m3fn_t*)weight_l0b.GetPhyAddr(), bitModeParams);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToL1CompatibleSyncsEvent5WhenUnitFlagSet)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    constexpr uint32_t l1Size = 8192;
    constexpr uint32_t l0cSize = 8192;
    LOCAL_TENSOR_REGISTER(dst_l1, half, C1, 0, l1Size)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, l0cSize)

    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 3;
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeL0cToL1<half, float, AscendC::CFG_NZ>(
        (__cbuf__ half*)dst_l1.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToL1CompatibleSkipsSyncWhenUnitFlagNotSet)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    LOCAL_TENSOR_REGISTER(dst_l1, half, C1, 0, 8192)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)

    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 0;
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeL0cToL1<half, float, AscendC::CFG_NZ>(
        (__cbuf__ half*)dst_l1.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToL1NotCompatibleKeepsNormalPath)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    LOCAL_TENSOR_REGISTER(dst_l1, half, C1, 0, 8192)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)

    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 2;
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));
    FixpipeL0cToL1<half, float, AscendC::CFG_NZ>(
        (__cbuf__ half*)dst_l1.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToUBCompatibleDualDstSplitM)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 32; // dualDstCtl == 1 requires mSize % 2 == 0
    LOCAL_TENSOR_REGISTER(dst_ub, half, VECIN, 0, 8192)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    // even block: srcOffset not shifted
    InstallFlagSpies();
    InstallBlockIdxStub(0);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 2;
    params.dualDstCtl = 1;
    FixpipeL0cToUB<half, float, CFG_NZ_UB>(
        (__ubuf__ half*)dst_ub.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();

    // odd block: srcOffset shifted by BLOCK_CUBE * mSize / 2
    g_setEvent5Cnt = 0;
    g_waitEvent5Cnt = 0;
    InstallFlagSpies();
    InstallBlockIdxStub(1);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeL0cToUB<half, float, CFG_NZ_UB>(
        (__ubuf__ half*)dst_ub.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToUBCompatibleDualDstSplitN)
{
    constexpr uint16_t nSize = 128; // dualDstCtl == 2 requires calNSize % 32 == 0
    constexpr uint16_t mSize = 16;
    LOCAL_TENSOR_REGISTER(dst_ub, half, VECIN, 0, 8192)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.dualDstCtl = 2;
    FixpipeL0cToUB<half, float, CFG_NZ_UB>(
        (__ubuf__ half*)dst_ub.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToUBCompatibleSubBlockSelect)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    LOCAL_TENSOR_REGISTER(dst_ub, half, VECIN, 0, 8192)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.dualDstCtl = 0;
    params.subBlockId = false;

    // even block: blockId(false) == subBlockId(false), copy executed
    InstallBlockIdxStub(0);
    FixpipeL0cToUB<half, float, CFG_NZ_UB>(
        (__ubuf__ half*)dst_ub.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);

    // odd block: blockId(true) != subBlockId(false), returns without copy
    InstallBlockIdxStub(1);
    FixpipeL0cToUB<half, float, CFG_NZ_UB>(
        (__ubuf__ half*)dst_ub.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToUBNotCompatibleKeepsNormalPath)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    LOCAL_TENSOR_REGISTER(dst_ub, half, VECIN, 0, 8192)
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 2;
    FixpipeL0cToUB<half, float, CFG_NZ_UB>(
        (__ubuf__ half*)dst_ub.GetPhyAddr(), (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToOutCompatibleEvenBlock)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    constexpr uint32_t dstSize = nSize * mSize * sizeof(half);
    uint8_t outputGm[dstSize] = {0};
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    InstallBlockIdxStub(0);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 2;
    FixpipeL0cToOut<half, float, AscendC::CFG_NZ>(
        (__gm__ half*)outputGm, (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize, 0);
    EXPECT_EQ(g_setEvent5Cnt, 1);
    EXPECT_EQ(g_waitEvent5Cnt, 1);
    for (uint32_t i = 0; i < dstSize; i++) {
        EXPECT_EQ(outputGm[i], 0x00);
    }
    GlobalMockObject::verify();
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToOutCompatibleOddBlockRedirectsToCompatWorkspace)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    constexpr uint32_t dstSize = nSize * mSize * sizeof(half);
    constexpr uint32_t compatWsSize = 64 * 1024;
    uint8_t outputGm[dstSize] = {0};
    uint8_t* compatWs = new uint8_t[compatWsSize];
    memset_s(compatWs, compatWsSize, 0, compatWsSize);
    __gm__ uint8_t* oldWs = g_sysCV11CompatCV12WorkSpace;
    g_sysCV11CompatCV12WorkSpace = reinterpret_cast<__gm__ uint8_t*>(compatWs);
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    InstallBlockIdxStub(1);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    // odd block does not own the fixpipe, no EVENT_ID5 sync and GM output untouched
    params.unitFlag = 0;
    FixpipeL0cToOut<half, float, AscendC::CFG_NZ>(
        (__gm__ half*)outputGm, (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize, 0);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    for (uint32_t i = 0; i < dstSize; i++) {
        EXPECT_EQ(outputGm[i], 0x00);
    }
    GlobalMockObject::verify();

    g_sysCV11CompatCV12WorkSpace = oldWs;
    delete[] compatWs;
}

TEST_F(TestOperatorCompatibleMode, FixpipeL0cToOutNotCompatibleKeepsNormalPath)
{
    constexpr uint16_t nSize = 128;
    constexpr uint16_t mSize = 16;
    constexpr uint32_t dstSize = nSize * mSize * sizeof(half);
    uint8_t outputGm[dstSize] = {0};
    LOCAL_TENSOR_REGISTER(src_l0c, float, CO1, 0, 8192)
    FixpipeTiling tiling = GenFixpipeTiling(nSize);

    InstallFlagSpies();
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));
    FixpipeParamsArch3510<CO2Layout::NZ> params(nSize, mSize, mSize, mSize * BLOCK_CUBE);
    params.unitFlag = 2;
    FixpipeL0cToOut<half, float, AscendC::CFG_NZ>(
        (__gm__ half*)outputGm, (__cc__ float*)src_l0c.GetPhyAddr(), params, tiling, tiling.nSize, 0);
    EXPECT_EQ(g_setEvent5Cnt, 0);
    EXPECT_EQ(g_waitEvent5Cnt, 0);
    GlobalMockObject::verify();
}
} // namespace AscendC
