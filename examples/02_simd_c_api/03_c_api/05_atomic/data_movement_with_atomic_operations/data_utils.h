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
 * \brief 数据搬运随路原子操作样例的数据文件读写辅助函数。
 */

#ifndef DATA_UTILS_H
#define DATA_UTILS_H
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fstream>
#include <cstdint>
#include <limits>

#define ERROR_LOG(fmt, args...) fprintf(stdout, "[ERROR]  " fmt "\n", ##args)

bool ReadFile(const std::string& filePath, size_t& fileSize, void* buffer, size_t bufferSize)
{
    fileSize = 0;
    if (buffer == nullptr) {
        ERROR_LOG("Read file failed. buffer is nullptr");
        return false;
    }
    struct stat sBuf;
    int fileStatus = stat(filePath.data(), &sBuf);
    if (fileStatus == -1) {
        ERROR_LOG("failed to get file");
        return false;
    }
    if (S_ISREG(sBuf.st_mode) == 0) {
        ERROR_LOG("%s is not a file, please enter a file", filePath.c_str());
        return false;
    }

    std::ifstream file;
    file.open(filePath, std::ios::binary);
    if (!file.is_open()) {
        ERROR_LOG("Open file failed. path = %s", filePath.c_str());
        return false;
    }

    std::filebuf* buf = file.rdbuf();
    const std::streamoff length = buf->pubseekoff(0, std::ios::end, std::ios::in);
    if (length <= 0) {
        ERROR_LOG("file size is invalid. path = %s", filePath.c_str());
        file.close();
        return false;
    }
    if (static_cast<std::uintmax_t>(length) > bufferSize || length > (std::numeric_limits<std::streamsize>::max)()) {
        ERROR_LOG("file size is larger than buffer size");
        file.close();
        return false;
    }
    if (buf->pubseekpos(0, std::ios::in) == std::streampos(-1)) {
        ERROR_LOG("seek to file begin failed. path = %s", filePath.c_str());
        return false;
    }
    const std::streamsize requested = static_cast<std::streamsize>(length);
    if (buf->sgetn(static_cast<char*>(buffer), requested) != requested) {
        ERROR_LOG("read file failed or incomplete. path = %s", filePath.c_str());
        return false;
    }
    fileSize = static_cast<size_t>(length);
    file.close();
    return true;
}

bool WriteFile(const std::string& filePath, const void* buffer, size_t size)
{
    if (buffer == nullptr) {
        ERROR_LOG("Write file failed. buffer is nullptr");
        return false;
    }

    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWRITE);
    if (fd < 0) {
        ERROR_LOG("Open file failed. path = %s", filePath.c_str());
        return false;
    }

    size_t writeSize = write(fd, buffer, size);
    (void)close(fd);
    if (writeSize != size) {
        ERROR_LOG("Write file Failed.");
        return false;
    }

    return true;
}
#endif // DATA_UTILS_H
