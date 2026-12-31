# assert/ascendc_assert

<!-- md-trans-meta sourceCommit=30e50ed4847336a9e4bad65f6c7d39f9df1cc776 translatedAt=2026-12-28T16:23:11.097Z pushedAt=2026-12-29T08:12:46.292Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/Utils-API/tuning_interface/assert_res.md#id1 -->

The support of each programming scenario on different products is shown in the following table.

**Table 1**  Supported capabilities

<table>
    <tr>
        <th>Product</th>
        <th>SIMD</th>
        <th>SIMT</th>
        <th>SIMT VF</th>
        <th>SIMD VF</th>
    </tr>
    <!-- npu="950" id10 -->
    <tr>
        <td>Ascend 950PR&950DT products</td>
        <td>Supported</td>
        <td>Supported</td>
        <td>Supported</td>
        <td>Supported</td>
    </tr>
    <!-- end id10 -->
    <!-- npu="A3" id11 -->
    <tr>
        <td>Atlas A3 products</td>
        <td>Supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
    </tr>
    <!-- end id11 -->
    <!-- npu="910b" id12 -->
    <tr>
        <td>Atlas A2 products</td>
        <td>Supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
    </tr>
    <!-- end id12 -->
    <!-- npu="310p" id13 -->
    <tr>
        <td>Atlas inference products AI Core</td>
        <td>Supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
    </tr>
    <!-- end id13 -->
    <!-- npu="310p" id14 -->
    <tr>
        <td>Atlas inference products Vector Core</td>
        <td>Supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
        <td>Not supported</td>
    </tr>
    <!-- end id14 -->
</table>

## Description

The header file path is `"utils/debug/asc_assert.h"`.

`assert` and `ascendc_assert` are used to perform assertion checks in Device-side code. When the assertion condition holds, the subsequent code continues to execute; when the assertion condition does not hold, the API prints assertion failure information and triggers an exception, causing the operator execution to fail.

If a custom error message needs to be output when the assertion fails, a format string and corresponding parameters can be passed in after the condition.

- In the SIMD, SIMD VF, SIMT, and SIMT VF programming scenarios, `assert` and `ascendc_assert` provide the same assertion capability, and either can be used. When `fmt` and `args` are passed in, an assertion failure outputs a custom error message after the standard assertion message.

> [!CAUTION] Caution
> This API is used for debugging. Using it affects operator performance. In production environments, disable it by setting [ASCENDC_DUMP=0](../../SIMD-API/basic_api/debug_interface/disable_ascendc_dump.md).

## Prototype

```cpp
assert(expr)
assert(expr, fmt, args...)

ascendc_assert(expr)
ascendc_assert(expr, fmt, args...)
```

## Parameters

**Table 2**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| expr | Input | Assertion condition. When it is `true`, the Kernel continues running; when it is `false`, the API prints the assertion failure message and triggers an exception. |
| fmt | Input | Optional. Format control string for custom error message, containing ordinary characters and conversion specifications. Ordinary characters are output as-is; conversion specifications begin with a percent sign (%) and control the conversion and output of the corresponding arguments in `args`. For supported conversion types and data types, see the parameter description in [printf](printf.md). |
| args | Input | Optional. Additional arguments corresponding to the conversion specifications in `fmt`. Each argument replaces the corresponding conversion specification in `fmt`. The number and types of arguments should match the conversion specifications. |

## Return Value

None

## Constraints

### General Constraints

- In Release mode of a CMake project, the `NDEBUG` macro is enabled by default, and this API does not take effect.
- When using `assert`, if you need to include the standard library header `<cassert>`, include `<cassert>` first and then `"kernel_operator.h"` or `"utils/debug/asc_assert.h"` to prevent the standard library from overriding the Ascend C `assert` definition.

### SIMD Programming Scenario

