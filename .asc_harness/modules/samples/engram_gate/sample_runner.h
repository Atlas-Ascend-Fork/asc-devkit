/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ASC_SAMPLE_RUNNER_H
#define ASC_SAMPLE_RUNNER_H

#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "acl/acl.h"

namespace asc_sample {

enum class ArgKind : uint8_t {
    Tensor = 0,
    TensorNz = 1,
    Int = 2,
    F32 = 3,
    Bytes = 4,
};

struct BufferRecord {
    size_t nbytes = 0;
    size_t alloc_bytes = 0;
    std::string mode;
    std::string in_file;
    std::string out_file;
    void* dev_ptr = nullptr;
};

struct ArgRecord {
    ArgKind kind = ArgKind::Tensor;
    int rank = 0;
    size_t buf_id = 0;
    size_t byte_offset = 0;
    int64_t shape[5] = {0, 0, 0, 0, 0};
    int64_t stride[5] = {0, 0, 0, 0, 0};
    int64_t physical_shape[4] = {0, 0, 0, 0};
    int64_t physical_stride[4] = {0, 0, 0, 0};
    int64_t int_val = 0;
    float f32_val = 0.0f;
    std::vector<uint8_t> raw_bytes;
};

inline bool ReadBinaryFile(const std::string& path, std::vector<uint8_t>& out, size_t expected_bytes)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::fprintf(stderr, "[ERROR] Failed to open input file: %s\n", path.c_str());
        return false;
    }
    const std::streamoff size = file.tellg();
    if (size < 0 || static_cast<size_t>(size) != expected_bytes) {
        std::fprintf(
            stderr, "[ERROR] File size mismatch for %s: expected %zu bytes, got %lld\n", path.c_str(), expected_bytes,
            static_cast<long long>(size));
        return false;
    }
    out.resize(expected_bytes);
    if (expected_bytes > 0) {
        file.seekg(0, std::ios::beg);
        file.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(expected_bytes));
        if (!file) {
            std::fprintf(stderr, "[ERROR] Failed to read input file: %s\n", path.c_str());
            return false;
        }
    }
    return true;
}

inline bool WriteBinaryFile(const std::string& path, const uint8_t* data, size_t nbytes)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        std::fprintf(stderr, "[ERROR] Failed to open output file: %s\n", path.c_str());
        return false;
    }
    if (nbytes > 0) {
        file.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(nbytes));
        if (!file) {
            std::fprintf(stderr, "[ERROR] Failed to write output file: %s\n", path.c_str());
            return false;
        }
    }
    return true;
}

class SampleRunner {
public:
    SampleRunner() = default;
    SampleRunner(const SampleRunner&) = delete;
    SampleRunner& operator=(const SampleRunner&) = delete;

    ~SampleRunner() { Cleanup(); }

    aclrtStream stream() const { return stream_; }

    bool LoadAndUpload(const std::string& case_dir)
    {
        if (!ParseManifest(case_dir)) {
            return false;
        }
        const char* dev_env = std::getenv("ASC_SAMPLE_DEVICE_ID");
        if (dev_env != nullptr && dev_env[0] != '\0') {
            device_id_ = std::atoi(dev_env);
        }
        if (!CheckAcl(aclInit(nullptr), "aclInit")) {
            return false;
        }
        acl_initialized_ = true;
        if (!CheckAcl(aclrtSetDevice(device_id_), "aclrtSetDevice")) {
            return false;
        }
        device_set_ = true;
        if (!CheckAcl(aclrtCreateStream(&stream_), "aclrtCreateStream")) {
            return false;
        }

        for (size_t i = 0; i < buffers_.size(); ++i) {
            auto& buf = buffers_[i];
            buf.alloc_bytes = (buf.nbytes > 0) ? buf.nbytes : 32;
            if (!CheckAcl(aclrtMalloc(&buf.dev_ptr, buf.alloc_bytes, ACL_MEM_MALLOC_HUGE_FIRST), "aclrtMalloc")) {
                return false;
            }
            if (buf.mode == "zero") {
                if (!CheckAcl(aclrtMemset(buf.dev_ptr, buf.alloc_bytes, 0, buf.alloc_bytes), "aclrtMemset")) {
                    return false;
                }
            } else if (buf.mode == "in" || buf.mode == "inout") {
                if (buf.nbytes > 0) {
                    std::vector<uint8_t> host_bytes;
                    if (!ReadBinaryFile(case_dir + "/" + buf.in_file, host_bytes, buf.nbytes)) {
                        return false;
                    }
                    const aclError status =
                        aclrtMemcpy(buf.dev_ptr, buf.nbytes, host_bytes.data(), buf.nbytes, ACL_MEMCPY_HOST_TO_DEVICE);
                    if (!CheckAcl(status, "aclrtMemcpy(H2D)")) {
                        return false;
                    }
                }
            } else if (buf.mode != "out" && buf.mode != "empty") {
                std::fprintf(stderr, "[ERROR] Unsupported buffer mode '%s' for buf %zu\n", buf.mode.c_str(), i);
                return false;
            }
        }
        return true;
    }

