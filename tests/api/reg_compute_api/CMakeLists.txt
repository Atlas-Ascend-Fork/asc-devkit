# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
project(ascendc_reg_compute_tests)
cmake_minimum_required(VERSION 3.16.0)
set(CMAKE_CXX_STANDARD 17)


add_subdirectory(ascendc_reg_header_checker)

set(previous_micro_default ascend950pr_9599 mc62cm12aa ${KIRIN_PRODUCT_TYPE_LIST})
set(MICRO_PRODUCT_TYPE_LIST_INIT ascend960dt_968b7 ${previous_micro_default})
set(MICRO_PRODUCT_TYPE_LIST ${MICRO_PRODUCT_TYPE_LIST_INIT} CACHE STRING "Supported product types")
if(MICRO_PRODUCT_TYPE_LIST STREQUAL previous_micro_default)
    set(MICRO_PRODUCT_TYPE_LIST ${MICRO_PRODUCT_TYPE_LIST_INIT} CACHE STRING "Supported product types" FORCE)
endif()
filter_unavailable_kirin_products(MICRO_PRODUCT_TYPE_LIST)

set(ASCENDC_TEST_HEADER_FILES
    ../common
    ${ASCENDC_DIR}
    ${ASCENDC_DIR}/include
    ${ASCENDC_DIR}/include/basic_api
    ${ASCENDC_DIR}/include/basic_api/reg_compute
    ${ASCENDC_DIR}/include/utils
    ${ASCENDC_DIR}/impl
    ${ASCENDC_DIR}/impl/basic_api
    ${ASCENDC_DIR}/impl/basic_api/reg_compute
)

# # ================ reg_compute_api kernel ut ================
# kirinx90 reg_compute test cases
file(GLOB ASCENDC_TEST_kirinx90_MICRO_CASE_SRC_FILES
    ascendc_case_kirinx90_reg_compute/*.cpp
    test_kirin_mask.cpp
)

# kirin9030 reg_compute test cases
file(GLOB ASCENDC_TEST_kirin9030_MICRO_CASE_SRC_FILES
    ascendc_case_kirin9030_reg_compute/*.cpp
    test_kirin_mask.cpp
)

# kirin9050 reg_compute test cases
file(GLOB ASCENDC_TEST_kirin9050_MICRO_CASE_SRC_FILES
    ascendc_case_kirin9050_reg_compute/*.cpp
)

# kirindev0001 reg_compute test cases
file(GLOB ASCENDC_TEST_kirindev0001_MICRO_CASE_SRC_FILES
    ascendc_case_kirindev0001_reg_compute/*.cpp
)

# kirindev0002 reg_compute test cases
file(GLOB ASCENDC_TEST_kirindev0002_MICRO_CASE_SRC_FILES
    ascendc_case_kirindev0002_reg_compute/*.cpp
)

# kirindev0003 reg_compute test cases
file(GLOB ASCENDC_TEST_kirindev0003_MICRO_CASE_SRC_FILES
    ascendc_case_kirindev0003_reg_compute/*.cpp
)

foreach(product_type ${MICRO_PRODUCT_TYPE_LIST})
    if(NOT product_type IN_LIST KIRIN_PRODUCT_TYPE_LIST)
        continue() # Built with the repository runtime in tests/stub.
    endif()
    add_executable(ascendc_ut_reg_compute_${product_type}
        ${ASCENDC_DIR}/tests/main_global.cpp
        ../common/k3_pvwrap.cpp
        ${ASCENDC_TEST_${product_type}_MICRO_CASE_SRC_FILES}
    )

    target_compile_definitions(ascendc_ut_reg_compute_${product_type} PRIVATE
        UT_TEST
        ASCENDC_OOM=1
        ASCENDC_DUMP=0
        $<$<STREQUAL:${product_type},kirinx90>:__NPU_ARCH__=3003;__DAV_L300__;__DAV_L300_VEC__;__DAV_L300_VEC__>
        $<$<STREQUAL:${product_type},kirin9030>:__NPU_ARCH__=3113;__DAV_L311__;__DAV_L311_VEC__;__DAV_L311_VEC__>
        $<$<STREQUAL:${product_type},kirin9050>:__NPU_ARCH__=5101>
        $<$<STREQUAL:${product_type},kirindev0001>:__NPU_ARCH__=5161>
        $<$<STREQUAL:${product_type},kirindev0002>:__NPU_ARCH__=5165>
        $<$<STREQUAL:${product_type},kirindev0003>:__NPU_ARCH__=5163>
        __callee__=
    )

    target_include_directories(ascendc_ut_reg_compute_${product_type} PRIVATE
        ${ASCENDC_TEST_HEADER_FILES}
        ${ASCEND_CANN_PACKAGE_PATH}/include/base/
        ${ASCEND_CANN_PACKAGE_PATH}/include/metadef/
    )

    target_compile_options(ascendc_ut_reg_compute_${product_type} PRIVATE
        -fno-access-control
        -UASCENDC_DEBUG
    )

    list(FIND KIRIN_PRODUCT_TYPE_LIST ${product_type} _is_kirin)
    if(_is_kirin GREATER -1)
        target_compile_options(ascendc_ut_reg_compute_${product_type} PRIVATE
            -fpermissive
            -Wno-error
        )
    endif()

    target_link_libraries(ascendc_ut_reg_compute_${product_type} PRIVATE
        $<BUILD_INTERFACE:intf_llt_pub_basic>
        $<$<STREQUAL:${product_type},kirinx90>:tikicpulib::kirinx90>
        $<$<STREQUAL:${product_type},kirin9030>:tikicpulib::kirin9030>
        $<$<STREQUAL:${product_type},kirin9050>:tikicpulib::kirin9050>
        $<$<STREQUAL:${product_type},kirindev0001>:tikicpulib::kirindev0001>
        $<$<STREQUAL:${product_type},kirindev0002>:tikicpulib::kirindev0002>
        $<$<STREQUAL:${product_type},kirindev0003>:tikicpulib::kirindev0003>
        kernel_tiling
        -Wl,--no-as-needed
        error_manager
        mmpa
        c_sec
        -Wl,--as-needed
    )

    run_llt_test(
        TARGET ascendc_ut_reg_compute_${product_type}
        TASK_NUM 1
    )
endforeach()
