# RoundMode<a name="ZH-CN_TOPIC_0000001956862301"></a>

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:14:36.335Z pushedAt=2026-12-29T08:12:46.023Z nl=2 -->

| Parameter | Description |
| :-- | :-- |
| RoundMode | Used to set the rounding mode.<br>enum class RoundMode { <br>    CAST_NONE = 0, <br>    CAST_RINT, <br>    CAST_FLOOR,<br>    CAST_CEIL,<br>    CAST_ROUND,<br>    CAST_TRUNC,<br>    CAST_ODD,<br>    CAST_HYBRID <br>};<br>&bull;&nbsp;&nbsp;CAST_NONE: When the conversion process involves precision loss, it is handled in the CAST_RINT mode; when no precision loss occurs, no rounding is performed.<br>&bull;&nbsp;&nbsp;CAST_RINT: Round to the nearest even number.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the first bit of the part to be rounded is 0, no carry occurs.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the first bit of the part to be rounded is 1 and the subsequent bits are not all 0, a carry occurs.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the first bit of the part to be rounded is 1 and the subsequent bits are all 0: when the last bit of the non-rounded part is 0, no carry occurs. When the last bit of the non-rounded part is 1, a carry occurs.<br>&bull;&nbsp;&nbsp;CAST_FLOOR: Round toward negative infinity.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the sign bit (S) is 0 (positive number), no carry occurs.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the sign bit (S) is 1 (negative number): when the part to be rounded is all 0, no carry occurs. Otherwise, a carry occurs.<br>&bull;&nbsp;&nbsp;CAST_CEIL: Round toward positive infinity.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the sign bit (S) is 1 (negative number), no carry occurs.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the sign bit (S) is 0 (positive number): when the part to be rounded is all 0, no carry occurs. Otherwise, a carry occurs.<br>&bull;&nbsp;&nbsp;CAST_ROUND: Round half up. If the first bit of the part to be rounded is 0, no carry occurs. Otherwise, a carry occurs.<br>&bull;&nbsp;&nbsp;CAST_TRUNC: Directly discard the part to be rounded.<br>&bull;&nbsp;&nbsp;CAST_ODD: Round to the nearest odd number.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the part to be rounded is all 0, no carry occurs.<br>&nbsp;&nbsp;&nbsp;&nbsp;-&nbsp;&nbsp;If the part to be rounded is not all 0: when the last bit of the non-rounded part is 1, no carry occurs. When the last bit of the non-rounded part is 0, a carry occurs.<br>&bull;&nbsp;&nbsp;CAST_HYBRID: Random rounding, which currently refers specifically to random rounding when the output result is of the hifloat8_t data type. |

```cpp
enum class RoundMode {
    CAST_NONE = 0,
    CAST_RINT,
    CAST_FLOOR,
    CAST_CEIL,
    CAST_ROUND,
    CAST_TRUNC,
    CAST_ODD,
    CAST_HYBRID
};
```
