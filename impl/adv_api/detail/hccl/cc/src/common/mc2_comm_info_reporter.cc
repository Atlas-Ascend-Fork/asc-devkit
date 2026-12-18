/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "mc2_comm_info_reporter.h"
#include "mc2_comm_info_state.h"
#include "mc2_kernel_profile.h"
#include "adapter_acl.h"
#include "alg_env_config.h"
#include <cstring>
#include "dlhcomm_function.h"
#include "mc2_comm_info_format.h"
#include "rt_external_stream.h"
#include "aprof_pub.h"
#include "log.h"
#include "securec.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <cstddef>
#include <dlfcn.h>
#include <limits>
#include <sstream>

extern "C" HcclWorkflowMode HcomGetWorkflowMode() __attribute__((weak));

namespace mc2_ops_hccl {
namespace {
using WireInfo = Hccl::ProfilingDeviceCommResInfo;
static_assert(sizeof(WireInfo) == 64, "MC2 comm info wire size changed");
static_assert(offsetof(WireInfo, aicpuKfcStreamId) == 20, "MC2 KFC stream offset changed");
static_assert(offsetof(WireInfo, commStreamIds) == 28, "MC2 SQ list offset changed");
static_assert(offsetof(WireInfo, reserve) == 60, "MC2 reserved offset changed");
static_assert(sizeof(WireInfo) <= sizeof(MsprofAdditionalInfo{}.data), "MC2 payload exceeds profapi storage");

class HostReporter {
public:
    static HostReporter& Get()
    {
        // profapi has no per-callback unregister. Keep state and library handles alive until process exit.
        static auto* reporter = new HostReporter;
        return *reporter;
    }

    bool Initialize()
    {
        std::call_once(init_, [this] {
            // Pin this DSO because a late profiling callback may outlive a client dlclose.
            Dl_info owner{};
            if (dladdr(reinterpret_cast<void*>(&Callback), &owner) == 0 || owner.dli_fname == nullptr) {
                return;
            }
            selfHandle_ = dlopen(owner.dli_fname, RTLD_NOW | RTLD_LOCAL | RTLD_NODELETE);
            handle_ = dlopen("libprofapi.so", RTLD_NOW | RTLD_LOCAL);
            if (selfHandle_ == nullptr || handle_ == nullptr) {
                return;
            }
            register_ = reinterpret_cast<decltype(register_)>(dlsym(handle_, "MsprofRegisterCallback"));
            registerType_ = reinterpret_cast<decltype(registerType_)>(dlsym(handle_, "MsprofRegTypeInfo"));
            hash_ = reinterpret_cast<decltype(hash_)>(dlsym(handle_, "MsprofGetHashId"));
            time_ = reinterpret_cast<decltype(time_)>(dlsym(handle_, "MsprofSysCycleTime"));
            report_ = reinterpret_cast<decltype(report_)>(dlsym(handle_, "MsprofReportAdditionalInfo"));
            kernel_.Bind(
                reinterpret_cast<decltype(&MsprofReportApi)>(dlsym(handle_, "MsprofReportApi")),
                reinterpret_cast<decltype(&MsprofReportCompactInfo)>(dlsym(handle_, "MsprofReportCompactInfo")));
            if (register_ == nullptr || hash_ == nullptr || time_ == nullptr) {
                return;
            }
            // Current Host profapi keeps a set of callbacks per module; this adds, never replaces HCOMM's.
            ready_ = register_(HCCL, Callback) == 0;
        });
        if (!ready_) {
            std::call_once(initWarning_, [] { HCCL_WARNING("[MC2] Host profiling callback unavailable"); });
        }
        return ready_;
    }

    void Save(Mc2CommRelation relation)
    {
        if (report_ != nullptr) {
            state_.Save(std::move(relation));
        }
    }

    uint64_t BeginKernel()
    {
        if (!Initialize()) {
            return 0;
        }
        if (!kernel_.Available()) {
            std::call_once(kernelWarning_, [] { HCCL_WARNING("[MC2] Kernel profiling unavailable"); });
            return 0;
        }
        return time_();
    }

