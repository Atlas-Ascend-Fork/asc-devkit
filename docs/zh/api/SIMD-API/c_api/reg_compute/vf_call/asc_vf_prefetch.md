---
okftype: reference.api
description: "预取SIMD VF指令，降低正式调用时指令缓存未命中造成的取指等待，仅在950的AIV上生效，限__aicore__执行空间。"
tag:
  - roles: [control]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/vf_call/asc_vf_call.md
    kind: related
    condition: "预取后通过asc_vf_call正式启动同一个SIMD VF"
version: ">=9.3.0-beta.1"
version_changes: []
---
# asc_vf_prefetch

## 产品支持情况

<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：不支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：不支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->

## 功能说明

头文件路径为：`"utils/base/helpers.h"`。

提前预取SIMD Vector Function（VF）的指令，降低正式调用VF时因指令缓存（ICache）未命中造成的取指等待。通常在Kernel入口、数据搬运之前调用本接口，随后执行数据搬运、同步等与VF无关的指令，再通过[asc_vf_call](asc_vf_call.md)正式调用同一个VF。

> [!CAUTION]注意
> 本接口是以优化空间换取取指延迟的显式取舍。只有当VF调用时的取指等待已被确定为性能瓶颈，且预取距离足够时才值得使用。预取不保证性能提升，应结合实际算子评估。

## 函数原型

```cpp
template <auto Func>
__aicore__ inline void asc_vf_prefetch()
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| Func | 非类型模板参数，目标为使用`__simd_vf__`修饰的函数。支持函数名、函数取地址、转换为`void *`的函数地址，以及指向SIMD VF的`constexpr`函数指针。具体形式见约束说明。 |

## 返回值说明

无

## 约束说明

- 本接口仅在AIV上生效，在AIC中调用时不执行任何操作。
- 本接口仅支持在`__aicore__`执行空间内调用，不支持在`__simd_vf__`或`__simt_vf__`执行空间内调用。
- 模板参数`Func`需满足以下约束，具体形式及支持情况见[表2](#template_argument_support)：
    - 必须且只能提供一个编译期确定的SIMD VF地址作为模板实参，且模板参数不支持运行时函数指针。
    - 模板参数`Func`对应的函数必须使用`__simd_vf__`修饰。
    - 支持非成员函数、类静态函数、命名空间中的函数和函数模板的具体特化，不支持类非静态成员函数。
    - 支持通过函数名、函数取地址、转换为`void *`的函数地址或`constexpr`函数指针指定目标VF。
    - 必须能够确定唯一的目标VF，不支持直接传入存在多个重载的函数名或未指定模板实参的函数模板。
- 本接口与对应VF正式调用之间需要保留适当距离。距离过近时，正式调用可能发生在预取完成之前；距离过远时，预取的指令可能被后续取指覆盖。通常建议放在Kernel入口、数据搬运之前。

**表2** 模板实参支持情况<a id="template_argument_support"></a>

[表2](#template_argument_support)中的调用均位于AIV的`__aicore__`执行空间。模板参数`Func`对应函数的修饰符以表中说明为准，未单独说明时使用`__simd_vf__`修饰。不满足模板实参约束时，编译失败。

| 模板实参形式 | 调用示例或说明 | 是否支持 |
| --- | --- | --- |
| 函数名 | `asc_vf_prefetch<vf_add>()` | 支持 |
| 函数取地址 | `asc_vf_prefetch<&vf_add>()` | 支持 |
| 转换为`void *`的函数地址 | `asc_vf_prefetch<(void *)vf_add>()` | 支持 |
| 运行时函数指针 | `ptr`的值来自运行时参数，调用`asc_vf_prefetch<ptr>()` | 不支持 |
| 模板参数`Func`对应函数的修饰符 | `vf_add`必须使用`__simd_vf__`修饰 | 未使用`__simd_vf__`修饰时不支持 |
| 多个模板实参 | `asc_vf_prefetch<vf_add, vf_abs>()` | 不支持 |
| 重载函数名 | `vf_add`存在多个重载，直接调用`asc_vf_prefetch<vf_add>()` | 不支持 |
| 类静态函数 | `asc_vf_prefetch<StaticVf::vf_add>()` | 支持 |
| 类非静态成员函数 | `asc_vf_prefetch<&MemberVf::vf_add>()` | 不支持 |
| 函数模板的具体特化 | `asc_vf_prefetch<vf_add<float>>()` | 支持 |
| 未指定模板实参的函数模板 | `vf_add`为函数模板，调用`asc_vf_prefetch<vf_add>()` | 不支持 |
| 命名空间函数 | `asc_vf_prefetch<named_vf::vf_add>()` | 支持 |
| `constexpr`函数指针 | 定义`constexpr auto ptr = &vf_add;`后调用`asc_vf_prefetch<ptr>()` | 支持 |

## 调用示例

本示例在Kernel入口调用本接口预取加法VF，然后通过[asc_lock](../../sync/intra_core_sync/asc_lock.md)与[asc_unlock](../../sync/intra_core_sync/asc_unlock.md)依次控制搬入、VF计算和搬出流水，最后调用`asc_sync()`等待全部流水完成后返回。Host校验全部64个`float`元素的加法结果。

<!-- npu="950" id8 -->
将代码保存为`example.asc`，针对Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`），编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/base/helpers.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t ELEMENTS = 64;
constexpr uint32_t BYTES = ELEMENTS * sizeof(float);
constexpr uint32_t UB_ALIGNMENT = 32;
constexpr int32_t DEVICE_ID = 0;

