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

set(CMAKE_ASC_RUN_MODE "npu" CACHE STRING "Run mode: npu, sim")
set(CMAKE_ASC_ARCHITECTURES "dav-3510" CACHE STRING "NPU architecture: dav-3510")
set(SCENARIO_NUM "7" CACHE STRING "Tutorial optimization scenario: 0 to 7")

if(NOT CMAKE_ASC_RUN_MODE STREQUAL "npu" AND NOT CMAKE_ASC_RUN_MODE STREQUAL "sim")
    message(FATAL_ERROR "CMAKE_ASC_RUN_MODE must be 'npu' or 'sim', got: '${CMAKE_ASC_RUN_MODE}'")
endif()

if(NOT CMAKE_ASC_ARCHITECTURES STREQUAL "dav-3510")
    message(FATAL_ERROR "01_matmul_mxfp4_high_performance_tutorial only supports CMAKE_ASC_ARCHITECTURES=dav-3510")
endif()

if(NOT SCENARIO_NUM MATCHES "^[0-7]$")
    message(FATAL_ERROR "SCENARIO_NUM must be an integer in [0, 7], got: '${SCENARIO_NUM}'")
endif()

find_package(ASC REQUIRED)

project(matmul_mxfp4_high_performance_tutorial LANGUAGES ASC CXX)

add_executable(demo
    mmad_mx.asc
    steps/mx_matmul_common.h
    steps/scenario0_baseline.h
    steps/scenario1_double_buffer.h
    steps/scenario2_swat_schedule.h
    steps/scenario3_tail_balance.h
    steps/scenario4_unit_flag.h
    steps/scenario5_half_l1.h
    steps/scenario6_scale_coalesce.h
    steps/scenario7_fullload.h
)

target_compile_definitions(demo PRIVATE
    NPU_ARCH_DAV_3510
    MX_SCENARIO_NUM=${SCENARIO_NUM}
)

target_link_libraries(demo PRIVATE
    tiling_api
    register
    platform
    ${CMAKE_DL_LIBS}
)

target_compile_options(demo PRIVATE
    $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=${CMAKE_ASC_ARCHITECTURES}>
)

message(STATUS "Tutorial scenario: ${SCENARIO_NUM}")
