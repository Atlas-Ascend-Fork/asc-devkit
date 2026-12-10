/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/* !
 * \file data_utils.h
 * \brief Utility functions for reading and writing binary files.
 */

#ifndef DATA_UTILS_H
#define DATA_UTILS_H

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

#define ERROR_LOG(fmt, args...) fprintf(stderr, "[ERROR] " fmt "\n", ##args)

inline bool ReadFile(const std::string& path, void* buffer, size_t size)
{
    if (buffer == nullptr || size == 0 || size > static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
        ERROR_LOG("invalid read arguments for %s", path.c_str());
        return false;
    }
    struct stat info {};
    if (stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size != static_cast<off_t>(size)) {
        ERROR_LOG("file size or type mismatch: %s", path.c_str());
        return false;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        ERROR_LOG("cannot open %s", path.c_str());
        return false;
    }
    file.read(static_cast<char*>(buffer), static_cast<std::streamsize>(size));
    if (file.gcount() != static_cast<std::streamsize>(size)) {
        ERROR_LOG("short read from %s", path.c_str());
        return false;
    }
    return true;
}

inline bool WriteFile(const std::string& path, const void* buffer, size_t size)
{
    if (buffer == nullptr) {
        ERROR_LOG("null write buffer for %s", path.c_str());
        return false;
    }
    const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    if (fd < 0) {
        ERROR_LOG("cannot open %s for writing", path.c_str());
        return false;
    }
    size_t written = 0;
    const char* data = static_cast<const char*>(buffer);
    while (written < size) {
        const ssize_t count = write(fd, data + written, size - written);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            ERROR_LOG("write failed for %s", path.c_str());
            (void)close(fd);
            return false;
        }
        written += static_cast<size_t>(count);
    }
    if (close(fd) != 0) {
        ERROR_LOG("close failed for %s", path.c_str());
        return false;
    }
    return true;
}

#endif // DATA_UTILS_H
