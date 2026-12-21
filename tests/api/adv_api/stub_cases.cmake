# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
file(GLOB ASCENDC_TEST_ascend950pr_9599_AIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/hccl/test_hccl_ccu_prepare_950.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/resource/cube_out_buffer/test_cube_out_buffer_co1_shared.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/param/test_matmul_cross_core_sync.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/kfc/test_matmul_server_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/kfc/test_matmul_server_c220.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_ub_to_l1_ss.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/tiling/test_matmul_constant_tiling_impl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_operator_matmul_mx_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_mx_matmul_impl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/utils/test_mx_matmul_utils.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_norm_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_mdl_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_k_loop_mdl_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_norm_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_mdl_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_params_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/copy_tile_to_cube/test_copy_tile_to_cube_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/param/test_matmul_shape_tiling.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_utils.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_out/test_copy_cube_out_fixpipe.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_out/test_quant_processor_fixpipe.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_load_to_l0aV2.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_load_to_l0bV2.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_load_to_l0a_gemv_mx.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/lib/test_matmul_client.cpp
)
file(GLOB ASCENDC_TEST_ascend950pr_9599_AIV_CASE_SRC_FILES
    #utils
    ${CMAKE_CURRENT_LIST_DIR}/utils/init_global_memory/test_operator_init_global_memory.cpp
    #activate
    ${CMAKE_CURRENT_LIST_DIR}/activation/gelu/test_operator_fast_gelu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/gelu/test_operator_fast_gelu_v2.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/sigmoid/test_operator_vec_sigmoid.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/softmax/test_operator_softmax_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/activation/softmax/kernel_softmax_flashv3_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/gelu/test_operator_gelu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/geglu/test_operator_geglu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/reglu/test_operator_reglu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/swish/test_operator_swish.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/silu/test_operator_silu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/swiglu/test_operator_swiglu.cpp
    #filter
    ${CMAKE_CURRENT_LIST_DIR}/filter/dropout/test_operator_dropout.cpp
    #index
    ${CMAKE_CURRENT_LIST_DIR}/index/arithprogression/test_operator_arithprogression.cpp
    #math
    ${CMAKE_CURRENT_LIST_DIR}/math/clamp/test_operator_clamp.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/bessel_i0/test_operator_bessel_i0.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/bitwise_and/test_operator_bitwise_and.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/logical_and/test_operator_logical_and.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/logical_ands/test_operator_logical_ands.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/logical_or/test_operator_logical_or.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/logical_ors/test_operator_logical_ors.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/logical_not/test_operator_logical_not.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/isnan/test_operator_isnan.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/isinf/test_operator_isinf.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/fma/test_operator_fma.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/rint/test_operator_rint.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sincos/test_operator_sincos.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/isfinite/test_operator_isfinite.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/atanh/test_operator_atan_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/cos/test_operator_cos_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/cumsum/test_operator_cumsum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erf/test_operator_erf.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/fmod/test_operator_fmod.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/hypot/test_operator_hypot.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/log/test_operator_log.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/ndtri/test_operator_ndtri.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/math/ndtri/kernel_ndtri_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/philox/test_operator_philox_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/power/test_operator_power_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sin/test_operator_sin_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/tanh/test_operator_tanh_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/cosh/test_operator_cosh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sinh/test_operator_sinh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sign/test_operator_sign.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/exp/test_operator_exphighprecision.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/where/test_operator_where.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/math/where/kernel_where_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/bitwise_not/test_operator_bitwise_not.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/bitwise_or/test_operator_bitwise_or.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/bitwise_xor/test_operator_bitwise_xor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/logical_xor/test_operator_logical_xor.cpp
    # normalization
    ${CMAKE_CURRENT_LIST_DIR}/normalization/welfordfinalize/test_operator_welfordfinalize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/normalize/test_operator_normalize_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/layernorm/test_operator_layernorm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/layernormV2/test_operator_layernormV2_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/welfordupdate/test_operator_welfordupdate.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/groupnorm/test_operator_groupnorm.cpp
    # quantization
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequantize/test_dequantize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquantize/test_antiquantize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_scalar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_weight_scalar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_weight_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_quant_per_group.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_quant_per_group_transpose.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_quant_per_token.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_quant_per_token_transpose.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_dequant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_dequant_per_group.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_ascend_dequant_per_token.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quant/test_ascend_quant_per_group_scalar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quant/test_ascend_quant_per_group.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quant/test_ascend_quant_per_token_scalar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quant/test_ascend_quant_per_token.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quantize/test_quantize_per_tensor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quantize/test_quantize_per_channel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quantize/test_quantize_per_token.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quantize/test_quantize_per_group.cpp
    # reduce
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_max/test_operator_reduce_max_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_min/test_operator_reduce_min_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_sum/test_operator_reduce_sum_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_all/test_operator_reduce_all_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_any/test_operator_reduce_any_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_prod/test_operator_reduce_prod_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/reduce/reduce_all/kernel_reduce_all_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/reduce/reduce_any/kernel_reduce_any_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/reduce/reduce_prod/kernel_reduce_prod_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/mean/test_operator_mean.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/sum/test_operator_sum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_xor_sum/test_operator_reduce_xor_sum.cpp
    # pad
    ${CMAKE_CURRENT_LIST_DIR}/pad/broadcast/test_operator_broadcast_c310.cpp
    ${CMAKE_CURRENT_LIST_DIR}/api_check/pad/broadcast/kernel_broadcast_check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/pad/pad/test_operator_pad.cpp
    # select
    ${CMAKE_CURRENT_LIST_DIR}/select/selectwithbytesmask/test_operator_selectwithbytesmask.cpp
    # sort
    ${CMAKE_CURRENT_LIST_DIR}/sort/sort/test_operator_radix_sort.cpp
    ${CMAKE_CURRENT_LIST_DIR}/sort/topk/test_operator_radix_topk.cpp
    # transpose
    ${CMAKE_CURRENT_LIST_DIR}/transpose/confusion_transpose/test_operator_confusion_transpose_c310.cpp
    # hccl
    ${CMAKE_CURRENT_LIST_DIR}/hccl/test_hccl_aicpu_950.cpp
)

