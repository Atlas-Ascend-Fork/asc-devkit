# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

set(src_list
    main.cc
    all_gather_nhr_testcase.cc
    all_gather_aicpu_testcase.cc
    all_to_all_mesh1d_aicpu_testcase.cc
    all_to_all_ccu_testcase.cc
    mc2_aicpu_task_cache_testcase.cc
)

add_executable(${HCCL_CHECKER_TARGET} ${src_list})

target_include_directories(${HCCL_CHECKER_TARGET} PRIVATE
    ${HCCL_CHECKER_COMMON_INCLUDE_LIST}
)

target_compile_options(${HCCL_CHECKER_TARGET} PRIVATE
    -std=c++14
    -Werror
    -fno-common
    -fno-strict-aliasing
    -pipe
    -O0
    -g
    -D_GLIBCXX_USE_CXX11_ABI=0
)

target_compile_definitions(${HCCL_CHECKER_TARGET} PRIVATE
    -DUT_TEST
    -DAICPU_COMPILE
)

target_link_libraries(${HCCL_CHECKER_TARGET} PRIVATE
    intf_llt_pub_basic
    -Wl,--whole-archive
    ${HCCL_CHECKER_SELECTOR_TARGET}
    ${HCCL_CHECKER_EXECUTOR_TARGET}
    -Wl,--no-whole-archive
    -Wl,--start-group
    ${HCCL_CHECKER_KERNEL_TARGET}
    ${HCCL_CHECKER_SELECTOR_TARGET}
    ${HCCL_CHECKER_EXECUTOR_TARGET}
    ${HCCL_CHECKER_MODEL_PROXY_TARGET}
    ${HCCL_CHECKER_VERIFIER_TARGET}
    -Wl,--end-group
    c_sec
    pthread
    dl
)

run_llt_test(
    TARGET ${HCCL_CHECKER_TARGET}
    TASK_NUM 1
)

set(HCCL_AICPU_ALLOC_CTX_TARGET ascendc_ut_adv_api_hccl_cc_aicpu_alloc_ctx)

add_executable(${HCCL_AICPU_ALLOC_CTX_TARGET}
    main.cc
    aicpu_alloc_ctx_res_testcase.cc
)

target_include_directories(${HCCL_AICPU_ALLOC_CTX_TARGET} PRIVATE
    ${HCCL_CHECKER_COMMON_INCLUDE_LIST}
)

target_compile_options(${HCCL_AICPU_ALLOC_CTX_TARGET} PRIVATE
    -std=c++14
    -Werror
    -fno-common
    -fno-strict-aliasing
    -pipe
    -O0
    -g
    -D_GLIBCXX_USE_CXX11_ABI=0
)

target_compile_definitions(${HCCL_AICPU_ALLOC_CTX_TARGET} PRIVATE
    -DUT_TEST
    -DAICPU_COMPILE
)

target_link_libraries(${HCCL_AICPU_ALLOC_CTX_TARGET} PRIVATE
    intf_llt_pub_basic
    mc2_client
    -Wl,--whole-archive
    ${HCCL_CHECKER_MODEL_PROXY_TARGET}
    -Wl,--no-whole-archive
    c_sec
    pthread
    dl
)

# The test must exercise the mc2_client built from the current source tree even
# when an older CANN installation is present in LD_LIBRARY_PATH.
# Prepend local build directories to LD_LIBRARY_PATH so that locally built
# libraries (libmc2_client.so, libmc2_compat.so) are loaded before any older
# versions from the CANN installation.
add_custom_command(
    TARGET ${HCCL_AICPU_ALLOC_CTX_TARGET} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}:$<TARGET_FILE_DIR:mc2_client>:$<TARGET_FILE_DIR:mc2_compat>:$ENV{LD_LIBRARY_PATH} $<TARGET_FILE:${HCCL_AICPU_ALLOC_CTX_TARGET}>
    COMMENT "Run ${HCCL_AICPU_ALLOC_CTX_TARGET} with local library path priority"
)

set(HCCL_AICPU_MC2_TARGET ascendc_ut_adv_api_hccl_cc_aicpu_mc2)