    bool SyncAndDump(const std::string& case_dir)
    {
        if (!CheckAcl(aclrtSynchronizeStream(stream_), "aclrtSynchronizeStream")) {
            return false;
        }
        for (size_t i = 0; i < buffers_.size(); ++i) {
            const auto& buf = buffers_[i];
            if (buf.out_file.empty() || buf.out_file == "-") {
                continue;
            }
            std::vector<uint8_t> host_bytes(buf.nbytes);
            if (buf.nbytes > 0) {
                const aclError status =
                    aclrtMemcpy(host_bytes.data(), buf.nbytes, buf.dev_ptr, buf.nbytes, ACL_MEMCPY_DEVICE_TO_HOST);
                if (!CheckAcl(status, "aclrtMemcpy(D2H)")) {
                    return false;
                }
            }
            if (!WriteBinaryFile(case_dir + "/" + buf.out_file, host_bytes.data(), buf.nbytes)) {
                return false;
            }
        }
        return true;
    }

    template <typename TensorArg, int Rank>
    TensorArg LoadTensor(size_t index) const
    {
        if (index >= args_.size() || args_[index].kind != ArgKind::Tensor || args_[index].rank != Rank) {
            std::fprintf(stderr, "[ERROR] Tensor arg %zu mismatch (expected rank %d)\n", index, Rank);
            std::exit(1);
        }
        const auto& arg = args_[index];
        TensorArg result{};
        result.ptr = reinterpret_cast<decltype(result.ptr)>(DevicePtr(arg.buf_id, arg.byte_offset));
        for (int axis = 0; axis < Rank; ++axis) {
            result.shape[axis] = arg.shape[axis];
            result.stride[axis] = arg.stride[axis];
        }
        return result;
    }

    template <typename NzTensorArg>
    NzTensorArg LoadTensorNz4D(size_t index) const
    {
        if (index >= args_.size() || args_[index].kind != ArgKind::TensorNz) {
            std::fprintf(stderr, "[ERROR] NZ4D tensor arg %zu mismatch\n", index);
            std::exit(1);
        }
        const auto& arg = args_[index];
        NzTensorArg result{};
        result.ptr = reinterpret_cast<decltype(result.ptr)>(DevicePtr(arg.buf_id, arg.byte_offset));
        for (int axis = 0; axis < 2; ++axis) {
            result.shape[axis] = arg.shape[axis];
            result.stride[axis] = arg.stride[axis];
        }
        for (int axis = 0; axis < 4; ++axis) {
            result.physical_shape[axis] = arg.physical_shape[axis];
            result.physical_stride[axis] = arg.physical_stride[axis];
        }
        return result;
    }

    int32_t LoadI32(size_t index) const
    {
        if (index >= args_.size() || args_[index].kind != ArgKind::Int || args_[index].int_val < INT32_MIN ||
            args_[index].int_val > INT32_MAX) {
            std::fprintf(stderr, "[ERROR] i32 arg %zu mismatch or out of range\n", index);
            std::exit(1);
        }
        return static_cast<int32_t>(args_[index].int_val);
    }

