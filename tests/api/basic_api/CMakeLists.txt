# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
project(ascendc_basic_api_tests)
cmake_minimum_required(VERSION 3.16.0)
set(CMAKE_CXX_STANDARD 17)

add_subdirectory(ascendc_header_checker)

add_subdirectory(ascendc_host_header_checker)

set(BASIC_UT_PRODUCT_TYPE_LIST_INIT
    ascend910
    ascend610Lite
    mc62cm12aa_AIC
    mc62cm12aa_BASIC
    mc62cm12aa_FRAMEWORK
    ascend610
    ascend310p
    ascend910B1_AIC
    ascend910B1_AIV
    ascend910B1_AIV_MSTX
    ascend310B1
    ascend950pr_9599_AIC
    ascend950pr_9599_AIV_BASIC
    ascend950pr_9599_AIV_FRAMEWORK
    ascend960dt_968b7_AIC
    ascend960dt_968b7_AIV_BASIC
    ascend960dt_968b7_AIV_FRAMEWORK
    ${KIRIN_PRODUCT_TYPE_LIST}
)
set(BASIC_UT_PRODUCT_TYPE_LIST ${BASIC_UT_PRODUCT_TYPE_LIST_INIT} CACHE STRING "Supported product types")
# Upgrade only the exact previous default left by an incremental build.
set(previous_basic_default ${BASIC_UT_PRODUCT_TYPE_LIST_INIT})
list(REMOVE_ITEM previous_basic_default ascend610Lite mc62cm12aa_AIC mc62cm12aa_BASIC mc62cm12aa_FRAMEWORK)
set(previous_stub_default ${BASIC_UT_PRODUCT_TYPE_LIST_INIT})
set(previous_basic_default_without_960 ${previous_basic_default})
list(FILTER previous_stub_default EXCLUDE REGEX "^ascend960dt_968b7_")
list(FILTER previous_basic_default_without_960 EXCLUDE REGEX "^ascend960dt_968b7_")
if(BASIC_UT_PRODUCT_TYPE_LIST STREQUAL previous_basic_default OR
   BASIC_UT_PRODUCT_TYPE_LIST STREQUAL previous_stub_default OR
   BASIC_UT_PRODUCT_TYPE_LIST STREQUAL previous_basic_default_without_960)
    set(BASIC_UT_PRODUCT_TYPE_LIST ${BASIC_UT_PRODUCT_TYPE_LIST_INIT} CACHE STRING "Supported product types" FORCE)
endif()
filter_unavailable_kirin_products(BASIC_UT_PRODUCT_TYPE_LIST)

set(ASCENDC_TEST_HEADER_FILES
    common
    ../common
    ${ASCENDC_DIR}
    ${ASCENDC_DIR}/include
    ${ASCENDC_DIR}/include/basic_api
    ${ASCENDC_DIR}/include/utils
    ${ASCENDC_DIR}/impl
    ${ASCENDC_DIR}/impl/basic_api
)

# common ut src files
file(GLOB ASCENDC_TEST_COMMON_SRC_FILES
    ../common/common.cpp
    ../common/alog_stub.cpp
    ../common/dlog_stub.cpp
)

