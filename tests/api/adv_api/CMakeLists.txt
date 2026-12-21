# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
project(ascendc_adv_api_tests)
cmake_minimum_required(VERSION 3.16.0)
set(CMAKE_CXX_STANDARD 17)

set(ASCENDC_ADV_API_INCLUDE ${ASCENDC_DIR}/include/adv_api)
set(ASCENDC_ADV_API_IMPL ${ASCENDC_DIR}/impl/adv_api)
set(ASCENDC_UTILS_INCLUDE ${ASCENDC_DIR}/include/utils)

set(PRODUCT_TYPE_LIST_INIT ascend610 ascend310p ascend910B1_AIC ascend910B1_AIV ascend950pr_9599_AIC ascend950pr_9599_AIV ascend310B1 ${KIRIN_PRODUCT_TYPE_LIST})
set(PRODUCT_TYPE_LIST ${PRODUCT_TYPE_LIST_INIT} CACHE STRING "Supported product types")
set(TILING_PRODUCT_TYPE_LIST ${PRODUCT_TYPE_LIST})
# The shared tiling cases assert server-side matmul parameters and are not valid for Kirin platforms.
list(REMOVE_ITEM TILING_PRODUCT_TYPE_LIST ${KIRIN_PRODUCT_TYPE_LIST})
filter_unavailable_kirin_products(PRODUCT_TYPE_LIST)

set(ASCENDC_DEP_HEADER_DIR
    ${ASCEND_CANN_PACKAGE_PATH}/include
    ${ASCEND_CANN_PACKAGE_PATH}/include/base
    ${ASCEND_CANN_PACKAGE_PATH}/pkg_inc/base
    ${CMAKE_BINARY_DIR}
    ${ASCENDC_UTILS_INCLUDE}
)

set(ASCENDC_TEST_HEADER_FILES
    ../common
    matmul/utils
    ${ASCENDC_DIR}
    ${ASCENDC_DIR}/include
    ${ASCENDC_DIR}/include/adv_api
    ${ASCENDC_DIR}/include/basic_api
    ${ASCENDC_DIR}/impl
    ${ASCENDC_DIR}/impl/basic_api
)

# # ================ adv_api kernel ut ================
# KirinX90 test cases
file(GLOB ASCENDC_TEST_kirinx90_CASE_SRC_PART_FILES
    math/asin/test_operator_asin.cpp
    math/acos/test_operator_acos.cpp
    math/atan/test_operator_atan.cpp
    math/cos/test_operator_cos.cpp
    math/cosh/test_operator_cosh.cpp
    math/erf/test_operator_erf.cpp
    math/erfc/test_operator_erfc.cpp
    math/floor/test_operator_floor.cpp
    math/log/test_operator_log.cpp
    math/sign/test_operator_sign.cpp
    math/sin/test_operator_sin.cpp
    math/tan/test_operator_tan.cpp
    math/tanh/test_operator_tanh.cpp
    select/selectwithbytesmask/test_operator_selectwithbytesmask.cpp
    index/arithprogression/test_operator_arithprogression.cpp
    reduce/sum/test_operator_sum.cpp
    activation/gelu/test_operator_gelu.cpp
    activation/silu/test_operator_silu.cpp
    activation/reglu/test_operator_reglu.cpp
    activation/sigmoid/test_operator_vec_sigmoid.cpp
    filter/dropout/test_operator_dropout.cpp
    pad/broadcast/test_operator_broadcast_v200.cpp
    matmul/test_matmul_shape_info.cpp
    matmul/test_matmul_shape_info_left.cpp
    matmul/test_matmul_l0c_buffer.cpp
    normalization/rmsnorm/test_operator_rmsnorm.cpp
    math/sinh/test_operator_sinh.cpp
    sort/sort/test_operator_radix_sort.cpp
    sort/topk/test_operator_radix_topk.cpp
    transpose/confusion_transpose/test_operator_confusion_transpose.cpp
    activation/geglu/test_operator_geglu.cpp
    activation/swiglu/test_operator_swiglu.cpp
    quantization/antiquant/test_ascend_antiquant.cpp
    quantization/dequant/test_ascend_dequant.cpp
    activation/gelu/test_operator_fast_gelu.cpp
    activation/softmax/test_operator_softmax_v220.cpp
)

