# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

set(ASCENDC_UT_RUNTIME_VALIDATION_NPU_ARCH_3510_AIC_CASE_SRC
    test_tensor_api_cube_runtime_validation.cpp
    test_tensor_api_cube_in_additional.cpp
    test_tensor_api_cube_in_operand_layout.cpp
    test_tensor_api_cube_out_additional.cpp
)

set(ASCENDC_UT_RUNTIME_VALIDATION_NPU_ARCH_3510_AIV_CASE_SRC
    test_tensor_api_runtime_validation.cpp
    test_tensor_api_data_structure_additional.cpp
    test_tensor_api_data_structure_matrix.cpp
    test_tensor_api_data_structure_strict.cpp
    test_tensor_api_vector_copy_abnormal.cpp
)

set(ASCENDC_UT_RUNTIME_VALIDATION_PRODUCT_TYPE_LIST
    NPU_ARCH_3510_AIC
    NPU_ARCH_3510_AIV
)

foreach(product_type ${ASCENDC_UT_RUNTIME_VALIDATION_PRODUCT_TYPE_LIST})
    set(target_name ascendc_ut_tensor_api_runtime_validation_${product_type})
    set(sources ${ASCENDC_UT_RUNTIME_VALIDATION_${product_type}_CASE_SRC})
    list(TRANSFORM sources PREPEND "${CMAKE_CURRENT_LIST_DIR}/")
    if(product_type MATCHES "AIC$")
        set(core __DAV_CUBE__)
    else()
        set(core __DAV_VEC__)
    endif()
    add_intrinsic_llt(${target_name} 3510 ${core} ${sources})
    target_compile_definitions(${target_name} PRIVATE ASC_LLT_TENSOR ASCENDC_DEBUG=1 ASCENDC_OOM=1 ASCENDC_DUMP=0)
    target_include_directories(${target_name} BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/stub ${CMAKE_CURRENT_LIST_DIR})
endforeach()
