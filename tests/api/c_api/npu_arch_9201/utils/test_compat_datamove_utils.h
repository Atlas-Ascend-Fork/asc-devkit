/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TESTS_C_API_9201_COMPAT_DATAMOVE_UTILS_H
#define TESTS_C_API_9201_COMPAT_DATAMOVE_UTILS_H

#include <new>
#include "test_compat_instr_utils.h"
#include "c_api/cube_datamove/cube_datamove.h"
#include "c_api/vector_datamove/vector_datamove.h"

namespace CompatTest {
constexpr uint32_t depth = C_API_COMPATIBLE_METADATA_QUEUE_DEPTH;
constexpr uint8_t core = 1;
constexpr int64_t streamId = 1;
constexpr uintptr_t l1Addr = 64;
constexpr uint64_t mapOffset =
    C_API_COMPATIBLE_COREID_MAP_REGION_OFFSET + streamId * C_API_COMPATIBLE_COREID_MAP_SLOT_SIZE;
constexpr uint64_t l1Offset = C_API_COMPATIBLE_L1_REGION_OFFSET + core * C_API_COMPATIBLE_L1_SLOT_SIZE;
constexpr uint64_t indicesOffset =
    C_API_COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET + core * C_API_COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE;
constexpr uint64_t queueOffset =
    C_API_COMPATIBLE_METADATA_QUEUE_REGION_OFFSET + core * depth * C_API_COMPATIBLE_METADATA_MSG_STRUCT_SIZE;
constexpr uint64_t oddOffset =
    C_API_COMPATIBLE_FIXPIPE_ODD_REGION_OFFSET + core * C_API_COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE;
static_assert(sizeof(asc_compatible_meta_data_message) == C_API_COMPATIBLE_METADATA_MSG_STRUCT_SIZE);
static_assert(indicesOffset + 2 * sizeof(uint32_t) <= sizeof(workspace));
static_assert(queueOffset + depth * sizeof(asc_compatible_meta_data_message) <= sizeof(workspace));
static_assert(oddOffset + C_API_COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE <= sizeof(workspace));

struct Store {
    void* dst;
    void* src;
    uint16_t n;
    uint16_t m;
    uint8_t unit = 0;
};

inline std::vector<Store> stores;
inline std::vector<void*> replayed;

inline void RecordReplay(
    void* dst, void* src, uint8_t sid, uint32_t count, uint32_t len, uint8_t, uint8_t, uint64_t srcStride,
    uint32_t dstStride, bool)
{
    EXPECT_EQ(sid, 0);
    EXPECT_EQ(src, g_sysCV11CompatCV12WorkSpace + l1Offset + reinterpret_cast<uintptr_t>(dst));
    EXPECT_EQ(count, 2U);
    EXPECT_EQ(len, 3U);
    EXPECT_EQ(srcStride, 5U);
    EXPECT_EQ(dstStride, 5U);
    EXPECT_TRUE(syncs.empty());
    replayed.push_back(dst);
}

class TestCompatDatamoveUtils : public TestCompatInstrUtils {
protected:
    void SetUp() override
    {
        TestCompatInstrUtils::SetUp();
        stores.clear();
        replayed.clear();
        blockId = 0;
        ctrl = 123;
        g_sysCV11CompatCV12WorkSpace = workspace;
        reset_copy_ubuf_to_gm_align_v2_stub_state();
        MockMemory();
        MOCKER_CPP(copy_cbuf_to_ubuf, decltype(CopyToUb)).stubs().will(invoke(CopyToUb));
        MOCKER_CPP(copy_gm_to_cbuf_v2, decltype(RecordReplay)).stubs().will(invoke(RecordReplay));
        MOCKER_CPP(copy_cbuf_to_fbuf, void(void*, void*, uint16_t, uint16_t, uint16_t, uint16_t)).stubs();
        MOCKER_CPP(copy_cbuf_to_bt, void(uint64_t, void*, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t)).stubs();
        using Load = void(half*, half*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool);
        MOCKER_CPP(load_cbuf_to_ca, Load).stubs();
        MOCKER_CPP(load_cbuf_to_cb, Load).stubs();
        MOCKER(get_block_idx).stubs().will(invoke(GetBlock));
        MOCKER(get_only_coreid).stubs().will(returnValue(int64_t{core}));
        MOCKER(get_acsqid).stubs().will(returnValue(streamId));
        MOCKER(get_ctrl).stubs().will(invoke(GetCtrl));
        MOCKER(set_atomic_none).stubs().will(invoke(DisableAtomic));
        MOCKER(set_ctrl).stubs().will(invoke(SetCtrl));
        MOCKER_CPP(dsb, void(mem_dsb_t)).stubs();
        MOCKER_CPP(dcci, void(void*, uint64_t, uint64_t)).stubs();
        MOCKER_CPP(copy_ubuf_to_cbuf, void(void*, void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t))
            .stubs()
            .will(invoke(CopyToL1));
    }

