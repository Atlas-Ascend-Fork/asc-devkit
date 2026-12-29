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
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(ascendc_local_llt LANGUAGES CXX)
    enable_testing()
    find_package(GTest REQUIRED)
    if(TARGET GTest::gtest)
        set(llt_gtest_target GTest::gtest)
    else()
        # CMake 3.16-3.19 FindGTest exports only the legacy target name.
        set(llt_gtest_target GTest::GTest)
    endif()
    if(NOT MOCKCPP_INCLUDE_DIR)
        find_path(MOCKCPP_INCLUDE_DIR mockcpp/mockcpp.hpp)
    endif()
    if(NOT MOCKCPP_LIBRARY)
        find_library(MOCKCPP_LIBRARY mockcpp)
    endif()
    if(MOCKCPP_INCLUDE_DIR AND MOCKCPP_LIBRARY)
        add_library(mockcpp_static STATIC IMPORTED)
        set_target_properties(mockcpp_static PROPERTIES IMPORTED_LOCATION "${MOCKCPP_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${MOCKCPP_INCLUDE_DIR}")
    else()
        message(WARNING "MockCPP unavailable. C API and Tensor LLTs will not be built.")
    endif()
endif()

set(chip_registry "${CMAKE_CURRENT_SOURCE_DIR}/../llt_chip_tasks.tsv")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${chip_registry}")
file(STRINGS "${chip_registry}" chip_tasks REGEX "^[0-9]")
foreach(row IN LISTS chip_tasks)
    string(REGEX MATCH "^([0-9]+)[ \t]+([^ \t]+)" entry "${row}")
    if(NOT entry OR DEFINED registered_arch_${CMAKE_MATCH_2})
        message(FATAL_ERROR "Invalid or duplicate LLT chip task: ${row}")
    endif()
    set(registered_arch_${CMAKE_MATCH_2} "${CMAKE_MATCH_1}")
endforeach()

function(add_local_llt target arch)
    # A C API child inherits the pipeline registration of its parent.
    string(REGEX REPLACE "__part_[a-z0-9_]+$" "" parent "${target}")
    if(NOT "${registered_arch_${parent}}" STREQUAL "${arch}")
        message(FATAL_ERROR "Register ${parent} for arch ${arch} in tests/llt_chip_tasks.tsv")
    endif()
    add_executable(${target} main.cpp ${ARGN})
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_include_directories(${target} PRIVATE ../.. ../../include)
    target_compile_definitions(${target} PRIVATE __NPU_ARCH__=${arch})
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        target_link_libraries(${target} PRIVATE ${llt_gtest_target})
        if(ENABLE_GCOV)
            target_compile_options(${target} PRIVATE --coverage)
            target_link_options(${target} PRIVATE --coverage)
        endif()
        add_test(NAME ${target} COMMAND ${target})
    else()
        target_link_libraries(${target} PRIVATE intf_llt_pub_basic)
        run_llt_test(TARGET ${target} TASK_NUM 1)
    endif()
endfunction()

