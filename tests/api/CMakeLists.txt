# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
project(ascendc_api_tests)
cmake_minimum_required(VERSION 3.16.0)

option(ASC_LLT_EXCLUDE_KIRIN "Exclude legacy Kirin simulator targets" OFF)
set(KIRIN_PRODUCT_TYPE_LIST kirinx90 kirin9030 kirin9050 kirindev0001 kirindev0002 kirindev0003)

# Full and explicitly requested Kirin runs keep the original simulator
# requirement. During CI discovery the candidates are not the final selection.
if(NOT ASC_LLT_EXCLUDE_KIRIN)
    if(TEST_MOD STREQUAL "all" OR (TEST_MOD MATCHES "_kirin" AND NOT DEFINED ENV{ASC_LLT_SELECT}))
        find_package(tikicpulib REQUIRED)
    else()
        find_package(tikicpulib QUIET)
    endif()
endif()

function(filter_unavailable_kirin_products products)
    set(enabled ${${products}})
    if(ASC_LLT_EXCLUDE_KIRIN)
        list(REMOVE_ITEM enabled ${KIRIN_PRODUCT_TYPE_LIST})
        set(${products} "${enabled}" PARENT_SCOPE)
        return()
    endif()
    foreach(product IN LISTS KIRIN_PRODUCT_TYPE_LIST)
        if(NOT product IN_LIST enabled)
            continue()
        endif()
        if(TARGET tikicpulib::${product})
            get_target_property(links tikicpulib::${product} INTERFACE_LINK_LIBRARIES)
            if(NOT "tikicpulib_${product}" IN_LIST links OR TARGET tikicpulib_${product})
                continue()
            endif()
        endif()
        message(WARNING "${product} is unavailable for ${products}, missing CPU simulation target")
        list(REMOVE_ITEM enabled ${product})
    endforeach()
    set(${products} "${enabled}" PARENT_SCOPE)
endfunction()

add_subdirectory(adv_api)
add_subdirectory(aicpu_api)
add_subdirectory(basic_api)
add_subdirectory(c_api)
add_subdirectory(tensor_api)
add_subdirectory(reg_compute_api)
add_subdirectory(simt_api)
add_subdirectory(utils)
