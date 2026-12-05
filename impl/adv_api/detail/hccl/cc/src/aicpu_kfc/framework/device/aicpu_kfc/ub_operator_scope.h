/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef UB_OPERATOR_SCOPE_H
#define UB_OPERATOR_SCOPE_H

#include <dlfcn.h>

namespace HcclApi {
// An older transport does not consume the optional operator boundary.
class UbOperatorScope {
public:
    explicit UbOperatorScope(bool singleContext)
    {
        if (exchange_ != nullptr) {
            exchange_(true, singleContext);
        }
    }
    ~UbOperatorScope()
    {
        if (exchange_ != nullptr) {
            exchange_(false, false);
        }
    }
    UbOperatorScope(const UbOperatorScope&) = delete;
    UbOperatorScope& operator=(const UbOperatorScope&) = delete;

private:
    using Exchange = void (*)(bool, bool);
    static Exchange Resolve()
    {
        static auto fn = reinterpret_cast<Exchange>(dlsym(RTLD_DEFAULT, "asccomm_mc2_ub_operator_scope"));
        return fn;
    }
    Exchange exchange_ = Resolve();
};
} // namespace HcclApi

#endif // UB_OPERATOR_SCOPE_H
