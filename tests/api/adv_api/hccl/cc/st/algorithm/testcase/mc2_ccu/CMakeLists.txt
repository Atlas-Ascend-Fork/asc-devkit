# --------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# --------------------------------------------------------------------------------------------

# ==========================================================================================================
# Target : selector / CalcRes / channel full-chain ST
# Compiles real selector / executor / template + kernel, verifies full chain
# ==========================================================================================================
set(HCCL_CCU_ST_TARGET ascendc_ut_adv_api_ccu_st)
set(HCCL_MC2_CCU_ALL_TO_ALL_V_DIR ${CMAKE_CURRENT_SOURCE_DIR}/all_to_all_v)
set(HCCL_MC2_CCU_ALL_TO_ALL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/all_to_all)
set(HCCL_MC2_CCU_REDUCE_SCATTER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/reduce_scatter)
set(HCCL_MC2_CCU_ALL_REDUCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/all_reduce)
set(HCCL_MC2_CCU_ALL_GATHER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/all_gather)
set(HCCL_MC2_CCU_EVENT_GROUP_TESTCASE ${CMAKE_CURRENT_SOURCE_DIR}/ccu_event_group_testcase.cpp)
set(HCCL_MC2_CCU_KFC_SEQUENCE_REGISTRATION_TESTCASE ${CMAKE_CURRENT_SOURCE_DIR}/kfc_sequence_registration_testcase.cpp)
set(HCCL_MC2_CCU_KFC_MESH2DIE_HANDSHAKE_TESTCASE ${CMAKE_CURRENT_SOURCE_DIR}/kfc_mesh2die_handshake_testcase.cpp)
set(HCCL_MC2_CCU_REDUCE_DTYPE_GUARD_TESTCASE ${CMAKE_CURRENT_SOURCE_DIR}/ccu_reduce_dtype_guard_testcase.cpp)