add_executable(${HCCL_AICPU_MC2_TARGET}
    main.cc
    test_aicpu_mc2.cc
)

target_include_directories(${HCCL_AICPU_MC2_TARGET} PRIVATE
    ${HCCL_CHECKER_COMMON_INCLUDE_LIST}
)

target_compile_options(${HCCL_AICPU_MC2_TARGET} PRIVATE
    -std=c++14
    -Werror
    -fno-common
    -fno-strict-aliasing
    -pipe
    -O0
    -g
    -D_GLIBCXX_USE_CXX11_ABI=0
)

target_compile_definitions(${HCCL_AICPU_MC2_TARGET} PRIVATE
    -DUT_TEST
    -DAICPU_COMPILE
)

target_link_libraries(${HCCL_AICPU_MC2_TARGET} PRIVATE
    intf_llt_pub_basic
    mc2_client
    -Wl,--whole-archive
    ${HCCL_CHECKER_MODEL_PROXY_TARGET}
    -Wl,--no-whole-archive
    c_sec
    pthread
    dl
)

add_custom_command(
    TARGET ${HCCL_AICPU_MC2_TARGET} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}:$<TARGET_FILE_DIR:mc2_client>:$<TARGET_FILE_DIR:mc2_compat>:$ENV{LD_LIBRARY_PATH} $<TARGET_FILE:${HCCL_AICPU_MC2_TARGET}>
    COMMENT "Run ${HCCL_AICPU_MC2_TARGET} with local library path priority"
)

add_subdirectory(mc2_ccu)

add_subdirectory(mc2_aicpu)

# Isolate primitive interception from the existing simulator and production libraries.
set(MESHCHUNK_TEST_TARGET ascendc_ut_adv_api_hccl_cc_meshchunk)
set(KFC_DECOUPLER_DIR ${HCCL_CC_SRC_DIR}/aicpu_kfc/framework/device/aicpu_kfc/decoupler)
add_executable(${MESHCHUNK_TEST_TARGET} main.cc reduce_scatter_meshchunk_testcase.cc
    ${KFC_DECOUPLER_DIR}/comm_kfc_open_kernel_adapter.cc
    ${KFC_DECOUPLER_DIR}/comm_kfc_open_kernel_executor.cc
    ${KFC_DECOUPLER_DIR}/cann_dispatch_bridge.cc)
target_include_directories(${MESHCHUNK_TEST_TARGET} PRIVATE
    ${KFC_DECOUPLER_DIR}
    ${HCCL_CC_SRC_DIR}
)
target_include_directories(${MESHCHUNK_TEST_TARGET} PRIVATE ${HCCL_CHECKER_COMMON_INCLUDE_LIST})
target_compile_options(${MESHCHUNK_TEST_TARGET} PRIVATE -std=c++14 -Werror -O0 -g -D_GLIBCXX_USE_CXX11_ABI=0)
target_compile_definitions(${MESHCHUNK_TEST_TARGET} PRIVATE UT_TEST AICPU_COMPILE)
get_target_property(MESHCHUNK_TEST_LIBS ${HCCL_CHECKER_TARGET} LINK_LIBRARIES)
target_link_libraries(${MESHCHUNK_TEST_TARGET} PRIVATE ${MESHCHUNK_TEST_LIBS})
# 产品代码已迁移 asccomm_* 原语，--wrap 须跟随（双保留 Hcomm*：桩内部仍转发）。
foreach(primitive HcommIsSupportHcommBatchTransferOnThread HcclHcommBatchTransferOnThread
        HcommChannelNotifyRecordOnThread HcommChannelNotifyWaitOnThread HcommWriteReduceOnThread HcommReadReduceOnThread
        HcommThreadNotifyRecordOnThread HcommThreadNotifyWaitOnThread HcommLocalCopyOnThread
        asccomm_channel_notify_record_on_thread asccomm_channel_notify_wait_on_thread
        asccomm_thread_notify_record_on_thread asccomm_thread_notify_wait_on_thread
        asccomm_local_copy_on_thread asccomm_local_reduce_on_thread
        asccomm_write_on_thread asccomm_write_reduce_on_thread
        asccomm_read_on_thread asccomm_read_reduce_on_thread
        asccomm_batch_transfer_on_thread)
    target_link_options(${MESHCHUNK_TEST_TARGET} PRIVATE "-Wl,--wrap=${primitive}")
