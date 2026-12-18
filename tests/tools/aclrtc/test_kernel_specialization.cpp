/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "acl/acl_rt_compile.h"
#include "specialization/kernel_specialization_types.h"

#include <boost/filesystem.hpp>
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

#define ACLRTC_STRINGIFY_IMPL(value) #value
#define ACLRTC_STRINGIFY(value) ACLRTC_STRINGIFY_IMPL(value)

namespace {
constexpr aclError ACL_ERROR_RTC_INVALID_INPUT = 176001;
constexpr aclError ACL_ERROR_RTC_INVALID_OPTION = 176002;
constexpr char RESOURCE_ID[] = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

aclrtcKernelSpecRequest CreateValidRequest()
{
    aclrtcKernelSpecRequest request{};
    request.resourceId = RESOURCE_ID;
    request.kernelEntry = "add_custom_100000";
    return request;
}

TEST(KernelSpecializationApiTest, RequestLayoutIsStableAndExtensible)
{
    static_assert(std::is_standard_layout_v<aclrtcKernelSpecRequest>);
    static_assert(std::extent_v<decltype(aclrtcKernelSpecRequest::reserved)> == 256);
    static_assert(std::is_same_v<decltype(aclrtcKernelSpecRequest::argsCount), uint64_t>);
    static_assert(std::is_same_v<decltype(aclrtcKernelSpecRequest::optionCount), uint64_t>);
    static_assert(std::is_same_v<decltype(aclrtcKernelSpecRequest::skOptionCount), uint64_t>);
    static_assert(offsetof(aclrtcKernelSpecRequest, resourceId) == 0U);
    static_assert(offsetof(aclrtcKernelSpecRequest, kernelEntry) == 8U);
    static_assert(offsetof(aclrtcKernelSpecRequest, outputKernelEntry) == 16U);
    static_assert(offsetof(aclrtcKernelSpecRequest, argsCount) == 24U);
    static_assert(offsetof(aclrtcKernelSpecRequest, options) == 48U);
    static_assert(offsetof(aclrtcKernelSpecRequest, skOptions) == 64U);
    static_assert(offsetof(aclrtcKernelSpecRequest, reserved) == 80U);
    static_assert(sizeof(aclrtcKernelSpecRequest) == 336U);
}

TEST(KernelSpecializationApiTest, PublicApiVisibilityMacroIsEmptyForConsumers)
{
    EXPECT_STREQ(ACLRTC_STRINGIFY(ACLRTC_API), "");
}

TEST(KernelSpecializationRequestTest, NormalizesBasicRequestAndCopiesOptions)
{
    const char* options[] = {"-g", "-DVALUE=1"};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.options = options;
    request.optionCount = 2;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest), 0);
    EXPECT_EQ(normalizedRequest.resourceId, RESOURCE_ID);
    EXPECT_EQ(normalizedRequest.kernelName, "add_custom_100000");
    EXPECT_EQ(normalizedRequest.outputElfPath, "/tmp/kernel.elf");
    EXPECT_EQ(normalizedRequest.enableSuperKernel, false);
    EXPECT_EQ(normalizedRequest.compilerOptions.basicOptions, (std::vector<std::string>{"-g", "-DVALUE=1"}));
    EXPECT_TRUE(normalizedRequest.compilerOptions.superKernelOptions.empty());
}

TEST(KernelSpecializationRequestTest, AcceptsOpaqueResourceIdAndNormalizesRelativeOutputPath)
{
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.resourceId = "vendor/operator/resource-v1";

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    ASSERT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "relative/kernel.elf", normalizedRequest), 0);
    EXPECT_EQ(normalizedRequest.resourceId, request.resourceId);
    EXPECT_EQ(normalizedRequest.outputElfPath, boost::filesystem::absolute("relative/kernel.elf").lexically_normal());
}

TEST(KernelSpecializationRequestTest, NormalizesOptionalOutputKernelNameAndOwnsItsStorage)
{
    auto request = CreateValidRequest();
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    for (const char* output : {static_cast<const char*>(nullptr), "", "add_custom_100000"}) {
        request.outputKernelEntry = output;
        ASSERT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized), 0);
        EXPECT_EQ(normalized.outputKernelName, request.kernelEntry);
    }
    std::string output = "specialized_add";
    request.outputKernelEntry = output.c_str();
    ASSERT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized), 0);
    output.assign("changed");
    EXPECT_EQ(normalized.kernelName, "add_custom_100000");
    EXPECT_EQ(normalized.outputKernelName, "specialized_add");

    for (const char* name :
         {"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789", "_specialized",
          "specialized_mix_aic_extra", "specialized_mix_aiv_extra", "specialized"}) {
        SCOPED_TRACE(name);
        for (const bool isOutputName : {false, true}) {
            request = CreateValidRequest();
            if (isOutputName) {
                request.outputKernelEntry = name;
            } else {
                request.kernelEntry = name;
            }
            ASSERT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized), 0);
            EXPECT_EQ(isOutputName ? normalized.outputKernelName : normalized.kernelName, name);
        }
    }
}