set(HCCL_SELECTOR_PRODUCT_SOURCES
    ${HCCL_CC_SRC_DIR}/ops/all_gather/selector/all_gather_auto_selector.cc
    ${HCCL_CC_SRC_DIR}/ops/all_gather/executor/ins_v2_all_gather_sole_executor.cc
    # Sequence AG（CcuSchedAllGatherSequenceMeshNHR）注册所在 executor（CalcRes CCU 分支全链路用例）；
    # 其 AICPU 模板的 vtable 符号由 hccl-model-proxy 的 KERNEL 库按需链入
    ${HCCL_CC_SRC_DIR}/ops/all_gather/executor/ins_v2_all_gather_sequence_executor_aicpu.cc
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu/ccu_temp_kfc_all_gather_mesh_1D_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu/kernel/ccu_kernel_kfc_all_gather_mesh1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu/kernel/ccu_kernel_kfc_all_gather_nhr1d_multi_jetty_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu/ccu_temp_kfc_all_gather_nhr_1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu/kernel/ccu_kernel_kfc_all_gather_nhr1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/selector/alltoall_auto_selector.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/selector/alltoallv_auto_selector.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/executor/ins_v2_all_to_all_v_sole_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/executor/ins_v2_all_to_all_concurrent_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/aicpu/ins_temp_all_to_all_v_pairwise.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/aicpu/ins_temp_ubx_all_to_all_v_mesh_1D.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/aicpu/ins_temp_all_to_all_v_mesh_1D.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/ccu_temp_all_to_all_mesh_1D.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/ccu_temp_all_to_all_v_mesh_1D.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/ccu_temp_all_to_all_v_mesh_1D_multi_jetty.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh1d.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d_multi_jetty.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/selector/reduce_scatter_auto_selector.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/executor/ins_v2_reduce_scatter_sole_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/executor/ins_reduce_scatter_concurrent_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/executor/ins_v2_reduce_scatter_sequence_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_two_level.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_mesh_1d_dpu.cc
    # aicpu 模板含 out-of-line 虚函数（key function）：executor 注册项经 vtable 急切实例化引用其符号，必须编入
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_mesh_1D.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_mesh_1D_meshchunk.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_nhr.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_aicpu_reduce_nhr.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_mesh_1D_Z_axis_detour.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu/ins_temp_reduce_scatter_mesh_1D_on_clos.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_mesh_1D_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_sequence_intra.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_sequence_inter.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_nhr_1D_multi_jetty_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_mesh_1D_mem2mem_peer_only.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_nhr_1D_multi_jetty_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_nhr_1D_2die_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_mesh1d_2die_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_nhr1d_multi_jetty_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_mem2mem_peer_only.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_nhr1d_multi_jetty_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_nhr1d_2die_mem2mem.cc
    # kfc_server 的 Sequence 分支引用该 kernel 符号，须一并编入
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_sequence_nhr1d_mem2mem.cc
    # ST 桩世界 A5/A6 dispatch 落同一 mangled 符号（peer_only 同款），仅编 A5 版即可
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_2die_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh1d_multi_jetty.cc
    # A2A/A2AV MultiLink（2Die 壳）：kfc_server dispatch 的 MultiLink 分支引用这两个 kernel，
    # sole executor 注册项引用两个 2Die 模板，须一并编入
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/ccu_temp_all_to_all_mesh1d_2die.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/ccu_temp_all_to_all_v_mesh1d_2die.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh2die.cc
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d_2die.cc
    # kfc_server 的 HALF_ALLTOALLV 分支引用该 kernel 符号，须一并编入
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel/ccu_kernel_kfc_half_alltoallv_mesh1d.cc
    # executor 注册项经 vtable 急切实例化引用 sliced 模板 out-of-line 虚函数符号，必须编入
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/ccu_temp_all_to_all_mesh1d_multi_jetty.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/selector/all_reduce_auto_selector.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/executor/ins_v2_all_reduce_nhr_multilink_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/executor/topo_match_all_reduce_nhr_multilink.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/executor/all_reduce_nhr_multilink_utils.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu/ins_temp_all_reduce_nhr_multilink.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/executor/ins_v2_all_reduce_sole_executor.cc
    # AR Sequence（CcuSchedAllReduceSequenceMeshNHR）四段 executor + 两级 topo 匹配
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/executor/ins_v2_all_reduce_sequence_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_two_level.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/ccu_temp_kfc_all_reduce_mesh_1D_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/kernel/ccu_kernel_kfc_all_reduce_mesh1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/ccu_temp_kfc_all_reduce_nhr_1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/kernel/ccu_kernel_kfc_all_reduce_nhr1d_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/ccu_temp_kfc_all_reduce_nhr_1d_multi_jetty_mem2mem.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/kernel/ccu_kernel_kfc_all_reduce_nhr1d_multi_jetty_mem2mem.cc
    # A6 版 kernel 已并入统一 asc-comm 数据面（V1/V2 由 GetCcuVersion() 运行时分派），
    # 不再单独编入 _a6.cc；此处紧接后文各算子源即可满足 kfc_server.cc 的 dispatch 引用。
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu/ins_temp_all_reduce_mesh_1D_two_shot.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu/ins_temp_all_reduce_mesh_1D_one_shot.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu/ins_temp_all_reduce_aicpu_reduce_nhr.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu/ins_temp_all_reduce_mesh_1D_two_shot_mesh_chunk.cc
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu/ins_temp_all_reduce_nhr.cc
    ${HCCL_CC_SRC_DIR}/ops/kfc_server/executor/ins_kfc_server_sole_executor.cc
    ${HCCL_CC_SRC_DIR}/ops/kfc_server/template/ccu/ccu_temp_kfc_server.cc
    ${HCCL_CC_SRC_DIR}/ops/kfc_server/template/ccu/kernel/ccu_kernel_kfc_server.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/op_common.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/selector/auto_selector_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/selector/execute_selector.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/selector/selector_registry.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/executor/executor_v2_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/executor/registry/coll_alg_v2_exec_registry.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/executor/registry/coll_alg_exec_registry.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/external_alg/alg_meta_registry.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/external_alg/external_alg_rules.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/external_alg/external_alg_resolver.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/external_alg/topo_pattern.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/template/ccu_alg_template_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/template/alg_v2_template_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/template/alg_template_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/template/template_utils.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/template/ccu/ccu_kernel_alg_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/template/ccu/ccu_kernel_utils.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/executor/channel/channel.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/executor/channel/channel_request.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_host.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_1d.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_base.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_multilevel.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_ubx.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_ubx_1d.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_pcie_mix.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_concurrent_v2.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_base_v2.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_one_level.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_one_level_detour.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_all_gather_concur_mesh_mesh.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/topo_match_two_level.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/physical_level_build.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/topo/physical_level_normalize.cc
    ${HCCL_CC_SRC_DIR}/common/hccl_alloc_ctx_res.cc
    ${HCCL_CC_SRC_DIR}/common/hccl_mc2.cc
    ${HCCL_CC_SRC_DIR}/ops/op_common/ccu_log.cc
)

