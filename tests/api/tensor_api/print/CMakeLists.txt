# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

add_intrinsic_llt(ascendc_ut_tensor_api_print 3510 __DAV_VEC__ ${CMAKE_CURRENT_LIST_DIR}/test_tensor_api_print.cpp)
add_intrinsic_llt(ascendc_ut_tensor_api_print_cube 3510 __DAV_CUBE__ ${CMAKE_CURRENT_LIST_DIR}/test_tensor_api_print_cube.cpp)
foreach(target_name IN ITEMS ascendc_ut_tensor_api_print ascendc_ut_tensor_api_print_cube)
    target_compile_definitions(${target_name} PRIVATE ASC_LLT_TENSOR ASCENDC_OOM=1 ASCENDC_DUMP=1)
    target_include_directories(${target_name} BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/stub)
endforeach()
