/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "bundle_source_generator.h"

#include <algorithm>
#include <fstream>
#include <ostream>
#include <utility>

#include "ascendc_tool_log.h"
#include "file_utils.h"
#include "manifest_abi_header_content.h"

namespace ascendc {
namespace manifest_generator {
namespace {

constexpr size_t MANIFESTS_PER_SOURCE = 16U;

bool OpenGeneratedOutput(const std::string& path, std::ofstream& output)
{
    if (FileUtils::IsSymlink(path)) {
        ASCENDLOGE("Rejected symlink generated output: %s", path.c_str());
        return false;
    }
    output.open(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        ASCENDLOGE("Failed to create generated output: %s", path.c_str());
        return false;
    }
    return true;
}

bool FinishGeneratedOutput(std::ofstream& output, const std::string& path)
{
    if (!FileUtils::FinalizeOutput(output)) {
        ASCENDLOGE("Failed to finalize generated output: %s", path.c_str());
        return false;
    }
    return true;
}

} // namespace

BundleSourceGenerator::BundleSourceGenerator(
    std::string workDir, const std::vector<ManifestUnit>& units, BundleOutputKind outputKind) noexcept
    : workDir_(std::move(workDir)), units_(units), outputKind_(outputKind)
{}

bool BundleSourceGenerator::Generate() const
{
    std::string resolvedWorkDir;
    if (!FileUtils::ResolveDirectory(workDir_, resolvedWorkDir)) {
        ASCENDLOGE("Generated output directory is unavailable: %s", workDir_.c_str());
        return false;
    }
    ASCENDLOGD("Generating bundle sources in %s", resolvedWorkDir.c_str());
    const std::string abiHeader = FileUtils::JoinPath(resolvedWorkDir, "ascendc_manifest_abi.h");
    ASCENDLOGD("Generating bundle ABI header %s", abiHeader.c_str());
    if (!EmitAbiHeader(abiHeader)) {
        return false;
    }
    const std::string bundleSource = FileUtils::JoinPath(resolvedWorkDir, "compile_resource_bundle.cpp");
    ASCENDLOGD("Generating bundle source %s", bundleSource.c_str());
    if (!EmitBundleSource(bundleSource)) {
        return false;
    }
    const std::string payloadPath = FileUtils::JoinPath(resolvedWorkDir, "resource_data.bin");
    std::ofstream payload;
    if (!OpenGeneratedOutput(payloadPath, payload)) {
        return false;
    }
    size_t payloadOffset = 0U;
    for (size_t first = 0; first < units_.size(); first += MANIFESTS_PER_SOURCE) {
        const std::string path = FileUtils::JoinPath(resolvedWorkDir, "manifest_" + std::to_string(first) + ".cpp");
        std::ofstream source;
        if (!OpenGeneratedOutput(path, source)) {
            return false;
        }
        const size_t end = std::min(first + MANIFESTS_PER_SOURCE, units_.size());
        for (size_t unitIndex = first; unitIndex < end; ++unitIndex) {
            EmitManifestSource(source, unitIndex, units_[unitIndex], payload, payloadOffset);
        }
        if (!FinishGeneratedOutput(source, path)) {
            return false;
        }
    }
    if (!FinishGeneratedOutput(payload, payloadPath)) {
        return false;
    }
    const std::string makefile = FileUtils::JoinPath(resolvedWorkDir, "Makefile");
    ASCENDLOGD("Generating build file %s", makefile.c_str());
    if (!EmitMakefile(makefile)) {
        return false;
    }
    ASCENDLOGI("Generated bundle sources for %zu manifest(s)", units_.size());
    return true;
}

bool BundleSourceGenerator::EmitAbiHeader(const std::string& path)
{
    std::ofstream output;
    if (!OpenGeneratedOutput(path, output)) {
        return false;
    }
    output << kManifestAbiHeaderContent;
    return FinishGeneratedOutput(output, path);
}

void BundleSourceGenerator::EmitByteArray(
    std::ostream& source, const std::string& name, const uint8_t* data, size_t size, std::ostream& payload,
    size_t& payloadOffset)
{
    if (size != 0U) {
        payload.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    }
    // The assembler embeds bytes directly, including large manifests, without parsing C++ literals.
    // GCC 15 mangles declarations in anonymous namespaces; bind the declaration to the assembler label explicitly.
    source << "extern \"C\" __attribute__((visibility(\"hidden\"))) const uint8_t " << name << "[] asm(\"" << name
           << "\");\n"
           << "asm(\".pushsection .rodata\\n\"\n"
           << "    \".local " << name << "\\n\"\n"
           << "    \".type " << name << ", %object\\n\"\n"
           << "    \"" << name << ":\\n\"\n"
           << "    \".incbin \\\"resource_data.bin\\\", " << payloadOffset << ", " << size << "\\n\"\n"
           << "    \".byte 0\\n\"\n"
           << "    \".size " << name << ", . - " << name << "\\n\"\n"
           << "    \".popsection\\n\");\n";
    payloadOffset += size;
}

void BundleSourceGenerator::EmitString(
    std::ostream& source, const std::string& name, const std::string& value, std::ostream& payload,
    size_t& payloadOffset)
{
    EmitByteArray(
        source, name + "_bytes", reinterpret_cast<const uint8_t*>(value.data()), value.size(), payload, payloadOffset);
    source << "static const AcString " << name << " = { reinterpret_cast<const char *>(" << name << "_bytes), "
           << value.size() << "ULL };\n";
}

void BundleSourceGenerator::EmitManifestSource(
    std::ostream& output, size_t unitIndex, const ManifestUnit& unit, std::ostream& payload, size_t& payloadOffset)
{
    const std::string prefix = "g_manifest_" + std::to_string(unitIndex);
    output << "#include \"ascendc_manifest_abi.h\"\n\nnamespace {\n";
    EmitString(output, prefix + "_json", unit.json, payload, payloadOffset);
    for (size_t fileIndex = 0; fileIndex < unit.files.size(); ++fileIndex) {
        const ResourceFile& file = unit.files[fileIndex];
        const std::string filePrefix = prefix + "_file_" + std::to_string(fileIndex);
        EmitString(output, filePrefix + "_name", file.fileName, payload, payloadOffset);
        EmitString(output, filePrefix + "_path", file.filePath, payload, payloadOffset);
        EmitByteArray(output, filePrefix + "_data", file.data.data(), file.data.size(), payload, payloadOffset);
    }
    if (!unit.files.empty()) {
        output << "static const AcCompileResourceFile " << prefix << "_files[] = {\n";
        for (size_t fileIndex = 0; fileIndex < unit.files.size(); ++fileIndex) {
            const std::string filePrefix = prefix + "_file_" + std::to_string(fileIndex);
            output << "    { " << filePrefix << "_name, " << filePrefix << "_path, " << filePrefix << "_data, "
                   << unit.files[fileIndex].data.size() << "ULL },\n";
        }
        output << "};\n";
    }
    output << "} // namespace\n\nnamespace ascendc {\nnamespace resource {\nnamespace generated {\n"
           << "AcCompileResourceManifest GetManifest" << unitIndex << "()\n{\n"
           << "    return { " << prefix << "_json, " << (unit.files.empty() ? "nullptr" : prefix + "_files") << ", "
           << unit.files.size()
           << "ULL };\n}\n} // namespace generated\n"
              "} // namespace resource\n} // namespace ascendc\n";
}

bool BundleSourceGenerator::EmitBundleSource(const std::string& path) const
{
    std::ofstream output;
    if (!OpenGeneratedOutput(path, output)) {
        return false;
    }
    output << "#include \"ascendc_manifest_abi.h\"\n\n"
              "namespace ascendc {\nnamespace resource {\nnamespace generated {\n";
    for (size_t unitIndex = 0; unitIndex < units_.size(); ++unitIndex) {
        output << "AcCompileResourceManifest GetManifest" << unitIndex << "();\n";
    }
    output << "} // namespace generated\n} // namespace resource\n} // namespace ascendc\n\nnamespace {\n";
    output << "static const AcCompileResourceManifest g_manifests[] = {\n";
    for (size_t unitIndex = 0; unitIndex < units_.size(); ++unitIndex) {
        output << "    ascendc::resource::generated::GetManifest" << unitIndex << "(),\n";
    }
    output << "};\nstatic const AcCompileResourceBundle g_bundle = {\n"
           << "    { AC_COMPILE_RESOURCE_MAGIC, AC_COMPILE_RESOURCE_ABI_VERSION, "
              "sizeof(AcCompileResourceBundle), 0U },\n"
              "    g_manifests, "
           << units_.size() << "ULL, nullptr, 0ULL\n};\n} // namespace\n\n"
           << "extern \"C\" __attribute__((visibility(\"default\")))\n"
              "const AcCompileResourceBundleHeader *AscendcGetCompileResourceBundle(void)\n"
              "{\n    return &g_bundle.header;\n}\n";
    return FinishGeneratedOutput(output, path);
}

bool BundleSourceGenerator::EmitMakefile(const std::string& path) const
{
    std::ofstream output;
    if (!OpenGeneratedOutput(path, output)) {
        return false;
    }
    output << "SOURCES := compile_resource_bundle.cpp";
    for (size_t unitIndex = 0; unitIndex < units_.size(); unitIndex += MANIFESTS_PER_SOURCE) {
        output << " manifest_" << unitIndex << ".cpp";
    }
    output << "\nOBJECTS := $(SOURCES:.cpp=.o)\n\n"
              ".PHONY: all\n"
              "all: $(OBJECTS)\n";
    if (outputKind_ == BundleOutputKind::kSharedObject) {
        output << "\t\"$${ASCENDC_BUNDLE_CXX}\" -shared $(OBJECTS) "
                  "-Wl,-z,relro,-z,now,-z,noexecstack "
                  "-o \"$${ASCENDC_BUNDLE_OUTPUT}\"\n\n";
    } else {
        output << "\t\"$${ASCENDC_BUNDLE_CXX}\" -r $(OBJECTS) -o \"$${ASCENDC_BUNDLE_OUTPUT}\"\n\n";
    }
    output << "%.o: %.cpp\n"
              "\t\"$${ASCENDC_BUNDLE_CXX}\" -std=c++11 -fPIC -fvisibility=hidden -O2 -c $< -o $@\n";
    return FinishGeneratedOutput(output, path);
}

} // namespace manifest_generator
} // namespace ascendc
