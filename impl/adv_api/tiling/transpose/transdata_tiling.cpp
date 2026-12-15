/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "adv_api/utils/types.h"
#include "adv_api/transpose/transdata_tiling.h"

#include <cstdint>
#include <algorithm>

#include "../../detail/host_log.h"
#include "utils/tiling/platform/platform_ascendc.h"
namespace AscendC {
namespace {
constexpr int32_t PAD_ELE_FOR_HALF = 16;
constexpr int32_t N_INDEX = 0;
constexpr int32_t C_INDEX = 1;
constexpr int32_t D_INDEX = 2;
constexpr int32_t H_INDEX = 3;
constexpr int32_t W_INDEX = 4;

struct TmpTransDataParams {
    int32_t n = 0;
    int32_t c = 0;
    int32_t d = 0;
    int32_t h = 0;
    int32_t w = 0;
};

int32_t DivCeil(int32_t a, int32_t b)
{
    if (b == 0) {
        return a;
    }
    return (a + b - 1) / b;
}

int32_t AlignUp(int32_t a, int32_t b) { return DivCeil(a, b) * b; }

bool GenerateFractalZ3DToNcdhwShapeInfo(
    const std::vector<int64_t>& dstDims, const std::vector<int64_t>& srcDims, TmpTransDataParams& param,
    const int32_t c0, const int32_t n0)
{
    ASCENDC_HOST_ASSERT(
        srcDims.size() == 7 && dstDims.size() == 5, return false,
        "[TransData][GetTransDataMaxMinTmpSize] src dims is %zu, dst dims is %zu, should be 7 and 5 for this "
        "DataFormat.",
        srcDims.size(), dstDims.size());
    param.n = dstDims[N_INDEX];
    param.c = dstDims[C_INDEX];
    param.d = dstDims[D_INDEX];
    param.h = dstDims[H_INDEX];
    param.w = dstDims[W_INDEX];
    // validate d, h, w
    ASCENDC_HOST_ASSERT(
        param.d == srcDims[0] && param.h == srcDims[2] && param.w == srcDims[3], return false,
        "[TransData][GetTransDataMaxMinTmpSize] d(%lld,%lld), h(%lld,%lld), w(%lld,%lld) are not matched.",
        static_cast<long long>(param.d), static_cast<long long>(srcDims[0]), static_cast<long long>(param.h),
        static_cast<long long>(srcDims[2]), static_cast<long long>(param.w), static_cast<long long>(srcDims[3]));
    ASCENDC_HOST_ASSERT(
        srcDims[6] == c0 && srcDims[1] * c0 == AlignUp(param.c, c0), return false,
        "[TransData][GetTransDataMaxMinTmpSize] src c0=%lld (expected %d), c1=%lld, c=%lld. "
        "c1 * %d must equal the aligned c (%lld).",
        static_cast<long long>(srcDims[6]), c0, static_cast<long long>(srcDims[1]), static_cast<long long>(param.c), c0,
        (static_cast<long long>(param.c) + c0 - 1) / c0 * c0);
    ASCENDC_HOST_ASSERT(
        srcDims[5] == n0 && srcDims[4] * n0 == AlignUp(param.n, n0), return false,
        "[TransData][GetTransDataMaxMinTmpSize] src n0=%lld (expected %d), n1=%lld, n=%lld. "
        "n1 * %d must equal the aligned n (%lld).",
        static_cast<long long>(srcDims[5]), n0, static_cast<long long>(srcDims[4]), static_cast<long long>(param.n), n0,
        (static_cast<long long>(param.n) + n0 - 1) / n0 * n0);
    return true;
}

bool GenerateNcdhwToFractalZ3DShapeInfo(
    const std::vector<int64_t>& dstDims, const std::vector<int64_t>& srcDims, TmpTransDataParams& param,
    const int32_t c0, const int32_t n0)
{
    ASCENDC_HOST_ASSERT(
        srcDims.size() == 5 && dstDims.size() == 7, return false,
        "[TransData][GetTransDataMaxMinTmpSize] src dims is %zu, dst dims is %zu, should be 5 and 7 for this "
        "DataFormat.",
        srcDims.size(), dstDims.size());
    param.n = srcDims[N_INDEX];
    param.c = srcDims[C_INDEX];
    param.d = srcDims[D_INDEX];
    param.h = srcDims[H_INDEX];
    param.w = srcDims[W_INDEX];
    // validate d, h, w
    ASCENDC_HOST_ASSERT(
        param.d == dstDims[0] && param.h == dstDims[2] && param.w == dstDims[3], return false,
        "[TransData][GetTransDataMaxMinTmpSize] d(%lld,%lld), h(%lld,%lld), w(%lld,%lld) are not matched.",
        static_cast<long long>(param.d), static_cast<long long>(dstDims[0]), static_cast<long long>(param.h),
        static_cast<long long>(dstDims[2]), static_cast<long long>(param.w), static_cast<long long>(dstDims[3]));
    ASCENDC_HOST_ASSERT(
        dstDims[6] == c0 && dstDims[1] * c0 == AlignUp(param.c, c0), return false,
        "[TransData][GetTransDataMaxMinTmpSize] dst c0=%lld (expected %d), c1=%lld, c=%lld. "
        "c1 * %d must equal the aligned c (%lld).",
        static_cast<long long>(dstDims[6]), c0, static_cast<long long>(dstDims[1]), static_cast<long long>(param.c), c0,
        (static_cast<long long>(param.c) + c0 - 1) / c0 * c0);
    ASCENDC_HOST_ASSERT(
        dstDims[5] == n0 && dstDims[4] * n0 == AlignUp(param.n, n0), return false,
        "[TransData][GetTransDataMaxMinTmpSize] dst n0=%lld (expected %d), n1=%lld, n=%lld. "
        "n1 * %d must equal the aligned n (%lld).",
        static_cast<long long>(dstDims[5]), n0, static_cast<long long>(dstDims[4]), static_cast<long long>(param.n), n0,
        (static_cast<long long>(param.n) + n0 - 1) / n0 * n0);
    return true;
}

bool GenerateShapeInfo(
    const TransDataConfig& config, const AscendC::TensorShape& srcShape, const AscendC::TensorShape& dstShape,
    AscendC::TensorDataType type, TmpTransDataParams& param)
{
    (void)type;
    constexpr int32_t c0 = 16, n0 = 16;
    std::vector<int64_t> srcDims = srcShape.GetDims();
    std::vector<int64_t> dstDims = dstShape.GetDims();
    if (config.srcFormat == DataFormat::NCDHW && config.dstFormat == DataFormat::NDC1HWC0) {
        ASCENDC_HOST_ASSERT(
            srcDims.size() == 5 && dstDims.size() == 6, return false,
            "[TransData][GetTransDataMaxMinTmpSize] src dims is %zu, dst dims is %zu, should be 5 and 6 for this "
            "DataFormat.",
            srcDims.size(), dstDims.size());
        param.n = srcDims[N_INDEX];
        param.c = srcDims[C_INDEX];
        param.d = srcDims[D_INDEX];
        param.h = srcDims[H_INDEX];
        param.w = srcDims[W_INDEX];
        // validate n, d, h, w
        ASCENDC_HOST_ASSERT(
            param.n == dstDims[0] && param.d == dstDims[1] && param.h == dstDims[3] && param.w == dstDims[4],
            return false,
            "[TransData][GetTransDataMaxMinTmpSize] n,d,h,w=(%d,%d,%d,%d), expected dst dimensions (%ld,%ld,%ld,%ld).",
            param.n, param.d, param.h, param.w, dstDims[0], dstDims[1], dstDims[3], dstDims[4]);
        ASCENDC_HOST_ASSERT(
            dstDims[5] == c0 && dstDims[2] * c0 == AlignUp(param.c, c0), return false,
            "[TransData][GetTransDataMaxMinTmpSize] dst C0=%ld (expected %d), C1=%ld; C1 times the expected C0 (%d) "
            "must equal aligned C (%lld), computed from C=%d.",
            dstDims[5], c0, dstDims[2], c0, (static_cast<long long>(param.c) + c0 - 1) / c0 * c0, param.c);
        return true;
    }
    if (config.srcFormat == DataFormat::NCDHW && config.dstFormat == DataFormat::FRACTAL_Z_3D) {
        return GenerateNcdhwToFractalZ3DShapeInfo(dstDims, srcDims, param, c0, n0);
    }
    if (config.srcFormat == DataFormat::FRACTAL_Z_3D && config.dstFormat == DataFormat::NCDHW) {
        return GenerateFractalZ3DToNcdhwShapeInfo(dstDims, srcDims, param, c0, n0);
    }
    if (config.srcFormat == DataFormat::NDC1HWC0 && config.dstFormat == DataFormat::NCDHW) {
        ASCENDC_HOST_ASSERT(
            srcDims.size() == 6 && dstDims.size() == 5, return false,
            "[TransData][GetTransDataMaxMinTmpSize] Source rank %zu (expected 6), destination rank %zu (expected 5).",
            srcDims.size(), dstDims.size());
        param.n = dstDims[N_INDEX];
        param.c = dstDims[C_INDEX];
        param.d = dstDims[D_INDEX];
        param.h = dstDims[H_INDEX];
        param.w = dstDims[W_INDEX];
        // validate n, d, h, w
        ASCENDC_HOST_ASSERT(
            param.n == srcDims[0] && param.d == srcDims[1] && param.h == srcDims[3] && param.w == srcDims[4],
            return false,
            "[TransData][GetTransDataMaxMinTmpSize] n,d,h,w=(%d,%d,%d,%d), expected src dimensions (%ld,%ld,%ld,%ld).",
            param.n, param.d, param.h, param.w, srcDims[0], srcDims[1], srcDims[3], srcDims[4]);
        ASCENDC_HOST_ASSERT(
            srcDims[5] == c0 && srcDims[2] * c0 == AlignUp(param.c, c0), return false,
            "[TransData][GetTransDataMaxMinTmpSize] src C0=%ld (expected %d), C1=%ld; C1 times the expected C0 (%d) "
            "must equal aligned C (%lld), computed from C=%d.",
            srcDims[5], c0, srcDims[2], c0, (static_cast<long long>(param.c) + c0 - 1) / c0 * c0, param.c);
        return true;
    }
    return false;
}

int32_t GetTmpBufferSize(const TransDataConfig& config, const TmpTransDataParams& param)
{
    constexpr int32_t dataSize = 2;
    int32_t n = param.n, c = param.c, d = param.d, h = param.h, w = param.w;
    constexpr int32_t c0 = 16, n0 = 16;
    int32_t c1 = DivCeil(c, c0), n1 = DivCeil(n, n0);
    int32_t padHw = AlignUp(h * w, 16);
    if (config.srcFormat == DataFormat::NCDHW && config.dstFormat == DataFormat::NDC1HWC0) {
        return d * padHw * dataSize + d * c1 * c0 * padHw * dataSize;
    }
    if (config.srcFormat == DataFormat::NDC1HWC0 && config.dstFormat == DataFormat::NCDHW) {
        constexpr int32_t redundantDataBuffer = 512;
        return d * c1 * c0 * padHw * dataSize + redundantDataBuffer;
    }
    if (config.srcFormat == DataFormat::NCDHW && config.dstFormat == DataFormat::FRACTAL_Z_3D) {
        auto tmpDupBufferSize = std::max(c * d * padHw * dataSize, d * h * w * n1 * n0 * dataSize);
        return tmpDupBufferSize + n1 * n0 * d * c1 * c0 * padHw * dataSize;
    }
    if (config.srcFormat == DataFormat::FRACTAL_Z_3D && config.dstFormat == DataFormat::NCDHW) {
        constexpr int32_t doubleTmpSize = 2;
        if (n == n0 * n1 && c == c0 * c1) {
            return n1 * n0 * c1 * c0 * d * padHw * dataSize;
        }
        return n1 * n0 * c1 * c0 * d * padHw * dataSize * doubleTmpSize;
    }
    return 0;
}
} // namespace

bool GetTransDataMaxMinTmpSize(
    const platform_ascendc::PlatformAscendC& platform, const AscendC::TensorShape& srcShape,
    const AscendC::TensorShape& dstShape, const AscendC::TensorDataType dataType, const TransDataConfig& config,
    uint32_t& maxValue, uint32_t& minValue)
{
    ASCENDC_HOST_ASSERT(
        dataType == AscendC::TensorDataType::DT_FLOAT16 || dataType == AscendC::TensorDataType::DT_BF16 ||
            dataType == AscendC::TensorDataType::DT_UINT16 || dataType == AscendC::TensorDataType::DT_INT16,
        return false,
        "[TransData][GetTransDataMaxMinTmpSize] Got data type %d; supported: DT_FLOAT16/DT_BF16/DT_UINT16/DT_INT16.",
        static_cast<int>(dataType));

    ASCENDC_HOST_ASSERT(
        ((config.srcFormat == DataFormat::NCDHW && config.dstFormat == DataFormat::FRACTAL_Z_3D) ||
         (config.srcFormat == DataFormat::FRACTAL_Z_3D && config.dstFormat == DataFormat::NCDHW) ||
         (config.srcFormat == DataFormat::NCDHW && config.dstFormat == DataFormat::NDC1HWC0) ||
         (config.srcFormat == DataFormat::NDC1HWC0 && config.dstFormat == DataFormat::NCDHW)),
        return false,
        "[TransData][GetTransDataMaxMinTmpSize] srcFormat=%d, dstFormat=%d; supported pairs: "
        "(NCDHW, FRACTAL_Z_3D)/(FRACTAL_Z_3D, NCDHW)/(NCDHW, NDC1HWC0)/(NDC1HWC0, NCDHW)!",
        static_cast<int>(config.srcFormat), static_cast<int>(config.dstFormat));

    const auto npuArch = platform.GetCurNpuArch();
    ;
    ASCENDC_HOST_ASSERT(
        (npuArch == NpuArch::DAV_2201 || npuArch == NpuArch::DAV_3510 || npuArch == NpuArch::DAV_9201 ||
         npuArch == NpuArch::DAV_5102 || npuArch == NpuArch::DAV_5162 || npuArch == NpuArch::DAV_3003 ||
         npuArch == NpuArch::DAV_3113),
        return false,
        "Unsupported NpuArch %d for TransData API. Supported: "
        "DAV_2201/DAV_3510/DAV_9201/DAV_5102/DAV_5162/DAV_3003/DAV_3113.",
        static_cast<int>(npuArch));

    TmpTransDataParams tmpParam;

    ASCENDC_HOST_ASSERT(
        GenerateShapeInfo(config, srcShape, dstShape, dataType, tmpParam), return false,
        "[TransData] GenerateShapeInfo failed: srcFormat=%d, dstFormat=%d, dataType=%d.",
        static_cast<int>(config.srcFormat), static_cast<int>(config.dstFormat), static_cast<int>(dataType));
    maxValue = GetTmpBufferSize(config, tmpParam);
    minValue = maxValue;
    return true;
}
} // namespace AscendC