TEST(KernelSpecializationRequestTest, EnforcesKernelEntryLengthBoundaries)
{
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    for (const auto field : {&aclrtcKernelSpecRequest::kernelEntry, &aclrtcKernelSpecRequest::outputKernelEntry}) {
        for (const size_t length : {1U, 256U, 257U}) {
            SCOPED_TRACE(length);
            auto request = CreateValidRequest();
            const std::string name(length, 'a');
            request.*field = name.c_str();
            const auto result =
                ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized);
            EXPECT_EQ(result, length <= 256U ? 0 : ACL_ERROR_RTC_INVALID_INPUT);
            if (result == 0) {
                EXPECT_EQ(normalized.outputKernelName, name);
            }
        }
    }
}

TEST(KernelSpecializationRequestTest, EnforcesResourceIdLengthBoundaries)
{
    auto request = CreateValidRequest();
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    for (const size_t length : {1U, 64U}) {
        const std::string resourceId(length, 'r');
        request.resourceId = resourceId.c_str();
        ASSERT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized), 0);
        EXPECT_EQ(normalized.resourceId, resourceId);
    }
    const std::string resourceId(65U, 'r');
    request.resourceId = resourceId.c_str();
    normalized.resourceId = "unchanged";
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized),
        ACL_ERROR_RTC_INVALID_INPUT);
    EXPECT_EQ(normalized.resourceId, "unchanged");
}

TEST(KernelSpecializationRequestTest, EnforcesOutputPathLengthBoundaries)
{
    const auto request = CreateValidRequest();
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    for (const size_t length : {1U, 4095U}) {
        std::string path(length, 'a');
        for (size_t index = 0U; index + 1U < path.size(); index += 2U) {
            path[index] = '/';
        }
        ASSERT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, path.c_str(), normalized), 0);
        EXPECT_EQ(normalized.outputElfPath, boost::filesystem::absolute(path));
    }
    const std::string path(4096U, 'a');
    normalized.outputElfPath = "unchanged";
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, path.c_str(), normalized),
        ACL_ERROR_RTC_INVALID_INPUT);
    EXPECT_EQ(normalized.outputElfPath, "unchanged");
}

TEST(KernelSpecializationRequestTest, RejectsRelativeOutputPathThatExceedsLimitAfterNormalization)
{
    const auto request = CreateValidRequest();
    std::string relativePath;
    while (relativePath.size() + 2U < 4095U) {
        relativePath += "a/";
    }
    relativePath += 'a';
    ASSERT_EQ(relativePath.size(), 4095U);
    ASSERT_GT(boost::filesystem::absolute(relativePath).native().size(), 4095U);
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    normalized.outputElfPath = "unchanged";
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, relativePath.c_str(), normalized),
        ACL_ERROR_RTC_INVALID_INPUT);
    EXPECT_EQ(normalized.outputElfPath, "unchanged");
}

TEST(KernelSpecializationRequestTest, RejectsInvalidKernelEntryNames)
{
    auto request = CreateValidRequest();
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    for (const char* name :
         {"1specialized", "specialized add", "specialized,alloc", "specialized\nadd", u8"specialized_\u4e2d", "mix_aic",
          "specialized_mix_aiv"}) {
        SCOPED_TRACE(name);
        for (const bool isOutputName : {false, true}) {
            request = CreateValidRequest();
            if (isOutputName) {
                request.outputKernelEntry = name;
            } else {
                request.kernelEntry = name;
            }
            normalized.kernelName = "unchanged";
            normalized.outputKernelName = "unchanged";
            EXPECT_EQ(
                ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized),
                ACL_ERROR_RTC_INVALID_INPUT);
            EXPECT_EQ(normalized.kernelName, "unchanged");
            EXPECT_EQ(normalized.outputKernelName, "unchanged");
        }
    }
}

TEST(KernelSpecializationRequestTest, EnablesSuperKernelAndRemovesControlOption)
{
    const char* skOptions[] = {"-g", "--enable-super-kernel", "-DDCCI_OFF"};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.skOptions = skOptions;
    request.skOptionCount = 3;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest), 0);
    EXPECT_EQ(normalizedRequest.enableSuperKernel, true);
    EXPECT_EQ(normalizedRequest.compilerOptions.superKernelOptions, (std::vector<std::string>{"-g", "-DDCCI_OFF"}));
}

