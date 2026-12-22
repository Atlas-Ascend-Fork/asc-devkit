# SIMT C API 总览与 VF 启动

SIMT API 基于 AI Core 硬件能力，通过 `asc_vf_call` 启动 `__simt_vf__` 子任务。每 32 个线程组成一个 Warp，Warp 内线程称为 Lane（编号 `0..31`）。

## 头文件包含

```cpp
#include "simt_api/asc_simt.h"   // 通用（非 half/bfloat16/fp8）
#include "simt_api/asc_fp16.h"   // half / half2
#include "simt_api/asc_bf16.h"   // bfloat16 / bfloat16x2_t
#include "simt_api/asc_fp8.h"    // hifloat8x2_t / float8_e4m3x2_t / float8_e5m2x2_t
```

## `asc_vf_call`（`#include "simt_api/common_functions.h"`）

```cpp
template <auto funcPtr, typename... Args>
__aicore__ inline void asc_vf_call(dim3 threadNums, Args &&...args);
```

- `funcPtr` 必须是使用 `__simt_vf__` 修饰的自由函数或类静态函数（不能是普通类成员函数）。
- `threadNums` 为 `dim3{dimx, dimy, dimz}`，总线程数 `dimx * dimy * dimz <= 2048`。
- `args` 仅支持裸指针与基本数据类型，不支持传递结构体或数组。

```cpp
__simt_vf__ __launch_bounds__(2048) inline void SimtCompute(
    __gm__ float* dst, __gm__ float* src0, __gm__ float* src1, int count)
{
    for (int idx = threadIdx.x + blockIdx.x * blockDim.x; idx < count; idx += gridDim.x * blockDim.x) {
        dst[idx] = src0[idx] + src1[idx];
    }
}

__global__ __aicore__ void SimtComputeShell(__gm__ float* x, __gm__ float* y, __gm__ float* z, const int size)
{
    asc_vf_call<SimtCompute>(dim3{1024, 1, 1}, x, y, z, size);
}
```

> 混合编程中的 SIMD 归约辅助接口（如 `asc_reduce_max_datablock`、`asc_reduce_sum_datablock`）属于 C API，请直接用 `python3 scripts/api_query.py lookup asc_reduce_sum_datablock --read` 查询带 Schema v6 注释的最新声明。
