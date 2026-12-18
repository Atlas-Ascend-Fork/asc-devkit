/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "kernel_specialization_types.h"

#include "ascendc_tool_log.h"

#include <algorithm>
#include <atomic>
#include <boost/filesystem/operations.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/system/error_code.hpp>
#include <cctype>
#include <cstring>
#include <limits.h>
#include <string_view>
#include <unistd.h>

namespace ascendc {
namespace aclrtc {
namespace {
constexpr size_t MAX_COMPILER_OPTION_BYTES = 1024U * 1024U;
constexpr size_t MAX_RESOURCE_ID_BYTES = 64U;
constexpr size_t MAX_KERNEL_ENTRY_BYTES = 256U;
constexpr size_t MAX_OUTPUT_PATH_BYTES = PATH_MAX - 1U;
constexpr size_t MAX_USER_OPTION_COUNT = 4096U;
constexpr size_t MAX_REQUEST_TEXT_BYTES = 4U * 1024U * 1024U;
constexpr char SUPER_KERNEL_ENABLE_OPTION[] = "--enable-super-kernel";

bool CopyRequiredBoundedCString(
    const char* input, const char* inputLocation, std::string& output, size_t& copiedRequestTextByteCount,
    size_t maxStringBytes = MAX_COMPILER_OPTION_BYTES)
{
    if (input == nullptr) {
        ASCENDLOGE("%s must not be null", inputLocation);
        return false;
    }
    const size_t inputLength = strnlen(input, maxStringBytes + 1U);
    if (inputLength == 0U) {
        ASCENDLOGE("%s must not be empty", inputLocation);
        return false;
    }
    if (inputLength > maxStringBytes) {
        ASCENDLOGE("%s must be NUL-terminated and no longer than %zu bytes", inputLocation, maxStringBytes);
        return false;
    }
    if (inputLength > MAX_REQUEST_TEXT_BYTES - copiedRequestTextByteCount) {
        ASCENDLOGE(
            "%s would exceed the %zu-byte combined request text limit: already_copied=%zu field_bytes=%zu; reduce "
            "the number or length of compiler options",
            inputLocation, MAX_REQUEST_TEXT_BYTES, copiedRequestTextByteCount, inputLength);
        return false;
    }
    output.assign(input, inputLength);
    copiedRequestTextByteCount += inputLength;
    return true;
}

bool FindAsciiControlCharacter(const std::string& text, size_t& controlBytePosition, unsigned char& controlByteValue)
{
    for (size_t bytePosition = 0U; bytePosition < text.size(); ++bytePosition) {
        const unsigned char byteValue = static_cast<unsigned char>(text[bytePosition]);
        if (byteValue < 0x20U || byteValue == 0x7fU) {
            controlBytePosition = bytePosition;
            controlByteValue = byteValue;
            return true;
        }
    }
    return false;
}

bool ValidateKernelEntryName(const std::string& kernelEntry, const char* fieldName)
{
    for (size_t bytePosition = 0U; bytePosition < kernelEntry.size(); ++bytePosition) {
        const unsigned char byteValue = static_cast<unsigned char>(kernelEntry[bytePosition]);
        const bool isAsciiLetter = (byteValue >= 'A' && byteValue <= 'Z') || (byteValue >= 'a' && byteValue <= 'z');
        const bool isAsciiDigit = byteValue >= '0' && byteValue <= '9';
        if (!isAsciiLetter && byteValue != '_' && !(bytePosition != 0U && isAsciiDigit)) {
            ASCENDLOGE(
                "%s must start with an English letter or underscore and contain only English letters, digits or "
                "underscores: invalid byte 0x%02x at byte %zu",
                fieldName, static_cast<unsigned int>(byteValue), bytePosition);
            return false;
        }
    }
    for (const std::string suffix : {"mix_aic", "mix_aiv"}) {
        if (kernelEntry.size() >= suffix.size() &&
            kernelEntry.compare(kernelEntry.size() - suffix.size(), suffix.size(), suffix) == 0) {
            ASCENDLOGE("%s must not end with the reserved MIX suffix '%s'", fieldName, suffix.c_str());
            return false;
        }
    }
    return true;
}

bool OverridesCompilerOutputPath(const std::string& compilerOption)
{
    return compilerOption == "-o" || compilerOption == "--output" ||
           (compilerOption.size() > sizeof("-o") - 1U && compilerOption.compare(0, sizeof("-o") - 1U, "-o") == 0) ||
           compilerOption.compare(0, sizeof("--output=") - 1U, "--output=") == 0;
}

aclError ValidateCompilerOptionCharacters(
    const std::string& compilerOption, const char* optionFieldName, uint64_t optionIndex)
{
    size_t controlBytePosition = 0U;
    unsigned char controlByteValue = 0U;
    if (FindAsciiControlCharacter(compilerOption, controlBytePosition, controlByteValue)) {
        ASCENDLOGE(
            "%s[%llu] contains prohibited control byte 0x%02x at byte %zu; pass each compiler option as one "
            "plain argv string without control characters",
            optionFieldName, static_cast<unsigned long long>(optionIndex), static_cast<unsigned int>(controlByteValue),
            controlBytePosition);
        return ACLRTC_ERROR_INVALID_OPTION;
    }
    return ACLRTC_SUCCESS;
}

aclError ValidateForwardedCompilerOptionDoesNotRedirectFiles(
    const std::string& compilerOption, const char* optionFieldName, uint64_t optionIndex)
{
    if (compilerOption.front() == '@') {
        ASCENDLOGE(
            "%s[%llu] cannot use a compiler response file; pass its contents as separate %s entries", optionFieldName,
            static_cast<unsigned long long>(optionIndex), optionFieldName);
        return ACLRTC_ERROR_INVALID_OPTION;
    }
    if (OverridesCompilerOutputPath(compilerOption)) {
        ASCENDLOGE(
            "%s[%llu] cannot override compiler output; remove this option because aclrtc manages the output path",
            optionFieldName, static_cast<unsigned long long>(optionIndex));
        return ACLRTC_ERROR_INVALID_OPTION;
    }
    return ACLRTC_SUCCESS;
}

aclError CopyCompilerOptionsAndRejectControlCharacters(
    const char* const* apiOptions, uint64_t apiOptionCount, const char* optionFieldName,
    const char* optionCountFieldName, std::vector<std::string>& copiedOptions, size_t& copiedRequestTextByteCount)
{
    if (apiOptionCount == 0U) {
        return ACLRTC_SUCCESS;
    }
    if (apiOptions == nullptr) {
        ASCENDLOGE(
            "%s must not be null when %s=%llu; provide %llu entries or set %s to 0", optionFieldName,
            optionCountFieldName, static_cast<unsigned long long>(apiOptionCount),
            static_cast<unsigned long long>(apiOptionCount), optionCountFieldName);
        return ACLRTC_ERROR_INVALID_INPUT;
    }

    copiedOptions.reserve(static_cast<size_t>(apiOptionCount));
    for (uint64_t optionIndex = 0; optionIndex < apiOptionCount; ++optionIndex) {
        std::string copiedOption;
        const std::string optionLocation = std::string(optionFieldName) + "[" + std::to_string(optionIndex) + "]";
        if (!CopyRequiredBoundedCString(
                apiOptions[optionIndex], optionLocation.c_str(), copiedOption, copiedRequestTextByteCount)) {
            return ACLRTC_ERROR_INVALID_OPTION;
        }
        const aclError validationResult = ValidateCompilerOptionCharacters(copiedOption, optionFieldName, optionIndex);
        if (validationResult != ACLRTC_SUCCESS) {
            return validationResult;
        }
        copiedOptions.emplace_back(std::move(copiedOption));
    }
    return ACLRTC_SUCCESS;
}

aclError ValidateForwardedCompilerOptionsDoNotRedirectFiles(
    const std::vector<std::string>& compilerOptions, const char* optionFieldName)
{
    for (size_t optionIndex = 0U; optionIndex < compilerOptions.size(); ++optionIndex) {
        const aclError validationResult = ValidateForwardedCompilerOptionDoesNotRedirectFiles(
            compilerOptions[optionIndex], optionFieldName, optionIndex);
        if (validationResult != ACLRTC_SUCCESS) {
            return validationResult;
        }
    }
    return ACLRTC_SUCCESS;
}

aclError NormalizeBasicCompilerOptions(
    const aclrtcKernelSpecRequest& apiRequest, NormalizedKernelSpecializationRequest& normalizedRequest,
    size_t& copiedRequestTextByteCount)
{
    aclError result = CopyCompilerOptionsAndRejectControlCharacters(
        apiRequest.options, apiRequest.optionCount, "options", "optionCount",
        normalizedRequest.compilerOptions.basicOptions, copiedRequestTextByteCount);
    if (result != ACLRTC_SUCCESS) {
        return result;
    }
    return ValidateForwardedCompilerOptionsDoNotRedirectFiles(
        normalizedRequest.compilerOptions.basicOptions, "options");
}

aclError ValidateSuperKernelMacro(std::string_view option, size_t index)
{
    // Device code tests whether these macros are defined, so even =0 enables them.
    static constexpr std::string_view BARE_ONLY_MACROS[] = {
        "__ASCENDC_SUPERKERNEL_EARLY_START_V3", "__ASCENDC_ENABLE_SET_NEXT_TASK_START",
        "__ASCENDC_ENABLE_WAIT_PRE_TASK_END"};

    const bool hasDefine = option.substr(0, 2) == "-D";
    const auto definition = hasDefine ? option.substr(2) : option;
    // BiSheng also accepts -D=NAME as a definition of NAME.
    const auto start = definition.find_first_not_of(" =");
    if (start == std::string_view::npos) {
        return ACLRTC_SUCCESS;
    }

    const auto trimmed = definition.substr(start);
    for (const auto macro : BARE_ONLY_MACROS) {
        if (trimmed.substr(0, macro.size()) != macro || (hasDefine && definition == macro)) {
            continue;
        }
        if (trimmed.size() > macro.size()) {
            const auto next = static_cast<unsigned char>(trimmed[macro.size()]);
            // These bytes can extend the identifier, so skip macros that only share the early-start prefix.
            if (next >= 0x80U || std::isalnum(next) || next == '_' || next == '$') {
                continue;
            }
        }
        ASCENDLOGE(
            "Invalid skOptions[%zu] '%.*s', expected '-D%s'", index, static_cast<int>(option.size()), option.data(),
            macro.data());
        return ACLRTC_ERROR_INVALID_OPTION;
    }
    return ACLRTC_SUCCESS;
}

aclError NormalizeSuperKernelCompilerOptions(
    const aclrtcKernelSpecRequest& apiRequest, NormalizedKernelSpecializationRequest& normalizedRequest,
    size_t& copiedRequestTextByteCount)
{
    std::vector<std::string> copiedSuperKernelOptions;
    aclError result = CopyCompilerOptionsAndRejectControlCharacters(
        apiRequest.skOptions, apiRequest.skOptionCount, "skOptions", "skOptionCount", copiedSuperKernelOptions,
        copiedRequestTextByteCount);
    if (result != ACLRTC_SUCCESS) {
        return result;
    }

    const size_t superKernelEnableOptionCount = static_cast<size_t>(
        std::count(copiedSuperKernelOptions.begin(), copiedSuperKernelOptions.end(), SUPER_KERNEL_ENABLE_OPTION));
    if (superKernelEnableOptionCount > 1U) {
        ASCENDLOGE(
            "skOptions contains --enable-super-kernel %zu times; remove duplicates and provide it exactly once",
            superKernelEnableOptionCount);
        return ACLRTC_ERROR_INVALID_OPTION;
    }
    if (superKernelEnableOptionCount == 0U) {
        if (!copiedSuperKernelOptions.empty()) {
            ASCENDLOGW(
                "skOptions were provided without --enable-super-kernel; ignoring skOptions and compiling basic only");
        }
        return ACLRTC_SUCCESS;
    }

    normalizedRequest.enableSuperKernel = true;
    auto& options = normalizedRequest.compilerOptions.superKernelOptions;
    for (size_t optionIndex = 0U; optionIndex < copiedSuperKernelOptions.size(); ++optionIndex) {
        std::string& superKernelOption = copiedSuperKernelOptions[optionIndex];
        if (superKernelOption == SUPER_KERNEL_ENABLE_OPTION) {
            continue;
        }
        result = ValidateForwardedCompilerOptionDoesNotRedirectFiles(superKernelOption, "skOptions", optionIndex);
        if (result != ACLRTC_SUCCESS) {
            return result;
        }
        result = ValidateSuperKernelMacro(superKernelOption, optionIndex);
        if (result != ACLRTC_SUCCESS) {
            return result;
        }
        options.emplace_back(std::move(superKernelOption));
    }
    return ACLRTC_SUCCESS;
}

std::string CreateSpecializationSessionId()
{
    static std::atomic<uint64_t> specializationSessionSequence{0};
    return std::to_string(getpid()) + "_" +
           std::to_string(specializationSessionSequence.fetch_add(1U, std::memory_order_relaxed));
}
} // namespace

aclError NormalizeKernelSpecializationRequest(
    const aclrtcKernelSpecRequest& apiRequest, const char* outputElfPath,
    NormalizedKernelSpecializationRequest& normalizedRequest)
{
    const auto firstNonZeroReservedByte = std::find_if(
        std::begin(apiRequest.reserved), std::end(apiRequest.reserved), [](uint8_t value) { return value != 0U; });
    if (firstNonZeroReservedByte != std::end(apiRequest.reserved)) {
        ASCENDLOGE(
            "aclrtcKernelSpecRequest.reserved[%zu] must be zero; zero-initialize the request before use",
            static_cast<size_t>(firstNonZeroReservedByte - std::begin(apiRequest.reserved)));
        return ACLRTC_ERROR_INVALID_INPUT;
    }

    size_t copiedRequestTextByteCount = 0U;
    NormalizedKernelSpecializationRequest request;
    const bool copiedResourceId = CopyRequiredBoundedCString(
        apiRequest.resourceId, "resourceId", request.resourceId, copiedRequestTextByteCount, MAX_RESOURCE_ID_BYTES);
    if (!copiedResourceId) {
        return ACLRTC_ERROR_INVALID_INPUT;
    }
    const bool copiedKernelEntry = CopyRequiredBoundedCString(
        apiRequest.kernelEntry, "kernelEntry", request.kernelName, copiedRequestTextByteCount, MAX_KERNEL_ENTRY_BYTES);
    if (!copiedKernelEntry || !ValidateKernelEntryName(request.kernelName, "kernelEntry")) {
        return ACLRTC_ERROR_INVALID_INPUT;
    }
    if (apiRequest.outputKernelEntry == nullptr || apiRequest.outputKernelEntry[0] == '\0') {
        request.outputKernelName = request.kernelName;
    } else if (
        !CopyRequiredBoundedCString(
            apiRequest.outputKernelEntry, "outputKernelEntry", request.outputKernelName, copiedRequestTextByteCount,
            MAX_KERNEL_ENTRY_BYTES) ||
        !ValidateKernelEntryName(request.outputKernelName, "outputKernelEntry")) {
        return ACLRTC_ERROR_INVALID_INPUT;
    }

    std::string copiedOutputElfPath;
    const bool copiedOutputPath = CopyRequiredBoundedCString(
        outputElfPath, "outPath", copiedOutputElfPath, copiedRequestTextByteCount, MAX_OUTPUT_PATH_BYTES);
    if (!copiedOutputPath) {
        return ACLRTC_ERROR_INVALID_INPUT;
    }
    boost::system::error_code outputPathError;
    const boost::filesystem::path normalizedOutputElfPath =
        boost::filesystem::absolute(copiedOutputElfPath, outputPathError).lexically_normal();
    if (outputPathError) {
        ASCENDLOGE(
            "Failed to resolve outPath '%s' against the current working directory: error=%d message=%s",
            copiedOutputElfPath.c_str(), outputPathError.value(), outputPathError.message().c_str());
        return ACLRTC_ERROR_INVALID_INPUT;
    }
    if (normalizedOutputElfPath.native().size() > MAX_OUTPUT_PATH_BYTES) {
        ASCENDLOGE(
            "Absolute outPath must not exceed %zu bytes: %s", MAX_OUTPUT_PATH_BYTES, normalizedOutputElfPath.c_str());
        return ACLRTC_ERROR_INVALID_INPUT;
    }
    request.outputElfPath = normalizedOutputElfPath;

    if (apiRequest.optionCount > MAX_USER_OPTION_COUNT ||
        apiRequest.skOptionCount > MAX_USER_OPTION_COUNT - apiRequest.optionCount) {
        ASCENDLOGE(
            "optionCount + skOptionCount must not exceed %zu: optionCount=%llu skOptionCount=%llu; remove excess "
            "compiler options",
            MAX_USER_OPTION_COUNT, static_cast<unsigned long long>(apiRequest.optionCount),
            static_cast<unsigned long long>(apiRequest.skOptionCount));
        return ACLRTC_ERROR_INVALID_INPUT;
    }
    aclError result = NormalizeBasicCompilerOptions(apiRequest, request, copiedRequestTextByteCount);
    if (result != ACLRTC_SUCCESS) {
        return result;
    }

    result = NormalizeSuperKernelCompilerOptions(apiRequest, request, copiedRequestTextByteCount);
    if (result != ACLRTC_SUCCESS) {
        return result;
    }

    request.specializationSessionId = CreateSpecializationSessionId();
    request.kernelArgumentCount = apiRequest.argsCount;
    request.borrowedKernelArgumentDataPointers = apiRequest.argsAddr;
    request.borrowedKernelArgumentByteCounts = apiRequest.argsBytes;
    normalizedRequest = std::move(request);
    return ACLRTC_SUCCESS;
}

} // namespace aclrtc
} // namespace ascendc
