# Reg Vector Computation Programming<a name="ZH-CN_TOPIC_0000002509863892"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T13:08:58.322Z pushedAt=2026-12-29T02:20:27.238Z nl=2 -->

This document describes how to use the basic APIs (C++ template APIs) to write Reg vector computation code. The basic APIs and [Reg Vector Computation Programming (Language Extension C API)](../c_pointer_programming/reg_vector_computation.md) describe the same set of Reg vector hardware capabilities with identical functional semantics. The main differences lie in API naming, type expressions, and the way configurable parameters are expressed.

For content unrelated to API naming, such as the hardware principles of Reg vector programming, memory hierarchy, VF function execution domain, pipeline synchronization, Hardware Loop, and VF fusion, see [Reg Vector Computation Programming (Language Extension C API)](../c_pointer_programming/reg_vector_computation.md). This document only describes the API positioning, template parameters, data type system, API classification, and typical calling methods of the basic APIs.

## Basic API Positioning<a name="section_part1"></a>

The basic Reg vector computation APIs are located in the `AscendC::Reg` namespace and are C++ template-based wrappers of the language extension C APIs. The basic API does not change the Reg vector computation programming model: you still need to enter the `__simd_vf__` function through `asc_vf_call` in the `__aicore__` domain, and complete `Load` -> `Compute` -> `Store` within the VF function.

The main features of the basic API are as follows:

