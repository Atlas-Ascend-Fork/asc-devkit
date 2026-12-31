# EnableL1BankConflictOptimise

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:22:45.096Z pushedAt=2026-12-28T11:34:27.046Z nl=2 -->

## Description

Based on the Tiling parameters calculated by the [GetTiling](GetTiling.md) API, determines whether L1 Bank conflict optimization can be enabled. If this feature can be enabled, use it together with the TilingKey mechanism: by adding a TilingKey, associating the Host-side and kernel (Kernel)-side implementations, and adding a code implementation branch on the kernel (Kernel) side, set [enableL1BankConflictOptimise](../Matmul_Kernel/MatmulConfig.md#p84588523128) in MatmulConfig to true. This optimizes Bank conflicts on L1.

## Prototype

```cpp
bool EnableL1BankConflictOptimise()
```

## Parameters

None

## Return Value

- false: The kernel (Kernel) side cannot enable L1 Bank conflict optimization.
- true: The kernel (Kernel) side can enable L1 Bank conflict optimization.

## Constraints

Call this API using the created Tiling object, and call it only after the Tiling calculation ([GetTiling](GetTiling.md)) is complete.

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
// Whether L1 Bank conflict optimization can be enabled on the kernel side. It can be used together with the TilingKey mechanism.
bool enableL1BankConflictOptimise = tiling.EnableL1BankConflictOptimise();
```