# ascend910B1 aic test cases
file(GLOB ASCENDC_TEST_ascend910B1_AIC_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_operator_matmul_v220.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_operator_matmul_v220_batch.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_l0db.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_config.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_channel_split.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_normal.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_single_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_double_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_single_global_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_double_global_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_n_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/cube_in_buffer/test_cube_in_buffer_bmm_db.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_l0c_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_shape_info.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_shape_info_left.cpp
    ${CMAKE_CURRENT_LIST_DIR}/hccl/test_hccl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_norm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_mdl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_params.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_k_loop_norm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_k_loop_mdl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_k_loop_mdl_reorder.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_k_loop_n_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_m_loop_norm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_n_loop_norm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_m_loop_basic.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_n_loop_basic.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_m_loop_mdl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_n_loop_mdl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_m_loop_mdl_outer_product.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_n_loop_mdl_outer_product.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_m_loop_n_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_batch_loop.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_batch_loop_single.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_batch_m_loop.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_batch_n_loop.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/iterator/test_matmul_iterator.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_load_to_l0a.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_load_to_l0b.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_mmad_compute.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/load_buffer/test_matmul_tbufpool_l0.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/bias/test_bias_c1_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/bias/test_bias_c2_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/bias/test_copy_bias_in.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_mdl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_special_mdl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_norm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_intrablock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_norm_outer_product.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_mdl_outer_product.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_n_buffer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_mdl_fullload.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/bias_scheduler/test_bias_scheduler_v220.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/batch_scheduler/test_batch_scheduler.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/batch_scheduler/test_batch_scheduler_single.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/kfc/test_matmul_server_c220.cpp
)

