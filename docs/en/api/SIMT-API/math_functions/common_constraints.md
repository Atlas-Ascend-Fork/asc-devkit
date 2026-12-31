# Common Constraints

<!-- md-trans-meta sourceCommit=469aed2f5d74d6ccb4caa70ba692072826672661 translatedAt=2026-12-09T02:43:17.506Z pushedAt=2026-12-28T11:35:01.054Z nl=2 -->

This document describes the common constraints of SIMT math functions and type conversion APIs. The current content covers the saturation mode setting: how saturation behavior handles the special values nan and inf, and results that exceed the target type range after conversion, as well as how the CTRL register and API suffixes control saturation behavior. For a systematic introduction to saturation and overflow, see the [Saturation and Overflow Handling](../../../guide/technical_appendix/floating_point_computation/floating_point_basics.md#saturation-and-overflow-handling) section in *Floating-Point Computation Basics*.

## Saturation Mode Setting

### Saturation Behavior

**Table 1** Mode description of saturation behavior

| Mode | Description | API Name Format |
| --- | --- | --- |
| Non-saturation mode | Default mode.<br>If the input exceeds the range that this type can represent, the conversion result is the inf value with the corresponding sign.<br>If the input is nan, the conversion result is nan. | srctype2dsttype_r[xx] |
| Saturation mode | In saturation mode:<br>If the input is +inf, or exceeds the maximum value that this type can represent, the conversion result is the maximum value.<br>If the input is -inf, or is less than the minimum value that this type can represent, the conversion result is the minimum value.<br>If the input is nan, the conversion result is 0. | srctype2dsttype_r[xx]_sat |

### Ways to Control Saturation Behavior

Saturation behavior is controlled by the register CTRL\[60\], CTRL\[48\], and the API function simultaneously. In SIMD and SIMT mixed programming scenarios, for the CTRL register setting, see the [SetCtrlSpr\(ISASI\)](../../SIMD-API/basic_api/special_register_access/SetCtrlSpr_ISASI.md) API. **Setting the CTRL register is not supported in SIMT programming scenarios.**

When wide-range data is converted to narrow-range data and the target type of the conversion is not float, including float to half, float to bfloat16\_t, bfloat16\_t to half, float or half to hifloat8\_t, float8\_e4m3\_t, or float8\_e5m2\_t, the saturation behavior of the API is affected by the hardware registers CTRL\[60\] and CTRL\[48\]. The specific behavior is as follows:

- When CTRL\[60\] = 0, the saturation behavior is controlled independently by the API.
  - The API conversion result with the \_\_sat suffix is saturation mode.
  - The API conversion result without the \_\_sat suffix is non-saturation mode.

- When CTRL\[60\] = 1, the saturation behavior is controlled only globally by CTRL\[48\].
  - When CTRL\[48\] = 1, the API conversion result is non-saturation mode.
  - When CTRL\[48\] = 0, the API conversion result is saturation mode.

**Table 2** Final saturation behavior of wide-range data conversion to narrow-range data

| Ctrl[60] | Ctrl[48] | API Name Format | Final Saturation Behavior |
| --- | --- | --- | --- |
| 0 | / | Without __sat | Non-saturation |
| 1 | 1 | / | Non-saturation |
| 0 | / | __sat | Saturation |
| 1 | 0 | / | Saturation |

For the following two cases, the saturation behavior is controlled only by CTRL\[48\].

- Narrow-range data is converted to wide-range data, and the destination operand type of the conversion is not float, that is, half to bfloat16\_t, hifloat8\_t to half.
- half to half, bfloat16\_t to bfloat16\_t.

The specific behavior is as follows:

- When CTRL\[48\] = 1, the API conversion result is non-saturation mode.
- When CTRL\[48\] = 0, the API conversion result is saturation mode.

**Table 3** Final saturation behavior of narrow-range data conversion to wide-range data and same-type data conversion

| Ctrl[60] | Ctrl[48] | Final Saturation Behavior |
| --- | --- | --- |
| / | 1 | Non-saturation |
| / | 0 | Saturation |

For cases where the target type of the conversion is float, all type conversion APIs support only non-saturation mode. When a floating-point number is converted to an integer, the conversion result always uses saturation mode.
