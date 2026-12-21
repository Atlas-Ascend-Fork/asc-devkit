# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
# common test cases
file(GLOB ASCENDC_TEST_COMMON_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/*.cpp
)

# Enable the device sender only in the payload reservation tests.
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/ascendc_case_ascend950pr_9599_aic/test_dump_tensor.cpp
    PROPERTIES COMPILE_OPTIONS "-UASCENDC_DUMP;-DASCENDC_DUMP=1"
)

# ascend910 test cases
file(GLOB ASCENDC_TEST_ascend910_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend910/*.cpp
)

# ascend610 test cases
file(GLOB ASCENDC_TEST_ascend610_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend610/*.cpp
)

# ascend310p test cases
file(GLOB ASCENDC_TEST_ascend310p_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend310p/*.cpp
)

# ascend910B1 aiv test cases
file(GLOB ASCENDC_TEST_ascend910B1_AIV_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_data_copy_slice.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_disabled_mode_sys_constants.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_sys_constants.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_tscm_data.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend910b1/ascendc_case_ascend910b1_aiv/*.cpp
)

# ascend910B1 aiv mstx test cases
file(GLOB ASCENDC_TEST_ascend910B1_AIV_MSTX_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend910b1/ascendc_case_ascend910b1_aiv_mstx/test_operator_vec_mstx.cpp
)

# ascend910B1 aic test cases
file(GLOB ASCENDC_TEST_ascend910B1_AIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend910b1/ascendc_case_ascend910b1_aic/*.cpp
)

# ascend310B1 test cases
file(GLOB ASCENDC_TEST_ascend310B1_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_pop_stack_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend310b1/*.cpp
)

# ascend610Lite test cases
file(GLOB ASCENDC_TEST_ascend610Lite_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_pop_stack_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend610lite/*.cpp
)

# ascend950pr_9599 basic test cases
file(GLOB ASCENDC_TEST_ascend950pr_9599_AIV_BASIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_disabled_mode_sys_constants.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_sys_constants.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_pop_stack_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_type_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/test_pipe_framework.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/ascendc_case_ascend950pr_9599_aiv_basic/*.cpp
)

set(ASCENDC_TEST_ascend950pr_9599_AIV_BASIC_PRINTF_CASE_FILE
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/ascendc_case_ascend950pr_9599_aiv_basic/test_operator_printf.cpp
)
# Keep target-level ASCENDC_DUMP=0; enable it only for this source file.
set_source_files_properties(${ASCENDC_TEST_ascend950pr_9599_AIV_BASIC_PRINTF_CASE_FILE} PROPERTIES
    COMPILE_OPTIONS "-UASCENDC_DUMP;-DASCENDC_DUMP=1"
)

# ascend950pr_9599 framework test cases
file(GLOB ASCENDC_TEST_ascend950pr_9599_AIV_FRAMEWORK_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_pop_stack_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_type_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/test_pipe_framework.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/ascendc_case_ascend950pr_9599_aiv_framework/*.cpp
)

# ascend950pr_9599 aic test cases
file(GLOB ASCENDC_TEST_ascend950pr_9599_AIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_type_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/test_pipe_framework.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend950pr_9599/ascendc_case_ascend950pr_9599_aic/*.cpp
)

# mc62cm12aa basic test cases
file(GLOB ASCENDC_TEST_mc62cm12aa_BASIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_pop_stack_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_type_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_mc62cm12aa/ascendc_case_mc62cm12aa_basic/*.cpp
)

# mc62cm12aa framework test cases
file(GLOB ASCENDC_TEST_mc62cm12aa_FRAMEWORK_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_pop_stack_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_type_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_mc62cm12aa/ascendc_case_mc62cm12aa_framework/*.cpp
)

# mc62cm12aa aic test cases
file(GLOB ASCENDC_TEST_mc62cm12aa_AIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_kernel_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_common/test_type_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ascendc_case_mc62cm12aa/ascendc_case_mc62cm12aa_aic/*.cpp
)

foreach(core AIC AIV_BASIC AIV_FRAMEWORK)
    string(TOLOWER "${core}" suffix)
    file(GLOB ASCENDC_TEST_ascend960dt_968b7_${core}_CASE_SRC_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_LIST_DIR}/ascendc_case_ascend960dt_968b7/ascendc_case_ascend960dt_968b7_${suffix}/*.cpp")
endforeach()
