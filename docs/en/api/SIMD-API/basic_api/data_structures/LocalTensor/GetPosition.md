# GetPosition<a name="ZH-CN_TOPIC_0000002364845741"></a>

<!-- md-trans-meta sourceCommit=30378eb7a1050bcbaa328020afe15227e4cbf9cb translatedAt=2026-12-09T04:44:00.895Z pushedAt=2026-12-28T11:34:27.303Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/data_structures/LocalTensor/GetPosition_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

Obtains the [TPosition](../../aux_data_structures/TPosition.md) logical position of the LocalTensor. Supports TPosition values VECIN, VECOUT, VECCALC, A1, A2, B1, B2, CO1, and CO2.

## Prototype<a name="section620mcpsimp"></a>

```cpp
__aicore__ inline int32_t GetPosition() const
```

## Parameters<a name="section622mcpsimp"></a>

None

## Return Value<a name="section640mcpsimp"></a>

The [TPosition](../../aux_data_structures/TPosition.md) logical position where the **LocalTensor** is located.

## Constraints<a name="section633mcpsimp"></a>

None

## Examples<a name="section17531157161314"></a>

```cpp
// Example.
AscendC::TPosition srcPos = (AscendC::TPosition)inputLocal.GetPosition();
if (srcPos == AscendC::TPosition::VECCALC) {
    // Processing logic 1.
} else if (srcPos == AscendC::TPosition::A1) {
    // Processing logic 2.
} else {
    // Processing logic 3.
}
```