file(GLOB ASCENDC_TEST_ASCEND910B1_AIV_CASE_SRC_PART_FILES
    ${CMAKE_CURRENT_LIST_DIR}/activation/geglu/test_operator_geglu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/gelu/test_operator_fast_gelu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/gelu/test_operator_fast_gelu_v2.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/reglu/test_operator_reglu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/sigmoid/test_operator_vec_sigmoid.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/silu/test_operator_silu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/softmax/test_operator_softmax_v220.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/softmax/test_operator_softmaxflashv3_v220.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/swiglu/test_operator_swiglu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/swish/test_operator_swish.cpp
    ${CMAKE_CURRENT_LIST_DIR}/index/arithprogression/test_operator_arithprogression.cpp
    ${CMAKE_CURRENT_LIST_DIR}/pad/broadcast/test_operator_broadcast_v220.cpp
    ${CMAKE_CURRENT_LIST_DIR}/filter/dropout/test_operator_dropout.cpp
    ${CMAKE_CURRENT_LIST_DIR}/pad/pad/test_operator_pad.cpp
    ${CMAKE_CURRENT_LIST_DIR}/select/selectwithbytesmask/test_operator_selectwithbytesmask.cpp
    ${CMAKE_CURRENT_LIST_DIR}/transpose/confusion_transpose/test_operator_confusion_transpose.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/acos/test_operator_acos.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/acosh/test_operator_acosh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/asin/test_operator_asin.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/asinh/test_operator_asinh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/atan/test_operator_atan.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/atanh/test_operator_atanh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/axpy/test_operator_axpy.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/ceil/test_operator_ceil.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/clamp/test_operator_clamp.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/cos/test_operator_cos.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/cosh/test_operator_cosh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/cumsum/test_operator_cumsum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/digamma/test_operator_digamma.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erf/test_operator_erf.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erfc/test_operator_erfc.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/exp/test_operator_exp.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/exp/test_operator_exphighprecision.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/floor/test_operator_floor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/frac/test_operator_frac.cpp
    ${CMAKE_CURRENT_LIST_DIR}/# math/lgamma/test_operator_lgamma.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/log/test_operator_log.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/power/test_operator_power.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/round/test_operator_round.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sign/test_operator_sign.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sin/test_operator_sin.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/sinh/test_operator_sinh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/tan/test_operator_tan.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/tanh/test_operator_tanh.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/trunc/test_operator_trunc.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/fmod/test_operator_fmod.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/xor/test_operator_xor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/welfordfinalize/test_operator_welfordfinalize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/batchnorm/test_operator_batchnorm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/deepnorm/test_operator_deepnorm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/layernorm/test_operator_layernorm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/groupnorm/test_operator_groupnorm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/# normalization/layernorm/test_operator_layernormgrad.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/layernorm/test_operator_layernormgradbeta.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/normalize/test_operator_normalize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/layernormV2/test_operator_layernormV2.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/rmsnorm/test_operator_rmsnorm.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/welfordupdate/test_operator_welfordupdate.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_scalar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_weight_scalar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_weight.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_operator_dequant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quant/test_operator_quant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/quant/test_operator_quant_per_channel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/mean/test_operator_mean.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/sum/test_operator_sum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_prod/test_operator_reduce_prod.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_max/test_operator_reduce_max.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_min/test_operator_reduce_min.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_any/test_operator_reduce_any.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_all/test_operator_reduce_all.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_sum/test_operator_reduce_sum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_mean/test_operator_reduce_mean.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_xor_sum/test_operator_reduce_xor_sum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/sort/topk/test_operator_topk.cpp
    ${CMAKE_CURRENT_LIST_DIR}/utils/init_global_memory/test_operator_init_global_memory.cpp
    ${CMAKE_CURRENT_LIST_DIR}/transpose/transdata/*cpp
)
file(GLOB_RECURSE ASCENDC_TEST_ASCEND910B1_AIV_CASE_SRC_FILES_API_CHECK ${CMAKE_CURRENT_LIST_DIR}/api_check/*.cpp)
set(ASCENDC_TEST_ascend910B1_AIV_CASE_SRC_FILES
    ${ASCENDC_TEST_ASCEND910B1_AIV_CASE_SRC_PART_FILES}
    ${ASCENDC_TEST_ASCEND910B1_AIV_CASE_SRC_FILES_API_CHECK}
)

# ascend610 test cases
file(GLOB ASCENDC_TEST_ascend610_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/activation/sigmoid/test_operator_vec_sigmoid.cpp
    ${CMAKE_CURRENT_LIST_DIR}/pad/broadcast/test_operator_broadcast_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erf/test_operator_erf.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erfc/test_operator_erfc.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/round/test_operator_round.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_quant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_quant_per_channel.cpp
)

# ascend310p test cases
file(GLOB ASCENDC_TEST_ASCEND310P_CASE_SRC_PART_FILES
    ${CMAKE_CURRENT_LIST_DIR}/utils/init_global_memory/test_operator_init_global_memory.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_antiquant_m200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/activation/sigmoid/test_operator_vec_sigmoid.cpp
    ${CMAKE_CURRENT_LIST_DIR}/pad/broadcast/test_operator_broadcast_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erf/test_operator_erf.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/erfc/test_operator_erfc.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/round/test_operator_round.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_quant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/antiquant/test_ascend_quant_per_channel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/quantization/dequant/test_operator_dequant_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/exp/test_operator_exp.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_matmul_config.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_operator_matmul_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_mdl_310p.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/copy_cube_in/test_copy_cube_in_norm_310p.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/power/test_operator_power_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/reduce/reduce_xor_sum/test_operator_reduce_xor_sum.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/welfordupdate/test_operator_welfordupdate.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/welfordfinalize/test_operator_welfordfinalize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/normalize/test_operator_normalize.cpp
    ${CMAKE_CURRENT_LIST_DIR}/normalization/layernormV2/test_operator_layernormV2.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/bias_scheduler/test_bias_scheduler_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/batch_scheduler/test_batch_scheduler_v200.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_norm.cpp
)
file(GLOB_RECURSE ASCENDC_TEST_ASCEND310P_CASE_SRC_FILES_API_CHECK ${CMAKE_CURRENT_LIST_DIR}/api_check/math/*.cpp)
set(ASCENDC_TEST_ascend310p_CASE_SRC_FILES
    ${ASCENDC_TEST_ASCEND310P_CASE_SRC_PART_FILES}
    ${ASCENDC_TEST_ASCEND310P_CASE_SRC_FILES_API_CHECK}
)

# ascend310B1 test cases
file(GLOB ASCENDC_TEST_ascend310B1_CASE_SRC_FILES
    ${CMAKE_CURRENT_LIST_DIR}/activation/softmax/test_operator_softmax_v300.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/test_operator_matmul_v300.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/xor/test_operator_xor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/floor/test_operator_floor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/matmul/scheduler/test_scheduler_norm.cpp
)
