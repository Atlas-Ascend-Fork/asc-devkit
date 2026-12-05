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
#include "c_api/stub/cce_stub.h"
#include "c_api/defs/union.h"

namespace {
uint64_t configuredValue;
unsigned configCalls;
unsigned storeCalls;
const void* storedAddress;
unsigned char storedValue[sizeof(float)];

void RecordConfig(uint64_t config)
{
    EXPECT_EQ(storeCalls, 0U);
    configuredValue = config;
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
#define asc_set_store_atomic_config_v1 UtSetStoreAtomicConfig
#define set_st_atomic_cfg RecordConfig
#define st_atomic RecordStore
#define asc_get_store_atomic_config UtGetStoreAtomicConfig
#include "impl/c_api/memory_base_impl/scalar_atomic_intf_impl.h"
#undef asc_get_store_atomic_config
#undef st_atomic
#undef set_st_atomic_cfg
#undef asc_set_store_atomic_config_v1

class StoreAtomicOverloads : public testing::Test {
protected:
    void SetUp() override
    {
        configuredValue = 0;
        configCalls = 0;
        storeCalls = 0;
        storedAddress = nullptr;
        std::memset(storedValue, 0, sizeof(storedValue));
    }

    template <typename T>
    void Check(uint16_t type, T value)
    {
        T destination{};
        UtSetStoreAtomicConfig(type, 0, &destination, value);
        EXPECT_EQ(configuredValue, type);
        EXPECT_EQ(configCalls, 1U);
        EXPECT_EQ(storeCalls, 1U);
        EXPECT_EQ(storedAddress, &destination);
        EXPECT_EQ(std::memcmp(storedValue, &value, sizeof(T)), 0);
    }
};

TEST_F(StoreAtomicOverloads, Float) { Check(1, -4.25f); }
TEST_F(StoreAtomicOverloads, Half)
{
    half value = -4.25f;
    Check(2, value);
}
TEST_F(StoreAtomicOverloads, Int16) { Check(3, int16_t(-17)); }
TEST_F(StoreAtomicOverloads, Int32) { Check(4, int32_t(-65537)); }
TEST_F(StoreAtomicOverloads, Int8) { Check(5, int8_t(-7)); }
TEST_F(StoreAtomicOverloads, Bfloat16PreservesBits)
{
    const uint16_t expectedBits = 0x4080; // BF16 encoding of 4.0, not integer 4.
    bfloat16_t value;
    static_assert(sizeof(value) == sizeof(expectedBits));
    std::memcpy(&value, &expectedBits, sizeof(value));
    Check(6, value);
    uint16_t actualBits = 0;
    std::memcpy(&actualBits, storedValue, sizeof(actualBits));
    EXPECT_EQ(actualBits, expectedBits);
    EXPECT_NE(actualBits, uint16_t(4));
}
