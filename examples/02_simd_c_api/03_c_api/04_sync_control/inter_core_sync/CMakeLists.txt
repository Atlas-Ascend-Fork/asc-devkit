# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.16)
set(CMAKE_ASC_ARCHITECTURES "dav-3510" CACHE STRING "NPU architecture: dav-3510")
set(SCENARIO_NUM "0" CACHE STRING "Scenario number (0, 1, 2 or 3)")

if(NOT SCENARIO_NUM MATCHES "^(0|1|2|3)$")
    message(FATAL_ERROR "SCENARIO_NUM must be 0, 1, 2 or 3, but got ${SCENARIO_NUM}")
endif()

find_package(ASC REQUIRED)
project(c_api_inter_core_sync LANGUAGES ASC CXX)

add_executable(demo inter_core_sync.asc inter_core_sync.h)
target_compile_definitions(demo PRIVATE SCENARIO_NUM=${SCENARIO_NUM})
target_compile_options(demo PRIVATE
    -g
    $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=${CMAKE_ASC_ARCHITECTURES}>
)