    int64_t LoadI64(size_t index) const
    {
        if (index >= args_.size() || args_[index].kind != ArgKind::Int) {
            std::fprintf(stderr, "[ERROR] i64 arg %zu mismatch\n", index);
            std::exit(1);
        }
        return args_[index].int_val;
    }

    float LoadF32(size_t index) const
    {
        if (index >= args_.size()) {
            std::fprintf(stderr, "[ERROR] f32 arg %zu out of range\n", index);
            std::exit(1);
        }
        if (args_[index].kind == ArgKind::F32) {
            return args_[index].f32_val;
        }
        if (args_[index].kind == ArgKind::Int) {
            return static_cast<float>(args_[index].int_val);
        }
        std::fprintf(stderr, "[ERROR] f32 arg %zu type mismatch\n", index);
        std::exit(1);
    }

    template <typename PodStruct>
    PodStruct LoadBytes(size_t index) const
    {
        if (index >= args_.size() || args_[index].kind != ArgKind::Bytes ||
            args_[index].raw_bytes.size() != sizeof(PodStruct)) {
            std::fprintf(stderr, "[ERROR] bytes arg %zu mismatch (expected %zu bytes)\n", index, sizeof(PodStruct));
            std::exit(1);
        }
        PodStruct value{};
        std::memcpy(&value, args_[index].raw_bytes.data(), sizeof(PodStruct));
        return value;
    }

    void Cleanup()
    {
        for (auto& buf : buffers_) {
            if (buf.dev_ptr != nullptr) {
                (void)aclrtFree(buf.dev_ptr);
                buf.dev_ptr = nullptr;
            }
        }
        if (stream_ != nullptr) {
            (void)aclrtDestroyStream(stream_);
            stream_ = nullptr;
        }
        if (device_set_) {
            (void)aclrtResetDevice(device_id_);
            device_set_ = false;
        }
        if (acl_initialized_) {
            (void)aclFinalize();
            acl_initialized_ = false;
        }
    }

private:
    static bool CheckAcl(aclError status, const char* api_name)
    {
        if (status != ACL_SUCCESS) {
            std::fprintf(stderr, "[ERROR] %s failed with status=%d\n", api_name, static_cast<int>(status));
            return false;
        }
        return true;
    }

    void* DevicePtr(size_t buf_id, size_t byte_offset) const
    {
        if (buf_id >= buffers_.size()) {
            std::fprintf(stderr, "[ERROR] Invalid buffer id %zu (count=%zu)\n", buf_id, buffers_.size());
            std::exit(1);
        }
        const auto& buf = buffers_[buf_id];
        if (byte_offset > buf.alloc_bytes) {
            std::fprintf(
                stderr, "[ERROR] Buffer %zu offset %zu exceeds alloc size %zu\n", buf_id, byte_offset, buf.alloc_bytes);
            std::exit(1);
        }
        return static_cast<uint8_t*>(buf.dev_ptr) + byte_offset;
    }