set(ASCENDC_TEST_kirinx90_CASE_SRC_FILES
    ${ASCENDC_TEST_kirinx90_CASE_SRC_PART_FILES}
)

# Kirin9030 test cases
file(GLOB ASCENDC_TEST_kirin9030_CASE_SRC_PART_FILES
    math/asin/test_operator_asin.cpp
    math/acos/test_operator_acos.cpp
    math/atan/test_operator_atan.cpp
    math/cos/test_operator_cos.cpp
    math/cosh/test_operator_cosh.cpp
    math/erf/test_operator_erf.cpp
    math/erfc/test_operator_erfc.cpp
    math/floor/test_operator_floor.cpp
    math/log/test_operator_log.cpp
    math/sign/test_operator_sign.cpp
    math/sin/test_operator_sin.cpp
    math/tan/test_operator_tan.cpp
    math/tanh/test_operator_tanh.cpp
    select/selectwithbytesmask/test_operator_selectwithbytesmask.cpp
    index/arithprogression/test_operator_arithprogression.cpp
    reduce/sum/test_operator_sum.cpp
    activation/reglu/test_operator_reglu.cpp
    activation/sigmoid/test_operator_vec_sigmoid.cpp
    filter/dropout/test_operator_dropout.cpp
    pad/broadcast/test_operator_broadcast_v200.cpp
    matmul/test_matmul_shape_info.cpp
    matmul/test_matmul_shape_info_left.cpp
    matmul/test_matmul_l0c_buffer.cpp
    normalization/rmsnorm/test_operator_rmsnorm.cpp
    math/sinh/test_operator_sinh.cpp
    sort/sort/test_operator_radix_sort.cpp
    sort/topk/test_operator_radix_topk.cpp
    transpose/confusion_transpose/test_operator_confusion_transpose.cpp
    activation/geglu/test_operator_geglu.cpp
    activation/swiglu/test_operator_swiglu.cpp
    quantization/antiquant/test_ascend_antiquant.cpp
    quantization/dequant/test_ascend_dequant.cpp
    activation/gelu/test_operator_fast_gelu.cpp
    activation/softmax/test_operator_softmax_v220.cpp
    activation/gelu/test_operator_gelu.cpp
    activation/silu/test_operator_silu.cpp
)

set(ASCENDC_TEST_kirin9030_CASE_SRC_FILES
    ${ASCENDC_TEST_kirin9030_CASE_SRC_PART_FILES}
)

# kirin9050 test cases
file(GLOB ASCENDC_TEST_kirin9050_CASE_SRC_PART_FILES
    math/acos/test_operator_acos.cpp
    activation/gelu/test_operator_gelu.cpp
    activation/gelu/test_operator_fast_gelu.cpp
    activation/geglu/test_operator_geglu.cpp
    activation/swiglu/test_operator_swiglu.cpp
    transpose/confusion_transpose/test_operator_confusion_transpose.cpp
)

set(ASCENDC_TEST_kirin9050_CASE_SRC_FILES
    ${ASCENDC_TEST_kirin9050_CASE_SRC_PART_FILES}
)

# kirindev0001 test cases
file(GLOB ASCENDC_TEST_kirindev0001_CASE_SRC_PART_FILES
    math/acos/test_operator_acos.cpp
    normalization/rmsnorm/test_operator_rmsnorm.cpp
)

set(ASCENDC_TEST_kirindev0001_CASE_SRC_FILES
    ${ASCENDC_TEST_kirindev0001_CASE_SRC_PART_FILES}
)