    bool ReportKernel(aclrtStream stream, uint64_t begin, const char* name)
    {
        const uint64_t end = time_();
        int32_t user = -1;
        int32_t logic = -1;
        if (aclrtGetDevice(&user) != ACL_SUCCESS || user < 0 ||
            aclrtGetLogicDevIdByUserDevId(user, &logic) != ACL_SUCCESS || logic < 0) {
            return false;
        }
        bool graph = HcomGetWorkflowMode != nullptr &&
                     HcomGetWorkflowMode() == HcclWorkflowMode::HCCL_WORKFLOW_MODE_OPS_KERNEL_INFO_LIB;
        u64 model = 0;
        if (!graph) {
            aclmdlRICaptureStatus status = ACL_MODEL_RI_CAPTURE_STATUS_NONE;
            if (haclrtGetCaptureInfo(stream, status, model, graph) != HCCL_SUCCESS) {
                return false;
            }
        }
        const uint64_t id = hash_(name, std::strlen(name));
        return id != std::numeric_limits<uint64_t>::max() &&
               kernel_.Launch(
                   static_cast<uint32_t>(logic), graph, begin, end, static_cast<uint32_t>(syscall(SYS_gettid)), id,
                   reinterpret_cast<void*>(model), RegisterDestroy);
    }

private:
    static void OnGraphDestroy(void* model) noexcept
    {
        try {
            Get().kernel_.DestroyGraph(model);
        } catch (...) {
            HCCL_WARNING("[MC2] Failed to release captured kernel metadata");
        }
    }

    static bool RegisterDestroy(void* model)
    {
        return aclmdlRIDestroyRegisterCallback(model, OnGraphDestroy, model) == ACL_SUCCESS;
    }

    HostReporter()
        : state_([this](const Mc2CommRelation& relation, size_t offset, size_t count) {
              return Report(relation, offset, count);
          })
    {}

    static int32_t Callback(uint32_t type, void* data, uint32_t length) noexcept
    {
        try {
            if (type != PROF_CTRL_SWITCH || data == nullptr || length < sizeof(MsprofCommandHandle)) {
                return 0;
            }
            const auto& command = *static_cast<const MsprofCommandHandle*>(data);
            auto& reporter = Get();
            if (command.type == PROF_COMMANDHANDLE_TYPE_FINALIZE) {
                reporter.kernel_.Finalize();
                return 0;
            }
            uint64_t mask = command.profSwitch;
            if ((mask & PROF_TASK_TIME_MASK) && !GetExternalInputHcclAicpuUnfold()) {
                mask &= ~static_cast<uint64_t>(PROF_TASK_TIME_MASK);
            }
            if (command.type == PROF_COMMANDHANDLE_TYPE_MODEL_SUBSCRIBE ||
                command.type == PROF_COMMANDHANDLE_TYPE_MODEL_UNSUBSCRIBE) {
                if (!reporter.kernel_.Model(command, mask)) {
                    HCCL_WARNING("[MC2] Model profiling replay failed");
                }
                return 0;
            }
            if (command.type != PROF_COMMANDHANDLE_TYPE_START && command.type != PROF_COMMANDHANDLE_TYPE_STOP) {
                return 0;
            }
            if (command.devNums > MSPROF_MAX_DEV_NUM) {
                HCCL_WARNING(
                    "[ASC_MC2_COMMINFO] invalid profiling device count[%u], max supported device count[%u]",
                    command.devNums, MSPROF_MAX_DEV_NUM);
                return 0;
            }
            std::vector<uint32_t> devices(command.devIdList, command.devIdList + command.devNums);
            const bool start = command.type == PROF_COMMANDHANDLE_TYPE_START;
            if (start) {
                reporter.RegisterCommInfoType();
            }
            for (const auto device : devices) {
                if (!reporter.kernel_.Switch(device, start, mask)) {
                    HCCL_WARNING("[MC2] Kernel profiling replay failed for device[%u]", device);
                }
            }
            reporter.state_.Switch(devices, start);
        } catch (...) {
            HCCL_WARNING("[ASC_MC2_COMMINFO] profiling callback failed");
        }
        return 0;
    }