add_executable(
    ${HCCL_CCU_ST_TARGET}
    ${ASCENDC_DIR}/tests/main.cpp
    ${HCCL_MC2_CCU_ALL_TO_ALL_V_DIR}/all_to_all_v_testcase.cpp
    ${HCCL_MC2_CCU_ALL_TO_ALL_V_DIR}/ccu_all_to_all_v_mesh1d_adapter.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_V_DIR}/ccu_all_to_all_v_concur_adapter.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_V_DIR}/ccu_all_to_all_v_multilink_adapter.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_V_DIR}/ccu_all_to_all_v.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_DIR}/all_to_all_testcase.cpp
    ${HCCL_MC2_CCU_ALL_TO_ALL_DIR}/ccu_all_to_all_mesh1d_adapter.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_DIR}/ccu_all_to_all_mj_adapter.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_DIR}/ccu_all_to_all_multilink_adapter.cc
    ${HCCL_MC2_CCU_ALL_TO_ALL_DIR}/ccu_all_to_all.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/reduce_scatter_testcase.cpp
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/peer_only_local_copy_testcase.cpp
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_2die_calcres_testcase.cpp
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_selector_testcase.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_sequence_adapter.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_mesh1d_adapter.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_mesh1d_2die_adapter.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_nhr_multilink_adapter.cc
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}/ccu_reduce_scatter_nhr_2die_adapter.cc
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/all_reduce_testcase.cpp
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/all_reduce_sequence_testcase.cpp
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/kfc_server_calcres_testcase.cpp
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/ccu_all_reduce_mesh1d_mem2mem_adapter.cc
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/ccu_all_reduce_sequence_adapter.cc
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/ccu_all_reduce.cc
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/ccu_all_reduce_selector_testcase.cc
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/all_reduce_sequence_executor_testcase.cpp
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}/aicpu_all_reduce_selector_testcase.cc
    ${HCCL_MC2_CCU_ALL_GATHER_DIR}/all_gather_testcase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ccu_resource_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ccu_topo_match_ubx_test.cpp
    ${HCCL_MC2_CCU_ALL_GATHER_DIR}/parallel_all_gather_migration_test.cpp
    ${HCCL_MC2_CCU_ALL_GATHER_DIR}/sequence_all_gather_migration_test.cpp
    ${HCCL_MC2_CCU_ALL_GATHER_DIR}/ccu_all_gather_kfc_server_adapter.cc
    ${HCCL_MC2_CCU_ALL_GATHER_DIR}/ccu_all_gather.cc
    ${HCCL_MC2_CCU_EVENT_GROUP_TESTCASE}
    ${HCCL_MC2_CCU_KFC_SEQUENCE_REGISTRATION_TESTCASE}
    ${HCCL_MC2_CCU_KFC_MESH2DIE_HANDSHAKE_TESTCASE}
    ${HCCL_MC2_CCU_REDUCE_DTYPE_GUARD_TESTCASE}
    ${UTILS_DIR}/ccu_scenario/ccu_fixture.cc
    ${HCCL_SELECTOR_PRODUCT_SOURCES}
)

