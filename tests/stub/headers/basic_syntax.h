/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#pragma once
namespace AscendC {
enum { AIC_TYPE = 1, AIV_TYPE = 2 };
}
enum BasicMode {
    CRMODE_DEQSCALE_DEQ16,
    CRMODE_DEQSCALE_DEQ8,
    CRMODE_DEQSCALE_DEQS16,
    CRMODE_DEQSCALE_VDEQ16,
    CRMODE_DEQSCALE_VDEQ8,
    CRMODE_DEQSCALE_VDEQS16,
    CRMODE_F16_MUL,
    CRMODE_F16toF32_NONE,
    CRMODE_F32toF16_NONE,
    CRMODE_F32toF16_RELU,
    CRMODE_NONE,
    CRMODE_NONE_RELU,
    CRMODE_S32toF16_DEQSCALE_SPR,
    CRMODE_S32toF16_NONE,
    CSIZE0,
    CSIZE1,
    H128,
    L128,
};
template <class... Args>
void __ib_set_stub(Args...);
template <class... Args>
void __ib_wait_stub(Args...);
template <class... Args>
void __sync_all_stub(Args...);
#if !defined(ASC_LLT_REG_RUNTIME) || __NPU_ARCH__ != 2201
template <class... Args>
void copy_cbuf_to_gm(Args...);
#endif
template <class... Args>
void copy_gm_to_cbuf(Args...);
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz_b16(Args...);
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz_b32s(Args...);
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz_b8(Args...);
template <class... Args>
void copy_gm_to_ubuf(Args...);
template <class... Args>
void copy_matrix_cc_to_ubuf(Args...);
template <class... Args>
void copy_matrix_ubuf_to_cc(Args...);
template <class... Args>
void copy_vector_cc_to_ubuf(Args...);
template <class... Args>
void copy_vector_ubuf_to_cc(Args...);
template <class... Args>
void create_ca_matrix(Args...);
template <class... Args>
void create_cb_matrix(Args...);
template <class... Args>
uint64_t get_max_min_cnt(Args...);
template <class... Args>
void img2colv2_cbuf_to_ca_s4(Args...);
template <class... Args>
void img2colv2_cbuf_to_cb_s4(Args...);
template <class... Args>
void load_gm_to_ca_2dv2_s4(Args...);
template <class... Args>
void load_gm_to_cb_2dv2_s4(Args...);
template <class... Args>
void load_gm_to_cb_unzip(Args...);
template <class... Args>
void load_gm_to_cbuf_unzip(Args...);
template <class... Args>
void load_unzip_index_from_gm(Args...);
void set_aipp_spr_0(uint64_t);
void set_aipp_spr_1(uint64_t);
void set_aipp_spr_18(uint64_t);
void set_aipp_spr_19(uint64_t);
void set_aipp_spr_2(uint64_t);
void set_aipp_spr_20(uint64_t);
void set_aipp_spr_21(uint64_t);
void set_aipp_spr_3(uint64_t);
void set_aipp_spr_4(uint64_t);
void set_aipp_spr_5(uint64_t);
void set_aipp_spr_6(uint64_t);
void set_aipp_spr_7(uint64_t);
void set_aipp_spr_8(uint64_t);
template <class... Args>
void set_cmpmask(Args...);
template <class... Args>
void set_data_exp_0(Args...);
template <class... Args>
void set_data_exp_1(Args...);
template <class... Args>
void set_data_exp_2(Args...);
template <class... Args>
void set_data_exp_3(Args...);
template <class... Args>
void set_deqscale(Args...);
template <class... Args>
void set_fixp_addr(Args...);
template <class... Args>
void set_l1_3d_size(Args...);
template <class... Args>
void set_nd_para(Args...);
template <class... Args>
void v4dtrans(Args...);
template <class... Args>
void vadd(Args...);
template <class... Args>
void vadddeqrelu(Args...);
template <class... Args>
void vcbd_s322s16(Args...);
template <class... Args>
void vcmpv_eq(Args...);
template <class... Args>
void vcmpv_ge(Args...);
template <class... Args>
void vcmpv_gt(Args...);
template <class... Args>
void vcmpv_le(Args...);
template <class... Args>
void vcmpv_lt(Args...);
template <class... Args>
void vcmpv_ne(Args...);
template <class... Args>
void vcmpvs_eq(Args...);
template <class... Args>
void vcmpvs_ge(Args...);
template <class... Args>
void vcmpvs_gt(Args...);
template <class... Args>
void vcmpvs_le(Args...);
template <class... Args>
void vcmpvs_lt(Args...);
template <class... Args>
void vcmpvs_ne(Args...);
template <class... Args>
void vconv_deq(Args...);
template <class... Args>
void vconv_f162f32(Args...);
template <class... Args>
void vconv_f162s16r(Args...);
template <class... Args>
void vconv_f162s32a(Args...);
template <class... Args>
void vconv_f162s32c(Args...);
template <class... Args>
void vconv_f162s32f(Args...);
template <class... Args>
void vconv_f162s32r(Args...);
template <class... Args>
void vconv_f162s32z(Args...);
template <class... Args>
void vconv_f162s4(Args...);
template <class... Args>
void vconv_f162s8(Args...);
template <class... Args>
void vconv_f162s8a(Args...);
template <class... Args>
void vconv_f162s8c(Args...);
template <class... Args>
void vconv_f162s8f(Args...);
template <class... Args>
void vconv_f162s8z(Args...);
template <class... Args>
void vconv_f162u8(Args...);
template <class... Args>
void vconv_f162u8a(Args...);
template <class... Args>
void vconv_f162u8c(Args...);
template <class... Args>
void vconv_f162u8f(Args...);
template <class... Args>
void vconv_f162u8z(Args...);
template <class... Args>
void vconv_f322f16(Args...);
template <class... Args>
void vconv_f322f16o(Args...);
template <class... Args>
void vconv_f322s32a(Args...);
template <class... Args>
void vconv_f322s32c(Args...);
template <class... Args>
void vconv_f322s32f(Args...);
template <class... Args>
void vconv_f322s32r(Args...);
template <class... Args>
void vconv_f322s32z(Args...);
template <class... Args>
void vconv_s162f16(Args...);
template <class... Args>
void vconv_s322f32(Args...);
template <class... Args>
void vconv_s82f16(Args...);
template <class... Args>
void vconv_u82f16(Args...);
#if !defined(ASC_LLT_REG_RUNTIME) || (__NPU_ARCH__ != 1001 && __NPU_ARCH__ != 2002)
template <class... Args>
void vector_dup(Args...);
template <class... Args>
void vexp(Args...);
#endif
template <class... Args>
void vgather(Args...);
template <class... Args>
void vld_va_reg(Args...);
template <class... Args>
void vmax(Args...);
template <class... Args>
void vmin(Args...);
template <class... Args>
void vmulconv_f162s8(Args...);
template <class... Args>
void vmulconv_f162u8(Args...);
template <class... Args>
void vpadding(Args...);
template <class... Args>
void vrec(Args...);
template <class... Args>
void vreduce(Args...);
template <class... Args>
void vrsqrt(Args...);
template <class... Args>
void vshls(Args...);
template <class... Args>
void vshrs(Args...);
template <class... Args>
void copy_cbuf_to_gm_align(Args...);
template <class... Args>
void copy_gm_to_ubuf_align(Args...);
template <class... Args>
void copy_ubuf_to_gm_align(Args...);
template <class... Args>
void copy_gm_to_cbuf_multi_dn2nz(Args...);
template <class... Args>
void load_cbuf_to_ca(Args...);
template <class... Args>
void load_cbuf_to_cb(Args...);
template <class... Args>
void mad(Args...);
template <class... Args>
void broadcast_ub_to_cc(Args...);
template <class... Args>
void get_cmpmask(Args...);
template <class... Args>
void img2col_cbuf_to_ca(Args...);
template <class... Args>
void img2col_cbuf_to_cb(Args...);
template <class... Args>
void img2col_cbuf_to_ub(Args...);
template <class... Args>
void img2colv2_cbuf_to_ub(Args...);
template <class... Args>
void load_cbuf_to_ca_transpose(Args...);
template <class... Args>
void load_gm_to_ca(Args...);
template <class... Args>
void load_gm_to_ca_2dv2(Args...);
template <class... Args>
void load_gm_to_cb(Args...);
template <class... Args>
void load_gm_to_cb_2dv2(Args...);
template <class... Args>
void load_gm_to_cbuf(Args...);
template <class... Args>
void load_image_to_cbuf(Args...);
template <class... Args>
void nddma_out_to_ub_b32(Args...);
template <class... Args>
void vaddrelu(Args...);
template <class... Args>
void vbi(Args...);
template <class... Args>
void vbitsort(Args...);
template <class... Args>
void vconcat(Args...);
template <class... Args>
void vextract(Args...);
template <class... Args>
void vmaddrelu(Args...);
template <class... Args>
void vmla(Args...);
template <class... Args>
void vsubrelu(Args...);
template <class... Args>
void vaddreluconv_f322f16(Args...);
template <class... Args>
void vconv_vdeqs162b8(Args...);
template <class... Args>
void vsubreluconv_f322f16(Args...);
