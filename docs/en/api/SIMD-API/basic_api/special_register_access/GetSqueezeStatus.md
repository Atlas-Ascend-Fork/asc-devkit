# GetSqueezeStatus

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T06:40:07.975Z pushedAt=2026-12-28T11:34:27.498Z nl=2 -->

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
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"basic_api/kernel_operator_sys_var_intf.h"`.

Reads the valid data length of squeeze stored in the AR special register. The return value type is `int64_t`, and the unit is byte. When used together with [SqueezeAndStoreUnalign](../reg_vector_compute/compare_and_select/SqueezeAndStoreUnalign.md), it returns the cumulative valid data byte count of this group's continuous output.

## Prototype

```cpp
__aicore__ inline int64_t GetSqueezeStatus()
```

## Parameters

None

## Return Value

Returns the AR register value of type `int64_t`, in bytes.

## Constraints

- It can be called only outside VF functions. The namespace is `AscendC`, and the function modifier is `__aicore__`.
- Before each group continuous output, call [SqueezeAndStoreUnalignInit](../reg_vector_compute/compare_and_select/SqueezeAndStoreUnalignInit.md) to clear the AR register, and then call `SqueezeAndStoreUnalign` to complete the filter output.

## Examples

The following example first moves 256 `float` data elements from GM to UB, and then filters the first of every four elements via [SqueezeAndStoreUnalign](../reg_vector_compute/compare_and_select/SqueezeAndStoreUnalign.md) and outputs them continuously. After the VF execution completes and is synchronized via the `V_S` event, `GetSqueezeStatus` is called to obtain the cumulative valid data byte count recorded in the AR register, and finally the 64 filter results are moved back to GM.

In the example, `xGm` and `yGm` are initialized `AscendC::GlobalTensor<float>`, pointing to 256 input elements and 64 output elements respectively.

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
    // Can be printed via printf.
    AscendC::printf("arNum value is :%lld\n", arNum);

    AscendC::SetFlag<AscendC::HardEvent::S_MTE3>(EVENT_ID0);
    AscendC::WaitFlag<AscendC::HardEvent::S_MTE3>(EVENT_ID0);
    AscendC::DataCopy(yGm, yLocal, 64);
}
```

The result is as follows:

```text
Input 256 float data elements (xLocal): [1.0 1.0 1.0 ... ] // Data is all 1.0.
Output 64 float data elements (yLocal): [1.0 1.0 1.0 ... ] // Data is all 1.0.
arNum value: 256
```
