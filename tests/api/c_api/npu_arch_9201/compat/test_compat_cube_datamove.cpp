/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "../utils/test_compat_datamove_utils.h"

namespace CompatTest {
using Unit = asc_unit_flag_mode;
using Dual = asc_dual_dst_mode;
constexpr auto cache = asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM;
constexpr auto noRelu = asc_relu_pre_mode::NONE;
constexpr auto noQuant = asc_quant_mode::NoQuant;

// The local transfer stubs deduce each argument type, including literal zeros on the odd-block path.
template <
    typename Dst, typename DstStride = uint32_t, typename SrcStride = uint16_t, typename UnitFlag = uint8_t,
    typename Quant = QuantMode_t, typename Relu = uint8_t>
void RecordGm(
    Dst* dst, float* src, int, uint16_t n, uint16_t m, DstStride, SrcStride, uint8_t, bool, bool, UnitFlag unit, Quant,
    Relu, bool, bool, QuantMode_post, uint8_t, bool, bool, uint8_t, bool, bool, bool, bool, bool, bool)
{
    stores.push_back({dst, src, n, m, static_cast<uint8_t>(unit)});
}

template <typename Dst>
void RecordUb(
    Dst* dst, float* src, uint16_t n, uint16_t m, uint32_t, uint16_t, uint8_t, bool, bool, uint8_t, uint8_t unit,
    uint64_t, uint8_t, bool, bool, uint64_t, uint8_t, bool, bool, uint8_t, bool, bool, bool, bool, bool, bool)
{
    stores.push_back({dst, src, n, m, unit});
}

template <typename Dst>
void RecordL1(
    Dst* dst, float* src, uint16_t n, uint16_t m, uint32_t, uint16_t, bool, uint8_t, uint8_t unit, QuantMode_t, uint8_t,
    bool, bool, QuantMode_post, uint8_t, bool, bool, bool, bool, bool, bool, bool, bool, bool)
{
    stores.push_back({dst, src, n, m, unit});
}

class TestCompatCubeDatamove : public TestCompatDatamoveUtils {
protected:
    void ExpectStore(void* output, float* input, uint16_t n, uint16_t m, uint8_t unit)
    {
        ASSERT_EQ(stores.size(), 1U);
        EXPECT_EQ(stores[0].dst, output);
        EXPECT_EQ(stores[0].src, input);
        EXPECT_EQ(stores[0].n, n);
        EXPECT_EQ(stores[0].m, m);
        EXPECT_EQ(stores[0].unit, unit);
        stores.clear();
    }

    // Cover both block parities, native execution and the inactive vector core for each overload.
    template <typename Src, typename Dst>
    void CheckFixpipe()
    {
        constexpr size_t elementCount = 512;
        Src input[elementCount]{};
        Dst output[elementCount]{};
        auto run = [&](int block, int ratio, uint32_t type, size_t expectedSyncs) {
            blockId = block;
            mixVectorCount = ratio;
            g_coreType = type;
            asc_copy_l0c2gm(
                output, input, 32, 16, 256, 16, cache, Unit::DISABLE, noQuant, noRelu, false, false, false, false);
            EXPECT_TRUE(syncs.empty());
            asc_copy_l0c2ub(
                output, input, 32, 16, 256, 16, 1, Dual::DUAL_DST_DISABLE, Unit::ENABLE_UPDATE, noQuant, noRelu, false,
                false, false, false);
            ExpectSync(PIPE_M, PIPE_FIX, expectedSyncs);
            asc_copy_l0c2l1(
                output, input, 32, 16, 256, 16, Unit::ENABLE_KEEP, noQuant, noRelu, false, false, false, false);
            ExpectSync(PIPE_M, PIPE_FIX, expectedSyncs);
            asc_copy_l0c2ub(
                output, input, 32, 16, 256, 16, Unit::ENABLE_UPDATE, noQuant, noRelu, false, false, false, false);
            EXPECT_TRUE(syncs.empty());
        };
        run(0, 2, C_API_AIC_TYPE, 1);
        run(1, 2, C_API_AIC_TYPE, 1);
        run(1, 1, C_API_AIC_TYPE, 0);
        run(1, 2, C_API_AIV_TYPE, 0);
    }
};

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_float) { CheckFixpipe<float, float>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_half) { CheckFixpipe<float, half>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_bfloat16_t) { CheckFixpipe<float, bfloat16_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_fp8_e4m3fn_t) { CheckFixpipe<float, fp8_e4m3fn_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_hifloat8_t) { CheckFixpipe<float, hifloat8_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_int8_t) { CheckFixpipe<float, int8_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_uint8_t) { CheckFixpipe<float, uint8_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_float_To_int4b_t) { CheckFixpipe<float, int4b_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_int32_t_To_int32_t) { CheckFixpipe<int32_t, int32_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_int32_t_To_half) { CheckFixpipe<int32_t, half>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_int32_t_To_bfloat16_t) { CheckFixpipe<int32_t, bfloat16_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_int32_t_To_int8_t) { CheckFixpipe<int32_t, int8_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_int32_t_To_uint8_t) { CheckFixpipe<int32_t, uint8_t>(); }