- Use C++ types to express register objects, such as `RegTensor<T>`, `MaskReg`, `AddrReg`, `UnalignRegForLoad`, and `UnalignRegForStore`. For the mapping, see [Data Objects and Register Types](#section_part4).
- Use template parameters to express configurations such as data type, movement mode, and PostUpdate mode.
- Most APIs can automatically deduce the register type from parameters.
- The transfer APIs can connect to `LocalTensor`. They can support not operating on the Unified Buffer (UB) address, or the outer `__aicore__` code can obtain the UB physical address from `LocalTensor::GetPhyAddr()` and then pass it to the Reg transfer API in the VF function.
- Some computation APIs provide the `MaskMergeMode` template parameter to control how elements not selected by the mask are written to the destination register.

> 📌 **Note**:
>
> 1. The basic APIs and C APIs provide the same functionality. If you need to understand model-level content such as "why Reg vector programming is needed", "the relationship between registers and UB/GM", and "which scenarios require synchronization", read the C API version of the document directly.
>
> 2. The transfer APIs support the `LocalTensor` parameter, which will be provided in a later version and is not yet supported.

## Mapping with C APIs<a name="section_part2"></a>

The core difference between the basic APIs and C APIs lies in their expression forms.

| Dimension | Basic API (C++ Template) | C API (Language Extension) |
| --- | --- | --- |
| Namespace/Prefix | `AscendC::Reg::*` | `asc_*` |
| Naming Style | `LoadAlign`, `StoreUnalignPost` | `asc_loadalign`, `asc_storeunalign_post` |
| Vector data register | `RegTensor<T>` | `vector_float`, `vector_half`, `vector_int32_t`, etc. |
| Mask register | `MaskReg` | `vector_bool` |
| Address Register | `AddrReg` | `addr_reg` |
| Unaligned move-in/out register | `UnalignRegForLoad` / `UnalignRegForStore` | `vector_load_unalign` / `vector_store_unalign` |
| Data Type Selection | Template parameter `T`, usually deducible from arguments | Type name or API suffix, such as `_b8`, `_b16`, `_b32` |
| PostUpdate | `PostLiteral` template parameter | API name suffix, such as `_postupdate` |
| Mask Merge Mode | `MaskMergeMode` template parameter | Not yet supported |

Common API mappings are as follows:

| Function | Basic API | C API |
| --- | --- | --- |
| Create a full mask | `CreateMask<T, MaskPattern::ALL>()` | `asc_create_mask_b*()` |
| Update the tail block mask | `UpdateMask<T>(count)` | `asc_update_mask_b*()` |
| Create an address register | `CreateAddrReg<T>(...)` | `asc_update_addr_reg_b*()` |
| General move-in/out | `Load` / `Store` | `asc_load` / `asc_store` |
| Aligned move-in/out | `LoadAlign` / `StoreAlign` | `asc_loadalign` / `asc_storealign` |
| Unaligned move-in | `LoadUnalignPre` + `LoadUnalign` | `asc_loadunalign_pre` + `asc_loadunalign` |
| Unaligned move-out | `StoreUnalign` + `StoreUnalignPost` | `asc_storeunalign` + `asc_storeunalign_post` |
| Pipeline synchronization | `LocalMemBar<src, dst>()` | `asc_mem_bar(...)` |

## Template Parameter System<a name="section_part3"></a>

The basic APIs consolidate the capabilities expressed by "suffixes, enums, and special API names" in the C APIs into template parameters. Common template parameters are as follows.

| Template Parameter | Description | Typical Value/Type | Common API |
| --- | --- | --- | --- |
| `T` | Data Type | `float`, `half`, `int32_t`, etc. | `RegTensor<T>`, `LoadAlign<T>`, `Add<T>` |
| `PostLiteral` | Whether to update the UB address after transfer | `POST_MODE_NORMAL`, `POST_MODE_UPDATE` | `LoadAlign`, `StoreAlign`, `LoadUnalign`, `StoreUnalign` |
| `LoadDist` | Move-in mode | `DIST_NORM`, broadcast-type values, etc. | `LoadAlign` |
| `StoreDist` | Move-out mode | Normal move-out, first-element move-out, pack-type values, etc. | `StoreAlign` |
| `MaskMergeMode` | How to handle elements not selected by the mask | `ZEROING`, `MERGING` | Some computation APIs, such as Add |
| Computation mode enumeration | Specify the algorithm or computation variant | For example, `ReduceType`, `PairReduce`, etc. | Reduction, compound computation, etc. |

### Data Type Template Parameters

The basic APIs use `RegTensor<T>` to express a vector data register. `T` determines how the elements in the register are interpreted, while the register width is still determined by the hardware VL. For example, when VL is 256B, `RegTensor<float>` can represent 64 `float` elements, and `RegTensor<half>` can represent 128 `half` elements.

```cpp
AscendC::Reg::RegTensor<float> srcReg;
AscendC::Reg::RegTensor<float> dstReg;

AscendC::Reg::LoadAlign(srcReg, srcAddr);
AscendC::Reg::Add(dstReg, srcReg, srcReg, mask);
```

When an API parameter already contains `RegTensor<T>`, the template parameter `T` can usually be deduced by the compiler. When a specific mode or conversion API is used, or when ambiguity needs to be eliminated, it can be specified explicitly.

### Movement Mode Template Parameters

The basic APIs use template parameters such as `LoadDist`, `StoreDist`, and `PostLiteral` to express the movement mode.

```cpp
// Aligned load, using the LoadDist template parameter
AscendC::Reg::LoadAlign<float, AscendC::Reg::LoadDist::DIST_BRC_B32>(srcReg, srcAddr);

// PostUpdate aligned load. The API updates srcAddr after execution.
AscendC::Reg::LoadAlign<float, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg, srcAddr, stride);

// Aligned store, using the StoreDist template parameter
AscendC::Reg::StoreAlign<float, AscendC::Reg::StoreDist::DIST_FIRST_ELEMENT_B32>(dstAddr, dstReg, mask);
```

### MaskMergeMode Template Parameters

Some Reg computation APIs provide the `MaskMergeMode` template parameter, which describes how elements not selected by the mask are handled in the destination register:

- `MaskMergeMode::ZEROING`: Elements not selected by the mask are set to zero in `dstReg`.
- `MaskMergeMode::MERGING`: Elements not selected by the mask retain their original values in `dstReg`.

```cpp
AscendC::Reg::Add<T, AscendC::Reg::MaskMergeMode::ZEROING>(dstReg, src0Reg, src1Reg, mask);

AscendC::Reg::Add<T, AscendC::Reg::MaskMergeMode::MERGING>(dstReg, src0Reg, src1Reg, mask);
```

> 📌 **Note**: `MaskMergeMode` is supported only by some API forms and is implemented by software simulation. In actual use, refer to the function prototype and parameter description in the specific API document. For scenarios where the old values of unselected elements do not need to be retained, use the default `ZEROING` semantics.

## Data Objects and Register Types<a name="section_part4"></a>

The basic APIs use C++ types to express the register resources in Reg vector programming.

| Register Classification | Basic API Type | Purpose |
| --- | --- | --- |
| Vector data register | `RegTensor<T, regTrait>` | Stores vector data of VL or multiple-VL length and serves as the primary source/destination operand of computation APIs. |
| Mask register | `MaskReg` | Controls which elements participate in computation and can also carry comparison, logic, and other results. |
| Address Register | `AddrReg` | Stores the UB access offset and is suitable for transfer scenarios such as fixed stride and multi-dimensional indexing. |
| Unaligned Transfer In Register | `UnalignRegForLoad` | Temporary buffer for consecutive unaligned transfer in. |
| Unaligned Transfer Out Register | `UnalignRegForStore` | Temporary buffer for consecutive unaligned transfer out. |

Register objects such as `RegTensor` and `MaskReg` can only be used as a whole and cannot be accessed element by element in the manner of a C++ array. For the related hardware meaning, width, and mask bit correspondence, see the "Register Types and Application" section in [Reg Vector Computation Programming (Language Extension C API)](../c_pointer_programming/reg_vector_computation.md).

### Connecting to LocalTensor

The Reg vector movement APIs actually access UB addresses. In tensor-based Cpp programming, the outer layer typically uses `LocalTensor` to manage UB data.

```cpp
template <typename T>
__aicore__ inline void Compute()
{
    AscendC::LocalTensor<T> dst = ubAllocator.Alloc<T, TILE_LENGTH>();
    // Parameter computation, etc.
    ......
    asc_vf_call<AddVF<T>>(dst, src0, src1, oneRepeatSize, repeatTimes);
    // Tail processing
    ......
}
```

This approach allows the basic API to connect with the `LocalTensor` flow in `__aicore__`.

> 📌 **Note**: When using LocalTensor as a VF function parameter, you cannot use a reference LocalTensor &. This is because `__aicore__` and `__simd_vf__` are two mutually isolated execution domains, and access by reference across execution domains is not possible.

## Features<a name="section_part5"></a>

### Register Construction

#### Creating a Mask

[`CreateMask`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/register_data_types/MaskReg.md) is used to create a `MaskReg` with a fixed pattern, and [`UpdateMask`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/register_data_types/MaskReg.md) is used to generate a tail block mask based on the number of remaining elements.

```cpp
AscendC::Reg::MaskReg fullMask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALL>();

AscendC::Reg::MaskReg mask = AscendC::Reg::UpdateMask<T>(remainCount);
```

`UpdateMask<T>(remainCount)` is suitable for tail block processing in a VF loop. Its semantics are consistent with those of `asc_update_mask_b*` in the C API.

#### Creating an Address Register

[`CreateAddrReg`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/register_data_types/AddrReg.md) is used to create an `AddrReg` that stores the UB offset, supporting up to four levels of loop jumps.

```cpp
AscendC::Reg::AddrReg aReg;
for(uint16_t i = 0;i < extent1; i++){
    for(uint16_t j = 0;j < extent2; j++){
        for(uint16_t k = 0;k < extent3; k++){
            for(uint16_t m = 0;m < extent4; m++){
                aReg = AscendC::Reg::CreateAddrReg(i, const1, j, const2, k, const3, m, const4);
                AscendC::Reg::LoadAlign(srcReg, srcAddr, aReg);
            }
        }
    }
}
```

### Data Movement

#### General Movement

`Load`/`Store` do not require users to distinguish whether the UB address is 32-byte-aligned, making them suitable for scenarios where aligned and unaligned addresses need to be handled uniformly.

```cpp
AscendC::Reg::Load(srcReg, srcAddr);
AscendC::Reg::Store(dstAddr, dstReg);
AscendC::Reg::Store(dstAddr, dstReg, count);
```

General load/store is a software wrapper. When performance is critical and the address meets the alignment condition, use aligned load/store first.

#### Aligned Movement

[`LoadAlign`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_load/LoadAlign_continuous.md) / [`StoreAlign`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreAlign_continuous.md) are suitable for consecutive transfer in/out when the UB address meets the alignment requirement, and are the most common transfer APIs in Reg vector programming. During transfer, operations such as data layout can be performed along the way according to the built-in functions. For details, see the corresponding API sections.

```cpp
AscendC::Reg::LoadAlign(srcReg, srcAddr);
AscendC::Reg::StoreAlign(dstAddr, dstReg, mask);
```

#### Unaligned Movement

Consecutive unaligned transfer in is implemented by combining [`LoadUnalignPre`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_load/LoadUnalign_continuous.md) and [`LoadUnAlign`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_load/LoadUnalign_continuous.md); consecutive unaligned transfer out is implemented by combining [`StoreUnAlign`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreUnalign_continuous.md) and [`StoreUnalignPost`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreUnalign_continuous.md).

```cpp
AscendC::Reg::UnalignRegForLoad loadUreg;
AscendC::Reg::UnalignRegForStore storeUreg;

AscendC::Reg::LoadUnalignPre(loadUreg, srcAddr);
for (uint16_t i = 0; i < repeatTimes; ++i) {
    AscendC::Reg::LoadUnalign(srcReg, loadUreg, srcAddr, postUpdateStride);
    // Reg computation
    ...
    AscendC::Reg::StoreUnalign(dstAddr, dstReg, storeUreg, postUpdateStride);
}
AscendC::Reg::StoreUnalignPost(dstAddr, storeUreg, 0);
```

### Vector Computation

Vector computation APIs directly operate on `RegTensor<T>` or `MaskReg`, and usually carry a `MaskReg mask` to control the valid elements.

#### `RegTensor<T>` and `RegTensor<T>` Computation

The basic arithmetic APIs perform element-wise computation between registers, and the scalar arithmetic APIs perform element-wise computation between a register and a scalar.

```cpp
AscendC::Reg::Add(dstReg, src0Reg, src1Reg, mask);
AscendC::Reg::Mul(dstReg, src0Reg, src1Reg, mask);
AscendC::Reg::Adds(dstReg, srcReg, scalarValue, mask);
AscendC::Reg::Muls(dstReg, srcReg, scalarValue, mask);
```

#### `MaskReg` Computation

Logical APIs can operate on `RegTensor` or `MaskReg`; comparison APIs usually output the comparison result, and selection APIs choose between two source operands based on the mask.

```cpp
AscendC::Reg::And(dstMaskReg, src0MaskReg, src1MaskReg, mask);
AscendC::Reg::Compare(cmpMaskReg, src0Reg, src1Reg, mask);
AscendC::Reg::Select(dstReg, src0Reg, src1Reg, cmpMaskReg, mask);
```

These APIs often have more template parameters or restrictions. It is recommended that you refer to the corresponding API page when using them.

### Synchronization Control

The basic API uses [`LocalMemBar`](../../../../../api/SIMD-API/basic_api/reg_vector_compute/sync_control/LocalMemBar.md) to express the synchronization constraint on UB access pipeline within the VF.

```cpp
AscendC::Reg::Store(dstAddr, dstReg);
AscendC::Reg::LocalMemBar<AscendC::Reg::MemType::VEC_STORE,
                          AscendC::Reg::MemType::VEC_LOAD>();
AscendC::Reg::Load(srcReg, dstAddr);
```

When synchronization is required is independent of the API naming. For the judgment rules, see the "Pipeline Synchronization" section in [Reg Vector Computation Programming (Language Extension C API)](../c_pointer_programming/reg_vector_computation.md).

## Programming Example<a name="section_part6"></a>

The following example shows the typical calling method of the basic APIs. The outer `__aicore__` function is still responsible for `LocalTensor` management, and the VF function uses the Reg basic APIs to complete data copy-in, computation, and data copy-out.

```cpp
template <typename T>
__simd_vf__ inline void AddVFv1(AscendC::LocalTensor<T> dst,
                              AscendC::LocalTensor<T> src0,
                              AscendC::LocalTensor<T> src1,
                              uint32_t oneRepeatSize,
                              uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> src0Reg;
    AscendC::Reg::RegTensor<T> src1Reg;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask =
        AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALL>();

    for (uint16_t i = 0; i < repeatTimes; ++i) {
        uint32_t offset = i * oneRepeatSize;
        AscendC::Reg::LoadAlign(src0Reg, src0 + offset);
        AscendC::Reg::LoadAlign(src1Reg, src1 + offset);
        AscendC::Reg::Add(dstReg, src0Reg, src1Reg, mask);
        AscendC::Reg::StoreAlign(dst + offset, dstReg, mask);
    }
}

template <typename T>
__simd_vf__ inline void AddVFv2(__ubuf__ float* dstAddr,
                                __ubuf__ float* src0Addr,
                                __ubuf__ float* src1Addr,
                                uint32_t oneRepeatSize,
                                uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> src0Reg;
    AscendC::Reg::RegTensor<T> src1Reg;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask =
        AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALL>();

    for (uint16_t i = 0; i < repeatTimes; ++i) {
        uint32_t offset = i * oneRepeatSize;
        AscendC::Reg::LoadAlign(src0Reg, src0Addr + offset);
        AscendC::Reg::LoadAlign(src1Reg, src1Addr + offset);
        AscendC::Reg::Add(dstReg, src0Reg, src1Reg, mask);
        AscendC::Reg::StoreAlign(dstAddr + offset, dstReg, mask);
    }
}

template <typename T>
__aicore__ inline void Compute()
{
    AscendC::LocalTensor<T> dst = ubAllocator.Alloc<T, TILE_LENGTH>();

    constexpr uint32_t oneRepeatSize = 256 / sizeof(T);
    uint16_t repeatTimes = TILE_LENGTH / oneRepeatSize;
    // Use LocalTensor as a parameter.
    asc_vf_call<AddVFv1<T>>(dst, src0, src1, oneRepeatSize, repeatTimes);
    
    __ubuf__ T* dstAddr = (__ubuf__ T*)dst.GetPhyAddr();
    __ubuf__ T* src0Addr = (__ubuf__ T*)src0.GetPhyAddr();
    __ubuf__ T* src1Addr = (__ubuf__ T*)src1.GetPhyAddr();
    // Use the UB address as a parameter.
    asc_vf_call<AddVFv2<T>>(dstAddr, src0Addr, src1Addr, oneRepeatSize, repeatTimes);
}
```

If you need to process the tail block, you can use `UpdateMask<T>` in the VF loop:

```cpp
uint32_t remainCount = count;
for (uint16_t i = 0; i < repeatTimes; ++i) {
    AscendC::Reg::MaskReg mask = AscendC::Reg::UpdateMask<T>(remainCount);
    // Load / Compute / Store
}
```

## Summary<a name="section_part7"></a>

The basic APIs and C APIs describe the same set of Reg vector computation capabilities, and their programming models and hardware semantics remain consistent. The basic APIs differ mainly in the API expression: they organize APIs through the `AscendC::Reg::*` namespace, use C++ register types to describe the data objects inside the VF, and carry configurations such as data type, movement mode, and computation mode through template parameters. When interfacing with `LocalTensor`, you can directly pass `LocalTensor` as a parameter to a VF function in an `__aicore__` function, or obtain the UB address through `LocalTensor::GetPhyAddr()` and pass it to the VF function, and then use the Reg movement APIs inside the VF function to complete the access.

## Extended Tensor Programming Paradigm

This section describes the positioning, data objects, and primary features of the Tensor API vector APIs, and uses one-dimensional vector addition and multi-block computation to illustrate how these capabilities are combined into vector operators. This section uses the tensor construction, move, and synchronization APIs in `asc::te`, and the experimental Reg vector APIs in `asc::te::experimental`. For the products, data types, and constraints supported by each API, the corresponding API reference prevails.

### API Positioning

The Tensor API vector interface describes the storage location and layout of data through tensors, carries register data and its active element mask through `reg_tensor<T>`, and completes register data move-in, vector computation, and result move-out within the SIMD VF. Developers use tensors and coordinates to locate UB data, and express register computation through operators or named functions. The interface adopts a programming method close to C++ expressions, making the code expression of register-level computation closer to mathematical formulas.

Tensor API vector programming consists of two layers: the outer layer describes memory data, layout, and their movement, while the VF layer describes register data and its computation.

The APIs are organized by function as follows:

| API Category | Namespace | Primary Capability |
| --- | --- | --- |
| Memory data description | `asc::te` | Construct memory pointers, layouts, and tensors, and describe data access regions through coordinates or slices |
| Memory movement and synchronization | `asc::te` | Move data between storage such as GM and UB, and coordinate data dependencies of asynchronous pipelines |
| Register memory access and computation | `asc::te::experimental` | Create register objects and masks, perform movement between UB and registers, and perform arithmetic, comparison, conversion, reduction, and other computations |

This section first introduces the programming model, data objects, and API design features, then connects data movement and register computation through a vector addition example, and finally describes pipeline synchronization rules and performance optimization points.

### Programming Model

The data flow of a Tensor API vector operator is as follows:

![Tensor API vector operator data flow](../../../../figures/svg/reg_tensor_computation.svg)

The basic execution steps of the operator are as follows:

1. In the outer `__aicore__` code, construct GM and UB tensors, and use `copy` to move the input from GM into UB.
2. In the `__simd_vf__` function, use `load` to load data from UB into `reg_tensor<T>`, bind the active element mask and perform vector computation, and then use `store` to write the result back to UB.
3. In the outer code, use `copy` to move the result out of UB to GM. Synchronization is required between move in, computation, and move out to ensure that subsequent pipelines access the corresponding UB buffer only after the data is ready.

`copy` is used for data movement between tensors, while `load` and `store` load data from a UB tensor to registers and write data from registers back to a UB tensor, respectively. These two types of APIs serve data transfer at different stages.

The SIMD VF function marked by `__simd_vf__` has the following input parameter constraints:

- Pointer parameters are supported, and pointer variables must be qualified with the `__ubuf__` address space qualifier.
- Pass-by-reference is not supported. Objects such as Tensor and reg_tensor must be passed by value at the VF entry. For example, a VF function of the Tensor API should use the pass-by-value form such as `SrcTensor src`, and should not use `const SrcTensor&` or `SrcTensor&`.
- Passing a function pointer is not supported.

#### Data Object Introduction

[tensor](../../../../../api/SIMD-API/tensor_api/tensor/tensor.md) binds the memory access engine to the layout: the engine describes the storage location and access method, and the layout describes the shape and layout. From a usage perspective, tensor answers both "where the data is" and "how to locate data through logical coordinates".

[layout](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) constructs a layout data object according to shape and stride, describing the shape of the data tensor in logical dimensions and the stride information corresponding to each dimension. shape describes the logical shape, and stride describes the stride of each dimension, both in units of element count.

[slice](../../../../../api/SIMD-API/tensor_api/tensor/slice.md) is used to create a sub-tensor that shares the underlying storage. A sub-tensor is a sub-view of the data region described by the original tensor and does not copy data. Constructing different layout views for the same memory segment also does not perform transposition or data rearrangement. For complex layouts, the logical coordinate mapping and the support range of the specific move API should be confirmed separately; an arbitrary layout cannot be directly regarded as the data arrangement within registers.

[reg_tensor](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_tensor/reg_tensor.md) is a lightweight encapsulation of a vector register with value semantics. `reg_tensor<T>` contains two members: `reg` saves the architecture-related register data, and `mask` saves the active element mask associated with the data. The computation API can read the mask carried by the object, with no need to pass it in repeatedly on each call.

Among them, both `reg` and `mask` of `reg_tensor<bool>` are mask registers, but their purposes are different: `reg` can record comparison results or mask generation results; `mask` describes the active elements associated with the object itself. `with_mask(maskReg)` binds `maskReg.reg` to the `mask` of the current object. The comparison result and the active computation range should be distinguished, and the two cannot be mixed.

[reg_pair](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_tensor/reg_pair.md) contains two register objects, `first` and `second`, used to receive the paired results of some APIs.

### Design Features

#### Return Value Expression: Carrying Computation Results Through Returned Objects

Most Tensor API vector computation APIs provide results through return values, with no need to pre-declare a destination register object. The following snippets are call illustrations within a VF, where the source register has loaded data and has a valid mask bound.

```cpp
auto dst = asc::te::experimental::abs(src);
```

This expression method makes it convenient to use `auto` to derive the result type, name intermediate results, and nest calls to multiple computation APIs. For example:

```cpp
auto dst = asc::te::experimental::exp(asc::te::experimental::abs(src));
```

The register allocation for intermediate results is handled by the compiler, and developers only need to focus on the computation relationship and data dependency. Common APIs such as `exp`, `ln`, `sqrt`, `max`, `min`, `abs`, and `relu` use register objects as data operands and return the computation result. Some APIs still provide a form that takes the destination object as an input parameter; for specifics, the corresponding API reference prevails.

#### Operator Overloading: Describing Register Computation with Arithmetic Expressions

The Tensor API vector interfaces overload arithmetic operators such as `+`, `-`, `*`, and `/`, allowing register computation to be described through C++ expressions. Among them, `+`, `-`, and `*` also support bidirectional operations between registers and scalars; `/` supports division between registers. The data types and operand combinations supported by different operators are subject to the corresponding API reference.

```cpp
auto dst = src0 + src1;
auto scaled = (x_reg + 0.044715f * 3.0f) * (-1.595769f);
```

In addition to operators, the interfaces express other computation capabilities through named functions. For example, [add_carry](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_arith/add_carry.md) and [sub_carry](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_arith/sub_carry.md) return `reg_pair<T, bool>`, which carry the arithmetic result and the carry or no-borrow flag, respectively.

#### Mask Inlining: Binding the Active Element Range Through with_mask

When processing a tail block, `update_mask` can be used to generate the mask for the current round based on the number of remaining elements, and then `with_mask` is used to bind the mask to the register object after move-in:

```cpp
auto mask = asc::te::experimental::update_mask<float>(remaining);
auto x_reg = asc::te::experimental::load(x_tensor, asc::te::make_coord(offset)).with_mask(mask);
```

`load` first moves data into the register, but does not set which elements are active; the subsequently called `with_mask` specifies the active element range for subsequent computation or move-out operations, and cannot restrict the data range read by the preceding `load`. Therefore, even if a tail block mask is bound, it must be guaranteed that the move-in address satisfies the alignment requirement and that the actual read range does not exceed the buffer.

#### Mask Passing: Passing the Active Element Range Along the Computation Chain

For APIs that compute based on the source mask and pass the mask along, the mask can be bound once after data move-in. Subsequent computations directly read the mask carried by the operand and pass it to the result object. For example:

```cpp
auto src0 = asc::te::experimental::load(src0_tensor, asc::te::make_coord(offset)).with_mask(mask);
auto src1 = asc::te::experimental::load(src1_tensor, asc::te::make_coord(offset)).with_mask(mask);
auto dst = src0 + src1;
```

In the preceding addition, `src0.mask` is used to control the active elements, and the mask is saved in `dst.mask`, so there is no need to pass in a separate mask parameter. Different APIs may have different mask sources and return rules. When the active range in the computation chain changes, the applicable mask should be rebound. For detailed rules, see [Usage of mask](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_mask/mask_usage.md).

#### Compound Expression: Combining Multi-Step Register Computation

Return-value APIs and operator overloading support combining multiple computation steps into a single expression. For example, the following expression is computed according to the semantics of `(src0 + src1) - src2`:

```cpp
auto dst = src0 + src1 - src2;
```

The compiler is responsible for converting the expression into the corresponding instruction sequence and performing register allocation. A compound expression does not mean that multiple computation steps are necessarily fused into a single instruction.

Compound arithmetic expressions and chained calls serve different purposes: the former combines computation steps through operators, while the latter connects data move-in and object configuration through forms such as `load(...).with_mask(...)`.

### Programming Example

The following example adds two `float` vectors of length 64, connecting memory organization, Tensor construction, VF computation, move in, and move out. The feature snippets described earlier are categorized by feature, whereas the code in this section is organized according to the actual execution flow of the operator.

#### Constructing GM and UB Tensors

A memory tensor consists of a memory pointer and a layout. [make_mem_ptr](../../../../../api/SIMD-API/tensor_api/tensor/make_mem_ptr.md) encapsulates the memory address and its position, and [make_tensor](../../../../../api/SIMD-API/tensor_api/tensor/make_tensor.md) binds the pointer to the layout. The layout describes the data shape and the mapping from coordinates to memory offsets. The layout itself neither allocates memory nor moves data.

In the following code, the outer function first applies for a UB space through an array, and then divides it into two input buffers and one output buffer. `src0`, `src1`, and `dst` are GM pointers.

```cpp
using namespace asc::te;
constexpr uint32_t total_length = 64;
__ubuf__ float buffer[3 * total_length];
constexpr uint32_t src0_offset = 0;
constexpr uint32_t src1_offset = total_length;
constexpr uint32_t dst_offset = 2 * total_length;

auto layout = make_layout(make_shape(total_length));
auto src0_gm = make_tensor(make_mem_ptr(src0), layout);
auto src1_gm = make_tensor(make_mem_ptr(src1), layout);
auto dst_gm = make_tensor(make_mem_ptr(dst), layout);
auto src0_ub = make_tensor(make_mem_ptr(buffer + src0_offset), layout);
auto src1_ub = make_tensor(make_mem_ptr(buffer + src1_offset), layout);
auto dst_ub = make_tensor(make_mem_ptr(buffer + dst_offset), layout);
```

The array declaration is responsible for applying for UB memory. `buffer + offset` locates the start of each buffer, and `make_mem_ptr` derives the storage location from the pointer that carries address space information. Here the offset is measured in `float` elements rather than bytes. The three buffers do not overlap, and each has a length of 64 elements. When adjusting the length and offset, the address alignment and access range constraints of the subsequent move APIs must also be satisfied.

`src0_ub` and `src1_ub` serve both as the destination tensors for the GM-to-UB move and as the source tensors for `load` in the VF. `dst_ub` serves both as the destination tensor for `store` and as the source tensor for the UB-to-GM move.

#### Writing Vector Computation in a VF

[reg_tensor](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_tensor/reg_tensor.md) encapsulates the register data `reg` and the `mask` that selects active elements, which is different from a tensor that describes memory positions and layout. The following function receives a one-dimensional UB tensor for computation and completes addition within one register block.

```cpp
template <typename Src0TensorType, typename Src1TensorType, typename DstTensorType>
__simd_vf__ inline void compute_add(Src0TensorType src0_tensor, Src1TensorType src1_tensor, DstTensorType dst_tensor)
{
    using namespace asc::te;
    constexpr uint32_t offset = 0;
    const auto coord = make_coord(offset);
    auto mask = experimental::all_mask<float>();
    auto src0 = experimental::load(src0_tensor, coord).with_mask(mask);
    auto src1 = experimental::load(src1_tensor, coord).with_mask(mask);
    auto dst = src0 + src1;
    experimental::store(dst_tensor, coord, dst);
}
```

1. **Move in**: [load](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_load/load.md) determines the UB start address according to the tensor layout and `coord`, and returns the register data, but does not initialize the `mask` of the result. Use [all_mask](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_mask/all_mask.md) to create an all-active mask that matches the element type, and then bind it to the register object with `with_mask`.
2. **Computation**: [operator+](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_arith/operator_add.md) performs element-wise addition. For the two register operands in the example, the mask of the left operand controls the positions that participate in the computation, and the result retains that mask. The mask rules of other APIs are subject to their respective API references.
3. **Move out**: [store](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_store/store.md) determines the write position according to the destination tensor and coordinates. The example uses the default direct move-out mode, in which the `mask` of the result register controls which elements are written back.

`load(...).with_mask(...)` first performs the move-in and then sets the register mask. **The mask set afterward does not restrict the actual read range of this `load`**, and it cannot be used as a substitute for address alignment, coordinate, and buffer access range checks.

#### Connecting the Complete Operator

The outer layer uses the MTE2 pipeline to move data in, the V pipeline to execute VF computation, and the MTE3 pipeline to move data out. After the GM and UB tensors are constructed, connect the three stages in the following method, where `buffer_lock_id` is the lock ID shared by the three stages in this example:

```cpp
constexpr uint8_t buffer_lock_id = 0;
mutex<pipe_t::PIPE_MTE2> copy_in_mutex(buffer_lock_id);
copy_in_mutex.lock();
auto copy_in = make_copy(copy_gm_to_ub{});
copy(copy_in, src0_ub, src0_gm);
copy(copy_in, src1_ub, src1_gm);
copy_in_mutex.unlock();

mutex<pipe_t::PIPE_V> compute_mutex(buffer_lock_id);
compute_mutex.lock();
compute_add(src0_ub, src1_ub, dst_ub);
compute_mutex.unlock();

mutex<pipe_t::PIPE_MTE3> copy_out_mutex(buffer_lock_id);
copy_out_mutex.lock();
auto copy_out = make_copy(copy_ub_to_gm{});
copy(copy_out, dst_gm, dst_ub);
copy_out_mutex.unlock();
```

- `make_copy` constructs the move Atom by path, and then `copy(atom, dst, src)` executes the [GM-to-UB move](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/vector_compute_load/copy_gm_to_ub.md) or [UB-to-GM move](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/vector_compute_store/copy_ub_to_gm.md). VF writes the result to `dst_ub`, and the move-out stage reads the result directly from this tensor.
- The three code segments use the same lock ID and hand over the UB buffer through [mutex](../../../../../api/SIMD-API/tensor_api/sync/mutex.md): the V pipeline waits for the input move-in to complete, and the MTE3 pipeline waits for the result to be written back to UB.
- If there are other memory access dependencies on the same UB memory within VF, for example, reading again after writeback, [mem_bar](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_sync/mem_bar.md) can be used according to the specific pipeline dependency. It is not a replacement API for MTE pipeline synchronization.

#### Extending to Multiple Blocks and Tail Blocks

When the data to be processed exceeds one register block, increment the coordinate in the VF by the number of elements that each block can process, and execute move in, computation, and move out in a loop. The one-dimensional scenario of the [abs_diff sample](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/experimental/reg_vector_compute/abs_diff/README_en.md) processes 96 `float` elements: the first block processes 64 elements, and the second block processes the remaining 32 elements.

- Outside the loop, initialize `remain` to the total number of elements to be processed. In each round, call [update_mask](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_mask/update_mask.md) once to generate a mask according to the current remaining element count and update `remain`. The two inputs in the same round reuse this mask; do not call it once for each input separately.
- In each round, move in the input according to the starting coordinate of the current block, bind the mask of that round to the register, and then perform computation and writeback. The tail block mask only controls operations that use the mask; still verify the alignment, active length, and buffer range of register move in, register move out, and the move between GM and UB separately.
- For two-dimensional data, row and column coordinates can be used according to the layout to locate the computation start point of each row; see the two-dimensional scenario of the same sample. When UB memory access that does not satisfy the default alignment constraint needs to be processed, refer to [unalign_load](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_load/unalign_load.md) and [unalign_store](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_store/unalign_store.md); do not handle address misalignment only by modifying the mask.

The following VF fragment is excerpted from the one-dimensional scenario of the sample. `one_repeat_size` is the number of elements in a single register block, `repeat_times` is the number of blocks after rounding up, and `total` is the total number of elements to be computed. The outer layer also needs to prepare the UB buffer and the corresponding Tensor that satisfy the move constraints.

```cpp
template <typename Src0Tensor, typename Src1Tensor, typename DstTensor>
__simd_vf__ inline void abs_diff_vf(
    const Src0Tensor src0, const Src1Tensor src1, DstTensor dst, uint16_t repeat_times, uint32_t total,
    uint32_t one_repeat_size)
{
    using namespace asc::te;
    using data_type = typename Src0Tensor::data_type;
    uint32_t remain = total;
    for (uint16_t i = 0; i < repeat_times; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const auto coord = make_coord(offset);
        auto mask = experimental::update_mask<data_type>(remain);
        auto src0_reg = experimental::load(src0, coord).with_mask(mask);
        auto src1_reg = experimental::load(src1, coord).with_mask(mask);
        auto dst_reg = experimental::abs_diff(src0_reg, src1_reg);
        experimental::store(dst, coord, dst_reg);
    }
}
```

### Pipeline Synchronization

Tensor API vector computation involves multiple pipelines such as MTE2, V, and MTE3. The key to determining whether synchronization is required lies in whether there are unsatisfied read-write or write-write dependencies between overlapping UB accesses, rather than merely the order in the source code. The synchronization methods within VF in the following table are applicable to scenarios that require explicitly establishing the memory access order. If read and write instructions use the same register and the order is already guaranteed by hardware register ordering, no additional `mem_bar` needs to be inserted.

| Data dependency scenario | Synchronization method | Timing when the accessing party can continue execution |
| --- | --- | --- |
| After the GM-to-UB move-in is complete, VF reads the UB input | Configure a `mutex` with the same ID for `PIPE_MTE2` and `PIPE_V` to ensure that the V pipeline can read the data within VF only after MTE2 has completely moved the input data into UB | The `unlock` on the MTE2 side releases the lock after `copy` is complete, and the `lock` on the V side waits for the lock to be released before allowing the `load` within VF to read the UB input. |
| After VF writes the result back to UB, UB is moved out to GM | Configure a `mutex` with the same ID for `PIPE_V` and `PIPE_MTE3` to ensure that the MTE3 pipeline can move these results out to GM only after VF has completely written the computation result back to UB | The `unlock` on the V side releases the lock after VF writes the result back to UB, and the `lock` on the MTE3 side waits for the lock to be released before allowing `copy` to move the result out to GM. |
| After a vector write to UB within VF, a subsequent vector read of the same UB address | `mem_bar<vec_store, vec_load>` | The subsequent `load` should be initiated after `mem_bar`, waiting for the previous vector write to complete. |
| After a vector read of UB within VF, a subsequent vector write to the same UB address | `mem_bar<vec_load, vec_store>` | The subsequent `store` should be initiated after `mem_bar` to avoid unsatisfied read-write dependencies. |
| Multiple vector writes to the same UB address within VF, with write-after-write dependencies | `mem_bar<vec_store, vec_store>` | The later `store` should be initiated after `mem_bar` to guarantee the write order. |
| Accessing different and non-overlapping UB buffers, with no data dependency between pipelines | No additional synchronization is required | Each pipeline can execute in parallel, but it is still necessary to confirm that the respective Tensor and buffer remain active during use. |

Outer pipeline synchronization and intra-VF synchronization cannot replace each other: `mutex` is used for UB resource handover between asynchronous pipelines such as MTE2, V, and MTE3; `mem_bar` is used for supported vector UB read-write dependencies within VF. `mutex` does not replace `mem_bar` within VF, and `mem_bar` does not replace `mutex` between the GM-to-UB move stages.

When synchronization is required within VF, the dependency from the vector write pipeline to the vector read pipeline can be specified in the following form:

```cpp
asc::te::experimental::mem_bar<
    asc::te::experimental::mem_type::vec_store,
    asc::te::experimental::mem_type::vec_load>();
```

Synchronization should be inserted after the preceding operation that produces the dependency and before the subsequent access. For computations with no address overlap or with only register data dependencies, do not insert additional synchronization merely for code order. For the specific supported pipeline types and usage restrictions, the API reference of [mem_bar](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_sync/mem_bar.md) and [mutex](../../../../../api/SIMD-API/tensor_api/sync/mutex.md) prevails.

### Performance and Programming Constraints

#### Maintaining VF Loop Optimizability

When processing multiple data blocks in a VF, write the loop as a regular block loop with priority so that the compiler has the opportunity to recognize a Hardware Loop, thereby reducing loop counting, comparison, and jump overhead. The following writing style is recommended:

- Use `uint16_t` for the loop variable, starting from 0 with a stride of 1.
- Do not modify the loop boundary during loop execution, and avoid runtime `if/else` and complex jumps in the loop body.
- Process the tail block through `update_mask` instead of adding runtime branches in the main loop. Compute the loop count and coordinate offset outside the loop or with a fixed stride.
- Control the number of nested loop levels and the loop body size to avoid excessive scalar computation interrupting the move-in, computation, and move-out chain.

`update_mask` only controls register computation or move-out operations that support masks, and cannot replace address alignment, coordinate validity, and buffer range checks. Whether the loop is actually recognized as a Hardware Loop still depends on the compiler and target hardware constraints.

#### Reducing Invalid Move-in and Move-out

A compound expression can continuously organize multiple register computations, reducing the chance of intermediate results being written back to UB prematurely. For example, values already loaded into registers can directly participate in subsequent computation:

```cpp
auto dst = (src0 + src1) * scale;
```

However, a compound expression is not guaranteed to be compiled into a single instruction, and it should not be extended indefinitely. In the following cases, explicit writeback or splitting the computation can be considered:

- The intermediate result needs to be reused across VFs or stages and cannot be directly reserved in the current register computation chain;
- The expression is too long, resulting in too many register objects and increasing register resource pressure;
- Move, synchronization, or layout boundaries require the result to be temporarily stored in UB.

Except for the preceding cases, avoid repeatedly executing the same `load` and `store` in the computation chain. For the same block of data, complete the mergeable computations continuously in registers as much as possible, and then write back uniformly; do not additionally construct a Tensor or repeatedly establish a move Atom merely to change the form of the C++ expression.

#### Controlling VF Fusion and Register Resources

Moderately fusing adjacent VF computation loops can reduce VF calls, repeated `load/store`, and inter-stage synchronization, allowing intermediate results to remain in registers. Before fusion, confirm that the loop structure, Tensor layout, and mask processing method are compatible.

Larger VF fusion is not always better. Excessive fusion increases the number of simultaneously live `reg_tensor`, masks, and intermediate results, creating register resource pressure and potentially introducing additional data movement or reducing scheduling efficiency. When a significant increase in the number of register objects, an overly long computation chain, or performance degradation is observed, split the VF or write back to UB in stages. For related optimization methods, see [VF Fusion Optimization](../../../../operator_practice/simd_operator_optimization/vector_compute/vf_optimization/vf_fusion_optimization.md) and [VF Loop Optimization](../../../../operator_practice/simd_operator_optimization/vector_compute/vf_optimization/vf_loop_optimization.md).

#### Prefer Aligned Moves That Satisfy Constraints

When the address, length, and layout constraints are satisfied, prefer aligned moves. Unaligned moves are applicable to continuous data access that truly cannot satisfy the alignment conditions, but they usually require additional temporary state and post-processing, and the loop organization is also more complex. The address misalignment issue cannot be resolved merely by binding a tail block mask to a register; select the corresponding unaligned API according to the actual address and access range, and move initialization and post-processing outside the loop as much as possible. For specific constraints, see [unalign_load](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_load/unalign_load.md) and [unalign_store](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_store/unalign_store.md).

#### Reusing Tensor and Layout Descriptions

Tensor and Layout primarily describe the access method and are not responsible for applying for or copying the underlying data. For scenarios where the same memory is accessed with consistent shape, stride, and position, the existing Tensor and Layout should be reused to avoid unnecessary view conversion, slicing, and Atom reconstruction. A new Tensor view should be created only when the logical coordinate mapping, access range, or data layout actually changes. Changing the Shape itself does not automatically increase the number of VF computations; block loops, coordinate offsets, and tail block processing still need to be organized explicitly.

### Summary

Tensor API vector programming uses Tensor and Layout to describe memory positions and layouts, uses `reg_tensor<T>` to carry register data and its active element mask, and uses return-value APIs, operators, and compound expressions to organize computation.

During actual development, confirm the layout, coordinates, and buffer access range first, and then explicitly organize block loops and tail block masks. On the basis of guaranteeing correctness, maintain loops that satisfy the Hardware Loop recognition conditions, prioritize aligned moves that satisfy the constraints, and reuse intermediate results and moderately fuse VFs within the range allowed by register resources to reduce redundant moves and synchronization.