- During CPU-domain debugging, a multi-parameter call only checks the assertion condition and does not print the custom error information specified by `fmt` and `args`, behaving the same as a single-parameter call.
- The total amount of data printed by a single call to this API cannot exceed the print size limit, which defaults to 32KB. When the limit is exceeded, the assertion failure message is not printed, but the API still triggers an exception. This can be configured through the `simd_printf_fifo_size_per_core` field in the [aclInit API](https://gitcode.com/cann/runtime/blob/9.3.0/docs/en/api_ref/02_initialization_and_deinitialization.md#aclinit), with a configuration range of `[1KB,64MB]`. This configuration is not supported in PyTorch calls and operator graph scenarios.

### SIMD VF Programming Scenario

- During CPU-domain debugging, a multi-parameter call only checks the assertion condition and does not print the custom error information specified by `fmt` and `args`, behaving the same as a single-parameter call.
- `fmt` can directly use a string literal. When a string pointer is used, the pointer must point to a string in the Unified Buffer (UB), as shown in the following example:

    ```cpp
    __ubuf__ const char* fmt = "value is %d.\n";
    assert(value == 6, fmt, value);
    ```

- Each AIV core uses 2KB of reserved UB space to temporarily store debugging data during a single `asc_vf_call` execution. The `assert`, `ascendc_assert`, `printf`, and `asc_dump` calls within the same `asc_vf_call` share this space. After the data in this space is transferred, the space is reused, so the cumulative debugging data generated by the preceding APIs can exceed 2KB. A single assertion failure message must fit entirely in this space; otherwise, the message will not be printed, but the API will still trigger an exception.
- In the SIMD VF scenario, this API requires 2KB of reserved UB space to pass assertion information. After the `--cce-disable-asc-reserved-ubuf` option is enabled, this API is unavailable.
- In the SIMD VF scenario, `simd_printf_fifo_size_per_core` is recommended to be configured to 3KB or more. If the configuration is too small and the amount of printed data is large, the assertion failure message will not be printed, but the API will still trigger an exception.

<!-- npu="950" id15 -->
### SIMT Programming Scenario/SIMT VF Programming Scenario

- CPU-domain debugging is not supported.
- The assertion failure message is output through the cache space in Global Memory, which is shared with [printf](printf.md), and the cache space size defaults to 2 MB.
- This API introduces a certain performance overhead, the size of which is affected by factors such as the assertion call count, thread scale, and Kernel composition. In SIMT programming scenarios and SIMT VF programming scenarios, a Kernel using a single assert shows a performance degradation of less than 10% compared to a Kernel without assert. For the measured overhead reference values under each thread scale and assertion quantity, see [Appendix](#assert-performance-in-simt-programming-scenarios). The appendix data is observed under specific test configurations and can be used as a reference when evaluating Kernel performance.
<!-- end id15 -->

## Examples

### SIMD Programming Scenario

When the condition is not met, the API prints the AIC/AIV type, block number, source code location, function name, and conditional expression. When a format string and the corresponding arguments are passed, it also prints custom error information. The API then triggers an exception.

In the following example, `value` is 7, which does not satisfy `value == 6`, so the assertion is triggered.

```cpp
extern "C" __global__ __vector__ void AssertSimdKernel()
{
    int32_t value = 7;
    AscendC::printf("before assert, value is %d.\n", value);
    assert(value == 6, "value is %d.\n", value);
}
```

The assertion is triggered during program execution, and the actual output is as follows:

```plain
[AIV Block 0/1] before assert, value is 7.
[AIV Block 0/1] [ASSERT] .../assert_simd.asc:10: void AssertSimdKernel(): Assertion 'value == 6' failed. value is 7.
```

### SIMD VF Programming Scenario

When the condition is not met, the API prints the source code location, function name, and conditional expression. If a format string and its corresponding arguments are passed, the custom error information is appended after the assertion failure information. The API then triggers an exception.

```cpp
__simd_vf__ inline void AssertSimdVf()
{
    int32_t value = 7;
    assert(value == 6, "value is %d.\n", value);
}
```

The assertion is triggered during program execution, and the output format is as follows:

```plain
[ASSERT] .../assert_simd_vf.asc:12: void AssertSimdVf(): Assertion 'value == 6' failed. value is 7.
```

### SIMT VF Programming Scenario

- Call `assert` and pass in `expr`. When the condition is not met, the API prints the source code location, function name, and condition expression, and subsequently triggers an exception:

    ```cpp
    __simt_vf__ __launch_bounds__(1024) inline void simt_kernel(__gm__ float* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        assert(!isnan(x[idx]));
    }
    ```

    When the program runs, an assertion is triggered, and the output is as follows:

    ```plain
    [ASSERT] /home/.../assert_simt_vf.asc:44: void simt_kernel(__gm__ float *): Assertion `!isnan(x[idx])' failed.
    ```

- Call `ascendc_assert` and pass in `expr`, `fmt`, and `args`. When the condition is not met, the API prints the source code location, function name, and condition expression, then additionally prints the custom error message, and subsequently triggers an exception:

    ```cpp
    __simt_vf__ __launch_bounds__(THREAD_COUNT) inline void simt_check(__gm__ int32_t* data, __ubuf__ float* local)
    {
        if (threadIdx.x >= ELEM_COUNT) {
            return;
        }
        if (threadIdx.x == 0) {
            int32_t v = data[0];
            ascendc_assert(v >= 0, "[simt] value %d must be non-negative (tid=%u)\n", v, threadIdx.x);
        }
        local[threadIdx.x] = static_cast<float>(threadIdx.x);
    }
    ```

    When the program runs, an assertion is triggered, and the output is as follows:

    ```plain
    [ASSERT] /home/.../assert_simt_vf.asc:43: void simt_check(__gm__ int32_t *, __ubuf__ float *): Assertion `v >= 0' failed. [simt] value -5 must be non-negative (tid=0).
    ```

### SIMT Programming Scenario

- Call `assert` and pass in `expr`. When the condition is not met, the API prints the source code location, function name, and condition expression, and subsequently triggers an exception:

    ```cpp
    __global__ __launch_bounds__(1024) inline void simt_kernel(float* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        assert(!isnan(x[idx]));
    }
    ```

    When the program runs, an assertion is triggered, and the output is as follows:

    ```plain
    [ASSERT] /home/.../assert_simt.asc:44: void simt_kernel(float *): Assertion `!isnan(x[idx])' failed.
    ```

- Call `ascendc_assert` and pass in `expr`, `fmt`, and `args`. When the condition is not met, the API prints the source code location, function name, and condition expression, then additionally prints the custom error message, and subsequently triggers an exception:

    ```cpp
    constexpr uint32_t MIN_SHAPE = 64;

    __global__ void simt_assert(float* input, uint32_t in_shape)
    {
        ascendc_assert(in_shape >= MIN_SHAPE, "in_shape %u must be >= %u.\n", in_shape, MIN_SHAPE);
    }
    ```

    When the program runs, an assertion is triggered, and the output is as follows:

    ```plain
    [ASSERT] /home/.../assert_simt.asc:52: void simt_assert(float *, uint32_t): Assertion `in_shape >= MIN_SHAPE' failed. in_shape 32 must be >= 64.
    ```

For detailed examples, see [Assertion Print Sample](../../../../../examples/03_simt_api/01_utilities/01_assert/README.md).

<!-- npu="950" id16 -->
## Appendix

### assert Performance in SIMT Programming Scenarios

The following are the measured performance data of the assert API in SIMT programming scenarios, all measuring the overhead when the assertion passes. For reference, the result of the semantically equivalent hand-written `if (!cond) __trap()` is also measured, that is, the [\_\_trap API](__trap.md), abbreviated as __trap in the following table; the control group is a kernel without assertions. Each set of data takes the average of multiple samples. The actual overhead is related to the computation and memory access composition of the kernel. The following data is provided for performance evaluation reference.

On the Ascend 950PR products, execute the following kernel function code to obtain the following performance data. The kernel is launched with a single block, and the number of threads is the thread scale of each column in the following table. The kernel function is as follows:

```cpp
// Define the tested variant by selecting one of three compile-time macros:
//   Define GATHER_ASSERT for the assert group; define GATHER_TRAP for the __trap group; define neither for the control group.
#ifdef GATHER_ASSERT
#define CHECK(cond) assert(cond)
#elif defined(GATHER_TRAP)
#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            __trap(); \
        } \
    } while (0)
#else
#define CHECK(cond) ((void)(cond))
#endif

template <int THREADS, int WIDTH>
__global__ __launch_bounds__(THREADS) void task_gather(float* input, uint32_t* index, float* output,
    uint32_t in_rows, uint32_t index_len)
{
    uint32_t out_row = blockIdx.x * blockDim.x + threadIdx.x;
    if (out_row >= index_len) {
        return;
    }
    uint32_t in_row = index[out_row];
    uint32_t in_total = in_rows * WIDTH;
    uint32_t out_total = index_len * WIDTH;
    for (uint32_t col = 0; col < WIDTH; col++) {
        uint32_t input_idx = in_row * WIDTH + col;
        uint32_t output_idx = out_row * WIDTH + col;
        bool flag = (input_idx < in_total) && (output_idx < out_total) && __isfinite(input[input_idx]);
        CHECK(flag);
        output[output_idx] = input[input_idx];
    }
}
```

The average time consumption under each thread scale when the assertion passes is as follows, in us. The three values in the cell are the time consumption of assert, __trap, and the control group, in order:

| Number of Assertions | 32 Threads | 64 Threads | 128 Threads | 256 Threads | 512 Threads | 1024 Threads | 2048 Threads |
|---|---|---|---|---|---|---|---|
| 1 | 1.808/1.715/1.675 | 1.747/1.735/1.715 | 1.815/1.797/1.745 | 1.993/2.013/1.947 | 2.117/2.082/2.028 | 2.205/2.180/2.065 | 2.317/2.312/2.202 |
| 10 | 2.987/3.035/2.437 | 2.967/3.088/2.562 | 3.097/3.062/2.903 | 3.665/3.797/3.357 | 5.188/5.250/4.573 | 8.613/8.283/7.393 | 24.255/18.158/14.133 |
| 50 | 11.052/10.607/8.420 | 12.183/11.527/9.170 | 15.565/14.920/12.830 | 25.863/25.173/21.565 | 58.193/57.348/55.635 | 192.797/197.992/143.702 | 446.747/400.637/283.445 |
| 100 | 20.862/19.405/14.228 | 23.012/21.650/16.763 | 29.327/28.427/23.260 | 56.492/55.872/47.762 | 134.682/134.305/117.195 | 380.883/386.450/270.468 | 894.965/799.477/554.070 |
| 200 | 36.387/33.810/23.058 | 43.478/40.062/30.568 | 60.358/59.007/47.900 | 118.100/117.657/97.740 | 284.813/285.177/233.223 | 767.997/780.993/555.575 | 1786.717/1602.532/1098.692 |

The net overhead percentage increase compared to the control group is as follows. The two values in the cell are the net overhead increase of assert and __trap compared to the control group, in order:

| Number of Assertions | 32 Threads | 64 Threads | 128 Threads | 256 Threads | 512 Threads | 1024 Threads | 2048 Threads |
|---|---|---|---|---|---|---|---|
| 1 | +7.9/+2.4 | +1.8/+1.2 | +4.0/+3.0 | +2.4/+3.4 | +4.4/+2.6 | +6.8/+5.6 | +5.2/+5.0 |
| 10 | +22.6/+24.6 | +15.8/+20.6 | +6.7/+5.5 | +9.2/+13.1 | +13.4/+14.8 | +16.5/+12.0 | +71.6/+28.5 |
| 50 | +31.3/+26.0 | +32.9/+25.7 | +21.3/+16.3 | +19.9/+16.7 | +4.6/+3.1 | +34.2/+37.8 | +57.6/+41.3 |
| 100 | +46.6/+36.4 | +37.3/+29.2 | +26.1/+22.2 | +18.3/+17.0 | +14.9/+14.6 | +40.8/+42.9 | +61.5/+44.3 |
| 200 | +57.8/+46.6 | +42.2/+31.1 | +26.0/+23.2 | +20.8/+20.4 | +22.1/+22.3 | +38.2/+40.6 | +62.6/+45.9 |

<!-- end id16 -->
