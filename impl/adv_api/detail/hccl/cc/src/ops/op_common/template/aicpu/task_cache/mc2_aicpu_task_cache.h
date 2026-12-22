/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MC2_AICPU_TASK_CACHE_H
#define MC2_AICPU_TASK_CACHE_H

#include <array>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "alg_param.h"

namespace mc2_ops_hccl {

constexpr size_t MC2_TASK_CACHE_MAX_TRACKED_TAG_COUNT = 65536U;
constexpr size_t MC2_TASK_CACHE_MAX_TRACKED_TAG_BYTES = 8U * 1024U * 1024U;

enum class Mc2TaskCacheReserveResult {
    EXISTING,
    RESERVED,
    FULL,
};

struct Mc2AicpuTaskCachePlan {
    bool enabled = false;
    std::string tag;
    std::string exactKey;
    void* comm = nullptr;
    std::array<void*, 2> addrs{{nullptr, nullptr}};
    std::array<uint64_t, 2> sizes{{0U, 0U}};
};

struct Mc2RepeatShape {
    bool ready = false;
    std::string prefix;
    std::array<uint64_t, 2> sizes{{0, 0}};
};

// resourceDomainValidated is only valid within a pinned, immutable resource-holder domain.
// Standalone callers must leave it false to retain full resource identity.
HcclResult BuildMc2AicpuTaskCachePlan(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, Mc2AicpuTaskCachePlan& plan,
    bool asccommBackend = false, bool resourceDomainValidated = false, Mc2RepeatShape* repeat = nullptr);

// Checks immutable channel metadata once when binding a pinned resource holder.
bool ValidateMc2BinaryCacheResource(const AlgResourceCtxSerializable& resCtx);

HcclResult Mc2AicpuTaskCacheLookup(const Mc2AicpuTaskCachePlan& plan, bool& isHit);
HcclResult Mc2AicpuTaskCacheStart(const Mc2AicpuTaskCachePlan& plan);
HcclResult Mc2AicpuTaskCacheEnd(const Mc2AicpuTaskCachePlan& plan);
HcclResult Mc2AicpuTaskCacheExecute(const Mc2AicpuTaskCachePlan& plan);
HcclResult Mc2AicpuTaskCacheClear(const Mc2AicpuTaskCachePlan& plan);

struct Mc2BinaryCacheDomain;
std::shared_ptr<Mc2BinaryCacheDomain> BindMc2BinaryCacheDomain(
    void* comm, std::shared_ptr<const AlgResourceCtxSerializable> holder);

// A scope pins the deserialized resource identity during one Server invocation.
// Cache entries also retain this holder; a different holder never reuses their commands.
class Mc2BinaryCacheResourceScope {
public:
    explicit Mc2BinaryCacheResourceScope(
        std::shared_ptr<const AlgResourceCtxSerializable> holder,
        std::shared_ptr<Mc2BinaryCacheDomain> domain = nullptr, bool regularRepeatInvariant = false);
    ~Mc2BinaryCacheResourceScope();
    Mc2BinaryCacheResourceScope(const Mc2BinaryCacheResourceScope&) = delete;
    Mc2BinaryCacheResourceScope& operator=(const Mc2BinaryCacheResourceScope&) = delete;

private:
    std::shared_ptr<const AlgResourceCtxSerializable> previous_;
    std::shared_ptr<Mc2BinaryCacheDomain> previousDomain_;
    uint64_t previousUbDomain_ = 0;
    uint64_t previousScope_ = 0;
    size_t previousRepeat_ = 0;
    Mc2BinaryCacheDomain* previousLockedDomain_ = nullptr;
    std::unique_lock<std::mutex> domainLock_;
};
bool Mc2AsccommBinaryCaptureSupported();
bool Mc2AsccommRelocationSupported();
HcclResult RunWithAsccommBinaryCache(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, const std::function<HcclResult()>& execute);
HcclResult ClearAsccommBinaryCapture(void* comm);

// 记录通信域的线程句柄（主线程、从线程与展开流线程），供快恢或销毁时退役 asc-comm RTSQ takeover 上下文。
void Mc2TrackCommThreads(void* comm, const AlgResourceCtxSerializable& resCtx);
HcclResult Mc2RetireRtsqTakeover(void* comm);
#ifdef UT_TEST
// 注入 takeover 退役函数桩，供清理 kernel 的重试用例使用。
extern "C" void Mc2SetTakeoverRetireForTest(int32_t (*retire)(ThreadHandle*, uint32_t));
#endif

extern "C" __attribute__((visibility("default"))) uint32_t Mc2AicpuTaskCacheClearKernel(void** comm);

class Mc2AicpuTaskCacheManager {
public:
    static Mc2AicpuTaskCacheManager& Instance();

    explicit Mc2AicpuTaskCacheManager(
        size_t maxTagCount = MC2_TASK_CACHE_MAX_TRACKED_TAG_COUNT,
        size_t maxTagBytes = MC2_TASK_CACHE_MAX_TRACKED_TAG_BYTES);
    ~Mc2AicpuTaskCacheManager() = default;

    Mc2TaskCacheReserveResult TryReserve(void* comm, const std::string& tag);
    void Unregister(void* comm, const std::string& tag);
    HcclResult Evict(void* comm);
    void TrackThreads(void* comm, const std::vector<ThreadHandle>& threads, ThreadHandle extraThread = 0U);
    std::vector<ThreadHandle> GetThreads(void* comm);
    // 移除通信域的线程句柄登记；与 Evict 分开，退役成功后才调用，失败时保留句柄供重试。
    void ForgetThreads(void* comm);

private:
    Mc2AicpuTaskCacheManager(const Mc2AicpuTaskCacheManager&) = delete;
    Mc2AicpuTaskCacheManager& operator=(const Mc2AicpuTaskCacheManager&) = delete;

    std::mutex mutex_;
    std::unordered_map<void*, std::unordered_set<std::string>> commTags_;
    std::unordered_map<void*, std::vector<ThreadHandle>> commThreads_;
    size_t trackedTagCount_ = 0U;
    size_t trackedTagBytes_ = 0U;
    const size_t maxTagCount_;
    const size_t maxTagBytes_;
    bool capacityWarningReported_ = false;
};

} // namespace mc2_ops_hccl

#endif // MC2_AICPU_TASK_CACHE_H
