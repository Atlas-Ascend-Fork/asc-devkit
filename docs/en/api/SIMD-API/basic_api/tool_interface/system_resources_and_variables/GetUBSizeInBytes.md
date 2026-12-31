# GetUBSizeInBytes

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:30:41.573Z pushedAt=2026-12-29T08:12:46.053Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetUBSizeInBytes_res.md#id1 -->

## Description

The header file path is `"basic_api/kernel_operator_sys_var_intf.h"`.

Obtains the size of the Unified Buffer (UB) in bytes. Developers calculate parameter values such as the loop count based on the UB size.

## Prototype

```cpp
__aicore__ inline constexpr uint32_t GetUBSizeInBytes()
```

## Parameters

None

## Return Value

Returns the size of the UB space.

<!-- npu="950" id8 -->
Under the Ascend 950PR&950DT product architecture, returns the constant 248 KB, in bytes.
<!-- end id8 -->

## Constraints

None

## Examples

This example uses the UB size obtained by GetUBSizeInBytes to calculate the value of tileNum. For the complete operator sample, see [get\_ub\_size Sample](../../../../../../../examples/01_simd_cpp_api/03_basic_api/09_utils/get_ub_size).

```cpp
// totalLength is the total length of data to be processed (number of elements).
this->totalLength = totalLength;
// GetUBSizeInBytes() / sizeof(half) -> Calculates how many half-type elements the UB can hold.
// Divide by 2 -> Reserve 50% of the UB space.
if (totalLength > AscendC::GetUBSizeInBytes() / sizeof(half) / 2) {
    this->tileLength = AscendC::GetUBSizeInBytes() / sizeof(half) / 2;
} else { // Prevent the fragment size from exceeding the actual total data amount.
    this->tileLength = this->totalLength;
}
// Number of fragments to iterate over.
this->tileNum = this->totalLength / this->tileLength;
```

## See Also

| API | Description |
| --- | --- |
| [GetRuntimeUBSize](GetRuntimeUBSize.md) | Use **GetRuntimeUBSize** when the Unified Buffer (UB) capacity needs to be obtained at runtime. On some architectures, the Vector Core deducts the reserved space based on the runtime capacity. |
