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

find_package(ASC REQUIRED)

project(engram_gate LANGUAGES ASC CXX)

if(NOT CMAKE_ASC_ARCHITECTURES STREQUAL "dav-3510")
    message(FATAL_ERROR "This sample only supports CMAKE_ASC_ARCHITECTURES=dav-3510")
endif()

if(NOT CMAKE_ASC_RUN_MODE MATCHES "^(npu|sim)$")
    message(FATAL_ERROR "CMAKE_ASC_RUN_MODE must be npu or sim, but got ${CMAKE_ASC_RUN_MODE}")
endif()

set(SAMPLE_PROFILES "" CACHE STRING "Semicolon separated profile selection; empty means all")

function(add_sample_executable profile source)
    if(SAMPLE_PROFILES AND NOT "${profile}" IN_LIST SAMPLE_PROFILES)
        return()
    endif()
    add_executable(${profile} ${source})
    target_include_directories(${profile} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(${profile} PRIVATE
        $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=${CMAKE_ASC_ARCHITECTURES}>
        $<$<COMPILE_LANGUAGE:ASC>:-O2>
    )
endfunction()

add_sample_executable(b56_maskFalse kernels/b56_maskFalse.asc)
add_sample_executable(b56_maskTrue kernels/b56_maskTrue.asc)
add_sample_executable(b64_maskFalse kernels/b64_maskFalse.asc)
add_sample_executable(b64_maskTrue kernels/b64_maskTrue.asc)
