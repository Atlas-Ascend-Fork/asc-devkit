/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ASC_MC2_KERNEL_PROFILE_H
#define ASC_MC2_KERNEL_PROFILE_H

#include "aprof_pub.h"
#include <algorithm>
#include <cstdint>
#include <deque>
#include <map>
#include <mutex>
#include <set>

namespace mc2_ops_hccl {
// Capture stores the original launch timestamps. A later profiling session may replay the same graph.
class Mc2KernelProfile {
public:
    void Bind(decltype(&MsprofReportApi) api, decltype(&MsprofReportCompactInfo) compact)
    {
        api_ = api;
        compact_ = compact;
    }

    bool Available() const { return api_ != nullptr && compact_ != nullptr; }

    bool Switch(uint32_t device, bool start, uint64_t mask)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto& state = states_[device];
        state.deviceMask = start ? mask : 0;
        return Update(device, state);
    }

    // Unsubscribe carries only a model ID. Remember the original scope independently
    // of regular START/STOP so ending one subscription cannot disable another.
    bool Model(const MsprofCommandHandle& command, uint64_t mask)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (command.type == PROF_COMMANDHANDLE_TYPE_MODEL_SUBSCRIBE) {
            if (command.devNums > MSPROF_MAX_DEV_NUM) {
                return false;
            }
            models_[command.modelId] = {
                mask, std::set<uint32_t>(command.devIdList, command.devIdList + command.devNums)};
        } else {
            models_.erase(command.modelId);
        }
        bool ok = true;
        for (auto& entry : states_) {
            ok = Update(entry.first, entry.second) && ok;
        }
        return ok;
    }

    void Finalize()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        models_.clear();
        // A profiling session can end while the captured model is still executable.
        for (auto& entry : states_) {
            auto& state = entry.second;
            state.mask = 0;
            state.deviceMask = 0;
            RemoveExpired(state, true);
        }
    }

    void DestroyGraph(void* model)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        registered_.erase(model);
        for (auto& entry : states_) {
            auto& state = entry.second;
            for (auto& launch : state.graph) {
                if (launch.model == model) {
                    launch.expired = true;
                }
            }
            // Keep the current window's launch until STOP, even if the handle is reused.
            if (!(state.mask & LAUNCH_MASK)) {
                RemoveExpired(state, false);
            }
        }
    }

    bool Launch(
        uint32_t device, bool graph, uint64_t begin, uint64_t end, uint32_t tid, uint64_t name, void* model = nullptr,
        bool (*registerDestroy)(void*) = nullptr)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!Available()) {
            return false;
        }
        auto& state = states_[device];
        bool ok = Update(device, state);
        MsprofApi event{};
        event.level = MSPROF_REPORT_NODE_LEVEL;
        event.type = MSPROF_REPORT_NODE_LAUNCH_TYPE;
        event.threadId = tid;
        event.beginTime = begin;
        event.endTime = end;
        event.itemId = name;
        if (graph) {
            if (model != nullptr && registered_.insert(model).second) {
                if (registerDestroy == nullptr || !registerDestroy(model)) {
                    registered_.erase(model);
                    return false;
                }
            }
            if (state.graph.size() == MAX_GRAPH_LAUNCHES) {
                state.graph.pop_front();
                ok = false;
            }
            state.graph.push_back({event, model, false});
        } else if (state.mask & PROF_ACL_API_MASK) {
            ok = (api_(1, &event) == 0) && ok;
        }
        if (state.mask & DETAIL_MASK) {
            ok = ReportBasic(event, 1) && ok;
        }
        return ok;
    }

private:
    static constexpr uint64_t DETAIL_MASK = PROF_TASK_TIME_L1_MASK | PROF_HCCL_TRACE_MASK;
    static constexpr size_t MAX_GRAPH_LAUNCHES = 4096;
    static constexpr uint64_t LAUNCH_MASK = PROF_ACL_API_MASK | PROF_TASK_TIME_MASK | DETAIL_MASK;
    struct GraphLaunch {
        MsprofApi event;
        void* model;
        bool expired;
    };

    struct State {
        uint64_t deviceMask = 0;
        uint64_t mask = 0;
        std::deque<GraphLaunch> graph;
    };

    static void RemoveExpired(State& state, bool finalize)
    {
        auto& graph = state.graph;
        graph.erase(
            std::remove_if(
                graph.begin(), graph.end(),
                [finalize](const GraphLaunch& launch) {
                    return launch.expired || (finalize && launch.model == nullptr);
                }),
            graph.end());
    }

    struct ModelSubscription {
        uint64_t mask;
        std::set<uint32_t> devices;
    };

    bool Update(uint32_t device, State& state)
    {
        uint64_t mask = state.deviceMask;
        for (const auto& entry : models_) {
            const auto& model = entry.second;
            if (model.devices.empty() || model.devices.count(device) != 0) {
                mask |= model.mask;
            }
        }
        // Match live Basic reporting. Overlapping detail subscriptions share one report.
        const bool replayBasic = (mask & DETAIL_MASK) && !(state.mask & DETAIL_MASK);
        const bool replayLaunch = !(mask & LAUNCH_MASK) && (state.mask & LAUNCH_MASK);
        state.mask = mask;
        if (!Available() || (!replayBasic && !replayLaunch)) {
            return true;
        }
        bool ok = true;
        for (const auto& launch : state.graph) {
            if (replayBasic && launch.expired) {
                continue;
            }
            const auto& event = launch.event;
            ok = (replayBasic ? ReportBasic(event, 0) : api_(0, &event) == 0) && ok;
        }
        if (replayLaunch) {
            RemoveExpired(state, false);
        }
        return ok;
    }

    bool ReportBasic(const MsprofApi& event, uint32_t aging) const
    {
        MsprofCompactInfo info{};
        info.level = MSPROF_REPORT_NODE_LEVEL;
        info.type = MSPROF_REPORT_NODE_BASIC_INFO_TYPE;
        info.threadId = event.threadId;
        info.timeStamp = event.endTime;
        info.dataLen = sizeof(MsprofNodeBasicInfo);
        info.data.nodeBasicInfo.opName = event.itemId;
        info.data.nodeBasicInfo.opType = event.itemId;
        info.data.nodeBasicInfo.taskType = MSPROF_GE_TASK_TYPE_HCCL;
        return compact_(aging, &info, sizeof(info)) == 0;
    }

    std::mutex mutex_;
    std::set<void*> registered_;
    std::map<uint32_t, State> states_;
    std::map<uint32_t, ModelSubscription> models_;
    decltype(&MsprofReportApi) api_ = nullptr;
    decltype(&MsprofReportCompactInfo) compact_ = nullptr;
};
} // namespace mc2_ops_hccl
#endif