__simd_vf__ inline void vf_add(__ubuf__ float* dst, __ubuf__ float* src0, __ubuf__ float* src1)
{
    vector_float dst_reg;
    vector_float src0_reg;
    vector_float src1_reg;
    uint32_t count = ELEMENTS;
    vector_bool mask = asc_update_mask_b32(count);
    asc_loadalign(src0_reg, src0);
    asc_loadalign(src1_reg, src1);
    asc_add(dst_reg, src0_reg, src1_reg, mask);
    asc_storealign(dst, dst_reg, mask);
}

__aicore__ inline void compute(__gm__ float* output, __gm__ float* src0, __gm__ float* src1)
{
    asc_vf_prefetch<vf_add>();
    asc_init();
    __ubuf__ float x[ELEMENTS] __attribute__((aligned(UB_ALIGNMENT)));
    __ubuf__ float y[ELEMENTS] __attribute__((aligned(UB_ALIGNMENT)));
    __ubuf__ float z[ELEMENTS] __attribute__((aligned(UB_ALIGNMENT)));
    constexpr uint8_t MUTEX_ID = 1;
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(x, src0, BYTES);
    asc_copy_gm2ub_align(y, src1, BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    // 仅阻塞计算流水，等待输入搬入完成。
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<vf_add>(z, x, y);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, z, BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);

    asc_sync();
}

__global__ __vector__ void prefetch_kernel(__gm__ float* output, __gm__ float* src0, __gm__ float* src1)
{
    compute(output, src0, src1);
}

bool check_acl(aclError status, const char* operation)
{
    if (status == ACL_SUCCESS) {
        return true;
    }
    std::cerr << operation << " failed: " << status << std::endl;
    return false;
}

struct Runtime {
    bool initialized = false;
    bool device_set = false;
    float* src0 = nullptr;
    float* src1 = nullptr;
    float* output = nullptr;
    bool cleanup_ok = true;

    void close()
    {
        if (device_set) {
            cleanup_ok &= check_acl(aclrtSynchronizeDevice(), "aclrtSynchronizeDevice");
        }
        if (output != nullptr) {
            cleanup_ok &= check_acl(aclrtFree(output), "aclrtFree output");
            output = nullptr;
        }
        if (src1 != nullptr) {
            cleanup_ok &= check_acl(aclrtFree(src1), "aclrtFree src1");
            src1 = nullptr;
        }
        if (src0 != nullptr) {
            cleanup_ok &= check_acl(aclrtFree(src0), "aclrtFree src0");
            src0 = nullptr;
        }
        if (device_set) {
            cleanup_ok &= check_acl(aclrtResetDevice(DEVICE_ID), "aclrtResetDevice");
            device_set = false;
        }
        if (initialized) {
            cleanup_ok &= check_acl(aclFinalize(), "aclFinalize");
            initialized = false;
        }
    }

    ~Runtime() { close(); }
};

bool run_example(Runtime& runtime)
{
    std::vector<float> src0(ELEMENTS), src1(ELEMENTS), output(ELEMENTS), golden(ELEMENTS);
    for (uint32_t i = 0; i < ELEMENTS; ++i) {
        src0[i] = static_cast<float>(i);
        src1[i] = static_cast<float>(ELEMENTS - i);
        golden[i] = src0[i] + src1[i];
    }
    runtime.initialized = check_acl(aclInit(nullptr), "aclInit");
    if (!runtime.initialized) {
        return false;
    }
    runtime.device_set = check_acl(aclrtSetDevice(DEVICE_ID), "aclrtSetDevice");
    if (!runtime.device_set) {
        return false;
    }
    if (!check_acl(
            aclrtMalloc(reinterpret_cast<void**>(&runtime.src0), BYTES, ACL_MEM_MALLOC_HUGE_FIRST), "malloc src0") ||
        !check_acl(
            aclrtMalloc(reinterpret_cast<void**>(&runtime.src1), BYTES, ACL_MEM_MALLOC_HUGE_FIRST), "malloc src1") ||
        !check_acl(
            aclrtMalloc(reinterpret_cast<void**>(&runtime.output), BYTES, ACL_MEM_MALLOC_HUGE_FIRST),
            "malloc output")) {
        return false;
    }
    if (!check_acl(aclrtMemcpy(runtime.src0, BYTES, src0.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE), "copy src0") ||
        !check_acl(aclrtMemcpy(runtime.src1, BYTES, src1.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE), "copy src1")) {
        return false;
    }
    prefetch_kernel<<<1, 0>>>(runtime.output, runtime.src0, runtime.src1);
    if (!check_acl(aclrtSynchronizeDevice(), "aclrtSynchronizeDevice") ||
        !check_acl(
            aclrtMemcpy(output.data(), BYTES, runtime.output, BYTES, ACL_MEMCPY_DEVICE_TO_HOST), "copy output")) {
        return false;
    }
    // 输入和结果均为可精确表示的整数，此处使用精确比较。
    return output == golden;
}
} // namespace

int main()
{
    Runtime runtime;
    const bool computed = run_example(runtime);
    runtime.close();
    const bool passed = computed && runtime.cleanup_ok;
    std::cout << (passed ? "[Success] asc_vf_prefetch passed." : "[Failed] asc_vf_prefetch failed.") << std::endl;
    return passed ? 0 : 1;
}
```
