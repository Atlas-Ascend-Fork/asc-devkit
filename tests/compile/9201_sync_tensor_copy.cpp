/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "tensor_api/tensor.h"

using namespace asc::te;

__aicore__ void CheckTensorCopy(__gm__ int8_t* gm, __ubuf__ int8_t* src, __ubuf__ int8_t* dst, __cbuf__ int8_t* l1)
{
    auto layout = make_frame_layout<nd_ext_layout_ptn, layout_trait_default<int8_t>>(4, 128);
    auto global = make_tensor(make_mem_ptr<location::gm>(gm), layout);
    auto input = make_tensor(make_mem_ptr<location::ub>(src), layout);
    auto output = make_tensor(make_mem_ptr<location::ub>(dst), layout);
    auto local = make_tensor(make_mem_ptr<location::l1>(l1), layout);
    auto offset = make_coord(1, 32);
    auto region = make_shape(2, 32);
    copy(input, global);
    copy(output, input);
    copy(local, input);
    copy(global, output);
    set_copy_pad_val<int8_t>(-9);
    gm_to_ub_params padding{1, 2, true};
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)
    padding.enable_pre_load_ignore_sync = true;
#endif
    copy(make_copy(copy_gm_to_ub{}).with(padding), input, global, zero_coord, offset, region);
    copy(output, input, offset, zero_coord, region);
    copy(local, output, zero_coord, offset, region);
    copy(global, output, zero_coord, offset, region);
}