endforeach()
add_custom_command(TARGET ${MESHCHUNK_TEST_TARGET} POST_BUILD
    COMMAND $<TARGET_FILE:${MESHCHUNK_TEST_TARGET}>
    COMMENT "Run isolated MeshChunk primitive and data-semantics tests")
add_dependencies(${HCCL_CHECKER_TARGET} ${MESHCHUNK_TEST_TARGET})


# 快恢状态桥契约测试（fail-open/转发/缺符号降级）。
set(MC2_COMM_STATUS_TEST_TARGET ascendc_ut_adv_api_hccl_cc_mc2_comm_status)
add_executable(${MC2_COMM_STATUS_TEST_TARGET} main.cc mc2_comm_status_test.cc
    ${HCCL_CC_SRC_DIR}/common/hcomm_dlsym/hcomm_comm_status_dl.cc)
target_include_directories(${MC2_COMM_STATUS_TEST_TARGET} PRIVATE ${HCCL_CHECKER_COMMON_INCLUDE_LIST})
target_compile_options(${MC2_COMM_STATUS_TEST_TARGET} PRIVATE -std=c++14 -Werror -O0 -g
    -D_GLIBCXX_USE_CXX11_ABI=0)
target_compile_definitions(${MC2_COMM_STATUS_TEST_TARGET} PRIVATE UT_TEST AICPU_COMPILE)
get_target_property(MC2_COMM_STATUS_TEST_LIBS ${HCCL_CHECKER_TARGET} LINK_LIBRARIES)
target_link_libraries(${MC2_COMM_STATUS_TEST_TARGET} PRIVATE ${MC2_COMM_STATUS_TEST_LIBS})
add_custom_command(TARGET ${MC2_COMM_STATUS_TEST_TARGET} POST_BUILD
    COMMAND $<TARGET_FILE:${MC2_COMM_STATUS_TEST_TARGET}>
    COMMENT "Run isolated MC2 communication-status bridge tests")
add_dependencies(${HCCL_CHECKER_TARGET} ${MC2_COMM_STATUS_TEST_TARGET})

# MC2 server 异常标志契约测试（回调置位/一次性消费/快恢清零）。
set(MC2_SERVER_EXCEPTION_TEST_TARGET ascendc_ut_adv_api_hccl_cc_mc2_server_exception)
add_executable(${MC2_SERVER_EXCEPTION_TEST_TARGET} main.cc mc2_server_exception_test.cc
    ${KFC_DECOUPLER_DIR}/mc2_server_exception_state.cc
    ${HCCL_CC_SRC_DIR}/common/hcomm_dlsym/hcomm_exception_dl.cc)
target_include_directories(${MC2_SERVER_EXCEPTION_TEST_TARGET} PRIVATE ${HCCL_CHECKER_COMMON_INCLUDE_LIST})
target_compile_options(${MC2_SERVER_EXCEPTION_TEST_TARGET} PRIVATE -std=c++14 -Werror -O0 -g
    -D_GLIBCXX_USE_CXX11_ABI=0)
target_compile_definitions(${MC2_SERVER_EXCEPTION_TEST_TARGET} PRIVATE UT_TEST AICPU_COMPILE)
get_target_property(MC2_SERVER_EXCEPTION_TEST_LIBS ${HCCL_CHECKER_TARGET} LINK_LIBRARIES)
target_link_libraries(${MC2_SERVER_EXCEPTION_TEST_TARGET} PRIVATE ${MC2_SERVER_EXCEPTION_TEST_LIBS})
add_custom_command(TARGET ${MC2_SERVER_EXCEPTION_TEST_TARGET} POST_BUILD
    COMMAND $<TARGET_FILE:${MC2_SERVER_EXCEPTION_TEST_TARGET}>
    COMMENT "Run isolated MC2 server exception-state tests")
add_dependencies(${HCCL_CHECKER_TARGET} ${MC2_SERVER_EXCEPTION_TEST_TARGET})