    void RegisterCommInfoType() const
    {
        // START can replay cached relations before HCOMM registers its profiling types.
        if (registerType_ == nullptr) {
            HCCL_WARNING("[ASC_MC2_COMMINFO] MsprofRegTypeInfo unavailable");
            return;
        }
        if (kernel_.Available() &&
            registerType_(MSPROF_REPORT_NODE_LEVEL, MSPROF_REPORT_NODE_BASIC_INFO_TYPE, "node_basic_info") != 0) {
            HCCL_WARNING("[MC2] Failed to register node_basic_info");
        }
        const auto ret = registerType_(MSPROF_REPORT_NODE_LEVEL, MSPROF_REPORT_NODE_MC2_COMMINFO_TYPE, "mc2_comm_info");
        if (ret != 0) {
            HCCL_WARNING("[ASC_MC2_COMMINFO] MsprofRegTypeInfo failed ret[%d]", ret);
        }
    }

    bool Report(const Mc2CommRelation& relation, size_t offset, size_t count)
    {
        WireInfo wire{};
        wire.groupName = hash_(relation.commName.data(), relation.commName.size());
        if (wire.groupName == std::numeric_limits<uint64_t>::max()) {
            HCCL_WARNING("[ASC_MC2_COMMINFO] failed to hash comm[%s]", relation.commName.c_str());
            return false;
        }
        wire.rankId = relation.rank;
        wire.rankSize = relation.rankSize;
        // Experimental fallback: parent rank is not available through current public resource queries.
        wire.usrRankId = relation.rank;
        wire.aicpuKfcStreamId = relation.kfcStream;
        wire.commStreamSize = static_cast<uint32_t>(count);
        std::copy_n(relation.queues.begin() + offset, count, wire.commStreamIds);
        MsprofAdditionalInfo info{};
        info.level = MSPROF_REPORT_NODE_LEVEL;
        info.type = MSPROF_REPORT_NODE_MC2_COMMINFO_TYPE;
        info.threadId = static_cast<uint32_t>(syscall(SYS_gettid));
        info.timeStamp = time_();
        info.dataLen = sizeof(wire);
        const auto copyRet = memcpy_s(info.data, sizeof(info.data), &wire, sizeof(wire));
        if (copyRet != EOK) {
            HCCL_WARNING(
                "[ASC_MC2_COMMINFO] memcpy_s failed comm[%s] batchOffset[%zu] ret[%d]", relation.commName.c_str(),
                offset, copyRet);
            return false;
        }
        const auto ret = report_(1, &info, sizeof(info));
        if (ret != 0) {
            HCCL_WARNING(
                "[ASC_MC2_COMMINFO] report failed comm[%s] batchOffset[%zu] ret[%d]", relation.commName.c_str(), offset,
                ret);
            return false;
        }
        HCCL_INFO(
            "[ASC_MC2_COMMINFO] reported comm[%s] device[%u] rank[%u] kfcStream[%u] offset[%zu] count[%zu]",
            relation.commName.c_str(), relation.device, relation.rank, relation.kfcStream, offset, count);
        return true;
    }

