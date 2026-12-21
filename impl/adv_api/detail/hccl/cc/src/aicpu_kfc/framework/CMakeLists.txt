# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
set(HCCL_PACKET_FLAG 1)

if(BUILD_OPEN_PROJECT)
    message(STATUS "open TOP_DIR = ${TOP_DIR}")
    set(HCCL_BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../)
    set(HCCL_OPEN_CODE_BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../)
    set(HCCL_THIRD_PARTY_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../../../)
else()
    message(STATUS "close TOP_DIR = ${TOP_DIR}")
    set(HCCL_BASE_DIR ${TOP_DIR}/hcomm/src/)
    set(HCCL_OPEN_CODE_BASE_DIR ${TOP_DIR}/hcomm/src/)
    set(HCCL_THIRD_PARTY_DIR ${TOP_DIR})
    set(INSTALL_CCL_KERNEL_JSON_DIR ${INSTALL_LIBRARY_DIR})
    set(INSTALL_DPU_KERNEL_JSON_DIR ${INSTALL_LIBRARY_DIR})
endif()

message(STATUS "HCCL_OPEN_CODE_BASE_DIR = ${HCCL_OPEN_CODE_BASE_DIR}")
message(STATUS "HCCL_BASE_DIR = ${HCCL_BASE_DIR}")
message(STATUS "framework KERNEL_MODE=${KERNEL_MODE}")
message(STATUS "framework BUILD_OPEN_PROJECT=${BUILD_OPEN_PROJECT}")

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT BUILD_OPEN_PROJECT OR (BUILD_OPEN_PROJECT AND KERNEL_MODE))
    add_library(asc_ccl_kernel INTERFACE)

    target_compile_options(asc_ccl_kernel INTERFACE
        -Wfloat-equal
        -Wall
        -fno-common
        -fstack-protector-strong
        -fno-strict-aliasing
        -pipe
        -O3
        -std=c++14
    )

    target_link_options(asc_ccl_kernel INTERFACE
        -Wl,-z,relro
        -Wl,-z,now
        -Wl,-z,noexecstack
        -s
    )

    target_compile_definitions(asc_ccl_kernel INTERFACE
        HCCD
        CCL_KERNEL_AICPU
    )

    if(BUILD_OPEN_PROJECT AND KERNEL_MODE)
        target_compile_definitions(asc_ccl_kernel INTERFACE
            OPEN_BUILD_PROJECT
            -D_GLIBCXX_USE_CXX11_ABI=1
        )
    endif()

    set(MC2_SERVER_CCL_INCLUDE_LIST
        ${HCCL_LOCAL_HEADER_DIRS}
        ${HCCL_HCOMM_HEADER_DIR}
        ${HCCL_HCOMM_HEADER_DIR}/hccl
        ${HCCL_HCOMM_HEADER_DIR}/pkg_inc
        ${HCCL_HCOMM_HEADER_DIR}/pkg_inc/hccl
        ${HCCL_HCOMM_HEADER_DIR}/pkg_inc/hcomm/ccu
        ${HCCL_HCOMM_HEADER_DIR}/externel_depends/tsch
        ${HCCL_BASE_DIR}/pub_inc
        ${HCCL_BASE_DIR}/pub_inc/aicpu
        ${HCCL_CC_DIR}/src/common
        ${HCCL_BASE_DIR}/common/debug/config
        ${HCCL_BASE_DIR}/framework
        ${HCCL_BASE_DIR}/framework/communicator/impl
        ${HCCL_BASE_DIR}/framework/device
        ${HCCL_BASE_DIR}/framework/device/aicpu_kfc
        ${HCCL_BASE_DIR}/framework/device/common
        ${HCCL_BASE_DIR}/framework/device/inc
        ${ASCEND_CANN_PACKAGE_PATH}/${HCCL_HOST_ARCH_PREFIX}/pkg_inc/base
        ${ASCEND_CANN_PACKAGE_PATH}/${HCCL_HOST_ARCH_PREFIX}/pkg_inc/runtime
        ${ASCEND_CANN_PACKAGE_PATH}/${HCCL_HOST_ARCH_PREFIX}/pkg_inc/profiling
        ${THIRD_PARTY_NLOHMANN_PATH}
    )

    list(REMOVE_DUPLICATES MC2_SERVER_CCL_INCLUDE_LIST)

    target_include_directories(asc_ccl_kernel INTERFACE
        ${MC2_SERVER_CCL_INCLUDE_LIST}
    )

    if(TARGET json)
        target_link_libraries(asc_ccl_kernel INTERFACE json)
        add_dependencies(asc_ccl_kernel json)
    endif()

    set(MC2_SERVER_CCL_OBJECT_ALLOWLIST
        mc2_server_aicpu_kfc_common
    )

    function(add_mc2_server_ccl_object target_name)
        if("${target_name}" IN_LIST MC2_SERVER_CCL_OBJECT_ALLOWLIST)
            add_mc2_server_object(${target_name} ${ARGN})
        else()
            add_mc2_server_detached_object(${target_name} ${ARGN})
        endif()
    endfunction()

    configure_mc2_server_minimal_target()
    add_subdirectory(device/aicpu_kfc)
endif()
