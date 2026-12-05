/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <gtest/gtest.h>
#include <cstring>
#include "stub_fun.h"

namespace {
uint64_t configuredValue;
unsigned configCalls;
unsigned storeCalls;
const void* storedAddress;
unsigned char storedValue[sizeof(float)];

void RecordConfig(atomic_type_t type, atomic_op_t op)
{
    EXPECT_EQ(storeCalls, 0U);
    configuredValue = static_cast<uint64_t>(type);
    EXPECT_EQ(op, atomic_op_t::ATOMIC_SUM);
    ++configCalls;
}

template <typename T>
void RecordStore(T value, T* address)
{
    EXPECT_EQ(configCalls, 1U);
    ++storeCalls;
    storedAddress = address;
    std::memcpy(storedValue, &value, sizeof(T));
}
} // namespace

// Redirect only this translation unit's intrinsic calls to observable test doubles.
#define SetStoreAtomicConfig UtSetStoreAtomicConfig
#define SetStoreAtomicConfigImpl UtSetStoreAtomicConfigImpl
#define set_st_atomic_cfg RecordConfig
#define st_atomic RecordStore
#include "basic_api/kernel_operator_common_intf.h"
#undef st_atomic
#undef set_st_atomic_cfg
#undef SetStoreAtomicConfigImpl
#undef SetStoreAtomicConfig

class BasicStoreAtomicOverloads : public testing::Test {
protected:
    void SetUp() override
    {
        configuredValue = 0;
        configCalls = 0;
        storeCalls = 0;
        storedAddress = nullptr;
        std::memset(storedValue, 0, sizeof(storedValue));
    }

    template <AscendC::AtomicDtype type, typename T>
    void Check(T value)
    {
        T destination{};
        AscendC::UtSetStoreAtomicConfig<type, AscendC::AtomicOp::ATOMIC_SUM>(&destination, value);
        EXPECT_EQ(configuredValue, static_cast<uint64_t>(type));
        EXPECT_EQ(configCalls, 1U);
        EXPECT_EQ(storeCalls, 1U);
        EXPECT_EQ(storedAddress, &destination);
        EXPECT_EQ(std::memcmp(storedValue, &value, sizeof(T)), 0);
    }
};

TEST_F(BasicStoreAtomicOverloads, Float) { Check<AscendC::AtomicDtype::ATOMIC_F32>(-4.25f); }
TEST_F(BasicStoreAtomicOverloads, Half)
{
    half value = -4.25f;
    Check<AscendC::AtomicDtype::ATOMIC_F16>(value);
}
TEST_F(BasicStoreAtomicOverloads, Int16) { Check<AscendC::AtomicDtype::ATOMIC_S16>(int16_t(-17)); }
TEST_F(BasicStoreAtomicOverloads, Int32) { Check<AscendC::AtomicDtype::ATOMIC_S32>(int32_t(-65537)); }
TEST_F(BasicStoreAtomicOverloads, Int8) { Check<AscendC::AtomicDtype::ATOMIC_S8>(int8_t(-7)); }
TEST_F(BasicStoreAtomicOverloads, Bfloat16PreservesBits)
{
    const uint16_t expectedBits = 0x4080; // BF16 encoding of 4.0, not integer 4.
    bfloat16_t value;
    static_assert(sizeof(value) == sizeof(expectedBits));
    std::memcpy(&value, &expectedBits, sizeof(value));
    Check<AscendC::AtomicDtype::ATOMIC_BF16>(value);
    uint16_t actualBits = 0;
    std::memcpy(&actualBits, storedValue, sizeof(actualBits));
    EXPECT_EQ(actualBits, expectedBits);
    EXPECT_NE(actualBits, uint16_t(4));
}
