# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.16)

set(CMAKE_ASC_ARCHITECTURES "dav-3510" CACHE STRING "NPU architecture: dav-3510 or dav-9201")
set(SCENARIO_NUM 1 CACHE STRING "1: contiguous copy, 2: ND2NZ copy")
if(NOT SCENARIO_NUM MATCHES "^[12]$")
    message(FATAL_ERROR "SCENARIO_NUM must be 1 or 2.")
endif()
if(NOT CMAKE_ASC_ARCHITECTURES MATCHES "^dav-(3510|9201)$")
    message(FATAL_ERROR "Unsupported architecture: ${CMAKE_ASC_ARCHITECTURES}")
endif()
if(CMAKE_ASC_ARCHITECTURES STREQUAL "dav-9201")
    set(mix_aiv_count 1)
else()
    set(mix_aiv_count 2)
endif()

find_package(ASC REQUIRED)

project(kernel_samples LANGUAGES ASC CXX)

add_executable(demo
    data_copy_ub2l1.asc
)

target_compile_options(demo PRIVATE
    $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=${CMAKE_ASC_ARCHITECTURES}>
)

# 开启SSBUF通信
ascendc_compile_definitions(demo PRIVATE
    -DENABLE_CV_COMM_VIA_SSBUF=true
    -DSCENARIO_NUM=${SCENARIO_NUM}
    -DMIX_AIV_COUNT=${mix_aiv_count}
)
