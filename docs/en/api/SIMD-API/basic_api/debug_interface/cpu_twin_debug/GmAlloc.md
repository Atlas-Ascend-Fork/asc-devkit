# GmAlloc<a name="ZH-CN_TOPIC_0000002044684566"></a>

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T04:47:39.256Z pushedAt=2026-12-28T11:34:27.307Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/debug_interface/cpu_twin_debug/GmAlloc_res.md#id1 -->

## Description<a name="zh-cn_topic_0000001963639306_zh-cn_topic_0000001541764188_section259105813316"></a>

The header file path is `"tools/cpudebug/include/stub_def.h"`.

Used to create shared memory when performing CPU-side execution verification of the kernel function: creates a shared file in the /tmp directory and returns the mapping pointer of the file.

## Prototype<a name="zh-cn_topic_0000001963639306_zh-cn_topic_0000001541764188_section2067518173415"></a>

```cpp
void *GmAlloc(size_t size)
```

## Parameters<a name="zh-cn_topic_0000001963639306_zh-cn_topic_0000001541764188_section158061867342"></a>

**Table 1**  Parameters

| Parameter | Input/Output | Description |
| ------ | ------ | ------ |
| size | Input | Size of the shared memory that the user wants to apply for.|

## Return Value<a name="zh-cn_topic_0000001963639306_zh-cn_topic_0000001541764188_section640mcpsimp"></a>

Returns the base address of the shared memory space.

## Constraints<a name="zh-cn_topic_0000001963639306_zh-cn_topic_0000001541764188_section794123819592"></a>

- To preserve API compatibility, it is recommended to compile with [<<<>>>](../../../../../guide/programming_guide/debug_and_tuning/functional_debug/cpu_twin_debug.md).
- This API generates temporary files in the /tmp directory of the system, so sufficient disk space is required to generate shared memory properly.
- It must be used together with [GmFree](GmFree.md) for release.

## Examples<a name="zh-cn_topic_0000001963639306_zh-cn_topic_0000001541764188_section82241477610"></a>

```cpp
uint32_t numBlocks = 8;    // Total number of cores.
uint32_t blockLength = 2048;    // Memory size allocated per core.
size_t len = numBlocks * blockLength * sizeof(uint16_t);    // Shared memory size.
uint8_t* x = (uint8_t*)AscendC::GmAlloc(len);
```