TEST_F(TestCompatCubeDatamove, Fixpipe_int32_t_To_int4b_t) { CheckFixpipe<int32_t, int4b_t>(); }

TEST_F(TestCompatCubeDatamove, GmRoutesOnlyOddCompatibleBlocksToWorkspace)
{
    auto gm = HookInstruction<RecordGm<float>>(copy_matrix_cc_to_gm);
    auto oddGm = HookInstruction<RecordGm<float, int, int, int, int, int>>(copy_matrix_cc_to_gm);
    auto copy = [&] {
        asc_copy_l0c2gm(
            dst, src, 64, 32, 1024, 48, cache, Unit::ENABLE_UPDATE, noQuant, noRelu, false, false, false, false);
    };
    copy();
    ExpectSync(PIPE_M, PIPE_FIX);
    ExpectStore(dst, src, 64, 32, 0);
    blockId = 1;
    copy();
    ExpectSync(PIPE_M, PIPE_FIX);
    ExpectStore(workspace + oddOffset, src, 16, 1, 0);
    mixVectorCount = 1;
    copy();
    EXPECT_TRUE(syncs.empty());
    ExpectStore(dst, src, 64, 32, 3);
}

TEST_F(TestCompatCubeDatamove, UbSplitsSourceAndSelectsSingleDestination)
{
    auto ub = HookInstruction<RecordUb<float>>(copy_matrix_cc_to_ub);
    auto copy = [&](Dual mode) {
        asc_copy_l0c2ub(
            dst, src, 64, 32, 1024, 48, 0, mode, Unit::ENABLE_KEEP, noQuant, noRelu, false, false, false, false);
        ExpectSync(PIPE_M, PIPE_FIX, mixVectorCount == 2 ? 1 : 0);
    };
    for (int block : {0, 1}) {
        blockId = block;
        copy(Dual::DUAL_DST_SPLIT_M);
        ExpectStore(dst, src + block * 256, 64, 16, 0);
        copy(Dual::DUAL_DST_SPLIT_N);
        ExpectStore(dst, src + block * 32 * 48, 32, 32, 0);
        copy(Dual::DUAL_DST_DISABLE);
        if (block == 0) {
            ExpectStore(dst, src, 64, 32, 0);
        } else {
            EXPECT_TRUE(stores.empty());
        }
    }
    asc_copy_l0c2ub(dst, src, 64, 32, 1024, 48, Unit::ENABLE_UPDATE, noQuant, noRelu, false, false, false, false);
    EXPECT_TRUE(syncs.empty());
    ExpectStore(dst, src, 64, 32, 3);
    mixVectorCount = 1;
    copy(Dual::DUAL_DST_SPLIT_N);
    ExpectStore(dst, src, 64, 32, 2);
}

TEST_F(TestCompatCubeDatamove, L1ClearsUnitFlagOnlyInCompatibilityMode)
{
    auto l1 = HookInstruction<RecordL1<float>>(copy_matrix_cc_to_cbuf);
    for (int ratio : {2, 1}) {
        mixVectorCount = ratio;
        asc_copy_l0c2l1(dst, src, 64, 32, 1024, 48, Unit::ENABLE_KEEP, noQuant, noRelu, false, false, false, false);
        ExpectSync(PIPE_M, PIPE_FIX, ratio == 2 ? 1 : 0);
        ExpectStore(dst, src, 64, 32, ratio == 2 ? 0 : 2);
    }
}

TEST_F(TestCompatCubeDatamove, LegacyUbSynchronizesBothModes)
{
    blockId = 1;
    for (uint8_t mode : {0, 2}) {
        asc_copy_l0c2ub(
            dst, src, 64, 32, 1024, 48, mode, false, 0, 3, 0, 0, false, false, 0, 0, false, 0, false, false, false,
            false);
        ExpectSync(PIPE_M, PIPE_FIX);
    }
}

