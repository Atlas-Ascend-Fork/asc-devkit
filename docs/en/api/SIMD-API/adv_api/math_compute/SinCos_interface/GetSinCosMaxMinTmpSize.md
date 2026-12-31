# GetSinCosMaxMinTmpSize

<!-- md-trans-meta sourceCommit=aa6d602ebc3dbc8f7b50f91dc72aceefdfa67b49 translatedAt=2026-12-09T03:26:43.416Z pushedAt=2026-12-28T11:34:27.165Z nl=2 -->

## Description

The SinCos API on the kernel-side requires you to reserve or allocate temporary space for computation. This API is used to obtain the maximum and minimum temporary space sizes to reserve or allocate on the host side. Based on this range, you can select an appropriate space size as a Tiling parameter to pass to the kernel-side.

- To ensure correct functionality, the reserved or allocated temporary space size must not be smaller than the minimum temporary space size.
- Within the range from the minimum to the maximum temporary space size, as the temporary space increases, the computation performance of the kernel-side API improves to a certain extent. To achieve better performance, you can reserve or allocate space based on the actual memory usage.

## Prototype

```cpp
void GetSinCosMaxMinTmpSize(const platform_ascendc::PlatformAscendC& ascendcPlatform, const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

## Parameters

**Table 1**  API parameter list

| Parameter | Input/Output | Description |
| --- | --- | --- |
| ascendcPlatform | Input | Platform information input. For the definition of PlatformAscendC, see [Constructors and Destructors](../../../../Utils-API/platform_info/PlatformAscendC/constructor_and_destructor.md). |
| srcShape | Input | Input shape information. The parameter type is [AscendC::TensorShape](../../data_structures/TensorShape.md). |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| isReuseSource | Input | Whether to reuse the space of the source operand input. Keep it consistent with the isReuseSource parameter of the SinCos API. This parameter can be enabled for float inputs but not for half inputs. |
| maxValue | Output | Maximum temporary space size, in bytes, required for the SinCos API to complete computation. Space beyond this value is not used by this API. Within the range from the minimum temporary space to the maximum temporary space, as the temporary space increases, the computing performance of the API on the kernel function side is improved to some extent. To achieve better performance, the developer can reserve/request space based on the actual memory usage. A maximum space size of 0 indicates that no temporary space is required for computation.<br><br>Note that maxValue is only a reference value and may be larger than the remaining space of the Unified Buffer (UB). In this case, the developer needs to select an appropriate temporary space size based on the remaining UB space. |
| minValue | Output | Minimum temporary space size, in bytes, required for the SinCos API to complete computation. To ensure correct functionality, the temporary space reserved/requested during API computation must not be less than this value. A minimum space size of 0 indicates that no temporary space is required for computation. |

## Return Value

None

## Constraints

None

## Examples

For the complete call example, see [More Examples](../more_examples.md).

```cpp
// Input shape information is 1024; the operator input data type is half; the source operand cannot be modified.
std::vector<int64_t> shape_vec = {1024};
AscendC::TensorShape shape(shape_vec);
uint32_t maxValue = 0;
uint32_t minValue = 0;
auto plat = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
AscendC::GetSinCosMaxMinTmpSize(plat, shape, 2, false, maxValue, minValue);
```
