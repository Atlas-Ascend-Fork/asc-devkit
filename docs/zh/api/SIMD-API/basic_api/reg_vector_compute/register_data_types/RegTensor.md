---
type: API
title: RegTensor
description: RegTensor寄存器是矢量计算基本单元，RegTensor位宽为VL（Vector Length），长度为256B。b64或complex32类型下，支持通过RegTrait模板参数扩展存储2VL用于复杂计算。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/register_data_types/RegTensor.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_struct_intf.h
---

# RegTensor<a name="ZH-CN_TOPIC_0000001928794188"></a>

## 产品支持情况<a name="section1550532418810"></a>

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
<!-- npu="9050" id9 -->
- Kirin9050处理器系列产品：支持
<!-- end id9 -->
<!-- npu="kirin1" id10 -->
- KirinDev0001处理器系列产品：支持
<!-- end id10 -->
<!-- npu="kirin2" id11 -->
- KirinDev0002处理器系列产品：支持
<!-- end id11 -->
<!-- npu="kirin3" id12 -->
- KirinDev0003处理器系列产品：支持
<!-- end id12 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/register_data_types/RegTensor_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

RegTensor寄存器是矢量计算基本单元，RegTensor位宽为VL（Vector Length），长度为256B。b64或complex32类型下，支持通过RegTrait模板参数扩展存储2VL用于复杂计算。

## 定义原型<a name="section620mcpsimp"></a>

```cpp
template <typename T, const RegTrait& regTrait = RegTraitNumOne> struct RegTensor;
```

## 参数说明<a name="section622mcpsimp"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :-- | :------------ |
| T | 操作数数据类型，支持的数据类型(宽度)为b8、b16、b32、b64。<br>&bull; b8：bool、int8_t、uint8_t、fp4x2_e2m1_t、fp4x2_e1m2_t、hifloat8_t、fp8_e5m2_t、fp8_e4m3fn_t、fp8_e8m0_t（fp4x2_e2m1_t、fp4x2_e1m2_t这两个b4类型在Vector侧的内存排布需要为两个一组，表现为b8类型；int4b_t也使用b8类型表达；bool数据类型只支持数据搬运）。<br>&bull; b16：int16_t、uint16_t、half、bfloat16_t。<br>&bull; b32：int32_t、uint32_t、float、complex32。<br>&bull; b64：int64_t、uint64_t、complex64。| 
| regTrait | 类型为RegTrait，支持配置为RegTraitNumOne或RegTraitNumTwo。<br>&bull; RegTraitNumOne：该RegTensor类型中包含1个相应数据类型的矢量Reg，长度为VL。支持的数据类型为：b8、b16、b32、b64。<br>&bull; RegTraitNumTwo：该RegTensor类型中包含2个相应数据类型的矢量Reg，每个矢量Reg长度为VL，总长度为2*VL。支持的数据类型为：complex32、b64。|

## 约束说明<a name="section177921451558"></a>

-   RegTensor寄存器数量上限为32。超出限制上限的寄存器数据会写入预留的8KUB内存中，可能会引起性能劣化。编译器会自动复用生命周期结束的寄存器和预留内存，若寄存器与预留内存均存在可用空间，将优先复用寄存器。
-   寄存器的生命周期限定于单个VF内部。
<!-- npu="9050,kirin1,kirin2,kirin3" id13 -->
- Kirin9050处理器系列产品、KirinDev0001处理器系列产品、KirinDev0002处理器系列产品和KirinDev0003处理器系列产品不支持complex32、complex64、b64类型。
<!-- end id13 -->

## 关键特性

-   complex32类型RegTensor存储结构

    下图为complex32在RegTraitNumOne和RegTraitNumTwo场景下RegTensor存储情况：

    **图1** RegTensor搬运complex32<a id="fig1"></a>

    ![](../../../../figures/regtensor_move_complex32.png "RegTensor搬运complex32")

    complex32是一个包含两个half（实部real、虚部imag）类型的复合类型，通常是连续存储，低位为实部高位为虚部。
    
    在RegTraitNumOne场景下，从Unified Buffer（UB，src0Addr）中以DIST_NORM模式搬运VL数据量，在RegTensor中连续存储。
    
    在RegTraitNumTwo场景下，从UB（src0Addr）中以DIST_DINTLV_B16双搬入模式读取2*VL数据量，将complex32数据交错搬运，偶数索引（实部）的元素存入reg[0]，将奇数索引（虚部）的元素存入reg[1]，数据类型为uint16_t。两个RegTensor存储512B的数据量，reg[0]存的是128个complex32的前16位（实部），reg[1]存的是128个complex32的后16位（虚部）。

