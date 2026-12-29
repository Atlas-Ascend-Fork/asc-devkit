# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
target_sources(mc2_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/ins_v2_all_reduce_nhr_multilink_executor.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/topo_match_all_reduce_nhr_multilink.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/all_reduce_nhr_multilink_utils.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/ins_v2_all_reduce_sole_executor.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/ins_v2_all_reduce_parallel_executor.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/ins_v2_all_reduce_omnipipe_executor.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/ins_v2_all_reduce_sequence_executor.cc
)