    void TearDown() override
    {
        g_sysCV11CompatCV12WorkSpace = savedWorkspace;
        TestCompatInstrUtils::TearDown();
    }

    template <typename T>
    static uint64_t Read(T* ptr, int16_t offset)
    {
        EXPECT_EQ(offset, 0);
        return *ptr;
    }

    template <typename T>
    static void Write(T value, T* ptr, int16_t offset)
    {
        EXPECT_EQ(offset, 0);
        *ptr = value;
    }

    static uint64_t ReadPeer(uint8_t* ptr, int16_t offset)
    {
        const auto peer = blockId == evenBlock ? oddBlock : evenBlock;
        EXPECT_EQ(ptr, g_sysCV11CompatCV12WorkSpace + mapOffset + peer * sizeof(asc_compatible_core_id_info));
        EXPECT_EQ(offset, 0);
        return core;
    }

    static void MockMemory()
    {
        MOCKER_CPP(ld_dev, uint64_t(uint8_t*, int16_t)).stubs().will(invoke(ReadPeer));
        MOCKER_CPP(ld_dev, uint64_t(uint16_t*, int16_t)).stubs().will(invoke(Read<uint16_t>));
        MOCKER_CPP(ld_dev, uint64_t(uint32_t*, int16_t)).stubs().will(invoke(Read<uint32_t>));
        MOCKER_CPP(ld_dev, uint64_t(uint64_t*, int16_t)).stubs().will(invoke(Read<uint64_t>));
        MOCKER_CPP(st_dev, void(uint16_t, uint16_t*, int16_t)).stubs().will(invoke(Write<uint16_t>));
        MOCKER_CPP(st_dev, void(uint32_t, uint32_t*, int16_t)).stubs().will(invoke(Write<uint32_t>));
        MOCKER_CPP(st_dev, void(uint64_t, uint64_t*, int16_t)).stubs().will(invoke(Write<uint64_t>));
    }

    static void CopyToUb(void* dst, void* src, bool sid, uint16_t n, uint16_t len, uint16_t sg, uint16_t dg)
    {
        EXPECT_FALSE(sid);
        stores.push_back({dst, src, n, len});
    }

    static int64_t GetBlock() { return blockId; }
    static int64_t GetCtrl() { return ctrl; }
    static void DisableAtomic() { ctrl = 0; }
    static void SetCtrl(uint64_t value) { ctrl = value; }
    static void CopyToL1(void* dst, void* src, uint8_t sid, uint16_t n, uint16_t len, uint16_t sg, uint16_t dg)
    {
        EXPECT_EQ(sid, 0);
        EXPECT_EQ(ctrl, mixVectorCount == 2 ? 0U : 123U);
        stores.push_back({dst, src, n, len});
    }

    inline static int64_t blockId = 0;
    inline static uint64_t ctrl = 0;
    uint32_t* indices = new (workspace + indicesOffset) uint32_t[2]{};
    using Message = asc_compatible_meta_data_message;
    Message* messages = new (workspace + queueOffset) Message[depth]{};
    float src[3072]{};
    float dst[3072]{};
    uint8_t* savedWorkspace = g_sysCV11CompatCV12WorkSpace;
};
} // namespace CompatTest
#endif