function(add_intrinsic_llt target arch core)
    add_local_llt(${target} ${arch} ${ARGN})
    target_include_directories(${target} BEFORE PRIVATE intrinsics ../api ../../include/basic_api
        ../../include/c_api ../../include/simt_api ../../include/utils ../../impl ../../impl/basic_api)
    target_compile_definitions(${target} PRIVATE
        $<$<EQUAL:${arch},9201>:__DAV_920R1__>
        $<$<EQUAL:${arch},3510>:__DAV_C310__>
        $<$<AND:$<EQUAL:${arch},3510>,$<STREQUAL:${core},__DAV_VEC__>>:__DAV_C310_VEC__>
        $<$<AND:$<EQUAL:${arch},3510>,$<STREQUAL:${core},__DAV_CUBE__>>:__DAV_C310_CUBE__>
        $<$<EQUAL:${arch},2201>:__DAV_C220__>
        $<$<AND:$<EQUAL:${arch},2201>,$<STREQUAL:${core},__DAV_VEC__>>:__DAV_C220_VEC__>
        $<$<AND:$<EQUAL:${arch},2201>,$<STREQUAL:${core},__DAV_CUBE__>>:__DAV_C220_CUBE__>
        ${core} ASC_DEVKIT_VERSION_NUM=90300000
        ASCENDC_CPU_DEBUG=1 UT_TEST __CCE_KT_TEST__=1 __disable_kernel_type_autoinfer__= __callee__=)
    if(arch EQUAL 9201)
        target_compile_options(${target} PRIVATE "-idirafter${CMAKE_CURRENT_SOURCE_DIR}/simt")
    endif()
    if(arch EQUAL 9201 AND target MATCHES "^ascendc_ut_c_api_")
        target_compile_definitions(${target} PRIVATE __simd_vf__=)
    endif()
    target_compile_options(${target} PRIVATE -fno-access-control)
    target_link_libraries(${target} PRIVATE mockcpp_static)
endfunction()

