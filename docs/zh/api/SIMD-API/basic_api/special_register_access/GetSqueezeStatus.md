---
type: API
title: GetSqueezeStatus
description: 头文件路径为："basic_api/kernel_operator_sys_var_intf.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/special_register_access/GetSqueezeStatus.md
  role: primary
created_at: '2026-12-24T12:38:36Z'
updated_at: '2026-12-24T12:38:36Z'
platforms:
- '950'
source_headers:
- include/basic_api/kernel_operator_sys_var_intf.h
---

# GetSqueezeStatus

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/special_register_access/GetSqueezeStatus_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_sys_var_intf.h"`。

读取AR特殊寄存器中保存的squeeze有效数据长度，返回值类型为`int64_t`，单位为字节。与[SqueezeAndStoreUnalign](../reg_vector_compute/compare_and_select/SqueezeAndStoreUnalign.md)配合使用时，返回本组连续搬出的累计有效数据字节数。

## 函数原型

```cpp
__aicore__ inline int64_t GetSqueezeStatus()
```

## 参数说明

无

## 返回值说明

返回`int64_t`类型的AR寄存器值，单位为字节。

## 约束说明

- 仅支持在VF函数外调用，命名空间为`AscendC`，函数修饰符为`__aicore__`。
- 每组连续搬出前，先调用[SqueezeAndStoreUnalignInit](../reg_vector_compute/compare_and_select/SqueezeAndStoreUnalignInit.md)清零AR寄存器，再调用`SqueezeAndStoreUnalign`完成筛选搬出。

## 调用示例

如下示例先将256个`float`数据从GM搬入UB，再通过[SqueezeAndStoreUnalign](../reg_vector_compute/compare_and_select/SqueezeAndStoreUnalign.md)筛选每4个元素中的第1个并连续搬出。VF执行完成并通过`V_S`事件同步后，调用`GetSqueezeStatus`获取AR寄存器记录的累计有效数据字节数，最后将64个筛选结果搬回GM。

示例中的`xGm`和`yGm`为已初始化的`AscendC::GlobalTensor<float>`，分别指向256个输入元素和64个输出元素。

```cpp
template <typename T>
__simd_vf__ inline void SqueezeVF(__ubuf__ T* xAddr, __ubuf__ T* yAddr, uint32_t repeatTimes, uint32_t oneRepeatSize)
{
    AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::M4>();
    AscendC::Reg::RegTensor<T> xReg;
    AscendC::Reg::RegTensor<T> yReg;
    AscendC::Reg::UnalignRegForStore ureg;
    AscendC::Reg::SqueezeAndStoreUnalignInit();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(xReg, xAddr, oneRepeatSize);
        AscendC::Reg::SqueezeAndStoreUnalign(yAddr, yReg, ureg, xReg, mask);
    }
    AscendC::Reg::SqueezeAndStoreUnalignFinalize(yAddr, ureg);
}

__aicore__ inline void Process()
{
    AscendC::LocalMemAllocator<AscendC::Hardware::UB> ubAllocator;
    AscendC::LocalTensor<float> xLocal = ubAllocator.Alloc<float, 256>();
    AscendC::LocalTensor<float> yLocal = ubAllocator.Alloc<float, 64>();

    AscendC::DataCopy(xLocal, xGm, 256);
    AscendC::SetFlag<AscendC::HardEvent::MTE2_V>(EVENT_ID0);
    AscendC::WaitFlag<AscendC::HardEvent::MTE2_V>(EVENT_ID0);

    __ubuf__ float* xAddr = reinterpret_cast<__ubuf__ float*>(xLocal.GetPhyAddr());
    __ubuf__ float* yAddr = reinterpret_cast<__ubuf__ float*>(yLocal.GetPhyAddr());
    constexpr uint32_t oneRepeatSize = AscendC::GetVecLen() / sizeof(float);
    uint16_t repeatTimes = 256 / oneRepeatSize;

    asc_vf_call<SqueezeVF<float>>(xAddr, yAddr, repeatTimes, oneRepeatSize);
    AscendC::SetFlag<AscendC::HardEvent::V_S>(EVENT_ID0);
    AscendC::WaitFlag<AscendC::HardEvent::V_S>(EVENT_ID0);
    int64_t arNum = AscendC::GetSqueezeStatus();
    // 可通过printf打印
    AscendC::printf("arNum的值为:%lld\n", arNum);

    AscendC::SetFlag<AscendC::HardEvent::S_MTE3>(EVENT_ID0);
    AscendC::WaitFlag<AscendC::HardEvent::S_MTE3>(EVENT_ID0);
    AscendC::DataCopy(yGm, yLocal, 64);
}
```

结果示例如下：

```text
输入256个float的数据(xLocal): [1.0 1.0 1.0 ... ] // 数据为全1.0的数
输出64个float的数据(yLocal): [1.0 1.0 1.0 ... ] // 数据为全1.0的数
arNum的值为:256
```
