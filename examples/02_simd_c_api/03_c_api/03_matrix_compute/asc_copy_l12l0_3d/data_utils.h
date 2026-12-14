/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef DATA_UTILS_H
#define DATA_UTILS_H

#include <stdbool.h>
#include <stdio.h>

static inline bool read_file(const char* path, void* buffer, size_t size)
{
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        perror(path);
        return false;
    }

    bool success = fread(buffer, 1, size, file) == size && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    if (!success) {
        fprintf(stderr, "[ERROR] Failed to read %zu bytes from %s. Run gen_data.py for this scenario.\n", size, path);
    }
    return success;
}

static inline bool write_file(const char* path, const void* buffer, size_t size)
{
    FILE* file = fopen(path, "wb");
    if (file == NULL) {
        perror(path);
        return false;
    }

    size_t written = fwrite(buffer, 1, size, file);
    bool closed = fclose(file) == 0;
    if (written != size || !closed) {
        fprintf(stderr, "[ERROR] Failed to write %zu bytes to %s.\n", size, path);
        return false;
    }
    return true;
}
#endif // DATA_UTILS_H