# kirindev0002 test cases
file(GLOB ASCENDC_TEST_kirindev0002_CASE_SRC_PART_FILES
    math/acos/test_operator_acos.cpp
    normalization/rmsnorm/test_operator_rmsnorm.cpp
)

set(ASCENDC_TEST_kirindev0002_CASE_SRC_FILES
    ${ASCENDC_TEST_kirindev0002_CASE_SRC_PART_FILES}
)

# kirindev0003 test cases
file(GLOB ASCENDC_TEST_kirindev0003_CASE_SRC_PART_FILES
    math/acos/test_operator_acos.cpp
    normalization/rmsnorm/test_operator_rmsnorm.cpp
)

set(ASCENDC_TEST_kirindev0003_CASE_SRC_FILES
    ${ASCENDC_TEST_kirindev0003_CASE_SRC_PART_FILES}
)

foreach(product_type ${PRODUCT_TYPE_LIST})
    if(NOT product_type IN_LIST KIRIN_PRODUCT_TYPE_LIST)
        continue() # Registered in tests/stub.
    endif()
    add_executable(ascendc_ut_adv_api_kernel_${product_type}
        ${ASCENDC_DIR}/tests/main_global.cpp
        $<$<STREQUAL:${product_type},kirinx90>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirin9030>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirin9050>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirindev0001>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirindev0002>:../common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirindev0003>:../common/k3_pvwrap.cpp>
        ${ASCENDC_TEST_${product_type}_CASE_SRC_FILES}
    )

    target_compile_definitions(ascendc_ut_adv_api_kernel_${product_type} PRIVATE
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

    target_include_directories(ascendc_ut_adv_api_kernel_${product_type} PRIVATE
        ${ASCENDC_TEST_HEADER_FILES}
        ${ASCENDC_DEP_HEADER_DIR}
    )

    target_compile_options(ascendc_ut_adv_api_kernel_${product_type} PRIVATE
        -fno-access-control
        -Werror
        -UASCENDC_DEBUG
    )

    list(FIND KIRIN_PRODUCT_TYPE_LIST ${product_type} _is_kirin)
    if(_is_kirin GREATER -1)
        target_compile_options(ascendc_ut_adv_api_kernel_${product_type} PRIVATE
            -fpermissive
            -Wno-error
        )
    endif()

    target_link_libraries(ascendc_ut_adv_api_kernel_${product_type} PRIVATE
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
        TARGET ascendc_ut_adv_api_kernel_${product_type}
        TASK_NUM 1
    )
endforeach()

# ================ adv_api tiling ut ================
file(GLOB ASCENDC_TILING_TEST_SRC_FILES
    tiling/test_hccl_tiling.cpp
    tiling/test_matmul_api_tiling.cpp
    tiling/test_broadcast_tiling.cpp
    tiling/test_tiling_v310.cpp
    tiling/test_tiling.cpp
    tiling/conv/*.cpp
    tiling/conv_backprop/*.cpp
)

file(GLOB ASCENDC_TILING_SRC_FILES
    ${ASCENDC_ADV_API_IMPL}/tiling/activation/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/filter/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/index/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/math/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/matmul/*cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/hccl/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/normalization/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/pad/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/quantization/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/reduce/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/select/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/sort/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/transpose/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/conv/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/conv_backprop/*.cpp
    ${ASCENDC_ADV_API_IMPL}/tiling/experimental/math/*.cpp
    ${ASCENDC_ADV_API_IMPL}/detail/host_log.cpp
)

# ascendc_tiling_utest
foreach(product_type ${TILING_PRODUCT_TYPE_LIST})
    add_executable(ascendc_ut_adv_api_tiling_${product_type}
        ${ASCENDC_DIR}/tests/main.cpp
        ../common/platform_stub.cpp
        ../common/ascendc_platform_stub.cpp
        ${ASCENDC_TILING_SRC_FILES}
        ${ASCENDC_TILING_TEST_SRC_FILES}
    )

    target_compile_definitions(ascendc_ut_adv_api_tiling_${product_type} PRIVATE
        UT_TEST
        $<$<STREQUAL:${product_type},ascend310p>:__NPU_ARCH__=2002>
        $<$<STREQUAL:${product_type},ascend610>:__NPU_ARCH__=2002>
        $<$<STREQUAL:${product_type},ascend910B1_AIC>:__NPU_ARCH__=2201>
        $<$<STREQUAL:${product_type},ascend910B1_AIV>:__NPU_ARCH__=2201>
        $<$<STREQUAL:${product_type},ascend950pr_9599_AIC>:__NPU_ARCH__=3510>
        $<$<STREQUAL:${product_type},ascend950pr_9599_AIV>:__NPU_ARCH__=3510>
        $<$<STREQUAL:${product_type},ascend310B1>:__NPU_ARCH__=3002>
  	    $<$<STREQUAL:${product_type},kirinx90>:__NPU_ARCH__=3003>
  	    $<$<STREQUAL:${product_type},kirin9030>:__NPU_ARCH__=3113>
  	    $<$<STREQUAL:${product_type},kirin9050>:__NPU_ARCH__=5101>
  	    $<$<STREQUAL:${product_type},kirindev0001>:__NPU_ARCH__=5161>
  	    $<$<STREQUAL:${product_type},kirindev0002>:__NPU_ARCH__=5165>
  	    $<$<STREQUAL:${product_type},kirindev0003>:__NPU_ARCH__=5163>
    )

    target_include_directories(ascendc_ut_adv_api_tiling_${product_type} PRIVATE
        ../common/
        ${ASCENDC_TEST_HEADER_FILES}
        ${ASCENDC_DEP_HEADER_DIR}
        ${ASCENDC_TEST_${product_type}_HEADER_FILES}
        ${ASCENDC_ADV_API_IMPL}/detail/hccl/cc/src/ops/op_common/external_alg
        ${ASCENDC_ADV_API_INCLUDE}/
        ${ASCENDC_ADV_API_INCLUDE}/activation/
        ${ASCENDC_ADV_API_INCLUDE}/filter/
        ${ASCENDC_ADV_API_INCLUDE}/index/
        ${ASCENDC_ADV_API_INCLUDE}/math/
        ${ASCENDC_ADV_API_INCLUDE}/matmul/
        ${ASCENDC_ADV_API_INCLUDE}/normalization/
        ${ASCENDC_ADV_API_INCLUDE}/pad/
        ${ASCENDC_ADV_API_INCLUDE}/quantization/
        ${ASCENDC_ADV_API_INCLUDE}/reduce/
        ${ASCENDC_ADV_API_INCLUDE}/select/
        ${ASCENDC_ADV_API_INCLUDE}/sort/
        ${ASCENDC_ADV_API_INCLUDE}/transpose/
        ${ASCENDC_ADV_API_INCLUDE}/conv/
        ${ASCENDC_ADV_API_INCLUDE}/conv_backprop/
        ${ASCENDC_ADV_API_INCLUDE}/conv/conv3d/
    )
    target_link_directories(ascendc_ut_adv_api_tiling_${product_type} PRIVATE
        ${ASCEND_CANN_PACKAGE_PATH}/lib64
    )

    target_link_libraries(ascendc_ut_adv_api_tiling_${product_type} PRIVATE
        $<BUILD_INTERFACE:intf_llt_pub_basic>
        kernel_tiling
        register
        platform
        graph
        graph_base
        unified_dlog
        ascend_protobuf
        error_manager
        mmpa
        c_sec
        dl
    )

    run_llt_test(
        TARGET ascendc_ut_adv_api_tiling_${product_type}
        TASK_NUM 1
    )
endforeach()

add_subdirectory(hccl/cc)
add_subdirectory(hccl/ccu)

add_subdirectory(api_host_check)