TEST_F(TestCompatCubeDatamove, NativeRoundOverloadsSkipCompatibility)
{
    blockId = 1;
    auto gm = HookInstruction<RecordGm<half>>(copy_matrix_cc_to_gm);
    auto ub = HookInstruction<RecordUb<half>>(copy_matrix_cc_to_ub);
    auto l1 = HookInstruction<RecordL1<half>>(copy_matrix_cc_to_cbuf);
    half fp16[256]{};
    bfloat16_t bf16[256]{};
    constexpr auto round = asc_quant_pre_round_mode::RO;
    auto check = [&](auto* output, asc_quant_mode quant) {
        auto expectNative = [&] {
            EXPECT_TRUE(syncs.empty());
            if (quant == asc_quant_mode::F322F16 && g_coreType == C_API_AIC_TYPE) {
                ExpectStore(output, src, 16, 16, 2);
            } else {
                EXPECT_TRUE(stores.empty());
            }
        };
        asc_copy_l0c2gm(
            output, src, 16, 16, 256, 16, cache, round, Unit::ENABLE_KEEP, quant, noRelu, false, false, false, false);
        expectNative();
        asc_copy_l0c2l1(
            output, src, 16, 16, 256, 16, round, Unit::ENABLE_KEEP, quant, noRelu, false, false, false, false);
        expectNative();
        asc_copy_l0c2ub(
            output, src, 16, 16, 256, 16, round, Unit::ENABLE_KEEP, quant, noRelu, false, false, false, false);
        expectNative();
    };
    for (auto type : {C_API_AIC_TYPE, C_API_AIV_TYPE}) {
        g_coreType = type;
        check(fp16, asc_quant_mode::F322F16);
        check(bf16, asc_quant_mode::F322BF16);
    }
}

TEST_F(TestCompatCubeDatamove, WrappedMessageIsConsumedOnceBeforeL1Read)
{
    blockId = evenBlock;
    indices[0] = indices[1] = depth - 1;
    g_coreType = C_API_AIV_TYPE;
    auto* l1 = reinterpret_cast<void*>(l1Addr);
    asc_copy_ub2l1(l1, src, 2, 3, 1, 2);
    ASSERT_EQ(indices[1], 0U);
    EXPECT_EQ(messages[depth - 1].dstBlockId, oddBlock);
    syncs.clear();
    g_coreType = C_API_AIC_TYPE;
    half tile[256]{};
    asc_copy_l12l0a(tile, tile, 0, 0, 1, 1, 1, 1);
    EXPECT_EQ(replayed, std::vector<void*>{l1});
    EXPECT_EQ(indices[0], 0U);
    ExpectSync(PIPE_MTE2, PIPE_MTE1);
    asc_copy_l12l0b(tile, tile, 0, 0, 1, 1, 1, 1);
    ExpectSync(PIPE_MTE2, PIPE_MTE1);
    EXPECT_EQ(replayed.size(), 1U);
}

TEST_F(TestCompatCubeDatamove, EmptyQueueStillSynchronizesTheDestinationPipe)
{
    asc_copy_l12fb(dst, src, 64);
    ExpectSync(PIPE_MTE2, PIPE_FIX);
    asc_copy_l12bt(0, static_cast<void*>(src), 64);
    ExpectSync(PIPE_MTE2, PIPE_MTE1);
    asc_copy_l12ub(dst, src, 1, 1, 2, 0, 0);
    ExpectSync(PIPE_MTE2, PIPE_MTE1);
    EXPECT_TRUE(stores.empty());
    blockId = 1;
    asc_copy_l12ub(dst, src, 1, 1, 2, 0, 0);
    ExpectSync(PIPE_MTE2, PIPE_MTE1);
    ASSERT_EQ(stores.size(), 1U);
    EXPECT_EQ(stores[0].dst, dst);
    EXPECT_TRUE(replayed.empty());
}

TEST_F(TestCompatCubeDatamove, WrongCoreDoesNotIssueTransfers)
{
    asc_copy_ub2l1(dst, src, 32);
    g_coreType = C_API_AIV_TYPE;
    asc_copy_l12ub(dst, src, 0, 1, 1, 0, 0);
    half tile[256]{};
    asc_copy_l12l0a(tile, tile, 0, 0, 1, 1, 1, 1);
    asc_copy_l12l0b(tile, tile, 0, 0, 1, 1, 1, 1);
    asc_copy_l12fb(dst, src, 64);
    asc_copy_l12bt(0, static_cast<void*>(src), 64);
    asc_copy_l0c2ub(
        dst, src, 64, 32, 1024, 48, 0, false, 0, 3, 0, 0, false, false, 0, 0, false, 0, false, false, false, false);
    EXPECT_TRUE(syncs.empty());
    EXPECT_TRUE(stores.empty());
}
} // namespace CompatTest
