/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if defined(__NPU_COMPILER_INTERNAL_PURE_SIMT__)
#error "reg_sync.h cannot be used with compile flag --enable-simt enabled."
#endif

#if !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_REG_COMPUTE_REG_SYNC_H
#endif

#ifndef INCLUDE_C_API_REG_COMPUTE_REG_SYNC_H
#define INCLUDE_C_API_REG_COMPUTE_REG_SYNC_H
#include "c_api/defs/defs.h"

/**
 * @ingroup simd_c_api.reg_compute.reg_sync
 * @brief Inserts a compile-time UB memory access barrier inside a __simd_vf__ function across all 12 MEM_TYPE
 *   sub-pipeline pairs.
 *
 * @archs 3510
 * @param [in] mem_type Compile-time MEM_TYPE enum constant (12 valid values, source->dest): Vector<->Vector: VV_ALL
 *   (VEC_ALL->VEC_ALL), VST_VLD (VEC_STORE->VEC_LOAD), VLD_VST (VEC_LOAD->VEC_STORE), VST_VST (VEC_STORE->VEC_STORE);
 *   Vector->Scalar: VS_ALL, VST_LD, VLD_ST, VST_ST; Scalar->Vector: SV_ALL, ST_VLD, LD_VST, ST_VST. Must be a
 *   compile-time constant (use template<bool> with if constexpr rather than a runtime branch).
 *
 * @vf_pipeline Synchronizes VEC_LOAD / VEC_STORE / SCALAR_LOAD / SCALAR_STORE per MEM_TYPE enum (VV_ALL, VST_VLD,
 *   VLD_VST, VST_VST, VS_ALL, VST_LD, VLD_ST, VST_ST, SV_ALL, ST_VLD, LD_VST, ST_VST).
 * @sync Official dependency rules judge hazards by overlapping UB byte address ranges (not active mask bits).
 *   Different vector registers accessing overlapping UB addresses require asc_mem_bar (VST_VST for store->store,
 *   VST_VLD for store->load, VLD_VST for load->store); omitting it causes undefined hazard, while accesses using the
 *   same register are already hardware-ordered.
 */
#define asc_mem_bar mem_bar

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_REG_COMPUTE_REG_SYNC_H)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_REG_COMPUTE_REG_SYNC_H
#endif
