/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef MMAD_GEMV_DATA_UTILS_H
#define MMAD_GEMV_DATA_UTILS_H

#include <stdbool.h>
#include <stdio.h>

static bool read_file(const char* path, void* buffer, size_t size)
{
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        perror(path);
        return false;
    }

    bool ok = fread(buffer, 1, size, file) == size && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    if (!ok) {
        fprintf(stderr, "Failed to read exactly %zu bytes from %s\n", size, path);
    }
    return ok;
}

static bool write_file(const char* path, const void* buffer, size_t size)
{
    FILE* file = fopen(path, "wb");
    if (file == NULL) {
        perror(path);
        return false;
    }

    size_t written = fwrite(buffer, 1, size, file);
    int close_status = fclose(file);
    if (written != size || close_status != 0) {
        fprintf(stderr, "Failed to write %zu bytes to %s\n", size, path);
        return false;
    }
    return true;
}

#endif // MMAD_GEMV_DATA_UTILS_H
