/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef RMS_NORM_QUANT_SAMPLE_DATA_UTILS_H
#define RMS_NORM_QUANT_SAMPLE_DATA_UTILS_H

#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

template <typename DataType>
std::vector<DataType> read_tensor(const std::string& path, size_t elements)
{
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    size_t bytes = elements * sizeof(DataType);
    if (!input || input.tellg() != static_cast<std::streamoff>(bytes)) {
        throw std::invalid_argument("Wrong tensor file size: " + path);
    }
    std::vector<DataType> data(elements);
    input.seekg(0);
    input.read(reinterpret_cast<char*>(data.data()), bytes);
    if (!input)
        throw std::runtime_error("Unable to read " + path);
    return data;
}

template <typename DataType>
void write_tensor(const std::string& path, const std::vector<DataType>& data)
{
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char*>(data.data()), data.size() * sizeof(DataType));
    if (!output)
        throw std::runtime_error("Unable to write " + path);
}

#endif
