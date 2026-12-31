# mem_bar

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:28:51.900Z pushedAt=2026-12-28T11:35:01.034Z nl=2 -->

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

The header file path is `"tensor_api/experimental/arch/vector/control/register_sync.h"`, and the API namespace is `asc::te::experimental`.

`mem_bar` is a synchronization API between different pipelines inside a Reg vector compute function. The API specifies the source pipeline and the destination pipeline through template parameters: Unified Buffer (UB) accesses located after `mem_bar` in the destination pipeline need to wait for all UB accesses located before `mem_bar` in the source pipeline to complete before they can be executed.

In the read/write scenario, if the read instruction and the write instruction use the same register, the hardware can trigger register ordering, and the instructions are executed in code order, with no need to insert a synchronization API. If different registers are used and the two pipelines need to access the same block of UB address space in code order, this API needs to be called. The write-after-write scenario is similar.

This API takes effect only on the AIV and is not used for MTE pipeline synchronization, inter-core synchronization, or whole-core synchronization.

## Prototype

```cpp
template <mem_type src, mem_type dst>
__simd_callee__ inline void mem_bar()
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| --- | --- |
| src | Source pipeline, of type `mem_type`. UB accesses located before this API in this pipeline need to complete first. For specific values, see [Table 2](#mem-type-values). |
| dst | Destination pipeline, of type `mem_type`. UB accesses located after this API in this pipeline wait for the source pipeline. For specific values, see [Table 2](#mem-type-values). |

<a id="mem-type-values"></a>

**Table 2** mem_type values

| mem_type Value | Meaning |
| --- | --- |
| vec_store | Vector write UB pipeline inside the `__simd_vf__` function, corresponding to the register-to-UB data move-out API, such as `store`. |
| vec_load | Vector read UB pipeline inside the `__simd_vf__` function, corresponding to the UB-to-register data move-in API, such as `load`. |
| scalar_store | Scalar write UB pipeline inside the `__simd_vf__` function. |
| scalar_load | Scalar read UB pipeline inside the `__simd_vf__` function. |
| vec_all | All vector read/write UB pipelines inside the `__simd_vf__` function. |
| scalar_all | All scalar read/write UB pipelines inside the `__simd_vf__` function. |

<a id="mem-bar-supported-combinations"></a>

**Table 3** `src` and `dst` combination values

| src | dst |
| --- | --- |
| `mem_type::vec_store` | `mem_type::vec_load` |
| `mem_type::vec_load` | `mem_type::vec_store` |
| `mem_type::vec_store` | `mem_type::vec_store` |
| `mem_type::vec_store` | `mem_type::scalar_load` |
| `mem_type::vec_store` | `mem_type::scalar_store` |
| `mem_type::vec_load` | `mem_type::scalar_store` |
| `mem_type::scalar_store` | `mem_type::vec_load` |
| `mem_type::scalar_store` | `mem_type::vec_store` |
| `mem_type::scalar_load` | `mem_type::vec_store` |
| `mem_type::vec_all` | `mem_type::vec_all` |
| `mem_type::vec_all` | `mem_type::scalar_all` |
| `mem_type::scalar_all` | `mem_type::vec_all` |

## Return Value

None

## Data Type

None

## Constraints

- Only the template parameter combinations listed in [Table 3](#mem-bar-supported-combinations) are supported. Other combinations cause compile-time errors.
- In the read/write dependency scenario, if the read instruction and the write instruction use the same register, register ordering is triggered, and there is no need to additionally call this API.
- Use this API only when the UB addresses accessed by different pipelines have a dependency. Redundant synchronization degrades performance.
- This API should be called in a `__simd_vf__` function or a `__simd_callee__` function.

## Examples

In the following example, `data` is both the source tensor for moving data in and the destination tensor for moving data out. The vector read UB operation in the later loop iteration and the vector write UB operation in the previous loop iteration access the same block of UB address space. Therefore, `mem_bar` needs to be called before each read so that the vector read pipeline waits for the vector write pipeline to complete.

```cpp
template <typename Tensor>
__simd_vf__ inline void Process(Tensor data, uint16_t repeatTimes)
{
    using T = typename Tensor::data_type;
    const auto mask = asc::te::experimental::all_mask<T>();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        asc::te::experimental::mem_bar<asc::te::experimental::mem_type::vec_store,
                                       asc::te::experimental::mem_type::vec_load>();
        auto value = asc::te::experimental::load(data, asc::te::make_coord(0));
        value.with_mask(mask);
        // Use value to complete register computation.
        asc::te::experimental::store(data, asc::te::make_coord(0), value);
    }
}
```
