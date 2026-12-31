# asc\_mark\_stamp

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T04:11:33.743Z pushedAt=2026-12-28T11:35:01.207Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
- Atlas inference products Vector Core: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/Utils-API/tuning_interface/asc_mark_stamp_res.md#id1 -->

## Description

In SIMD scenarios, the user calls this API to mark a specific position during operator execution, facilitating later analysis of the code execution path and performance hotspots through the pipeline graph.

## Prototype

```cpp
template<pipe_t pipe = PIPE_S>
__aicore__ inline void asc_mark_stamp(uint16_t idx)

template<pipe_t pipe = PIPE_S, uint16_t idx>
__aicore__ inline void asc_mark_stamp()
```

## Parameters

| Parameter | Description |
| --- | --- |
| pipe | Specifies the pipeline type where the mark is placed. |
| idx | Unique ID of the mark set by the user. |

## Return Value

None

## Constraints

- The value range of idx is \[0,4095\]. To make it easier to locate the corresponding code in the mark graph, avoid reusing the same idx.
- On the AIV side, only the PIPE_S, PIPE_V, PIPE_MTE2, and PIPE_MTE3 pipeline types are supported. On the AIC side, only the PIPE_S, PIPE_MTE1, PIPE_MTE2, PIPE_FIX, and PIPE_M pipeline types are supported.
- If an asc_mark_stamp instruction is added inside a loop, a mark is output each time the instruction is executed, and the idx remains the same.
- If you place marks in two adjacent VFs, the compiler may fuse VF A and VF B, causing asc_mark_stamp1 and asc_mark_stamp2 to be optimized out, and no marks will be output.

## Examples

```cpp
mte2_opt();
// Logging at the start of operator execution.
asc_mark_stamp<PIPE_V, 0>();
// Execute the core computation.
vector_opt();
// Logging at the end of operator execution.
asc_mark_stamp<PIPE_V, 1>();
mte3_opt();
```
