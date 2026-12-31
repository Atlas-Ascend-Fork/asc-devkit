# ReleaseMutexID \(ISASI\)<a name="ZH-CN_TOPIC_0000002406521145"></a>

<!-- md-trans-meta sourceCommit=f1ee4326e55ba94afac809c5da19e78e355efe77 translatedAt=2026-12-28T14:28:51.648Z pushedAt=2026-12-29T08:12:46.048Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: supported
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
- Atlas inference products AI Core: not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/intra_core_sync/ReleaseMutexID_ISASI_res.md#id1 -->

## Description<a name="section1386110162210"></a>

The header file path is `"basic_api/kernel_common.h"`.

Releases the MutexID obtained from the framework through [AllocMutexID](AllocMutexID_ISASI.md). When the static Tensor programming paradigm is used, the MutexID must be planned and managed by you, and this API cannot be called. For related constraints, see [Mutex description](Mutex_ISASI.md).

## Prototype<a name="section620mcpsimp"></a>

```cpp
__aicore__ inline void ReleaseMutexID(MutexID id)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| id | Input | MutexID type. Pass the MutexID obtained by calling AllocMutexID. |

## Return Value<a name="section640mcpsimp"></a>

None

## Constraints<a name="section633mcpsimp"></a>

The number of MutexIDs is limited. After use, call [ReleaseMutexID](ReleaseMutexID_ISASI.md) immediately to release the MutexID and prevent MutexID exhaustion.

## Examples<a name="section837496171220"></a>

For an example, see [Lock Example](Lock.md#section123275308128).