    bool ParseManifest(const std::string& case_dir)
    {
        const std::string manifest_path = case_dir + "/case.txt";
        std::ifstream file(manifest_path);
        if (!file.is_open()) {
            std::fprintf(stderr, "[ERROR] Failed to open case manifest: %s\n", manifest_path.c_str());
            return false;
        }
        std::string line;
        size_t expected_buffers = 0;
        size_t expected_args = 0;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') {
                continue;
            }
            std::istringstream iss(line);
            std::string tag;
            iss >> tag;
            if (tag == "buffers") {
                iss >> expected_buffers;
                buffers_.clear();
                buffers_.reserve(expected_buffers);
            } else if (tag == "buf") {
                size_t id = 0;
                BufferRecord rec;
                if (!(iss >> id >> rec.nbytes >> rec.mode >> rec.in_file >> rec.out_file) || id != buffers_.size()) {
                    std::fprintf(stderr, "[ERROR] Invalid buf line: %s\n", line.c_str());
                    return false;
                }
                buffers_.push_back(std::move(rec));
            } else if (tag == "args") {
                iss >> expected_args;
                args_.clear();
                args_.reserve(expected_args);
            } else if (tag == "tensor") {
                ArgRecord rec;
                rec.kind = ArgKind::Tensor;
                if (!(iss >> rec.rank >> rec.buf_id >> rec.byte_offset) || rec.rank < 1 || rec.rank > 5) {
                    std::fprintf(stderr, "[ERROR] Invalid tensor line: %s\n", line.c_str());
                    return false;
                }
                for (int axis = 0; axis < rec.rank; ++axis) {
                    if (!(iss >> rec.shape[axis])) {
                        std::fprintf(stderr, "[ERROR] Invalid tensor shape in line: %s\n", line.c_str());
                        return false;
                    }
                }
                for (int axis = 0; axis < rec.rank; ++axis) {
                    if (!(iss >> rec.stride[axis])) {
                        std::fprintf(stderr, "[ERROR] Invalid tensor stride in line: %s\n", line.c_str());
                        return false;
                    }
                }
                args_.push_back(std::move(rec));
            } else if (tag == "tensor_nz") {
                ArgRecord rec;
                rec.kind = ArgKind::TensorNz;
                rec.rank = 2;
                if (!(iss >> rec.buf_id >> rec.byte_offset >> rec.shape[0] >> rec.shape[1] >> rec.stride[0] >>
                      rec.stride[1] >> rec.physical_shape[0] >> rec.physical_shape[1] >> rec.physical_shape[2] >>
                      rec.physical_shape[3] >> rec.physical_stride[0] >> rec.physical_stride[1] >>
                      rec.physical_stride[2] >> rec.physical_stride[3])) {
                    std::fprintf(stderr, "[ERROR] Invalid tensor_nz line: %s\n", line.c_str());
                    return false;
                }
                args_.push_back(std::move(rec));
            } else if (tag == "int" || tag == "i32" || tag == "i64") {
                ArgRecord rec;
                rec.kind = ArgKind::Int;
                if (!(iss >> rec.int_val)) {
                    std::fprintf(stderr, "[ERROR] Invalid int line: %s\n", line.c_str());
                    return false;
                }
                args_.push_back(std::move(rec));
            } else if (tag == "f32_bits") {
                ArgRecord rec;
                rec.kind = ArgKind::F32;
                std::string hex_bits;
                if (!(iss >> hex_bits)) {
                    std::fprintf(stderr, "[ERROR] Invalid f32_bits line: %s\n", line.c_str());
                    return false;
                }
                const uint32_t bits = static_cast<uint32_t>(std::stoul(hex_bits, nullptr, 16));
                std::memcpy(&rec.f32_val, &bits, sizeof(float));
                args_.push_back(std::move(rec));
            } else if (tag == "bytes") {
                ArgRecord rec;
                rec.kind = ArgKind::Bytes;
                size_t nbytes = 0;
                std::string filename;
                if (!(iss >> nbytes >> filename)) {
                    std::fprintf(stderr, "[ERROR] Invalid bytes line: %s\n", line.c_str());
                    return false;
                }
                if (!ReadBinaryFile(case_dir + "/" + filename, rec.raw_bytes, nbytes)) {
                    return false;
                }
                args_.push_back(std::move(rec));
            } else {
                std::fprintf(stderr, "[ERROR] Unknown manifest directive '%s'\n", tag.c_str());
                return false;
            }
        }
        if (buffers_.size() != expected_buffers || args_.size() != expected_args) {
            std::fprintf(
                stderr, "[ERROR] Manifest count mismatch: buffers=%zu/%zu args=%zu/%zu\n", buffers_.size(),
                expected_buffers, args_.size(), expected_args);
            return false;
        }
        return true;
    }

    int32_t device_id_ = 0;
    bool acl_initialized_ = false;
    bool device_set_ = false;
    aclrtStream stream_ = nullptr;
    std::vector<BufferRecord> buffers_;
    std::vector<ArgRecord> args_;
};

} // namespace asc_sample

#endif // ASC_SAMPLE_RUNNER_H