TEST(KernelSpecializationRequestTest, KeepsBareEarlyStartAndUnrelatedDefinitions)
{
    const char* skOptions[] = {
        "--enable-super-kernel",
        "-D__ASCENDC_SUPERKERNEL_EARLY_START_V3",
        "-D__ASCENDC_ENABLE_SET_NEXT_TASK_START",
        "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END",
        "-D__ASCENDC_ENABLE_SET_NEXT_TASK_START_EXTRA=1",
        "-D__ASCENDC_ENABLE_SET_NEXT_TASK_STARTXXX",
        "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END2",
        "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END$X",
        "-DOTHER__ASCENDC_ENABLE_SET_NEXT_TASK_START",
        "-DOTHER=__ASCENDC_ENABLE_SET_NEXT_TASK_START",
        "-D__SUPER_KERNEL_STATIC_BLOCK_NUM__=7",
        "-D__ASCENDC_SUPER_KERNEL_DEBUG__=0",
        "-D__ASCENDC_SUPER_KERNEL_ENABLE_GM_GET_SET_VALUE_DCCI__=1",
        "-D",
        "KEEP=0"};
    auto request = CreateValidRequest();
    request.skOptions = skOptions;
    request.skOptionCount = std::size(skOptions);
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
    ASSERT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized), 0);
    const std::vector<std::string> expected(skOptions + 1, std::end(skOptions));
    EXPECT_EQ(normalized.compilerOptions.superKernelOptions, expected);
}

TEST(KernelSpecializationRequestTest, RejectsNonBareEarlyStartDefinitions)
{
    for (const std::vector<const char*>& skOptions : std::vector<std::vector<const char*>>{
             {"--enable-super-kernel", "-D__ASCENDC_SUPERKERNEL_EARLY_START_V3=1"},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_SET_NEXT_TASK_START=0"},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END=TOKEN"},
             {"--enable-super-kernel", "-D__ASCENDC_SUPERKERNEL_EARLY_START_V3="},
             {"--enable-super-kernel", "__ASCENDC_ENABLE_SET_NEXT_TASK_START"},
             {"--enable-super-kernel", "__ASCENDC_ENABLE_WAIT_PRE_TASK_END=true"},
             {"--enable-super-kernel", "-D __ASCENDC_ENABLE_SET_NEXT_TASK_START"},
             {"--enable-super-kernel", "-D  __ASCENDC_ENABLE_SET_NEXT_TASK_START"},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END "},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END =1"},
             {"--enable-super-kernel", "-D __ASCENDC_SUPERKERNEL_EARLY_START_V3 = 1"},
             {"--enable-super-kernel", "-D", " __ASCENDC_ENABLE_SET_NEXT_TASK_START"},
             {"--enable-super-kernel", "-D", "__ASCENDC_ENABLE_WAIT_PRE_TASK_END = 1"},
             {"--enable-super-kernel", "-D=__ASCENDC_SUPERKERNEL_EARLY_START_V3"},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END(x)=x"},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_WAIT_PRE_TASK_END-extra"},
             {"--enable-super-kernel", "-D__ASCENDC_ENABLE_SET_NEXT_TASK_START-extra"},
             {"--enable-super-kernel", "-D__ASCENDC_SUPERKERNEL_EARLY_START_V3+extra"},
             {"--enable-super-kernel", "-D", "__ASCENDC_ENABLE_WAIT_PRE_TASK_END.extra"},
             {"--enable-super-kernel", "-D", "__ASCENDC_ENABLE_WAIT_PRE_TASK_END"},
             {"--enable-super-kernel", "-D __ASCENDC_ENABLE_SET_NEXT_TASK_START=0"},
             {"--enable-super-kernel", "-D", "__ASCENDC_ENABLE_WAIT_PRE_TASK_END=1"},
             {"-D", "--enable-super-kernel", "__ASCENDC_ENABLE_SET_NEXT_TASK_START=0"}}) {
        SCOPED_TRACE(skOptions.back());
        auto request = CreateValidRequest();
        request.skOptions = skOptions.data();
        request.skOptionCount = std::size(skOptions);
        ascendc::aclrtc::NormalizedKernelSpecializationRequest normalized;
        EXPECT_EQ(
            ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "kernel.elf", normalized),
            ACL_ERROR_RTC_INVALID_OPTION);
    }
}

TEST(KernelSpecializationRequestTest, IgnoresSuperKernelOptionsWithoutEnable)
{
    const char* skOptions[] = {"-g", "-oignored"};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.skOptions = skOptions;
    request.skOptionCount = 2;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest), 0);
    EXPECT_EQ(normalizedRequest.enableSuperKernel, false);
    EXPECT_TRUE(normalizedRequest.compilerOptions.superKernelOptions.empty());
}

