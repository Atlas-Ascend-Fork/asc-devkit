# In-Transit Quantization

<!-- md-trans-meta sourceCommit=738572a8c12f54eac11ea37d9fe7c272a8821ebf translatedAt=2026-12-09T01:16:58.612Z pushedAt=2026-12-28T11:35:00.974Z nl=2 -->

In-transit quantization is a data conversion capability applied when cube computation results are moved from the L0C Buffer to Global Memory or the Unified Buffer (UB). Depending on whether the `quant` parameter is passed, the movement from the L0C Buffer to Global Memory/UB automatically selects the no-quantization, direct cast, scalar quantization, or tensor quantization mode.

## Call Form

When the `quant` parameter is not passed, the API selects either non-quantized output or direct cast output based on the source type and destination type:

```cpp
auto atom = make_copy(copy_l0c_to_gm{}).with(fixpipe_params);
copy(atom, dst, src);
```

When a `quant` parameter of the `uint64_t` type is passed, it indicates scalar quantization. The entire C cube shares the same quantization parameter:

```cpp
uint64_t quant = 1;
auto atom = make_copy(copy_l0c_to_gm{}).with(fixpipe_params);
copy(atom, dst, src, quant);
```

When a Tensor API tensor is passed as the `quant` parameter, it indicates tensor quantization. The quantization parameter is usually located in the L1 Buffer, with an element type of `uint64_t`, and each channel dimension corresponds to one quantization parameter:

```cpp
auto quant = make_tensor(make_mem_ptr(quant_addr),
    make_frame_layout<nd_ext_layout_ptn>(1, n));
auto atom = make_copy(copy_l0c_to_gm{}).with(fixpipe_params);
copy(atom, dst, src, quant);
```

## Quantization Parameters

The element type of both scalar quantization parameters and tensor quantization parameters is `uint64_t`.

<!-- npu="950" id1 -->
For Ascend 950PR&950DT products, the bit meanings of the quantization parameters are as follows:

| Bit | Meaning |
| :--- | :--- |
| 0 to 12 | Invalid bits. No attention is required. |
| 13 to 31 | M1. The data type is treated as float. The hardware uses the (1, 8, 10) format, that is, 1 sign bit, 8 exponent bits, and 10 mantissa bits, as the value to be multiplied in the quantization calculation. Bit 31 is the sign bit, bits 23 to 30 are the exponent bits, and bits 13 to 22 are the mantissa bits. The value cannot be inf/nan. |
| 32 to 36 | Invalid bits. No attention is required. |
| 37 to 45 | Offset. 9-bit integer data. The calculation result of multiplying the source data by the quantization coefficient or the accompanying coefficient can be added to the integer value indicated by Offset. If offset is not used, set it to 0. |
| 46 | Sign flag. If set to 1, the quantization result is signed (int8). If set to 0, the quantization result is unsigned (uint8). |
| 47 to 63 | Invalid bits. No attention is required. |
<!-- end id1 -->

## Constraints

- The tensor quantization parameter tensor should reside in the L1 Buffer, with an element type of `uint64_t` and a 32-byte aligned address.
- Quantization parameters cannot be `inf`, `nan`, or denormalized numbers. This is a hardware constraint, and the API does not check the parameter values separately.
- `round_mode::hybrid` is supported only in quantization output scenarios where the source type is `float` and the destination type is `hifloat8_t`.
- When `quant` is not passed, only non-quantized output or direct cast output from `float` to `half`/`bfloat16_t` is supported.
