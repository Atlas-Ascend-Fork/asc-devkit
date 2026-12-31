# Real-time Quantization

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:55:56.687Z pushedAt=2026-12-29T08:12:46.110Z nl=2 -->

## Feature Description

Cube move-out supports real-time type conversion and coefficient-based quantization, allowing value processing to be completed while the L0C Buffer result is being moved out. The quantize mode determines the processing method, and the quantize parameter provides the scaling coefficient, offset, and other information required by that mode. After the quantize parameter is configured, the corresponding mode must still be selected in the move-out API.

<!-- npu="950" id10 -->
For Ascend 950PR&950DT products:

When moving out through [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm_arch_3510.md), [asc_copy_l0c2l1](../cube_compute_store/asc_copy_l0c2l1_arch_3510.md), or [asc_copy_l0c2ub](../cube_compute_store/asc_copy_l0c2ub.md), use `quant_pre_mode` to select the quantize mode. For its values, see [asc_quant_mode](../../defs/enum/asc_quant_mode.md). Depending on whether a quantize coefficient is required and the sharing range of the coefficient, the following three cases apply:

- **Type conversion**: Use `asc_quant_mode::F322F16` or `asc_quant_mode::F322BF16` to convert float to half or bfloat16_t. No quantize coefficient needs to be configured, and the rounding mode is CAST_RINT.
- **Scalar quantization**: The entire C cube shares one quantize parameter, which is provided by the QUANT_PRE register.
- **Tensor/Vector quantization**: Each column of the C cube corresponds to one 8B quantize parameter, and the parameter shape is [N], where N is the number of columns of the C cube. The parameter is provided by the quantize parameter region of the Fixpipe Buffer. Each element is a packed `uint64_t` and cannot be used directly as a float array.

Among them, `QF322F16_PRE`/`VQF322F16_PRE` and `QF322BF16_PRE`/`VQF322BF16_PRE` also output half or bfloat16_t, but they belong to coefficient-based quantization and require parameters to be prepared in Scalar or Vector mode. The `V` prefix in the mode name indicates Vector granularity. Scalar and Vector use the same quantize parameter encoding. For the meaning of each field, see [Ascend 950PR&950DT products encoding table](#quant-pre-3510).

**Configuration and call sequence:**

1. Based on the source/destination data type, move-out path, and output layout, confirm the supported quantize modes and their combination constraints in the corresponding move-out API.
2. Prepare parameters according to the selected mode: Type conversion requires no coefficient configuration. Scalar quantization sets parameters through [asc_set_l0c_copy_prequant(scale, offset, is_signed)](../cube_store_aux_config/asc_set_l0c_copy_prequant.md). Vector quantization prepares the per-column parameters in the L1 Buffer, moves them into the quantize parameter region of the Fixpipe Buffer through [asc_copy_l12fb](../cube_compute_load/asc_copy_l12fb_arch_3510.md), and then sets `quant_pre_addr` through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md). If the Vector parameters are originally in GM, they must first be moved into the L1 Buffer through [asc_copy_gm2l1](../cube_compute_load/asc_copy_gm2l1.md).
3. After completing [intra-core synchronization](../../sync/intra_core_sync/intra_core_sync.md) based on the dependency between input data and parameter movement, call the L0C move-out API and pass the selected `asc_quant_mode` enumeration value in `quant_pre_mode`.

For Vector quantization, `quant_pre_addr` is the start byte address of the quantize parameter region divided by 128, and cannot be passed directly as an element index. If real-time ReLU is also required, see [Real-time ReLU](accompanying_relu.md): the activation parameter address index is in units of 64B and is addressed independently of the quantize parameter region. The start address and occupied range of both types of parameters must not exceed their respective regions. For specific requirements, see [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md).
<!-- end id10 -->

<!-- npu="A3,910b" id2 -->
For the following product models:

<!-- npu="A3" id4 -->
- Atlas A3 products
<!-- end id4 -->
<!-- npu="910b" id5 -->
- Atlas A2 products
<!-- end id5 -->

