/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "impl/adv_api/detail/hccl/cc/src/common/mc2_kernel_profile.h"
#include <cstdlib>
#include <vector>

namespace {
std::vector<uint32_t> launches;
std::vector<uint32_t> nodes;

void Check(bool ok)
{
    if (!ok) {
        std::abort();
    }
}

int32_t Api(uint32_t aging, const MsprofApi* event)
{
    Check(event->level == MSPROF_REPORT_NODE_LEVEL && event->type == MSPROF_REPORT_NODE_LAUNCH_TYPE);
    Check(event->beginTime == 10 && event->endTime == 20 && event->threadId == 30 && event->itemId == 40);
    launches.push_back(aging);
    return 0;
}

int32_t Compact(uint32_t aging, void* data, uint32_t length)
{
    Check(length == sizeof(MsprofCompactInfo));
    const auto& event = *static_cast<const MsprofCompactInfo*>(data);
    Check(event.level == MSPROF_REPORT_NODE_LEVEL && event.type == MSPROF_REPORT_NODE_BASIC_INFO_TYPE);
    Check(event.timeStamp == 20 && event.threadId == 30 && event.dataLen == sizeof(MsprofNodeBasicInfo));
    Check(event.data.nodeBasicInfo.opName == 40 && event.data.nodeBasicInfo.opType == 40);
    Check(event.data.nodeBasicInfo.taskType == MSPROF_GE_TASK_TYPE_HCCL && event.data.nodeBasicInfo.blockDim == 0);
    nodes.push_back(aging);
    return 0;
}
uint32_t registrations = 0;
bool RegisterDestroy(void*)
{
    ++registrations;
    return true;
}

void TestGraphMasks()
{
    const uint64_t masks[] = {
        PROF_ACL_API_MASK, PROF_HCCL_TRACE_MASK, PROF_TASK_TIME_L1_MASK, PROF_ACL_API_MASK | PROF_HCCL_TRACE_MASK,
        PROF_ACL_API_MASK | PROF_TASK_TIME_L1_MASK};
    for (auto mask : masks) {
        for (bool early : {true, false}) {
            launches.clear();
            nodes.clear();
            mc2_ops_hccl::Mc2KernelProfile profile;
            profile.Bind(Api, Compact);
            if (early) {
                Check(profile.Switch(1, true, mask));
            }
            Check(profile.Launch(1, true, 10, 20, 30, 40));
            Check(profile.Switch(1, true, mask));
            Check(profile.Switch(1, false, 0));
            Check(launches == std::vector<uint32_t>({0}));
            Check(nodes == std::vector<uint32_t>(mask == PROF_ACL_API_MASK ? 0 : 1, early ? 1 : 0));
        }
    }
}

void TestOverlappingDetails()
{
    launches.clear();
    nodes.clear();
    mc2_ops_hccl::Mc2KernelProfile profile;
    profile.Bind(Api, Compact);
    Check(profile.Launch(1, true, 10, 20, 30, 40));
    Check(profile.Switch(1, true, PROF_ACL_API_MASK));
    Check(nodes.empty());
    MsprofCommandHandle command{};
    command.type = PROF_COMMANDHANDLE_TYPE_MODEL_SUBSCRIBE;
    command.modelId = 7;
    Check(profile.Model(command, PROF_HCCL_TRACE_MASK));
    Check(profile.Switch(1, true, PROF_TASK_TIME_L1_MASK));
    command.type = PROF_COMMANDHANDLE_TYPE_MODEL_UNSUBSCRIBE;
    Check(profile.Model(command, 0));
    Check(nodes == std::vector<uint32_t>({0}) && launches.empty());
    Check(profile.Switch(1, false, 0));
    Check(launches == std::vector<uint32_t>({0}));
}

void TestGraphLifetime()
{
    mc2_ops_hccl::Mc2KernelProfile profile;
    profile.Bind(Api, Compact);
    int graphA = 0;
    int graphB = 0;
    auto capture = [&](void* graph) { Check(profile.Launch(1, true, 10, 20, 30, 40, graph, RegisterDestroy)); };
    auto window = [&](size_t expected) {
        launches.clear();
        nodes.clear();
        Check(profile.Switch(1, true, PROF_ACL_API_MASK | PROF_HCCL_TRACE_MASK));
        Check(profile.Switch(1, false, 0));
        Check(launches == std::vector<uint32_t>(expected, 0));
        Check(nodes == std::vector<uint32_t>(expected, 0));
    };
    Check(!profile.Launch(1, true, 10, 20, 30, 40, &graphA, [](void*) { return false; }));
    window(0);
    capture(&graphA);
    capture(&graphA);
    capture(&graphB);
    Check(registrations == 2);
    window(3);
    profile.DestroyGraph(&graphA);
    window(1);
    profile.Finalize();
    window(1);

    // Destroy during collection and reuse the same address before STOP.
    launches.clear();
    nodes.clear();
    Check(profile.Switch(1, true, PROF_ACL_API_MASK | PROF_HCCL_TRACE_MASK));
    profile.DestroyGraph(&graphB);
    capture(&graphB);
    Check(registrations == 3);
    Check(profile.Switch(1, false, 0));
    Check(launches == std::vector<uint32_t>({0, 0}));
    Check(nodes == std::vector<uint32_t>({0, 1}));
    window(1);
    profile.DestroyGraph(&graphB);
    window(0);
}
} // namespace

int main()
{
    mc2_ops_hccl::Mc2KernelProfile profile;
    profile.Bind(Api, nullptr);
    Check(!profile.Available());
    profile.Bind(Api, Compact);
    Check(profile.Launch(1, false, 10, 20, 30, 40));
    Check(profile.Launch(1, true, 10, 20, 30, 40));
    Check(profile.Switch(0, true, PROF_ACL_API_MASK));
    Check(launches.empty() && nodes.empty());
    Check(profile.Switch(1, true, PROF_ACL_API_MASK));
    Check(profile.Switch(1, true, PROF_ACL_API_MASK));
    Check(profile.Launch(1, false, 10, 20, 30, 40));
    Check(profile.Switch(1, false, 0));
    Check(profile.Switch(1, false, 0));
    Check(launches == std::vector<uint32_t>({1, 0}) && nodes.empty());
    Check(profile.Switch(1, true, PROF_HCCL_TRACE_MASK));
    Check(profile.Launch(1, true, 10, 20, 30, 40));
    Check(profile.Launch(0, false, 10, 20, 30, 40));
    Check(profile.Switch(1, false, 0));
    Check(launches == std::vector<uint32_t>({1, 0, 1, 0, 0}) && nodes == std::vector<uint32_t>({0, 1}));
    profile.Finalize();
    launches.clear();
    nodes.clear();
    MsprofCommandHandle command{};
    command.type = PROF_COMMANDHANDLE_TYPE_MODEL_SUBSCRIBE;
    command.devNums = 1;
    command.devIdList[0] = 1;
    command.modelId = 7;
    Check(profile.Model(command, PROF_ACL_API_MASK));
    Check(profile.Launch(0, false, 10, 20, 30, 40));
    Check(profile.Launch(1, true, 10, 20, 30, 40));
    Check(profile.Switch(1, true, PROF_ACL_API_MASK));
    command.type = PROF_COMMANDHANDLE_TYPE_MODEL_UNSUBSCRIBE;
    command.devNums = 0;
    Check(profile.Model(command, 0));
    Check(launches.empty() && nodes.empty());
    Check(profile.Switch(1, false, 0));
    Check(launches == std::vector<uint32_t>({0}));
    TestGraphLifetime();
    TestGraphMasks();
    TestOverlappingDetails();
    return 0;
}