-   complex64类型RegTensor存储结构

    下图为complex64在RegTraitNumOne和RegTraitNumTwo场景下RegTensor存储情况：

    **图2** RegTensor搬运complex64<a id="fig2"></a>

    ![](../../../../figures/regtensor_move_complex64.png "RegTensor搬运complex64")

    complex64是一个包含两个float（实部real、虚部imag）类型的复合类型，通常是连续存储，低位为实部高位为虚部。
    
    在RegTraitNumOne场景下，从UB（src0Addr）中以DIST_NORM模式搬运VL数据量，在RegTensor中连续存储。
    
    在RegTraitNumTwo场景下，从UB（src0Addr）中以DIST_DINTLV_B32双搬入模式读取2*VL数据量，将complex64数据交错搬运，偶数索引（实部）的元素存入reg[0]，将奇数索引（虚部）的元素存入reg[1]，数据类型为uint32_t。两个RegTensor存储512B的数据量，reg[0]存的是64个complex64的前32位（实部），reg[1]存的是64个complex64的后32位（虚部）。

-   b64类型RegTensor存储结构

    下图为b64（uint64_t、int64_t）在RegTraitNumOne和RegTraitNumTwo场景下RegTensor存储情况：

    **图3** RegTensor搬运b64<a id="fig3"></a>

    ![](../../../../figures/regtensor_move_b64.png "RegTensor搬运b64")

    在RegTraitNumOne场景下，从UB（src0Addr）中以DIST_NORM模式搬运VL数据量。
    
    在RegTraitNumTwo场景下，从UB（src0Addr）中以DIST_DINTLV_B32双搬入模式读取2*VL数据量，将b64数据交错搬运，偶数索引（低位）的元素存入reg[0]，将奇数索引（高位）的元素存入reg[1]，数据类型为b32。两个RegTensor存储512B的数据量，reg[0]存的是64个b64的前32位（低位），reg[1]存的是64个b64的后32位（高位）。

## 调用示例<a name="section1398164912391"></a>

以下示例使用`__simd_vf__`修饰符定义VF函数，在`__aicore__`函数中通过[asc_vf_call](../vf_call/asc_vf_call.md)调用。使用时需包含头文件`kernel_operator.h`。传入的UB地址须按32字节对齐，输入数据须在调用前准备就绪，输出须在VF执行完成后使用。

-   示例一：对64个uint32_t元素加1。src和dst均须至少容纳256字节。

    ```cpp
    __simd_vf__ inline void AddsVF(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src)
    {
        AscendC::Reg::RegTensor<uint32_t> reg;
        AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<uint32_t>();
        AscendC::Reg::LoadAlign(reg, src);
        AscendC::Reg::Adds(reg, reg, static_cast<uint32_t>(1), mask);
        AscendC::Reg::StoreAlign(dst, reg, mask);
    }
    ```

<!-- npu="960,950" id14 -->
- 示例二：使用RegTraitNumTwo完成uint64_t加法。适用于如下型号：

  <!-- npu="960" id15 -->
  - Ascend 960DT系列产品
  <!-- end id15 -->

  <!-- npu="950" id16 -->
  - Ascend 950PR&950DT系列产品
  <!-- end id16 -->

  每次处理64个元素；输入缓冲区容量须向上补齐到64个元素的整数倍，因为LoadAlign会读取完整寄存器的数据。dst须至少容纳count个元素，尾块通过mask控制写入。

    ```cpp
    __simd_vf__ inline void AddVF(__ubuf__ uint64_t* dstAddr, __ubuf__ uint64_t* src0Addr,
                                 __ubuf__ uint64_t* src1Addr, uint32_t count)
    {
        constexpr uint32_t elementsPerRepeat = 64; // 两个256字节寄存器容纳64个uint64_t元素
        AscendC::Reg::RegTensor<uint64_t, AscendC::Reg::RegTraitNumTwo> srcReg0;
        AscendC::Reg::RegTensor<uint64_t, AscendC::Reg::RegTraitNumTwo> srcReg1;
        AscendC::Reg::RegTensor<uint64_t, AscendC::Reg::RegTraitNumTwo> dstReg;
        const uint32_t repeatTimes = count / elementsPerRepeat + (count % elementsPerRepeat != 0);
        for (uint16_t i = 0; i < repeatTimes; ++i) {
            auto mask = AscendC::Reg::UpdateMask<uint64_t, AscendC::Reg::RegTraitNumTwo>(count);
            AscendC::Reg::LoadAlign(srcReg0, src0Addr + i * elementsPerRepeat);
            AscendC::Reg::LoadAlign(srcReg1, src1Addr + i * elementsPerRepeat);
            AscendC::Reg::Add(dstReg, srcReg0, srcReg1, mask);
            AscendC::Reg::StoreAlign(dstAddr + i * elementsPerRepeat, dstReg, mask);
        }
    }
    ```
<!-- end id14 -->
