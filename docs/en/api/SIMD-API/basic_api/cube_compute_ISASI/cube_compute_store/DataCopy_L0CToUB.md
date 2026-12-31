# DataCopy (L0C to UB Data Movement)<a name="ZH-CN_TOPIC_0000002382867725"></a>

<!-- md-trans-meta sourceCommit=dc45bc749ff205db2899b9fbe82df1ada8e423a0 translatedAt=2026-12-09T04:21:32.320Z pushedAt=2026-12-28T11:34:27.269Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_store/DataCopy_L0CToUB_res.md#id1 -->

## Description<a name="section474617392321"></a>

The header file path is `"basic_api/kernel_operator_data_copy_intf.h"`.

The result of cube computation is stored in the L0C Buffer. The DataCopy API is used to move the result to the Unified Buffer (UB), and it supports operations such as inline quantization during data movement.

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products as an example, the following figure shows the valid combinations, intermediate data types, and data paths of real-time quantization, real-time ReLU, and real-time channel merge. In the following figure, F32-\>F16 and F32-\>BF16 are non-quantization modes, which are only Cast, and the rest are real-time scalar/tensor quantization modes.

**Figure 1** Support status of on-the-fly functions for DataCopy L0C Buffer to UB data movement

![](../../../../figures/L0C2UB_Function_Combination_950.png)
<!-- end id8 -->

## Prototype<a name="section1954364615315"></a>

<!-- npu="950" id9 -->
For the Ascend 950PR&950DT products, the DataCopy cube move-out API supports combinations of multiple on-the-fly capabilities. Different registers need to be set, and data movement instructions are used to enable different data movement capabilities. The corresponding APIs are as follows:

- Data movement API, path L0C Buffer-\>UB, which cooperates with register settings to implement quantization and ReLU activation, and cube fractal format conversion. The function prototype is as follows:

    ```cpp
    template <typename T, typename U>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const LocalTensor<U>& src, const DataCopyCO12DstParams& intriParams)
    ```

- [SetFixPipeConfig](../cube_store_aux_config/SetFixPipeConfig.md): register setting API. Set Vector real-time quantization by calling this API, where each element of the tensor represents a quantization parameter. This needs to be set when tensor quantization is enabled.

- [SetFixpipePreQuantFlag](../cube_store_aux_config/SetFixpipePreQuantFlag.md): register setting API. Set Scalar real-time quantization parameters by calling this API, where this element represents the quantization parameter used by the entire output cube. This needs to be set when Scalar quantization is enabled.

- [SetFixpipeNz2ndFlag](../cube_store_aux_config/SetFixpipeNz2ndFlag.md): register setting API. Set the real-time [Nz2ND](../cube_store_key_features/NZ2ND.md) format conversion configuration by calling this API. This needs to be set when real-time Nz2ND is used.

- [SetFixpipeNz2dnFlag](../cube_store_aux_config/SetFixpipeNz2dnFlag.md): register setting API. Set the on-the-fly [Nz2DN](../cube_store_key_features/NZ2DN.md) format conversion configuration by calling this API. Required when using on-the-fly Nz2DN.
<!-- end id9 -->

<!-- npu="310p" id10 -->
For the AI Core of Atlas inference products, the supported function prototypes are as follows:

