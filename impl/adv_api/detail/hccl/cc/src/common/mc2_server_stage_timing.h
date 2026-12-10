/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MC2_SERVER_STAGE_TIMING_H
#define MC2_SERVER_STAGE_TIMING_H
#include <cstdint>
#include <ctime>
#include <dlfcn.h>
#include <cstdio>
#include "log.h"
namespace Mc2ServerStageTiming {
constexpr uint32_t LOG_SCHEMA_VERSION = 2;
// Stable reason_schema=1; checked against the asccomm contract by its adapter.
constexpr uint32_t REPLAY_REASON_COUNT = 57;
constexpr unsigned DECIMAL_RADIX = 10U;             // Radix of the decimal reason counters.
constexpr unsigned UINT32_MAX_DECIMAL_DIGITS = 10U; // Longest decimal form of uint32_t (4294967295).
constexpr uint32_t SAMPLES_PER_BATCH = 30;
constexpr uint32_t EXPECTED_MESSAGES_PER_SAMPLE = 1;
constexpr uint64_t NANOSECONDS_PER_SECOND = 1000000000ULL;
constexpr uint32_t SAMPLE_SIZE_BYTES = 48;

constexpr int32_t STATUS_SUCCESS = 0;
constexpr int32_t STATUS_CLOCK_FAILURE = -1;
constexpr int32_t STATUS_MULTIPLE_MESSAGES = -2;
constexpr int32_t STATUS_INCOMPLETE_SAMPLE = -3;
constexpr int32_t STATUS_INVALID_TIMESTAMPS = -4;

constexpr int32_t CACHE_UNKNOWN = -1;
constexpr int32_t CACHE_MISS = 0;
constexpr int32_t CACHE_HIT = 1;
constexpr int32_t CACHE_MIXED = 2;

constexpr uint32_t VALID_ENTRY = 1U << 0;
constexpr uint32_t VALID_POLL = 1U << 1;
constexpr uint32_t VALID_PARSED = 1U << 2;
constexpr uint32_t VALID_SUBMITTED = 1U << 3;
constexpr uint32_t VALID_ALL = VALID_ENTRY | VALID_POLL | VALID_PARSED | VALID_SUBMITTED;

struct Sample {
    uint64_t entry, poll, parsed, submitted;
    uint32_t messages, valid;
    int32_t cache, status;
};
static_assert(sizeof(Sample) == SAMPLE_SIZE_BYTES, "server timing sample layout");
inline Sample& Get()
{
    static thread_local Sample sample;
    return sample;
}
inline uint64_t& Launch()
{
    static thread_local uint64_t launch;
    return launch;
}
inline uint64_t Now()
{
    timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        Get().status = STATUS_CLOCK_FAILURE;
        return 0;
    }
    return static_cast<uint64_t>(ts.tv_sec) * NANOSECONDS_PER_SECOND + ts.tv_nsec;
}
inline bool& Enabled()
{
    // 显式初始化入 .data：AICPU 加载域 .bss 零初始化不可信，默认关闭语义不依赖它。
    static thread_local bool enabled = false;
    return enabled;
}
// Descending order; equal values represent distinct samples and must be retained.
struct Top3 {
    uint64_t first, second, third;
};
inline void UpdateTop3(Top3& top, uint64_t value)
{
    if (value <= top.third)
        return;
    if (value > top.first) {
        top.third = top.second;
        top.second = top.first;
        top.first = value;
    } else if (value > top.second) {
        top.third = top.second;
        top.second = value;
    } else {
        top.third = value;
    }
}
struct Batch {
    uint64_t init, msg, sq, first, last;
    Top3 initTop, msgTop, sqTop;
    uint32_t count;
    int32_t cache, status;
};
inline Batch& Totals()
{
    static thread_local Batch batch{};
    return batch;
}
inline uintptr_t& Context()
{
    static thread_local uintptr_t context;
    return context;
}
// Counter-only audit; no detail clock, allocation or per-command output.
struct ReplayAudit {
    uint64_t binary, command, unavailable, preflight, errors, captures, ready, sqe, wqe, db, missing;
    uint32_t reasons[REPLAY_REASON_COUNT];
};
inline ReplayAudit& Audit()
{
    static thread_local ReplayAudit a{};
    return a;
}
inline bool& BinaryRequested()
{
    static thread_local bool b = true;
    return b;
}
inline void SelectBinary(bool requested, bool reset)
{
    (void)requested; // Binary-only backend; legacy selector no longer enables command replay.
    BinaryRequested() = true;
    if (reset) {
        Audit() = {};
    }
}
inline void Start(bool enabled, uintptr_t context = 0, bool = false)
{
    Enabled() = enabled;
    if (!enabled) {
        Totals() = {};
        Context() = 0;
        return;
    }
    if (Context() != context) {
        Totals() = {};
        Context() = context;
    }

    auto& s = Get();
    s.status = STATUS_SUCCESS;
    s.entry = Now();
    s.messages = 0;
    s.valid = VALID_ENTRY;
    s.cache = CACHE_UNKNOWN;
    ++Launch();
}
inline void PollBegin()
{
    if (!Enabled())
        return;
    auto& s = Get();
    s.poll = Now();
    s.valid |= VALID_POLL;
}
inline void Receive(uint32_t)
{
    if (!Enabled())
        return;
    auto& s = Get();
    if (++s.messages != EXPECTED_MESSAGES_PER_SAMPLE)
        s.status = STATUS_MULTIPLE_MESSAGES;
}
inline void Parsed()
{
    if (!Enabled())
        return;
    auto& s = Get();
    if (s.valid & VALID_PARSED)
        s.status = STATUS_MULTIPLE_MESSAGES;
    s.parsed = Now();
    s.valid |= VALID_PARSED;
}
inline void Cache(bool hit)
{
    if (!Enabled())
        return;
    auto& s = Get();
    const int32_t value = hit ? CACHE_HIT : CACHE_MISS;
    s.cache = s.cache == CACHE_UNKNOWN || s.cache == value ? value : CACHE_MIXED;
}
inline void Submitted(int status)
{
    if (!Enabled())
        return;
    auto& s = Get();
    s.submitted = Now();
    s.valid |= VALID_SUBMITTED;
    if (status)
        s.status = status;
}
inline void Finish(uint32_t status)
{
    if (!Enabled())
        return;
    auto& s = Get();
    if (status || s.valid != VALID_ALL || s.messages != EXPECTED_MESSAGES_PER_SAMPLE)
        s.status = STATUS_INCOMPLETE_SAMPLE;
    uint64_t init = 0, msg = 0, sq = 0;
    if (s.valid == VALID_ALL) {
        if (s.entry == 0 || s.poll < s.entry || s.parsed < s.poll || s.submitted < s.parsed)
            s.status = STATUS_INVALID_TIMESTAMPS;
        else {
            init = s.poll - s.entry;
            msg = s.parsed - s.poll;
            sq = s.submitted - s.parsed;
        }
    }
    auto& b = Totals();
    if (b.count == 0) {
        b.first = Launch();
        b.cache = s.cache;
    } else if (b.cache != s.cache)
        b.cache = CACHE_MIXED;
    b.last = Launch();
    b.init += init;
    b.msg += msg;
    b.sq += sq;
    // Aggregate after all stage timestamps; no sorting or per-sample logging.
    UpdateTop3(b.initTop, init);
    UpdateTop3(b.msgTop, msg);
    UpdateTop3(b.sqTop, sq);
    if (s.status)
        b.status = s.status;
    if (++b.count != SAMPLES_PER_BATCH)
        return;
    HCCL_RUN_INFO(
        "[MC2_SERVER_PERF] schema=%u first=%llu last=%llu count=%u init_mean_ns=%.6f msg_parse_mean_ns=%.6f "
        "sq_expand_mean_ns=%.6f cache=%d status=%d "
        "init_top3_ns=%llu,%llu,%llu msg_parse_top3_ns=%llu,%llu,%llu sq_expand_top3_ns=%llu,%llu,%llu",
        LOG_SCHEMA_VERSION, static_cast<unsigned long long>(b.first), static_cast<unsigned long long>(b.last), b.count,
        static_cast<double>(b.init) / SAMPLES_PER_BATCH, static_cast<double>(b.msg) / SAMPLES_PER_BATCH,
        static_cast<double>(b.sq) / SAMPLES_PER_BATCH, b.cache, b.status,
        static_cast<unsigned long long>(b.initTop.first), static_cast<unsigned long long>(b.initTop.second),
        static_cast<unsigned long long>(b.initTop.third), static_cast<unsigned long long>(b.msgTop.first),
        static_cast<unsigned long long>(b.msgTop.second), static_cast<unsigned long long>(b.msgTop.third),
        static_cast<unsigned long long>(b.sqTop.first), static_cast<unsigned long long>(b.sqTop.second),
        static_cast<unsigned long long>(b.sqTop.third));
    const auto& a = Audit();
    char reasons[REPLAY_REASON_COUNT * (UINT32_MAX_DECIMAL_DIGITS + 1U) + 1U];
    size_t next = 0;
    for (unsigned i = 0; i < REPLAY_REASON_COUNT; ++i) {
        if (i) {
            reasons[next++] = ',';
        }
        char digits[UINT32_MAX_DECIMAL_DIGITS];
        unsigned used = 0;
        uint32_t value = a.reasons[i];
        do {
            digits[used++] = static_cast<char>(static_cast<uint32_t>('0') + value % DECIMAL_RADIX);
            value /= DECIMAL_RADIX;
        } while (value);
        while (used) {
            reasons[next++] = digits[--used];
        }
    }
    reasons[next] = '\0';
    HCCL_RUN_INFO(
        "[MC2_REPLAY_AUDIT] schema=1 first=%llu last=%llu count=%u cache=%d requested=%s "
        "binary=%llu command=%llu unavailable=%llu preflight=%llu errors=%llu captures=%llu ready=%llu "
        "sqe=%llu wqe=%llu db=%llu missing=%llu reason_schema=1 reasons=%s",
        static_cast<unsigned long long>(b.first), static_cast<unsigned long long>(b.last), b.count, b.cache,
        BinaryRequested() ? "binary" : "command", static_cast<unsigned long long>(a.binary),
        static_cast<unsigned long long>(a.command), static_cast<unsigned long long>(a.unavailable),
        static_cast<unsigned long long>(a.preflight), static_cast<unsigned long long>(a.errors),
        static_cast<unsigned long long>(a.captures), static_cast<unsigned long long>(a.ready),
        static_cast<unsigned long long>(a.sqe), static_cast<unsigned long long>(a.wqe),
        static_cast<unsigned long long>(a.db), static_cast<unsigned long long>(a.missing), reasons);
    Audit() = {};
    b = {};
}
} // namespace Mc2ServerStageTiming
#endif
