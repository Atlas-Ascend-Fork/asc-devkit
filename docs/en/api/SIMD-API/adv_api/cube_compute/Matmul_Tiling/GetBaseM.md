# GetBaseM

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:23:43.894Z pushedAt=2026-12-28T11:34:27.047Z nl=2 -->

## Description

Obtains the **baseM** value calculated by Tiling. For details about the **baseM** parameter, see [Table 1](TCubeTiling_struct.md#tcubetiling-struct).

## Prototype

```cpp
int32_t GetBaseM() const
```

## Parameters

None

## Return Value

Returns the **baseM** value calculated by Tiling.

## Constraints

Call this API using the created **Tiling** object, and it must be called after the Tiling calculation is completed ([GetTiling](GetTiling.md)).

## Examples

```cpp
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
tiling.SetAType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
tiling.SetBType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT16);
tiling.SetCType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
tiling.SetBiasType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
tiling.SetShape(1024, 1024, 1024);
tiling.SetOrgShape(1024, 1024, 1024);
tiling.SetBias(true);
tiling.SetBufferSpace(-1, -1, -1);

optiling::TCubeTiling tilingData;
int ret = tiling.GetTiling(tilingData);
int baseM = tiling.GetBaseM(); // Obtain the baseM value calculated by Tiling.
```