function(add_c_api_vector_llt target arch)
    add_intrinsic_llt(${target} ${arch} __DAV_VEC__ ${ARGN})
    if(NOT DEFINED ENV{ASC_LLT_SELECT} OR CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        return()
    endif()
    # Partition the original list, so newly registered sources cannot be omitted.
    set(modules "")
    foreach(source IN LISTS ARGN)
        get_filename_component(folder "${source}" DIRECTORY)
        get_filename_component(module "${folder}" NAME)
        list(APPEND modules "${module}")
        list(APPEND files_${module} "${source}")
    endforeach()
    list(REMOVE_DUPLICATES modules)
    foreach(module IN LISTS modules)
        set(child "${target}__part_${module}")
        add_intrinsic_llt(${child} ${arch} __DAV_VEC__ ${files_${module}})
        set_property(TARGET ${child} PROPERTY EXCLUDE_FROM_ALL TRUE)
    endforeach()
endfunction()

if(TARGET mockcpp_static)
    foreach(arch IN ITEMS 2201 3510)
        file(GLOB cache_sources CONFIGURE_DEPENDS ../api/c_api/npu_arch_${arch}/cache_ctrl/*.cpp)
        add_intrinsic_llt(ascendc_ut_cache_api_${arch} ${arch} __DAV_VEC__ ${cache_sources})
    endforeach()
    set(c_api ../api/c_api/npu_arch_3510)
    file(GLOB cube CONFIGURE_DEPENDS ${c_api}/cube_compute/*.cpp ${c_api}/cube_datamove/*.cpp
        ${c_api}/sys_var/test_asc_vf_prefetch.cpp ${c_api}/sys_var/test_asc_get_pipe_idle_slot_count.cpp
        ${c_api}/sys_var/test_asc_set_l13d_padding.cpp ${c_api}/sys_var/test_asc_set_l12l0_padding_val.cpp)
    file(GLOB vector CONFIGURE_DEPENDS ${c_api}/atomic/*.cpp ${c_api}/misc/*.cpp ${c_api}/scalar_compute/*.cpp
        ${c_api}/sync/*.cpp ${c_api}/sys_var/*.cpp ${c_api}/vector_compute/*.cpp ${c_api}/vector_datamove/*.cpp)
    add_intrinsic_llt(ascendc_ut_c_api_ascend950pr_9599_AIC 3510 __DAV_CUBE__ ${cube})
    add_c_api_vector_llt(ascendc_ut_c_api_ascend950pr_9599_AIV 3510 ${vector})
    set(c_api ../api/c_api/npu_arch_2201)
    file(GLOB cube CONFIGURE_DEPENDS ${c_api}/cube_compute/*.cpp ${c_api}/cube_datamove/*.cpp)
    file(GLOB vector CONFIGURE_DEPENDS ${c_api}/simd_atomic/*.cpp ${c_api}/sys_var/*.cpp
        ${c_api}/vector_compute/*.cpp ${c_api}/vector_datamove/*.cpp ${c_api}/misc/*.cpp)
    add_intrinsic_llt(ascendc_ut_c_api_ascend910B1_AIC 2201 __DAV_CUBE__ ${cube})
    add_c_api_vector_llt(ascendc_ut_c_api_ascend910B1_AIV 2201 ${vector})
    foreach(module IN ITEMS scalar_compute sync)
        file(GLOB module_sources CONFIGURE_DEPENDS ../api/c_api/npu_arch_2201/${module}/*.cpp)
        add_intrinsic_llt(ascendc_ut_${module}_2201 2201 __DAV_VEC__ ${module_sources})
    endforeach()
    include(../api/tensor_api/print/CMakeLists.txt)
    include(../api/tensor_api/runtime_validation/CMakeLists.txt)
    file(GLOB tensor_aic CONFIGURE_DEPENDS ../api/tensor_api/npu_arch_3510/aic/*.cpp)
    file(GLOB tensor_aiv CONFIGURE_DEPENDS ../api/tensor_api/npu_arch_3510/aiv/*.cpp)
    add_intrinsic_llt(ascendc_ut_tensor_api_NPU_ARCH_3510_AIC 3510 __DAV_CUBE__ ${tensor_aic})
    add_intrinsic_llt(ascendc_ut_tensor_api_NPU_ARCH_3510_AIV 3510 __DAV_VEC__ ${tensor_aiv})
    foreach(core IN ITEMS AIC AIV)
        target_compile_definitions(ascendc_ut_tensor_api_NPU_ARCH_3510_${core} PRIVATE ASC_LLT_TENSOR)
        # Keep MockCPP entry patches for short functions such as asc_nop clear of adjacent functions.
        target_compile_options(ascendc_ut_tensor_api_NPU_ARCH_3510_${core} PRIVATE -falign-functions=32)
    endforeach()
    file(GLOB tensor_basic CONFIGURE_DEPENDS ../api/tensor_api/basic_struct/layout/*.cpp
        ../api/tensor_api/basic_struct/pointer/*.cpp ../api/tensor_api/basic_struct/tensor/*.cpp)
    add_intrinsic_llt(ascendc_ut_tensor_basic_3510_AIC 3510 __DAV_CUBE__ ${tensor_basic})
    add_intrinsic_llt(ascendc_ut_tensor_basic_3510_AIV 3510 __DAV_VEC__ ${tensor_basic})
    set(c_api ../api/c_api/npu_arch_9201)
    file(GLOB cube CONFIGURE_DEPENDS ${c_api}/cube_compute/*.cpp ${c_api}/cube_datamove/*.cpp ${c_api}/misc/*.cpp)
    # The compatibility case needs ASCEND_OP_COMPATIBILITY_MODE and stays in the compat target only.
    file(GLOB sync_9201 CONFIGURE_DEPENDS ${c_api}/sync/*.cpp)
    list(FILTER sync_9201 EXCLUDE REGEX "test_compat_sync\\.cpp$")
    file(GLOB vector CONFIGURE_DEPENDS ${c_api}/misc/*.cpp ${c_api}/cache_ctrl/*.cpp ${c_api}/sys_var/*.cpp
        ${c_api}/vector_compute/*.cpp ${c_api}/vector_datamove/*.cpp ${sync_9201})
    file(GLOB tensor CONFIGURE_DEPENDS ../api/tensor_api/npu_arch_9201/aiv/*.cpp)
    add_intrinsic_llt(ascendc_ut_c_api_ascend960dt_AIC 9201 __DAV_CUBE__ ${cube})
    add_c_api_vector_llt(ascendc_ut_c_api_ascend960dt_AIV 9201 ${vector})
    file(GLOB compat CONFIGURE_DEPENDS ${c_api}/compat/*.cpp)
    add_intrinsic_llt(ascendc_ut_c_api_ascend960dt_compat 9201 __DAV_CUBE__
        ${c_api}/sync/test_compat_sync.cpp ${compat})
    target_compile_definitions(ascendc_ut_c_api_ascend960dt_compat PRIVATE ASCEND_OP_COMPATIBILITY_MODE=1)
    add_intrinsic_llt(ascendc_ut_tensor_api_NPU_ARCH_9201_AIV 9201 __DAV_VEC__ ${tensor_basic} ${tensor})
endif()

add_local_llt(ascendc_ut_basic_api_kfc_comm_9201 9201 ../api/basic_api/ascendc_case_kfc_comm/KfcComm9201Test.cpp)
target_include_directories(ascendc_ut_basic_api_kfc_comm_9201 BEFORE PRIVATE kfc)

foreach(arch IN ITEMS 2201 3510 9201)
    add_local_llt(ascendc_ut_cache_ctrl_${arch} ${arch} test_cache_ctrl.cpp)
    target_compile_definitions(ascendc_ut_cache_ctrl_${arch} PRIVATE ASC_DEVKIT_VERSION_NUM=90300000)
endforeach()

file(GLOB traits CONFIGURE_DEPENDS ../api/utils/std/type_traits/*.cpp)
foreach(arch IN ITEMS 2201 3510)
    add_local_llt(ascendc_ut_type_traits_${arch} ${arch} ${traits} ../api/utils/std/sequence/test_sequence.cpp)
endforeach()

target_sources(ascendc_ut_type_traits_2201 PRIVATE ../api/utils/std/tuple/test_operator_tuple.cpp)
add_local_llt(ascendc_ut_std_api_ascend950pr_9599 3510
    ../api/utils/std/cmath/test_abs.cpp ../api/utils/std/cmath/test_sqrt.cpp)

foreach(arch IN ITEMS 1001 2002 2103 2201 3002 3003 3102 3103 3113 3510 5101 5102 5161 5162 5163 5165 9201 9202)
    add_local_llt(ascendc_ut_ceil_div_${arch} ${arch} ../api/utils/std/cmath/test_ceil_div.cpp)
    target_compile_definitions(ascendc_ut_ceil_div_${arch} PRIVATE __NPU_DEVICE__ SPLIT_CORE_VEC)
endforeach()

if(NOT DEFINED SIMT_PRODUCT_TYPE_LIST OR "ascend960dt" IN_LIST SIMT_PRODUCT_TYPE_LIST)
    file(GLOB simt_sources CONFIGURE_DEPENDS ../api/simt_api/ascendc_case_ascend960dt_simt/*.cpp)
    add_local_llt(ascendc_ut_simt_api_ascend960dt 9201 ${simt_sources})
endif()

function(add_simt_llt target arch)
    add_local_llt(${target} ${arch} ${ARGN})
    target_include_directories(${target} BEFORE PRIVATE simt intrinsics)
    target_compile_definitions(${target} PRIVATE UT_TEST ASCENDC_CPU_DEBUG=1 ASCENDC_DEBUG=1
        $<$<EQUAL:${arch},3510>:__DAV_C310__> $<$<EQUAL:${arch},3510>:__DAV_C310_VEC__>
        $<$<EQUAL:${arch},9201>:__DAV_920R1__> __CCE_KT_TEST__=1 __callee__=)
endfunction()

set(simt_cases ../api/simt_api/ascendc_case_ascend950pr_9599_simt)
foreach(arch IN ITEMS 3510 5102 9201 9202)
    add_simt_llt(ascendc_ut_simt_atomic_${arch} ${arch} ${simt_cases}/test_operator_simt_c_atomic.cpp)
    target_sources(ascendc_ut_simt_atomic_${arch} PRIVATE ${simt_cases}/test_operator_simt_c_atomic_low_precision.cpp)
    add_simt_llt(ascendc_ut_simt_vector_${arch} ${arch} ${simt_cases}/test_operator_simt_c_vector_functions.cpp)
endforeach()

if(NOT DEFINED SIMT_PRODUCT_TYPE_LIST OR "ascend950pr_9599" IN_LIST SIMT_PRODUCT_TYPE_LIST)
    if(TARGET mockcpp_static)
        add_simt_llt(ascendc_ut_simt_groups_3510 3510 ${simt_cases}/test_operator_simt_c_cooperative_groups.cpp
            ../api/simt_api/common_simt/math_functions_debug.cpp
            ../api/simt_api/common_simt/kernel_simt_cpu.cpp ../api/simt_api/common_simt/device_warp_functions_debug.cpp
            ../api/simt_api/common_simt/device_sync_functions_debug.cpp)
        target_compile_options(ascendc_ut_simt_groups_3510 PRIVATE -fno-access-control -falign-functions=32)
        target_compile_definitions(ascendc_ut_simt_groups_3510 PRIVATE ASC_LLT_SIMT_WARP)
        target_link_libraries(ascendc_ut_simt_groups_3510 PRIVATE mockcpp_static)
    endif()
    add_simt_llt(ascendc_ut_simt_cpp_3510 3510 ${simt_cases}/test_operator_simt_common.cpp
        ${simt_cases}/test_operator_simt_math.cpp ../api/simt_api/common_simt/math_functions_debug.cpp)
    add_simt_llt(ascendc_ut_simt_api_ascend950pr_9599 3510
        simt/test_fp8.cpp
        ${simt_cases}/test_operator_simt_c_cast.cpp ${simt_cases}/test_operator_simt_c_common.cpp
        ${simt_cases}/test_operator_simt_fp16.cpp ${simt_cases}/test_operator_simt_bf16.cpp
        ${simt_cases}/test_operator_simt_subnormal.cpp ../api/simt_api/common_simt/math_functions_debug.cpp)
    target_compile_definitions(ascendc_ut_simt_api_ascend950pr_9599 PRIVATE ASC_LLT_SIMT_CAST)
    add_simt_llt(ascendc_ut_simt_cast_sat_3510 3510 ${simt_cases}/test_operator_simt_cast_sat.cpp)
    add_simt_llt(ascendc_ut_simt_warp_3510 3510 ${simt_cases}/test_operator_simt_warp.cpp
        ../api/simt_api/common_simt/kernel_simt_cpu.cpp ../api/simt_api/common_simt/device_warp_functions_debug.cpp)
    target_compile_definitions(ascendc_ut_simt_warp_3510 PRIVATE ASC_LLT_SIMT_WARP)
    add_simt_llt(ascendc_ut_simt_math_3510 3510 ${simt_cases}/test_operator_simt_c_math.cpp
        ../api/simt_api/common_simt/math_functions_debug.cpp)
    add_simt_llt(ascendc_ut_simt_device_3510 3510 ${simt_cases}/test_operator_simt_c_device_functions.cpp
        ../api/simt_api/common_simt/math_functions_debug.cpp)
    foreach(ftz IN ITEMS false true)
        foreach(prec IN ITEMS false true)
            set(target ascendc_ut_simt_subnormal_ftz_${ftz}_prec_${prec})
            add_simt_llt(${target} 3510 ../api/simt_api/common_simt/math_functions_debug.cpp
                ${simt_cases}/test_operator_simt_subnormal.cpp)
            target_compile_definitions(${target} PRIVATE
                $<$<BOOL:${ftz}>:__ASC_FTZ__> $<$<BOOL:${prec}>:__ASC_PREC_SQRT__>)
        endforeach()
    endforeach()
endif()

add_local_llt(ascendc_ut_std_api_ascend910B1 2201 ../api/adv_api/math/power/test_power.cpp)
target_include_directories(ascendc_ut_std_api_ascend910B1 BEFORE PRIVATE power ../../include/basic_api)
target_compile_definitions(ascendc_ut_std_api_ascend910B1 PRIVATE ASCENDC_CPU_DEBUG=1)

if(TARGET mockcpp_static AND (NOT DEFINED SIMT_PRODUCT_TYPE_LIST OR "mc62cm12aa" IN_LIST SIMT_PRODUCT_TYPE_LIST
        OR SIMT_PRODUCT_TYPE_LIST STREQUAL "ascend950pr_9599;ascend960dt"))
    file(GLOB mc_cases CONFIGURE_DEPENDS ../api/simt_api/ascendc_case_mc62cm12aa_simt/*.cpp)
    add_simt_llt(ascendc_ut_simt_api_mc62cm12aa 5102 ${mc_cases}
        ../api/simt_api/common_simt/kernel_simt_cpu.cpp ../api/simt_api/common_simt/math_functions_debug.cpp
        ../api/simt_api/common_simt/device_sync_functions_debug.cpp)
    target_include_directories(ascendc_ut_simt_api_mc62cm12aa PRIVATE ../api/simt_api/common_simt)
    target_compile_options(ascendc_ut_simt_api_mc62cm12aa PRIVATE -fno-access-control -falign-functions=32)
    target_link_libraries(ascendc_ut_simt_api_mc62cm12aa PRIVATE mockcpp_static)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(tiling_generator "${CMAKE_CURRENT_SOURCE_DIR}/../../impl/adv_api/cmake/scripts/gen_kernel_tiling_data_def.py")
    set(tiling_source "${CMAKE_CURRENT_SOURCE_DIR}/../../include/adv_api")
    set(tiling_file "${CMAKE_BINARY_DIR}/kernel_tiling/kernel_tiling.h")
    file(GLOB_RECURSE tiling_inputs CONFIGURE_DEPENDS "${tiling_source}/*tilingdata.h")
    add_custom_command(OUTPUT "${tiling_file}"
        COMMAND "${Python3_EXECUTABLE}" "${tiling_generator}" "${tiling_source}" "${tiling_file}"
        DEPENDS "${tiling_generator}" ${tiling_inputs} VERBATIM)
    add_custom_target(generate_kernel_headers DEPENDS "${tiling_file}")
endif()

function(add_reg_llt product arch)
    # Also recognize the previous default cached by incremental build.sh runs.
    set(old_reg_products "ascend950pr_9599;kirinx90;kirin9030;kirin9050;kirindev0001;kirindev0002;kirindev0003")
    if(DEFINED MICRO_PRODUCT_TYPE_LIST AND NOT product IN_LIST MICRO_PRODUCT_TYPE_LIST
        AND NOT MICRO_PRODUCT_TYPE_LIST STREQUAL old_reg_products)
        return()
    endif()
    file(GLOB reg_cases CONFIGURE_DEPENDS ../api/reg_compute_api/ascendc_case_${product}_reg_compute/*.cpp)
    set(reg_target ascendc_ut_reg_compute_${product})
    add_local_llt(${reg_target} ${arch} reg/reg_runtime.cpp reg/test_runtime.cpp ${reg_cases})
    configure_kernel_runtime(${reg_target} ${ARGN})
endfunction()

function(configure_kernel_runtime reg_target)
    # Include forced headers in the source manifest even before the first compile.
    target_sources(${reg_target} PRIVATE reg/reg_runtime.h)
    target_include_directories(${reg_target} PRIVATE reg headers intrinsics ${CMAKE_BINARY_DIR}
        ../../include/basic_api ../../include/basic_api/reg_compute ../../include/utils ../../impl ../../impl/basic_api)
    target_compile_definitions(${reg_target} PRIVATE ASCENDC_CPU_DEBUG=1 UT_TEST ASCENDC_OOM=1
        ASCENDC_DUMP=0 __callee__= ${ARGN})
    target_compile_options(${reg_target} PRIVATE -include reg_runtime.h -fno-access-control -UASCENDC_DEBUG
        "-idirafter${CMAKE_CURRENT_SOURCE_DIR}/simt" "-idirafter${CMAKE_CURRENT_SOURCE_DIR}/../api/simt_api/common_simt")
    if(TARGET generate_kernel_headers)
        add_dependencies(${reg_target} generate_kernel_headers)
    endif()
endfunction()

add_reg_llt(ascend950pr_9599 3510 __DAV_C310__ __DAV_C310_VEC__)
add_reg_llt(mc62cm12aa 5102)
add_reg_llt(ascend960dt_968b7 9201 __DAV_920R1__ __DAV_VEC__)


include(../api/adv_api/stub_cases.cmake)
function(add_adv_llt product arch)
    if(NOT TARGET mockcpp_static OR (DEFINED PRODUCT_TYPE_LIST AND NOT product IN_LIST PRODUCT_TYPE_LIST))
        return()
    endif()
    set(adv_target ascendc_ut_adv_api_kernel_${product})
    add_local_llt(${adv_target} ${arch} reg/reg_runtime.cpp ${ASCENDC_TEST_${product}_CASE_SRC_FILES})
    # Adv operators combine instructions whose numeric emulation is incomplete.
    # Keep a consistent instruction trace for these kernel interface tests.
    configure_kernel_runtime(${adv_target} ASC_LLT_ADV_TRACE ${ARGN})
    target_link_libraries(${adv_target} PRIVATE mockcpp_static)
    target_include_directories(${adv_target} PRIVATE ../api/common ../api/adv_api/matmul/utils ../../include/adv_api)
endfunction()
add_adv_llt(ascend950pr_9599_AIC 3510 __DAV_C310__ __DAV_C310_CUBE__ __DAV_CUBE__)
add_adv_llt(ascend950pr_9599_AIV 3510 __DAV_C310__ __DAV_C310_VEC__)
add_adv_llt(ascend910B1_AIC 2201 __DAV_C220__ __DAV_C220_CUBE__ __DAV_CUBE__)
add_adv_llt(ascend910B1_AIV 2201 __DAV_C220__ __DAV_C220_VEC__ __DAV_VEC__)
add_adv_llt(ascend310p 2002 __DAV_M200__)
add_adv_llt(ascend610 2002 __DAV_M200__)
add_adv_llt(ascend310B1 3002 __DAV_M300__)

# V3 and FORCE instantiate different inline implementations; keep their definitions isolated.
foreach(arch IN ITEMS 2201 3510)
    foreach(mode IN ITEMS v3 force)
        set(early_start ascendc_ut_early_start_${arch}_${mode})
        add_local_llt(${early_start} ${arch} reg/early_start_trace.h
            ../api/basic_api/early_start/test_early_start.cpp)
        configure_kernel_runtime(${early_start} $<$<EQUAL:${arch},2201>:__DAV_C220__>
            $<$<EQUAL:${arch},3510>:__DAV_C310__>)
        if(mode STREQUAL "v3")
            target_compile_definitions(${early_start} PRIVATE __ASCENDC_SUPERKERNEL_EARLY_START_V3
                __ASCENDC_ENABLE_WAIT_PRE_TASK_END __ASCENDC_ENABLE_SET_NEXT_TASK_START)
        endif()
    endforeach()
endforeach()

include(../api/basic_api/stub_cases.cmake)
function(add_basic_llt product arch)
    if(NOT TARGET mockcpp_static OR (DEFINED BASIC_UT_PRODUCT_TYPE_LIST AND NOT product IN_LIST BASIC_UT_PRODUCT_TYPE_LIST))
        return()
    endif()
    set(cases ${ASCENDC_TEST_${product}_CASE_SRC_FILES})
    if(product STREQUAL "ascend910B1_AIC")
        # This file exercises both VECIN and L1. A cube-only build removes the vector waits.
        set(mixed_cases ${cases})
        list(FILTER mixed_cases INCLUDE REGEX "/test_operator_atomic_datacopy[.]cpp$")
        list(REMOVE_ITEM cases ${mixed_cases})
        set(mixed_target ascendc_ut_basic_api_ascend910B1_atomic)
        add_local_llt(${mixed_target} ${arch} reg/reg_runtime.cpp ${mixed_cases})
        configure_kernel_runtime(${mixed_target} __disable_kernel_type_autoinfer__= __DAV_C220__)
        target_include_directories(${mixed_target} PRIVATE ../api/common ../api/basic_api/common)
        target_link_libraries(${mixed_target} PRIVATE mockcpp_static)
    endif()
    if(product MATCHES "^(ascend910|ascend310p|ascend610)$")
        list(APPEND cases ${ASCENDC_TEST_COMMON_CASE_SRC_FILES})
    endif()
    set(target ascendc_ut_basic_api_${product})
    if(arch MATCHES "^(1001|2002|3002|3102)$")
        list(APPEND cases reg/test_legacy_runtime.cpp)
    endif()
    add_local_llt(${target} ${arch} reg/reg_runtime.cpp ../api/common/common.cpp
        ../api/common/alog_stub.cpp ../api/common/dlog_stub.cpp ${cases})
    configure_kernel_runtime(${target} __disable_kernel_type_autoinfer__= ${ARGN})
    if(arch EQUAL 3510 OR arch EQUAL 5102 OR arch EQUAL 9201)
        target_compile_definitions(${target} PRIVATE ASC_LLT_BASIC_PV)
        target_sources(${target} PRIVATE ../api/common/k3_pvwrap.cpp)
    endif()
    target_include_directories(${target} PRIVATE ../api/common ../api/basic_api/common)
    target_link_libraries(${target} PRIVATE mockcpp_static)
endfunction()
add_basic_llt(ascend910 1001 __DAV_C100__)
add_basic_llt(ascend310p 2002 __DAV_M200__)
add_basic_llt(ascend610 2002 __DAV_M200__)
add_basic_llt(ascend910B1_AIC 2201 __DAV_C220__ __DAV_C220_CUBE__ __DAV_CUBE__)
add_basic_llt(ascend910B1_AIV 2201 __DAV_C220__ __DAV_C220_VEC__ __DAV_VEC__)
add_basic_llt(ascend910B1_AIV_MSTX 2201 __DAV_C220__ __DAV_C220_VEC__ __DAV_VEC__)
add_basic_llt(ascend310B1 3002 __DAV_M300__)
add_basic_llt(ascend610Lite 3102 __DAV_M310__)
add_basic_llt(ascend950pr_9599_AIC 3510 __DAV_C310__ __DAV_C310_CUBE__)
add_basic_llt(ascend950pr_9599_AIV_BASIC 3510 __DAV_C310__ __DAV_C310_VEC__)
add_basic_llt(ascend950pr_9599_AIV_FRAMEWORK 3510 __DAV_C310__ __DAV_C310_VEC__)
add_basic_llt(mc62cm12aa_AIC 5102)
add_basic_llt(mc62cm12aa_BASIC 5102)
add_basic_llt(mc62cm12aa_FRAMEWORK 5102)
add_basic_llt(ascend960dt_968b7_AIC 9201 __DAV_920R1__ __DAV_CUBE__)
add_basic_llt(ascend960dt_968b7_AIV_BASIC 9201 __DAV_920R1__ __DAV_VEC__)
add_basic_llt(ascend960dt_968b7_AIV_FRAMEWORK 9201 __DAV_920R1__ __DAV_VEC__)

# Compatibility mode changes the KFC workspace layout. Keep it target-local.
if(TARGET mockcpp_static)
    set(kfc_compat ascendc_ut_basic_api_kfc_compat_9201)
    add_local_llt(${kfc_compat} 9201 reg/reg_runtime.cpp ../api/basic_api/ascendc_case_kfc_comm/KfcCompat9201Test.cpp)
    configure_kernel_runtime(${kfc_compat} __DAV_920R1__ __DAV_CUBE__ ASCEND_OP_COMPATIBILITY_MODE=1)
    target_include_directories(${kfc_compat} PRIVATE ../api/common ../api/basic_api/common)
    target_link_libraries(${kfc_compat} PRIVATE mockcpp_static)
endif()