When moving out through [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm_arch_2201.md) or [asc_copy_l0c2l1](../cube_compute_store/asc_copy_l0c2l1_arch_2201.md), use the integer parameter `quant_pre` to select the quantize mode. The mode encoding can be obtained by explicitly converting the [asc_quant_mode](../../defs/enum/asc_quant_mode.md) enumeration. Scalar quantization passes the packed parameter through the `uint64_t config` overload of [asc_set_l0c_copy_prequant](../cube_store_aux_config/asc_set_l0c_copy_prequant.md), where the lower 32 bits are the bit pattern of a float and cannot be obtained through a numeric conversion from floating point to integer. Vector quantization prepares one packed `uint64_t` parameter for each column, moves it into the Fixpipe Buffer through [asc_copy_l12fb](../cube_compute_load/asc_copy_l12fb_arch_2201.md), and then configures the quantize parameter start address index through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md). For parameter encoding, see [Quantize parameter encoding table](#quant-pre-2201). When calling, follow the movement, alignment, and synchronization constraints of the corresponding API.
<!-- end id2 -->

The currently supported quantize modes and their function descriptions are as follows:

```text
DEQF16,                // DeQuant_Float16: Dequantize int32_t into half, scalar quantization
VDEQF16,               // Vector_DeQuant_Float16: Dequantize int32_t into half, tensor quantization
QF322B8_PRE,           // Quant_Float32_2_B8: Quantize float into int8_t/uint8_t, scalar quantization
VQF322B8_PRE,          // Vector_Quant_Float32_2_B8: Quantize float into int8_t/uint8_t, tensor quantization
REQ8,                  // ReQuant_int8: Weight quantize int32_t into int8_t/uint8_t, scalar quantization
VREQ8,                 // Vector_ReQuant_int8: Weight quantize int32_t into int8_t/uint8_t, tensor quantization
```

<!-- npu="950" id3 -->
In addition to the quantize modes above, the Ascend 950PR&950DT products also supports the following quantize modes:

```text
QF322FP8_PRE,          // Quant_Float32_2_FP8: Quantize float into fp8_e4m3fn_t, scalar quantization
VQF322FP8_PRE,         // Vector_Quant_Float32_2_FP8: Quantize float into fp8_e4m3fn_t, tensor quantization
QF322HIF8_PRE,         // Quant_Float32_2_HIF8: Quantize float into hifloat8_t (Half to Away Round), scalar quantization
VQF322HIF8_PRE,        // Vector_Quant_Float32_2_HIF8: Quantize float into hifloat8_t (Half to Away Round), tensor quantization
QF322HIF8_PRE_HYBRID,  // Quant_Float32_2_HIF8_Hybrid: Quantize float into hifloat8_t (Hybrid Round), scalar quantization
VQF322HIF8_PRE_HYBRID, // Vector_Quant_Float32_2_HIF8_Hybrid: Quantize float into hifloat8_t (Hybrid Round), tensor quantization
QS322BF16_PRE,         // Quant_Int32_2_BFloat16: Quantize int32_t into bfloat16_t, scalar quantization
VQS322BF16_PRE,        // Vector_Quant_Int32_2_BFloat16: Quantize int32_t into bfloat16_t, tensor quantization
QF322F16_PRE,          // Quant_Float32_2_Float16: Quantize float into half, scalar quantization
VQF322F16_PRE,         // Vector_Quant_Float32_2_Float16: Quantize float into half, tensor quantization
QF322BF16_PRE,         // Quant_Float32_2_BFloat16: Quantize float into bfloat16_t, scalar quantization
VQF322BF16_PRE,        // Vector_Quant_Float32_2_BFloat16: Quantize float into bfloat16_t, tensor quantization
QF322F32_PRE,          // Quant_Float32_2_Float32: Quantize float into float, scalar quantization, using a limited-precision quantize coefficient, requiring error verification by input range
VQF322F32_PRE,         // Vector_Quant_Float32_2_Float32: Quantize float into float, tensor quantization, using a limited-precision quantize coefficient, requiring error verification by input range
```
<!-- end id3 -->

For a detailed introduction to the quantization algorithms of different quantize modes, see [Real-time Quantization and Real-time ReLU Scenario Combination](accompanying_quantization_and_relu_scenario_combination.md).

The quantize parameter bit meanings are shown in the following table:

<!-- npu="A3,910b" id8 -->
<a id="quant-pre-2201"></a>

**Table 1** Quantize parameter QUANT\_PRE bit meaning mapping table ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Mode | Bit width | Variable name | Description |
| ------ | ---------- | -------- | ---------- |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16 | 0~31 | M1 | The 32-bit number is treated as float. The hardware uses the (1, 8, 10) format, that is, 1 sign bit, 8 exponent bits, and 10 mantissa bits, as the value to be multiplied in the quantization computation. Bit 31 is the sign bit, bits 23 to 30 are the exponent bits, and bits 13 to 22 are the mantissa bits. |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16 | 32~35 | N | A 4-bit field with a range of \[1, 16\] (b'0000 corresponds to 1, and b'1111 corresponds to 16).<br>When the mode is (V)REQ8 and the MCB flag bit is set to 1, the input value is shifted right by N bits. When the mode is (V)QF322B8_PRE, N is an invalid variable. |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16 | 36 | MCB flag bit | Mode Control Bit. If set to 0, the input int32_t is directly converted to float, and N is an invalid value. If set to 1, the input int32_t is first shifted right by N bits, converted to int16_t, and then converted to float. When the mode is (V)QF322B8_PRE, this flag bit is an invalid bit. |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16 | 37~45 | Offset | A 9-bit integer. The result of multiplying the source data by the quantize coefficient or the real-time coefficient can be added to the integer value represented by Offset. If offset is not used, set it to 0.<br>When the mode is (V)DEQF16, this variable is invalid. |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16 | 46 | Sign flag bit | If set to 1, the quantization result is signed (int8). If set to 0, the quantization result is unsigned (uint8). It is used only in (V)REQ8 and (V)QF322B8_PRE. |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16 | 47~63 | - | Invalid bits. The user does not need to focus on them. |
<!-- end id8 -->

<!-- npu="950" id9 -->
<a id="quant-pre-3510"></a>

**Table 2** Quantize parameter QUANT\_PRE bit meaning mapping table ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Mode | Bit Width | Variable Name | Description |
| --- | --- | --- | --- |
| &bull;(V)REQ8<br>&bull;(V)QF322B8_PRE<br>&bull;(V)DEQF16<br>&bull;(V)QF322FP8_PRE<br>&bull;(V)QF322HIF8_PRE<br>&bull;(V)QF322HIF8_PRE_HYBRID<br>&bull;(V)QS322BF16_PRE<br>&bull;(V)QF322F16_PRE<br>&bull;(V)QF322BF16_PRE<br>&bull;(V)QF322F32_PRE<br>&bull;(V)REQ4<br>&bull;(V)QF322S4_PRE | 0~12 | - | Invalid bits. The user does not need to focus on them. |
| Same as the first row | 13~31 | M1 | The data type is treated as float. The hardware uses the (1, 8, 10) format, that is, 1 sign bit, 8 exponent bits, and 10 mantissa bits, as the value to be multiplied in the quantization computation. Bit 31 is the sign bit, bits 23 to 30 are the exponent bits, and bits 13 to 22 are the mantissa bits. Its value cannot be inf/nan. |
| Same as the first row | 32~36 | - | Invalid bits. The user does not need to focus on them. |
| Same as the first row | 37~45 | Offset | A 9-bit integer. The result of multiplying the source data by the quantize coefficient or the real-time coefficient can be added to the integer value represented by Offset. If offset is not used, set it to 0. This variable takes effect when the mode is (V)REQ8, (V)QF322B8_PRE, (V)REQ4, or (V)QF322S4_PRE. |
| Same as the first row | 46 | Sign flag bit | If set to 1, the quantization result is signed (int8). If set to 0, the quantization result is unsigned (uint8). It is used only in (V)REQ8 and (V)QF322B8_PRE. |
| Same as the first row | 47~63 | - | Invalid bits. The user does not need to focus on them. |
<!-- end id9 -->

**Usage constraints and parameter precision:**

- The quantize parameter cannot be inf, nan, or a denormalized number. Before configuration, check the scaling coefficient. For specific limits, see the corresponding configuration API.
- The scaling coefficient participates in the computation according to the valid bits in the table and does not retain the full FP32 mantissa precision. Quantize modes whose output is still float are also affected by this valid precision.
- Offset and Sign take effect only in the modes listed in the table.

  <!-- npu="A3,910b" id17 -->
  For the Atlas A3 products and Atlas A2 products, N/MCB take effect only in the modes listed in the table.
  <!-- end id17 -->

  <!-- npu="950" id18 -->
  For the Ascend 950PR&950DT products, bits 32 to 36 are invalid, and the shift-right configuration of the Atlas A3 products and Atlas A2 products cannot be reused.
  <!-- end id18 -->

- Vector quantization parameters correspond to the N-dimension column index of the original C cube. When moving out in blocks, check the parameter region offset, number of columns, alignment, and occupied range synchronously. The quantization region and activation region of the Fixpipe Buffer are addressed independently, and the element index cannot be passed directly to the address index parameter.
- When different move-out tasks require different coefficients, reconfigure them before the corresponding move-out is executed. `asc_set_l0c_copy_config` overwrites the activation address, quantization address, and UnitFlag initialization parameter at the same time each time. For the meaning of these three, see the parameter description of that API.

**Usage Example:**

Scenarios 4 and 5 of the [asc_copy_l0c2gm sample](../../../../../../../examples/02_simd_c_api/03_c_api/03_matrix_compute/asc_copy_l0c2gm/README.md) demonstrate Scalar and Vector quantization respectively. At runtime, select the environment according to the product support range declared in the sample. For the algorithm illustration and the coordination between quantization and ReLU, see [Real-time Quantization and Real-time ReLU Scenario Combination](accompanying_quantization_and_relu_scenario_combination.md).