TEST(KernelSpecializationRequestTest, RejectsInvalidAbiFields)
{
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;

    aclrtcKernelSpecRequest request = CreateValidRequest();
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    request = CreateValidRequest();
    request.resourceId = "";
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    request = CreateValidRequest();
    request.reserved[1] = 1;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    request = CreateValidRequest();
    request.optionCount = 1;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);
}

TEST(KernelSpecializationRequestTest, RejectsSpecificRequestValidationFailures)
{
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;

    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.reserved[7] = 1U;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    request = CreateValidRequest();
    request.optionCount = 1U;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    const char* options[] = {"-o"};
    request = CreateValidRequest();
    request.options = options;
    request.optionCount = 1U;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);
}

TEST(KernelSpecializationRequestTest, RejectsInvalidRequestInputs)
{
    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;

    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.resourceId = nullptr;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    request = CreateValidRequest();
    request.kernelEntry = "";
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);

    const char* nullOption[] = {nullptr};
    request = CreateValidRequest();
    request.options = nullOption;
    request.optionCount = 1U;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);

    const char* optionWithControlByte[] = {"-DVALUE=line\nbreak"};
    request = CreateValidRequest();
    request.options = optionWithControlByte;
    request.optionCount = 1U;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);

    request = CreateValidRequest();
    request.skOptions = nullOption;
    request.skOptionCount = 1U;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);
}

TEST(KernelSpecializationRequestTest, RejectsCompilerOptionThatExceedsIndividualTextLimit)
{
    const std::string oversizedOption(1024U * 1024U + 1U, 'x');
    const char* options[] = {oversizedOption.c_str()};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.options = options;
    request.optionCount = 1U;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);
}

TEST(KernelSpecializationRequestTest, RejectsCompilerOptionsThatExceedCombinedTextLimit)
{
    const std::string maximumLengthOption(1024U * 1024U, 'x');
    const char* options[] = {
        maximumLengthOption.c_str(), maximumLengthOption.c_str(), maximumLengthOption.c_str(),
        maximumLengthOption.c_str(), maximumLengthOption.c_str()};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.options = options;
    request.optionCount = 5U;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);
}

TEST(KernelSpecializationRequestTest, RejectsTooManyCompilerOptions)
{
    const std::vector<const char*> options(4097U, "-g");
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.options = options.data();
    request.optionCount = options.size();

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_INPUT);
}

TEST(KernelSpecializationRequestTest, RejectsOptionsThatCanRedirectCompilerInputsOrOutputs)
{
    const std::array<const char*, 6> invalidOptions = {"@response.rsp",  "-o",         "-onew.o", "--output",
                                                       "--output=new.o", "line\nbreak"};

    for (const char* invalidOption : invalidOptions) {
        SCOPED_TRACE(invalidOption);
        const char* options[] = {invalidOption};
        aclrtcKernelSpecRequest request = CreateValidRequest();
        request.options = options;
        request.optionCount = 1;
        ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
        EXPECT_EQ(
            ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
            ACL_ERROR_RTC_INVALID_OPTION);
    }
}

TEST(KernelSpecializationRequestTest, RejectsSuperKernelOptionsThatRedirectCompilerOutputWhenForwarded)
{
    const char* skOptions[] = {"--enable-super-kernel", "-o", "unexpected.elf"};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.skOptions = skOptions;
    request.skOptionCount = 3U;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);
}

TEST(KernelSpecializationRequestTest, TreatsShellMetacharactersAsLiteralArgvText)
{
    const char* options[] = {"-DVALUE=$(touch /tmp/not-executed);still-literal"};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.options = options;
    request.optionCount = 1;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest), 0);
    ASSERT_EQ(normalizedRequest.compilerOptions.basicOptions.size(), 1U);
    EXPECT_EQ(normalizedRequest.compilerOptions.basicOptions[0], options[0]);
}

TEST(KernelSpecializationRequestTest, RejectsDuplicateSuperKernelEnableOption)
{
    const char* skOptions[] = {"--enable-super-kernel", "--enable-super-kernel"};
    aclrtcKernelSpecRequest request = CreateValidRequest();
    request.skOptions = skOptions;
    request.skOptionCount = 2;

    ascendc::aclrtc::NormalizedKernelSpecializationRequest normalizedRequest;
    EXPECT_EQ(
        ascendc::aclrtc::NormalizeKernelSpecializationRequest(request, "/tmp/kernel.elf", normalizedRequest),
        ACL_ERROR_RTC_INVALID_OPTION);
}
} // namespace
