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

set(CMAKE_ASC_RUN_MODE "npu" CACHE STRING "Run mode: npu, cpu, sim")
set(CMAKE_ASC_ARCHITECTURES "dav-2201" CACHE STRING "NPU architecture: dav-2201, dav-3510, dav-9201")

option(USE_FRONT_MODE "Enable SoftmaxGradFront mode (default: OFF)" OFF)

find_package(ASC REQUIRED)

project(kernel_samples LANGUAGES ASC CXX)

add_executable(demo
    softmaxgrad.asc
)

target_link_libraries(demo PRIVATE
    tiling_api
    register
    platform
    unified_dlog
    dl
    graph_base
)

target_compile_options(demo PRIVATE
    $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=${CMAKE_ASC_ARCHITECTURES}>
)

if(USE_FRONT_MODE)
    target_compile_definitions(demo PRIVATE USE_FRONT_MODE)
endif()

# Use the same target SoC for host tiling and the CPU model selected by ASC.
if(CMAKE_ASC_RUN_MODE STREQUAL "cpu")
    if(NOT _SOC_DIR)
        message(FATAL_ERROR "ASC did not configure a CPU model target SoC")
    endif()
    target_compile_definitions(demo PRIVATE ASCENDC_CPU_DEBUG_SOC_VERSION="${_SOC_DIR}")
endif()
