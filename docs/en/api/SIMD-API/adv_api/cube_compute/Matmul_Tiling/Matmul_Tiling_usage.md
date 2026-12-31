# Matmul Tiling Class Usage

<!-- md-trans-meta sourceCommit=45d8f3f3d32743fde16f4cee8e4da8f10f6576a2 translatedAt=2026-12-28T12:21:15.776Z pushedAt=2026-12-29T08:12:45.887Z nl=2 -->

Ascend C provides a set of Matmul Tiling APIs to help users obtain the Tiling parameters required for [Matmul kernel computation](../Matmul_Kernel/Matmul_usage.md#li5878185413338). Users only need to pass in information such as the Position, Format, and DType of the A/B/C cubes, and call the API to obtain the relevant parameters in the TCubeTiling structure in [Init](../Matmul_Kernel/Init.md).

The Matmul Tiling APIs are divided into the Matmul single-core Tiling API, the multi-core Tiling API, and the BatchMatmul Tiling API, which are used for Matmul single-core computation, multi-core computation, and BatchMatmul computation scenarios, respectively. The process of obtaining Tiling parameters is as follows:

1. Create a single-core Tiling object, a multi-core Tiling object, or a BatchMatmul Tiling object.
2. Set the parameter type information of A, B, C, and Bias; the shape information of M, N, Ka, and Kb; and so on.
3. Call the [GetTiling](GetTiling.md) API to obtain the Tiling information.

The following are examples of obtaining Tiling parameters using the Matmul single-core Tiling API, the multi-core Tiling API, and the BatchMatmul Tiling API:

- Matmul single-core Tiling

    ```cpp
    auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
    matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
    // Set the Position, Format, and DType information of the A, B, C, and Bias cubes.
    tiling.SetAType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
    tiling.SetBType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
    tiling.SetCType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
    tiling.SetBiasType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
    tiling.SetShape(1024, 1024, 1024);    // Set the M, N, and K sizes for single-core computation.
    tiling.SetOrgShape(1024, 1024, 1024); // Set the original input M, N, and K sizes. For single-core Tiling, this is the same as SetShape.
                                          // If Ka and Kb have different lengths, set tiling.SetOrgShape(1024, 1024, 1024, 1280).
    tiling.EnableBias(true);              // Set the matmul computation to include bias.
    tiling.SetBufferSpace(-1, -1, -1);    // Set the allowed space. By default, all space of the AI Processor is used.
    optiling::TCubeTiling tilingData;
    int64_t ret = tiling.GetTiling(tilingData); // if ret = -1, get tiling failed
    ```

- Matmul multi-core Tiling

    ```cpp
    auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
    matmul_tiling::MultiCoreMatmulTiling tiling(ascendcPlatform);
    tiling.SetDim(ascendcPlatform.GetCoreNumAic()); // Set the number of cores for multi-core compute, which is the number of available cores of the AI processor.
    tiling.SetAType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
    tiling.SetBType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
    tiling.SetCType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
    tiling.SetBiasType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
    tiling.SetShape(1024, 1024, 1024);
    tiling.SetSingleShape(-1, -1, -1); // Set the shape of single-core compute. -1 indicates that singleCoreM/N/K is not specified and the Tiling compute splits it automatically.
    tiling.SetOrgShape(1024, 1024, 1024);
    tiling.EnableBias(true);
    tiling.SetBufferSpace(-1, -1, -1); // Set the allowed space. By default, all space of the AI Processor is used.
    optiling::TCubeTiling tilingData;
    int64_t ret = tiling.GetTiling(tilingData); // if ret = -1, get tiling failed
    ```

- BatchMatmul Tiling

    ```cpp
    auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
    matmul_tiling::BatchMatmulTiling bmmTiling(ascendcPlatform);

    bmmTiling.SetAType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
    bmmTiling.SetBType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
    bmmTiling.SetCType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
    bmmTiling.SetBiasType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
    bmmTiling.EnableBias(true);
    bmmTiling.SetShape(64, 48, 32);
    bmmTiling.SetSingleShape(64, 48, 32);
    bmmTiling.SetOrgShape(64, 48, 32);
    // When the Layout type is NORMAL, set the Layout axis information of the A, B, and C cubes through SetBatchInfoForNormal.
    bmmTiling.SetBatchInfoForNormal(2, 2, 64, 48, 32);
    // When the Layout type is BSNGD, SBNGD, or BNGS1S2, use SetALayout, SetBLayout, and SetCLayout to set the Layout axis information of the A, B, and C cubes.
    // bmmTiling.SetALayout(3, 64, 2, 2, 32);
    // bmmTiling.SetBLayout(3, 32, 2, 2, 48);
    // bmmTiling.SetCLayout(3, 64, 2, 2, 48);
    bmmTiling.SetBatchNum(2);
    bmmTiling.SetBufferSpace(-1, -1, -1); // Set the allowed space. By default, all space of the AI Processor is used.
    optiling::TCubeTiling tilingData;
    int64_t ret = bmmTiling.GetTiling(tilingData); // if ret = -1, get tiling failed
    ```

The API list is as follows:

**Table 1**  Common APIs of MatmulApiTiling/MultiCoreMatmulTiling/BatchMatmulTiling

| API | Function |
| --- | --- |
| SetAType | Sets the position, data format, data type, and transpose information of cube A. |
| SetBType | Sets the position, data format, data type, and transpose information of cube B. |
| SetCType | Sets the position, data format, and data type of cube C. |
| SetDequantType | Sets the dequantization mode. |
| SetBiasType | Sets the position, data format, and data type of Bias. |
| SetShape | Sets the shape singleM, singleN, and singleK of a single Matmul computation, in elements. |
| SetOrgShape | Sets the original complete shapes M, N, Ka, and Kb for Matmul computation, in elements. |
| SetALayout | Sets the Layout axis information of cube A. |
| SetBLayout | Sets the Layout axis information of cube B. |
| SetCLayout | Sets the Layout axis information of cube C. |
| SetBatchInfoForNormal | Sets the M/N/K axis information of cubes A/B and the respective batch counts of cubes A/B. |
| SetBatchNum | Sets the maximum batch count for multi-Batch computation. |
| EnableBias | Sets whether Bias participates in the computation. |
| SetBias | Sets whether Bias participates in the computation. It is recommended to use the EnableBias API. |
| SetFixSplit | Sets fixed **baseM**, **baseN**, and **baseK**, in elements. |
| SetBufferSpace | Sets the L1/L0C/UB space size available for Matmul computation, in bytes. |
| SetTraverse | Sets the traversal mode, M-axis first or N-axis first. |
| SetMadType | Sets whether to enable the HF32 mode. This is not supported in the current version. |
| SetSplitRange | Sets the maximum and minimum values of baseM/baseN/baseK. |
| SetMatmulConfigParams | Customizes the MatmulConfig parameters. |
| SetDoubleBuffer | Sets whether to enable the double buffer function for A/B/C/Bias and whether ND2NZ or NZ2ND conversion is required. This API is reserved and is not supported in the current version. |
| GetBaseM | Obtains the baseM value. |
| GetBaseN | Obtains the baseN value. |
| GetBaseK | Obtains the baseK value. |
| GetTiling | Obtains the Tiling parameters. |

**Table 2**  Other APIs of MultiCoreMatmulTiling

| API | Function |
| --- | --- |
| SetDim | Sets the number of cores that can participate in the computation for multi-core Matmul. |
| SetSingleRange | Sets the maximum and minimum values of singleCoreM/singleCoreN/singleCoreK, in elements. |
| SetSingleShape | Sets the shape singleCoreM, singleCoreN, and singleCoreK of a single-core Matmul computation, in elements. |
| GetSingleShape | Obtains the calculated **singleCoreM**/**singleCoreN**/**singleCoreK**. |
| SetAlignSplit | Sets the alignment values of singleCoreM/singleCoreN/singleCoreK during multi-core splitting. |
| GetCoreNum | Obtains the numBlocks used after multi-core splitting. |
| SetSplitK | Enables K-axis splitting in the multi-core scenario. It is recommended to use the EnableMultiCoreSplitK API. |
| EnableMultiCoreSplitK | Enables K-axis splitting in the multi-core scenario. |

**Table 3**  Other APIs of BatchMatmulTiling

| API | Function |
| --- | --- |
| GetCoreNum | Obtains the numBlocks used after multi-core splitting. |

## Required Header File

- Matmul single-core Tiling

    ```cpp
    #include "lib/matmul/matmul_tiling.h"
    ```

- Matmul multi-core Tiling

    ```cpp
    #include "lib/matmul/bmm_tiling.h"
    ```

- BatchMatmul Tiling

    ```cpp
    #include "lib/matmul/bmm_tiling.h"
    ```