    std::once_flag init_;
    std::once_flag initWarning_;
    std::once_flag kernelWarning_;
    void* selfHandle_ = nullptr;
    void* handle_ = nullptr;
    decltype(&MsprofRegisterCallback) register_ = nullptr;
    decltype(&MsprofRegTypeInfo) registerType_ = nullptr;
    decltype(&MsprofGetHashId) hash_ = nullptr;
    decltype(&MsprofSysCycleTime) time_ = nullptr;
    decltype(&MsprofReportAdditionalInfo) report_ = nullptr;
    bool ready_ = false;
    Mc2CommInfoState state_;
    Mc2KernelProfile kernel_;
};

HcclResult CollectRelation(
    HcclComm comm, const OpParam& param, const AlgResourceCtxSerializable& resource, Mc2CommRelation& relation)
{
    if (resource.threads.empty() || resource.unfoldThread == 0) {
        return HCCL_E_PARA;
    }
    auto& api = DlHcommFunction::GetInstance();
    CHK_RET(api.DlHcommFunctionInit());
    if (!api.dlHcclThreadResGetInfo) {
        return HCCL_E_NOT_SUPPORT;
    }
    int32_t userDevice = -1;
    int32_t logicDevice = -1;
    int32_t logicalStream = -1;
    void* stream = nullptr;
    // Profiler START/STOP commands use runtime logic IDs, including when visible devices are remapped.
    const aclError deviceRet = aclrtGetDevice(&userDevice);
    if (deviceRet != ACL_SUCCESS || userDevice < 0) {
        HCCL_WARNING("[ASC_MC2_COMMINFO] aclrtGetDevice failed ret[%d] userDevice[%d]", deviceRet, userDevice);
        return HCCL_E_RUNTIME;
    }
    const aclError logicRet = aclrtGetLogicDevIdByUserDevId(userDevice, &logicDevice);
    if (logicRet != ACL_SUCCESS || logicDevice < 0) {
        HCCL_WARNING(
            "[ASC_MC2_COMMINFO] aclrtGetLogicDevIdByUserDevId failed ret[%d] userDevice[%d] logicDevice[%d]", logicRet,
            userDevice, logicDevice);
        return HCCL_E_RUNTIME;
    }
    relation.device = static_cast<uint32_t>(logicDevice);
    relation.commName = param.commName;
    CHK_RET(HcclGetRankId(comm, &relation.rank));
    CHK_RET(HcclGetRankSize(comm, &relation.rankSize));
    CHK_RET(api.dlHcclThreadResGetInfo(comm, resource.unfoldThread, nullptr, sizeof(void*), &stream));
    if (stream == nullptr || aclrtStreamGetId(stream, &logicalStream) != ACL_SUCCESS || logicalStream < 0) {
        return HCCL_E_RUNTIME;
    }
    relation.kfcStream = static_cast<uint32_t>(logicalStream);
    std::stringstream ssThreads;
    const bool logEnabled = HcclCheckLogLevel(HCCL_LOG_INFO);
    for (const auto thread : resource.threads) {
        stream = nullptr;
        CHK_RET(api.dlHcclThreadResGetInfo(comm, thread, nullptr, sizeof(void*), &stream));
        uint32_t sq = 0;
        if (stream == nullptr || rtStreamGetSqid(stream, &sq) != RT_ERROR_NONE) {
            return HCCL_E_RUNTIME;
        }
        relation.queues.push_back(sq);
        if (logEnabled) {
            ssThreads << "thread[0x" << std::hex << thread << "] sq[" << std::dec << sq << "; ";
        }
    }
    if (logEnabled) {
        HCCL_INFO(
            "[ASC_MC2_COMMINFO] comm[%s] threadCount[%zu], unfoldThread[%llu], kfcStream[%u], threads[%s]",
            param.commName, resource.threads.size(), static_cast<unsigned long long>(resource.unfoldThread),
            relation.kfcStream, ssThreads.str().c_str());
    }
    return HCCL_SUCCESS;
}
} // namespace

uint64_t BeginMc2KernelProfiling() noexcept
{
    try {
        return HostReporter::Get().BeginKernel();
    } catch (...) {
        HCCL_WARNING("[MC2] Kernel profiling initialization failed");
        return 0;
    }
}

void ReportMc2Kernel(aclrtStream stream, uint64_t begin, const char* name) noexcept
{
    if (begin == 0 || name == nullptr) {
        return;
    }
    try {
        if (HostReporter::Get().ReportKernel(stream, begin, name)) {
            return;
        }
    } catch (...) {
        // A successful launch must not be retried due to a profiling failure.
    }
    HCCL_WARNING("[MC2] Kernel profiling failed for %s", name);
}

void SaveMc2CommInfoForProfiling(
    HcclComm comm, const OpParam& param, const AlgResourceCtxSerializable& resource) noexcept
{
    try {
#ifdef MACRO_DEV_TYPE_NEW
        if (param.deviceType != DevType::DEV_TYPE_950 && param.deviceType != DevType::DEV_TYPE_960) {
#else
        if (param.deviceType != DevType::DEV_TYPE_910_95) {
#endif
            return;
        }
        auto& reporter = HostReporter::Get();
        if (!reporter.Initialize()) {
            return;
        }
        Mc2CommRelation relation{};
        const auto ret = CollectRelation(comm, param, resource, relation);
        if (ret != HCCL_SUCCESS) {
            HCCL_WARNING("[ASC_MC2_COMMINFO] collect failed comm[%s] ret[%d]", param.commName, ret);
            return;
        }
        reporter.Save(std::move(relation));
    } catch (...) {
        HCCL_WARNING("[ASC_MC2_COMMINFO] relation registration failed");
    }
}
} // namespace mc2_ops_hccl