# kirinx90 test cases
file(GLOB ASCENDC_TEST_kirinx90_CASE_SRC_FILES
    ascendc_case_kirinx90/*.cpp
    test_kirin_tensor.cpp
)

# kirin9030 test cases
file(GLOB ASCENDC_TEST_kirin9030_CASE_SRC_FILES
    ascendc_case_kirin9030/*.cpp
    test_kirin_tensor.cpp
)

# kirin9050 test cases
file(GLOB ASCENDC_TEST_kirin9050_CASE_SRC_FILES
    ascendc_case_kirin9050/*.cpp
)

# kirindev0001 test cases
file(GLOB ASCENDC_TEST_kirindev0001_CASE_SRC_FILES
    ascendc_case_kirindev0001/*.cpp
)

# kirindev0002 test cases
file(GLOB ASCENDC_TEST_kirindev0002_CASE_SRC_FILES
    ascendc_case_kirindev0002/*.cpp
)

# kirindev0003 test cases
file(GLOB ASCENDC_TEST_kirindev0003_CASE_SRC_FILES
    ascendc_case_kirindev0003/*.cpp
)

foreach(product_type ${BASIC_UT_PRODUCT_TYPE_LIST})
    if(NOT product_type IN_LIST KIRIN_PRODUCT_TYPE_LIST)
        continue()
    endif()
    add_executable(ascendc_ut_basic_api_${product_type}
        ${ASCENDC_DIR}/tests/main_global.cpp
        ${ASCENDC_TEST_COMMON_SRC_FILES}
        $<$<STREQUAL:${product_type},kirinx90>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirin9030>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirin9050>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirindev0001>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirindev0002>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirindev0003>:../common/k3_pvwrap.cpp>
        ${ASCENDC_TEST_${product_type}_CASE_SRC_FILES}
    )

    target_compile_definitions(ascendc_ut_basic_api_${product_type} PRIVATE
        UT_TEST
        ASCENDC_OOM=1
        ASCENDC_DUMP=0
        $<$<STREQUAL:${product_type},kirinx90>:__NPU_ARCH__=3003;__DAV_L300__;__DAV_L300_VEC__;__DAV_L300_VEC__>
        $<$<STREQUAL:${product_type},kirin9030>:__NPU_ARCH__=3113;__DAV_L311__;__DAV_L311_VEC__;__DAV_L311_VEC__>
        $<$<STREQUAL:${product_type},kirin9050>:__NPU_ARCH__=5101>
        $<$<STREQUAL:${product_type},kirindev0001>:__NPU_ARCH__=5161>
        $<$<STREQUAL:${product_type},kirindev0002>:__NPU_ARCH__=5165>
        $<$<STREQUAL:${product_type},kirindev0003>:__NPU_ARCH__=5163>
        __disable_kernel_type_autoinfer__=
        __callee__=
    )

    target_include_directories(ascendc_ut_basic_api_${product_type} PRIVATE
        ${ASCENDC_TEST_HEADER_FILES}
        ${ASCEND_CANN_PACKAGE_PATH}/include/base/
        ${ASCEND_CANN_PACKAGE_PATH}/include/metadef/
    )

    target_compile_options(ascendc_ut_basic_api_${product_type} PRIVATE
        -fno-access-control
        -Werror
        -UASCENDC_DEBUG
    )

    list(FIND KIRIN_PRODUCT_TYPE_LIST ${product_type} _is_kirin)
    if(_is_kirin GREATER -1)
        target_compile_options(ascendc_ut_basic_api_${product_type} PRIVATE
            -fpermissive
            -Wno-error
        )
    endif()

    target_link_libraries(ascendc_ut_basic_api_${product_type} PRIVATE
        $<BUILD_INTERFACE:intf_llt_pub_basic>
        kernel_tiling
        $<$<STREQUAL:${product_type},kirinx90>:tikicpulib::kirinx90>
        $<$<STREQUAL:${product_type},kirin9030>:tikicpulib::kirin9030>
        $<$<STREQUAL:${product_type},kirin9050>:tikicpulib::kirin9050>
        $<$<STREQUAL:${product_type},kirindev0001>:tikicpulib::kirindev0001>
        $<$<STREQUAL:${product_type},kirindev0002>:tikicpulib::kirindev0002>
        $<$<STREQUAL:${product_type},kirindev0003>:tikicpulib::kirindev0003>
        -Wl,--no-as-needed
        error_manager
        mmpa
        c_sec
        -Wl,--as-needed
    )

    run_llt_test(
        TARGET ascendc_ut_basic_api_${product_type}
        TASK_NUM 1
    )
endforeach()
