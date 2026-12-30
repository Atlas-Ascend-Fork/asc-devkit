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

set(CMAKE_ASC_RUN_MODE "sim" CACHE STRING "Run mode: npu, sim")
set(CMAKE_ASC_ARCHITECTURES "dav-9201" CACHE STRING "NPU architecture")
set(SCENARIO_NUM "1" CACHE STRING "Scenario number: 1 baseline, 2 prefetch")
if(NOT SCENARIO_NUM MATCHES "^[1-2]$")
    message(FATAL_ERROR "SCENARIO_NUM must be 1 or 2, but got ${SCENARIO_NUM}")
endif()
add_definitions(-DSCENARIO_NUM=${SCENARIO_NUM})

find_package(ASC REQUIRED)

project(prefetch_example LANGUAGES ASC CXX)

add_executable(prefetch_demo
    prefetch_add.asc
)

execute_process(
    COMMAND gcc -print-file-name=libstdc++.so
    OUTPUT_VARIABLE STDCPP_LIB_PATH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
get_filename_component(STDCPP_LIB_PATH "${STDCPP_LIB_PATH}" ABSOLUTE)
message(STATUS "Use system libstdc++: ${STDCPP_LIB_PATH}")

target_link_libraries(prefetch_demo PRIVATE
    tiling_api
    register
    platform
    m
    dl
    ${STDCPP_LIB_PATH}
)

target_compile_options(prefetch_demo PRIVATE
    $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=${CMAKE_ASC_ARCHITECTURES}>
)