- Local Memory -\> Local Memory

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyParams& intriParams, const DataCopyEnhancedParams& enhancedParams)
    ```

- Local Memory -> Local Memory, supporting inconsistent data types between the source operand and the destination operand.

    ```cpp
    template <typename T, typename U>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const LocalTensor<U>& src, const DataCopyParams& intriParams, const DataCopyEnhancedParams& enhancedParams)
    ```
<!-- end id10 -->

## Parameters<a name="section1592117358563"></a>

**Table 1** Template parameters

| Parameter | Description |
| ---------- | ---------- |
| T | Data type of the destination operand. For supported data types, refer to [data type](#section8664371012). |
| U | Data type of the source operand. For supported data types, refer to [data type](#section8664371012). |

<!-- npu="950" id11 -->
**Table 2** Parameters ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Parameter | Input/Output | Meaning |
| ---------- | ---------- | ---------- |
| dst | Output | Destination operand, of the LocalTensor type. The physical position is UB (TPosition is VECIN, VECOUT, or VECCALC). The data format is Nz, ND, or DN. The address must satisfy 32-byte alignment. |
| src | Input | Source operand, of the LocalTensor type. The physical position is L0C Buffer (TPosition is CO1). It is usually the computation result of the Mmad API. The data format is Nz. The address must satisfy 64-byte alignment. |
| intriParams | Input | Movement parameter, of the [DataCopyCO12DstParams](#zh-cn_topic_0000002542828493_table35908519282) type. <br>For the specific definition, refer to `${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`. Replace `${INSTALL_DIR}` with the file storage path after CANN software installation. |

**Table 3** DataCopyCO12DstParams structure parameter definition ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="zh-cn_topic_0000002542828493_table35908519282"></a>

| Parameter | Meaning |
| ---------- | ---------- |
| sid | This parameter does not need attention. Set it to 0. |
| nSize | Size of the source Nz cube in the N direction. The value range is nSize∈[0, 4095]. nSize must be a multiple of 16.<br>**Note: nSize=0 indicates that no movement is performed, and this API is treated as a NOP (no operation).** |
| mSize | Size of the source Nz cube in the M direction. The value range is mSize∈[0, 65535]. If Nz2DN is enabled, mSize*sizeof(T) must be a multiple of 32.<br>**Note: mSize=0 indicates that no movement is performed, and this API is treated as a NOP (no operation).** |
| dstStride | &bull;When Nz2ND/Nz2DN is not enabled ([Nz2Nz movement](../cube_store_key_features/NZ2NZ.md)): start address offset of adjacent Z arrangements in the destination Nz cube. The value is not 0. The unit is datablock (32 bytes).<br>&bull;When Nz2ND/Nz2DN is enabled: number of elements in each row of the destination ND/DN cube. The value is not 0. The unit is element. |
| srcStride | Start address offset of adjacent Z arrangements in the source Nz cube. The value range is srcStride∈[0, 65535]. The unit is C0_Size (16*sizeof(T)), where T is the data type of src. Its value should be set to mSize rounded up to a multiple of 16. |
| unitFlag | unitFlag is a fine-grained parallelism between the Mmad instruction and the Fixpipe instruction. When this function is enabled, the computation result is moved out each time the hardware finishes computing one fractal. The values are described as follows:<br>&nbsp;&nbsp;&bull; 0 (2'b00): unitFlag is not enabled.<br>&nbsp;&nbsp;&bull; 2 (2'b10): unitFlag is enabled. After the hardware finishes executing the instruction, the unit flag bit is not reset.<br>&nbsp;&nbsp;&bull; 3 (2'b11): unitFlag is enabled. After the hardware finishes executing the instruction, the unit flag bit is reset.<br>When this function is enabled, the unitFlag value of the Mmad instruction and the Fixpipe instruction must be set to 2 or 3.<br>For the parameter configuration scheme and feature details, refer to [UnitFlag](../mmad_compute_key_features/UnitFlag.md) in the key feature description of Mmad computation. |
| quantPre | Used to control the quantization mode. The type is QuantMode_t. The specific definition is as follows:<br>&nbsp;&nbsp;&bull; For float/int32_t output, this must be configured as QuantMode_t::NoQuant.<br>&nbsp;&nbsp;&bull; For half/bfloat16_t output, this parameter must be configured as QuantMode_t::F322F16/QuantMode_t::F322BF16.<br>&nbsp;&nbsp;&bull; When configured as scalar quantization, call the [SetFixpipePreQuantFlag](../cube_store_aux_config/SetFixpipePreQuantFlag.md) API to set the scalar quantization parameters.<br>&nbsp;&nbsp;&bull; When configured as tensor quantization, call [SetFixPipeConfig](../cube_store_aux_config/SetFixPipeConfig.md) to set the tensor quantization parameters. The tensor quantization parameters need to be moved from L1 Buffer to Fixpipe Buffer through DataCopy.<br>Note: This parameter must be configured manually and is not automatically derived to configure the corresponding quantization mode.<br>enum QuantMode_t<br>{<br>    NoQuant,               // Quantization disabled.<br>    F322F16,               // Float32_2_Float16: float cast to half, with the cast mode being CAST_RINT.<br>    F322BF16,              // Float32_2_BFloat16: float cast to bfloat16_t, with the cast mode being CAST_RINT.<br>    DEQF16,                // DeQuant_Float16: int32_t quantized to half, scalar quantization.<br>    VDEQF16,               // Vector_DeQuant_Float16: int32_t quantized to half, tensor quantization.<br>    QF322B8_PRE,           // Quant_Float32_2_B8: float quantized to int8_t/uint8_t, scalar quantization.<br>    VQF322B8_PRE,          // Vector_Quant_Float32_2_B8: float quantized to int8_t/uint8_t, tensor quantization.<br>    REQ8,                  // ReQuant_int8: int32_t quantized to int8_t/uint8_t, scalar quantization.<br>    VREQ8,                 // Vector_ReQuant_int8: int32_t quantized to int8_t/uint8_t, tensor quantization.<br>    QF322FP8_PRE,          // Quant_Float32_2_FP8: float quantized to fp8_e4m3fn_t, scalar quantization.<br>    VQF322FP8_PRE,         // Vector_Quant_Float32_2_FP8: float quantized to fp8_e4m3fn_t, tensor quantization.<br>    QF322HIF8_PRE,         // Quant_Float32_2_HIF8: float quantized to hifloat8_t (Half to Away Round), scalar quantization.<br>    VQF322HIF8_PRE,        // Vector_Quant_Float32_2_HIF8: float quantized to hifloat8_t (Half to Away Round), tensor quantization.<br>    QF322HIF8_PRE_HYBRID,  // Quant_Float32_2_HIF8_Hybrid: float quantized to hifloat8_t (Hybrid Round), scalar quantization.<br>    VQF322HIF8_PRE_HYBRID, // Vector_Quant_Float32_2_HIF8_Hybrid: float quantized to hifloat8_t (Hybrid Round), tensor quantization.<br>    QS322BF16_PRE,         // Quant_Int32_2_BFloat16: int32_t quantized to bfloat16_t, scalar quantization.<br>    VQS322BF16_PRE,        // Vector_Quant_Int32_2_BFloat16: int32_t quantized to bfloat16_t, tensor quantization.<br>    QF322F16_PRE,          // Quant_Float32_2_Float16: float quantized to half, scalar quantization.<br>    VQF322F16_PRE,         // Vector_Quant_Float32_2_Float16: float quantized to half, tensor quantization.<br>    QF322BF16_PRE,         // Quant_Float32_2_BFloat16: float quantized to bfloat16_t, scalar quantization.<br>    VQF322BF16_PRE,        // Vector_Quant_Float32_2_BFloat16: float quantized to bfloat16_t, tensor quantization.<br>    QF322F32_PRE,          // Quant_Float32_2_Float32: float quantized to float, scalar quantization. The precision can reach two thousandths but cannot reach two ten-thousandths. If two ten-thousandths precision is required, use the [AscendDeQuant](../../../adv_api/quantization/AscendDequant.md) high-level API.<br>    VQF322F32_PRE,         // Vector_Quant_Float32_2_Float32: float quantized to float, tensor quantization. The precision can reach two thousandths but cannot reach two ten-thousandths. If two ten-thousandths precision is required, use the [AscendDeQuant](../../../adv_api/quantization/AscendDequant.md) high-level API.<br>}; |
| reluPre | Used to configure the ReLU operation mode. The type is uint8_t. The values are as follows:<br>&nbsp;&nbsp;&bull; 0: ReLU is not enabled.<br>&nbsp;&nbsp;&bull; 1: Normal ReLU. |
| channelSplit | The type is bool. The default value is false. This path does not support Channel Split. Keep the default value. |
| nz2ndEn | The type is bool. Configures whether to enable Nz2ND format conversion.<br>To enable Nz2ND, call [SetFixpipeNz2ndFlag](../cube_store_aux_config/SetFixpipeNz2ndFlag.md) synchronously to set the related configuration information for format conversion.<br>&nbsp;&nbsp;&bull; false: not enabled.<br>&nbsp;&nbsp;&bull; true: enabled. |
| dualDstCtl | Dual-destination mode control parameter. For Ascend 950PR&950DT products, within the same AI Core, there is one Cube Core and two Vector Cores. When dual-destination mode control is enabled, the M×N matrix in L0C Buffer is split into two halves and written simultaneously to the UB of each of the two Vector Cores. The first half is written to SUB BLOCK0, and the second half is written to SUB BLOCK1.<br>&nbsp;&nbsp;&bull; 2'b00: single-destination mode. Writes the entire matrix to the target UB configured by the subBlockId parameter.<br>&nbsp;&nbsp;&bull; 2'b01: dual-destination mode. Splits into two matrices of shape M / 2 \* N along the M dimension and writes them to the two UBs respectively. M must be a multiple of 2.<br>&nbsp;&nbsp;&bull; 2'b10: dual-destination mode. Splits into two matrices of shape M \* N / 2 along the N dimension and writes them to the two UBs respectively. N must be a multiple of 32.<br>&nbsp;&nbsp;&bull; 2'b11: reserved value.<br>dualDstCtl is only supported in normal movement mode (Nz2Nz) or Nz2ND movement scenarios, and is not supported in on-the-fly function scenarios.<br>For the parameter configuration scheme and feature details, refer to [L0C to UB dual-destination mode](../cube_store_key_features/L0C_to_UB_dual_target_mode.md). |
| subBlockId | Indicates the SUB BLOCK ID of the target UB when single-destination mode is enabled. The value is 0 or 1. When the value is 0, it is written to SUB BLOCK0; when the value is 1, it is written to SUB BLOCK1. The default value is 0. |
| nz2dnEn | The type is bool. Configures whether to enable Nz2DN format conversion.<br>To enable Nz2DN, call [SetFixpipeNz2dnFlag](../cube_store_aux_config/SetFixpipeNz2dnFlag.md) synchronously to set the related configuration information for format conversion.<br>&nbsp;&nbsp;&bull; false: not enabled.<br>&nbsp;&nbsp;&bull; true: enabled. |
<!-- end id11 -->

<!-- npu="310p" id12 -->
**Table 4** Parameters ([NPU architecture version 2002](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Parameter | Input/Output | Meaning |
| ---------- | ---------- | ---------- |
| dst | Output | Destination operand, of the **LocalTensor** type. |
| src | Input | Source operand, of the **LocalTensor** type. |
| intriParams | Input | Data copy parameters, of the **DataCopyParams** type. |
| enhancedParams | Input | Enhanced information parameters, of the **DataCopyEnhancedParams** type.<br>For the definition, see `${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`. Replace `${INSTALL_DIR}` with the file storage path after the CANN software is installed. |

**Table 5** DataCopyEnhancedParams structure parameter description ([NPU architecture version 2002](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Parameter | Meaning |
| ---------- | ---------- |
| blockMode | Basic fractal of data movement, of the BlockMode enumeration type, which supports the following configurations:<br>&nbsp;&nbsp;&bull; BLOCK_MODE_NORMAL: indicates that the transfer unit is 32 bytes. Currently not supported.<br>&nbsp;&nbsp;&bull; BLOCK_MODE_MATRIX: indicates that the transfer unit is a 16 \* 16 cube fractal.<br>&nbsp;&nbsp;&bull; BLOCK_MODE_VECTOR: indicates that the transfer unit is a 1 \* 16 cube fractal.<br>&nbsp;&nbsp;&bull; BLOCK_MODE_SMALL_CHANNEL: indicates that the transfer unit is a 16 \* 4 cube fractal. Currently not supported.<br>&nbsp;&nbsp;&bull; BLOCK_MODE_DEPTHWISE: indicates that the transfer unit is a 16 \* 16 cube fractal, providing the real-time channel-split function. Currently not supported.<br>For the parameter units such as blockLen corresponding to each mode, see [Table 6](#table13396838183618). |
| deqScale | Real-time precision conversion auxiliary parameter, that is, the quantization mode. Refer to [Table 7](#table168091348673) for the supported quantization mode values and corresponding data types and other information. In the DEQ, DEQ8, and DEQ16 modes, the deqValue quantization coefficient needs to be passed in, and the corresponding bit of deqValue is set. In the VDEQ, VDEQ8, and VDEQ16 modes, a quantization parameter vector containing 16 elements (deqValue) needs to be passed in, and the corresponding bit of deqTensorAddr is set, while ensuring that each element (deqValue) of the dequantization parameter vector stored in DEQADDR meets the expectations and usage restrictions.<br>In VDEQ mode, the dequantization parameter vector length is 32 bytes (16 half elements); in other modes, the dequantization parameter vector length is 128 bytes (16 64-bit dequantization elements). |
| deqValue | Quantization coefficient. For the configuration method of **deqValue**, see [deqValue Configuration](#table54451538192912). |
| deqTensorAddr | Start address of the dequantization parameter vector stored in the Unified Buffer (UB). When **deqScale** is VDEQ/VDEQ8/VDEQ16, the address of the parameter vector used in the dequantization operation must be passed in. This address must be 32-byte aligned.<br>For VDEQ mode, this address points to a 32-byte dequantization parameter vector, where each element is 16 bits (half).<br>For VDEQ8 and VDEQ16 modes, each element in the dequantization parameter vector is 64 bits. During the copy, **blockCount** contiguous data blocks are transferred, and the length of each data block is **blockLen**. Each data block corresponds to a 128-byte dequantization vector. For the same data block, the 16 elements in the dequantization parameter vector are reused consecutively. Different data blocks correspond to different dequantization parameter vectors, and the address is offset by 12 accordingly. For example, assume that the start address is A. The start address of the dequantization parameter vector of the first data block is A, and that of the second data block is A + 12.<br>The MCB flag bit of each element in the same dequantization parameter vector must be consistent. |
| sidStoreMode | Configures the storage mode when **deqScale** is DEQ8/VDEQ8, controlling how the dequantization result is stored in the **dst** address. For the configuration effect, see [sidStoreMode Configuration Example](#fig5416115192414).<br>&nbsp;&nbsp;&bull; 0: The **dst** data is stored in the first half of each DataBlock, that is, the high 16 bytes of every 32 bytes.<br>&nbsp;&nbsp;&bull; 1: The **dst** data is stored in the second half of each DataBlock, that is, the low 16 bytes of every 32 bytes.<br>&nbsp;&nbsp;&bull; 2: The **dst** data is stored in the complete DataBlock, that is, the entire 32 bytes. |
| isRelu | Whether the ReLU operation can be performed in real time. When deqValue is configured, if this parameter is set to true, the ReLU flag bit of deqValue is refreshed to 1; if it is set to false, no modification is made. When deqTensorAddr is configured, the ReLU flag bit in the dequantization parameter vector elements does not take effect, and isRelu takes precedence.<br>In the scenario where only isRelu is configured and no quantization parameter is configured, that is, deqValue is configured as DEQ_NONE, the supported data type combinations of src and dst are as follows: {half, half}, {float, float}, {int32_t, int32_t}, {float, half}. In the scenario where both isRelu and the quantization parameter are configured, refer to [Table 7](#table168091348673) for the supported data type combinations. |
| padMode | Reserved parameter. Currently not supported. |

**Table 6** Parameter units corresponding to different blockMode ([NPU architecture version 2002](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="table13396838183618"></a>

| blockMode | src | dst | data type | blockLen Unit | srcStride Unit | dstStride Unit |
| ---------- | ---------- | ---------- | ---------- | ---------- | ---------- | ---------- |
| BLOCK_MODE_MATRIX | L0C Buffer (CO1) | UB (CO2) | half, int16_t, uint16_t | 512B | 512B | 32B |
| BLOCK_MODE_MATRIX | L0C Buffer (CO1) | UB (CO2) | float, int32_t, uint32_t | 1024B | 1024B | 32B |
| BLOCK_MODE_VECTOR | L0C Buffer (CO1) | UB (CO2) | half, int16_t, uint16_t | 32B | 512B | 32B |
| BLOCK_MODE_VECTOR | L0C Buffer (CO1) | UB (CO2) | float, int32_t, uint32_t | 64B | 1024B | 32B |

**Table 7** deqScale parameter list ([NPU architecture version 2002](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="table168091348673"></a>

| Quantization mode | src.dtype | dst.dtype | Parameters used together |
| ---------- | ---------- | ---------- | ---------- |
| DEQ | int32_t | half | Variable M in deqValue |
| DEQ | half | half | Variable M in deqValue |
| DEQ8 | int32_t | int8_t | &bull; deqValue<br>&nbsp;&nbsp;&bull;Variable M<br>&nbsp;&nbsp;&bull;Variable N<br>&nbsp;&nbsp;&bull; MCB flag bit<br>&nbsp;&nbsp;&bull; Offset<br>&nbsp;&nbsp;&bull; Sign flag bit<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| DEQ8 | int32_t | uint8_t | &bull; deqValue<br>&nbsp;&nbsp;&bull;Variable M<br>&nbsp;&nbsp;&bull;Variable N<br>&nbsp;&nbsp;&bull; MCB flag bit<br>&nbsp;&nbsp;&bull; Offset<br>&nbsp;&nbsp;&bull; Sign flag bit<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| DEQ16 | int32_t | half | &bull; deqValue<br>&nbsp;&nbsp;&bull;Variable M<br>&nbsp;&nbsp;&bull;Variable N<br>&nbsp;&nbsp;&bull; MCB flag bit<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| DEQ16 | int32_t | int16_t | &bull; deqValue<br>&nbsp;&nbsp;&bull;Variable N<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| VDEQ | int32_t | half | The parameters supported by the element deqValue in the dequantization parameter vector stored at the deqTensorAddr address correspond to the descriptions of DEQ/DEQ8/DEQ16 respectively.<br>&nbsp;&nbsp;&bull; deqTensorAddr<br>&nbsp;&nbsp;&bull; DEQADDR<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| VDEQ8 | int32_t | int8_t | The parameters supported by the element deqValue in the dequantization parameter vector stored at the deqTensorAddr address correspond to the descriptions of DEQ/DEQ8/DEQ16 respectively.<br>&nbsp;&nbsp;&bull; deqTensorAddr<br>&nbsp;&nbsp;&bull; DEQADDR<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| VDEQ8 | int32_t | uint8_t | The parameters supported by the element deqValue in the dequantization parameter vector stored at the deqTensorAddr address correspond to the descriptions of DEQ/DEQ8/DEQ16 respectively.<br>&nbsp;&nbsp;&bull; deqTensorAddr<br>&nbsp;&nbsp;&bull; DEQADDR<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| VDEQ16 | int32_t | half | The parameters supported by the element deqValue in the dequantization parameter vector stored at the deqTensorAddr address correspond to the descriptions of DEQ/DEQ8/DEQ16 respectively.<br>&nbsp;&nbsp;&bull; deqTensorAddr<br>&nbsp;&nbsp;&bull; DEQADDR<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |
| VDEQ16 | int32_t | int16_t | The parameters supported by the element deqValue in the dequantization parameter vector stored at the deqTensorAddr address correspond to the descriptions of DEQ/DEQ8/DEQ16 respectively.<br>&nbsp;&nbsp;&bull; deqTensorAddr<br>&nbsp;&nbsp;&bull; DEQADDR<br>&nbsp;&nbsp;&bull; ReLU flag bit<br>&nbsp;&nbsp;&bull; isRelu |

**Table 8** deqValue configuration method ([NPU architecture version 2002](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="table54451538192912"></a>

| Mode | Bit Range | Variable Name | Description |
| ---------- | ---------- | ---------- | ---------- |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 0~31 | M | The 32-bit value is treated as float and used as the value to be multiplied in the dequantization calculation. In the scenario where src is int32_t and dst is int16_t, variable M does not take effect. |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 32~35 | N | 4-bit field, representing a range of [1, 16] (b'0000 corresponds to 1, and b'1111 corresponds to 16).<br>When the mode is DEQ8 or VDEQ8 and the MCB flag bit is set to 1, the input value is right-shifted by N bits. When the mode is DEQ16 or VDEQ16 and the dst data type is int16_t, an N-bit right shift is performed directly, without being controlled by the MCB flag bit. |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 36 | MCB flag bit | Mode Control Bit. If set to 0, the input int32_t is directly converted to float. If set to 1, the input int32_t is first right-shifted by N bits, converted to int16_t, and then converted to float. |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 37~45 | Offset | 9-bit integer data. After the dequantization result of src * M is calculated, it is added to Offset. It is used only in DEQ8 and VDEQ8 modes. If offset is not used, set it to 0. |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 46 | Sign flag bit | If set to 1, the dequantization result is signed (int8); if set to 0, the dequantization result is unsigned (uint8). It is used only in DEQ8 and VDEQ8 modes. |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 47 | ReLU flag bit | If set to 1, ReLU is applied to the final result; if set to 0, no additional computation is performed.<br>&nbsp;&nbsp;&bull;For int32_t->int8_t, when ReLU is configured, offset must be configured as -128;<br>&nbsp;&nbsp;&bull;For int32_t->uint8_t, when ReLU is configured, offset must be configured as 0. |
| DEQ8, VDEQ8, DEQ16, VDEQ16 | 48~63 | - | Reserved |
| DEQ, VDEQ | 0 ~ 15 | M | These 16 bits are treated as half and used as the value to be multiplied in the dequantization calculation. |

**Figure 2** sidStoreMode configuration diagram ([NPU architecture version 2002](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="fig5416115192414"></a>  

![](../../../../figures/sidstoremode_config.png "sidStoreMode configuration example")
<!-- end id12 -->

## Data Type<a id="section8664371012"></a>

<!-- npu="950" id13 -->
For the Ascend 950PR&950DT products, the supported data type combinations are as follows:

| Source Cube (L0C Buffer) | Destination Cube (UB) |
| ---------- | ---------- |
| float | int8_t, uint8_t, hifloat8_t, fp8_e4m3fn_t, half, bfloat16_t, float. |
| int32_t | int8_t, uint8_t, half, bfloat16_t, int32_t. |
<!-- end id13 -->

<!-- npu="310p" id14 -->
For Atlas inference products AI Core:

- When the data types of the source operand and destination operand are consistent, the supported data types are: half, float, int32_t, uint32_t.

- When the data types of the source operand and destination operand are inconsistent, see the following table for the support status:

  | Data Type of the Source Operand | Data Type of the Destination Operand |
  | ---------- | ---------- |
  | float | half |
  | int32_t | int8_t, uint8_t, int16_t, half. |
<!-- end id14 -->

## Return Value<a name="section16867144513189"></a>

None

## Constraints<a name="section633mcpsimp"></a>

<!-- npu="950" id15 -->
For the Ascend 950PR&950DT products, the constraint description is as follows:

- The address of the source cube in Nz format must satisfy 64-byte alignment, and the address of the destination cube in Nz format must satisfy 32-byte alignment.
- When either mSize or nSize to be moved out is 0, the instruction is not executed.
- The quantization and ReLU parameters cannot be inf/nan or denormalized numbers.
- The target data must not overlap. If overlapping writes occur to the destination address, the hardware does not report any warning or error, and the write order of the overlapping data is not guaranteed.
- Enabling the unitFlag feature requires Mmad to be enabled simultaneously.
- dualDstCtl is only supported in normal movement mode (Nz2Nz) or Nz2ND movement scenarios.
- When Nz2DN is enabled and srcNzC0Stride is not equal to 1, unitFlag cannot be enabled simultaneously.
- This API is only applicable to Mix operator scenarios, and only supports a configuration where the ratio of Cube cores to Vector cores is 1:2. In this scenario, subBlockId only supports the value 0 or 1.
- Special value/boundary value constraint description:

    For floating-point inf/nan input and output, the CTRL\[48\] bit of the CTRL register (control register) can be used to set the saturation mode when floating-point data is moved out with quantization. This mode is directly determined by CTRL\[48\];

    For the fp8\_e4m3fn\_t type, the CTRL\[48\] bit of the CTRL register (control register) can be used for finer-grained settings;

  - Non-saturation mode: CTRL\[48\] is set to 1'b1, and inf/nan keep the original output. For the fp8\_e4m3fn\_t type, if the absolute value of the result is inf or greater than the maximum normalized value of fp8\_e4m3fn\_t, the output result is nan.
  - Saturation mode: CTRL\[48\] is set to 1'b0, the inf output is saturated to ±MAX, and the nan output is saturated to 0. For the fp8\_e4m3fn\_t type, when CTRL\[50\] is set to 1'b0, nan is converted to zero; when CTRL\[50\] is set to 1'b1, nan remains unchanged. If the absolute value of the result is inf or greater than the maximum normalized value of fp8\_e4m3fn\_t, the result is the maximum normalized value.

      ```cpp
      // This mode is directly determined by CTRL[48] and is not affected by the CTRL[60] restriction.
      AscendC::SetCtrlSpr<48, 48>(0);
      ```

    For integer types, only the saturation mode is available.
    For the boundary value summary of the L0C Buffer to UB data movement API, see [Boundary Value Summary of Cube Computation Move-Out Related APIs](../../../../appendix/matrix_compute_move_out_interface_boundary_value_summary.md).
<!-- end id15 -->

<!-- npu="310p" id16 -->
For the Atlas inference products AI Core, the constraints are as follows:

- The quantization parameter cannot be inf/nan or a denormalized number.
- Developers must ensure that the **isRelu** parameter configuration in **DataCopyEnhancedParams** is consistent with the ReLU flag bit configuration of the quantization coefficient **deqValue**/quantization parameter vector **deqTensorAddr**: both enabled or both disabled.
- If in-path precision conversion is involved, the **blockLen** unit of the operand must be halved.
<!-- end id16 -->

## Examples<a name="section1491211256313"></a>

<!-- npu="950" id17 -->
For the Ascend 950PR&950DT products, the call examples are as follows:

- The data type of input matrices A and B is half, and the output matrix C is int8_t. The Nz2ND and Nz2DN format conversions are not enabled, the dual-destination mode is not enabled, the default SUB BLOCK0 is moved in, and scalar quantization is enabled:
    
    ```cpp
    constexpr uint16_t c0Size = 32;
    AscendC::DataCopyCO12DstParams dataCopyParams;

    dataCopyParams.dstStride = baseM * c0Size * sizeof(outputType) / AscendC::ONE_BLK_SIZE;
    dataCopyParams.mSize = baseM;
    dataCopyParams.srcStride = CeilAlign(baseM, CUBE_BLOCK);
    dataCopyParams.nSize = baseN;
    dataCopyParams.quantPre = QuantMode_t::QF322B8_PRE;

    uint64_t deqScalar = static_cast<uint64_t>(*reinterpret_cast<int32_t*>(&quantScalar));
    constexpr bool sign = (AscendC::IsSameType<outputType, int8_t>::value) ? true : false;
    deqScalar = (deqScalar & ~(static_cast<uint64_t>(1) << 46)) | (static_cast<uint64_t>(sign) << 46);
    AscendC::SetFixpipePreQuantFlag(deqScalar);
    AscendC::DataCopy(ubLocal, c, dataCopyParams);
    ```
<!-- end id17 -->

<!-- npu="310p" id18 -->
For the Atlas inference products AI Core, the call examples are as follows:

- Local Memory -\> Local Memory

    ```cpp
    // srcLocal and dstLocal are LocalTensors of type half.
    // Use the copy API that takes DataCopyParams, which supports both contiguous and non-contiguous copy.
    DataCopyParams intriParams;
    intriParams.blockCount = 1; // The number of contiguous data blocks is 1.
    intriParams.blockLen = 512 * sizeof(half) / 32; // Length of a contiguous data block, in DataBlock units. Here the length is 512 half-type data elements.
    intriParams.srcGap = 0; // Perform contiguous copy on the source operand.
    intriParams.dstGap = 0; // The destination operands are arranged contiguously.
    DataCopyEnhancedParams enhancedParams;
    enhancedParams.blockMode = BlockMode::BLOCK_MODE_MATRIX; // The transfer unit is a 16*16 cube fractal.
    enhancedParams.deqScale = DeqScale::DEQ_NONE; // No quantization is performed.
    enhancedParams.deqValue = 0;
    enhancedParams.deqTensorAddr = 0;
    enhancedParams.sidStoreMode = 0; // Takes effect only when deqScale is DEQ8/VDEQ8.
    enhancedParams.isRelu = false; // ReLU is not supported.
    enhancedParams.padMode = pad_t::PAD_NONE; // Reserved parameter.
    // Functionally equivalent to basic data copy.
    AscendC::DataCopy(dstLocal, srcLocal, intriParams, enhancedParams);
    ```

- Local Memory -\> Local Memory, where the source operand and destination operand have different types.

    ```cpp
    // The following example demonstrates data copy over the L0C Buffer -> UB path, which is supported only on the AI Core of Atlas inference products. srcLocal is a LocalTensor of the int32_t type on the L0C Buffer, and dstLocal is a LocalTensor of the int8_t type on the UB.
    // Use the copy API that takes the DataCopyParams parameter, which supports both contiguous and non-contiguous copy.
    DataCopyParams intriParams;
    intriParams.blockCount = 1; // The number of contiguous data blocks is 1.
    intriParams.blockLen = 512 * sizeof(half) / 32; // Length of the contiguous data block, in DataBlock units. Here the length is 512 half-type data elements.
    intriParams.srcGap = 0; // Perform contiguous copy on the source operand.
    intriParams.dstGap = 0; // The destination operand is contiguously arranged.
    DataCopyEnhancedParams enhancedParams;
    enhancedParams.blockMode = BlockMode::BLOCK_MODE_MATRIX; // The transfer unit is a 16*16 cube fractal.
    enhancedParams.deqScale = DeqScale::DEQ8; // int32_t -> int8_t quantization mode, used together with deqValues.
    enhancedParams.deqValue = 70369809530880; // float 1 = uint64_t 1065353216, when s322s8 use 1065353216 | (1 << 46)
    enhancedParams.deqTensorAddr = 0; // Used only in VDEQ mode.
    enhancedParams.sidStoreMode = 2; // The data of dstLocal is stored in complete DataBlocks.
    enhancedParams.isRelu = false; // ReLU is not supported.
    enhancedParams.padMode = pad_t::PAD_NONE; // Reserved parameter.
    // At this point, dstLocal = srcLocal.
    AscendC::DataCopy(dstLocal, srcLocal, intriParams, enhancedParams);
    ```
<!-- end id18 -->
