# asc\_uni

<!-- md-trans-meta sourceCommit=82041cdd6a444ad8dcd89f8748b1f10c5cd47f30 translatedAt=2026-12-09T04:02:17.545Z pushedAt=2026-12-28T11:35:01.189Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/Warp_functions/Warp_vote_functions/asc_uni_res.md#id1 -->

## Description

The header file path is `"simt_api/device_warp_functions.h"`.

Determines whether the input of all active threads in a warp is all 0 or is all not 0.

After all active threads in a warp execute this API, the input operand `predicate` of all active threads is determined. If the `predicate` of all active threads is all 0 or is all not 0, 1 is returned; otherwise, 0 is returned. All active threads in the warp return the same result.

## Prototype

```cpp
inline int32_t asc_uni(int32_t predicate)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| predicate | Input | Operand. |

## Return Value

Returns 1 if the input of all active threads in a warp is all 0 or is all not 0; otherwise, returns 0.

## Constraints

None

## Examples

The following code example determines whether the input of active threads in the current warp is all 0 or all not 0, and Lane 0 writes the determination result to GM.

- SIMT programming scenario:

    ```cpp
    #include "simt_api/device_warp_functions.h"

    __global__ __launch_bounds__(1024) void KernelUni(
        const int32_t* input, int32_t* uniform_flags, uint64_t total_length)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }

        uint32_t lane_id = threadIdx.x % warpSize;
        uint32_t warp_id = idx / warpSize;
        int32_t uniform_flag = asc_uni(input[idx] != 0);
        if (lane_id == 0) {
            uniform_flags[warp_id] = uniform_flag;
        }
    }
    ```

- SIMD and SIMT hybrid programming scenario:

    ```cpp
    #include "simt_api/device_warp_functions.h"

    __simt_vf__ __launch_bounds__(1024) inline void KernelUni(
        __gm__ const int32_t* input, __gm__ int32_t* uniform_flags, uint64_t total_length)
    {
        // asc_vf_call parameter: dim3{1024, 1, 1}
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }

        uint32_t lane_id = threadIdx.x % warpSize;
        uint32_t warp_id = idx / warpSize;
        int32_t uniform_flag = asc_uni(input[idx] != 0);
        if (lane_id == 0) {
            uniform_flags[warp_id] = uniform_flag;
        }
    }
    ```

The input and output examples are as follows:

```text
input: 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8
total_length: 32
uniform_flags: 1

When the input is 32 zeros, uniform_flags is also 1; when the input contains a mix of 0 and non-0 values, uniform_flags is 0.
```