target_include_directories(
    ${HCCL_CCU_ST_TARGET}
    PRIVATE
    ${UTILS_DIR}/hccl_proxy
    ${HCCL_MC2_CCU_ALL_TO_ALL_V_DIR}
    ${HCCL_MC2_CCU_ALL_TO_ALL_DIR}
    ${HCCL_MC2_CCU_REDUCE_SCATTER_DIR}
    ${HCCL_MC2_CCU_ALL_REDUCE_DIR}
    ${HCCL_MC2_CCU_ALL_GATHER_DIR}
    ${HCCL_CHECKER_COMMON_INCLUDE_LIST}
    ${UTILS_DIR}/ccu_scenario
    ${HCCL_CC_SRC_DIR}
    ${HCCL_CC_SRC_DIR}/common
    ${HCCL_CC_SRC_DIR}/ops/op_common/external_alg
    ${HCCL_CC_SRC_DIR}/ops/all_gather/selector
    ${HCCL_CC_SRC_DIR}/ops/all_gather/executor
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu
    ${HCCL_CC_SRC_DIR}/ops/all_gather/template/ccu/kernel
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/selector
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/executor
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu
    ${HCCL_CC_SRC_DIR}/ops/all_to_all_v/template/ccu/kernel
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/selector
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/executor
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/aicpu
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu
    ${HCCL_CC_SRC_DIR}/ops/reduce_scatter/template/ccu/kernel
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/selector
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/executor
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/ccu/kernel
    ${HCCL_CC_SRC_DIR}/ops/all_reduce/template/aicpu
    ${HCCL_CC_SRC_DIR}/ops/kfc_server/template/ccu
    ${HCCL_CC_SRC_DIR}/ops/kfc_server/template/ccu/kernel
    ${HCCL_CC_INCLUDE_DIR}/hcomm/types
    ${HCCL_CC_INCLUDE_DIR}/hcomm/ccu
    ${HCCL_CC_INCLUDE_DIR}/hcomm/pkg_inc/hcomm/ccu
    ${ASCEND_CANN_PACKAGE_PATH}/pkg_inc/runtime/runtime
    ${ASCEND_CANN_PACKAGE_PATH}/pkg_inc/profiling
    ${ASCEND_CANN_PACKAGE_PATH}/pkg_inc/toolchain
    $ENV{ASCCOMM_PRIMITIVES_INCLUDE_DIR}
)

target_compile_options(
    ${HCCL_CCU_ST_TARGET}
    PRIVATE
    -std=c++14
    -O0
    -g
    -fno-inline
    -fprofile-update=atomic
    -Wno-unused-variable
    -Wno-unused-parameter
    -Wno-attributes
    -Wno-unknown-pragmas
    -D_GLIBCXX_USE_CXX11_ABI=0
)

target_compile_definitions(${HCCL_CCU_ST_TARGET} PRIVATE -DUT_TEST -DMC2_CLIENT_ENABLE_CCU=1)

target_link_libraries(
    ${HCCL_CCU_ST_TARGET}
    PRIVATE
    -Wl,--whole-archive
    hccl-model-proxy
    -Wl,--no-whole-archive
    ${HCCL_CHECKER_KERNEL_TARGET}
    hccl-verifier
    intf_llt_pub_basic
    asccomm_ccu_headers
    c_sec
    pthread
    dl
)

run_llt_test(
    TARGET ${HCCL_CCU_ST_TARGET}
    TASK_NUM 1
)
