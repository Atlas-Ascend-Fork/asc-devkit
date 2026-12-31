# General Constraints

<!-- md-trans-meta sourceCommit=a5710bf3f79bd344e7d43939c591ad06eba17605 translatedAt=2026-12-28T14:58:30.893Z pushedAt=2026-12-29T08:12:46.115Z nl=2 -->

The data movement APIs share general rules for address alignment, storage capacity, parameter units, and synchronization. Complete the checks in this section before calling the APIs. When the requirements in a specific API documentation are stricter, the specific API prevails.

## Address Alignment Constraints

The architecture baseline alignment of each storage unit in NPU architecture version 3510 is shown in the following table.

**Table 1** Address alignment requirements of storage units

| Storage Unit | Address Space or Object | Architecture Baseline Alignment | Description |
| --- | --- | --- | --- |
| Global Memory | `__gm__` | 1 byte | The API may still require 2-byte or 4-byte alignment based on the data type. |
| UB | `__ubuf__` | 32 bytes | Normal DMA movement usually requires 32-byte alignment. NDDMA and some Reg APIs have different requirements. |
| L1 Buffer | `__cbuf__` | 32 bytes | Consistent with the DataBlock size. |
| L0A/L0B Buffer | `__ca__`/`__cb__` | 512 bytes | Two-dimensional and three-dimensional cube movement usually uses a complete fractal as the granularity. |
| L0C Buffer | `__cc__` | 64 bytes | Requirement for the source address of the L0C move-out API. |
| BiasTable Buffer | `uint64_t` destination address | 64 bytes | The capacity upper limit is 4 KB. |
| Fixpipe Buffer quantize parameter space | `__fbuf__` | 128 bytes | The capacity upper limit is 4 KB. |
| Fixpipe Buffer ReLU parameter space | `__fbuf__` | 64 bytes | The capacity upper limit is 2 KB. |

The architecture baseline is not the final constraint for all prototypes. For example, the destination UB address of NDDMA allows 1-byte alignment, and some element or mask modes of Reg load and store can be aligned by data type, 8 bytes, or 16 bytes. When an address does not meet the requirements of a normal API, select the corresponding non-aligned API instead of rounding the address forward or expanding the access range to read/write unallocated space.

## Parameter Units

Data movement parameters commonly use the following units:

- `size` is usually in bytes, but APIs such as `asc_copy_ub2ub`, `asc_copy_ub2l1`, and `asc_copy_l12bt` process it at a 32-byte granularity, and the unaligned part may be truncated downward.
- `burst_len` and `len_burst` may be in bytes, 32-byte DataBlocks, 64 bytes, or 512-byte fractals.
- `src_stride` and `dst_stride` may represent the distance between the **start addresses** of adjacent data blocks. `src_gap` and `dst_gap` usually represent the interval from the **end address of the preceding data block to the start address of the next data block**.
- In L1-to-L0A/L0B two-dimensional movement, the row/column start positions and strides may be in units of 16 elements, 32 bytes, or 512-byte fractals, respectively.
- In NDDMA, the loop size of each dimension, source stride, destination stride, and Padding count are in units of elements.
- The offset of the Reg API may be in units of elements, bytes, or DataBlocks.

Parameters with the same name may use different units in different APIs. When calculating the source and destination address spans, first convert all parameters to bytes according to the API documentation, and then check the alignment and boundaries.

## Move Size and Storage Boundaries

The main on-chip storage capacities in [NPU architecture version 3510 hardware specifications](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md) are as follows:

| Storage Unit | Capacity Upper Limit |
| --- | --- |
| UB | 256 KB. The actually available space also deducts the SIMD VF stack, reserved space, and the Data Cache when SIMD and SIMT are mixed. |
| L1 Buffer | 512 KB |
| L0A/L0B Buffer | 64 KB each |
| L0C Buffer | 256 KB |
| L0A_MX/L0B_MX Buffer | 4 KB each |
| BiasTable Buffer | 4 KB |
| Fixpipe Buffer | 4 KB for the quantize parameter space and 2 KB for the ReLU parameter space |

The source and destination start addresses plus the actual access span must not exceed the allocated range. In high-dimensional tiling mode, add the start offset of the last data block to the block length. For a non-32-byte valid length between GM and UB, include the 32-byte padding access on the UB side, even when using a normal API. Left and right Padding must also be included in the actual span. For in-band format or type conversion, recalculate the space based on the destination data type and destination layout. For cube movement, also include the padding elements in the boundary fractals.

## Execution Scope

- Cube data movement APIs usually take effect only on the AIC, and vector data movement APIs usually take effect only on the AIV. When called on an unsupported execution core, some APIs return directly without performing the movement.
- The Reg load and store APIs are used only within the Vector Function (a function marked with `__simd_vf__`) on the AIV.
- The L1-to-UB API is issued on the AIC and selects the destination AIV through `sub_blockid`. When data is shared between the AIC and the AIV, the corresponding inter-core synchronization requirements must also be met.
- When macros are used to distinguish the AIC and AIV code paths, ensure that the API is executed only in the branch it supports.

## Multi-Instruction Synchronization

Move instructions are issued by the Scalar and then executed asynchronously on the corresponding hardware pipeline. The completion order between different pipelines cannot be inferred solely from the source code order. Synchronization falls into the following two categories:

- **Same-pipeline synchronization:** When the destination addresses of multiple PIPE_MTE2 or PIPE_MTE3 instructions overlap, use [asc_sync_pipe](../../sync/intra_core_sync/asc_sync_pipe.md) to wait for the preceding move to complete before issuing a subsequent move that overwrites the same region.
- **Different-pipeline synchronization:** When the producer and the consumer are on different pipelines, use [asc_sync_notify](../../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../../sync/intra_core_sync/asc_sync_wait.md) to establish an event dependency, or select the corresponding easy-to-use synchronization API according to the API documentation.

The left side of Figure 1 shows that the destination GM ranges of two UB-to-GM moves overlap, and the right side shows that the destination UB ranges of two GM-to-UB moves overlap. In both scenarios, wait for the preceding instruction to complete within the same move pipeline.

**Figure 1** Destination address overlap of the move

![Destination address overlap of the move](../../../../figures/datacopy_address_overlap_sync_diagram_c_api.png "Destination address overlap of the move")

The following code shows the synchronization method when the destination regions of two GM-to-UB moves on PIPE_MTE2 overlap:

```c
asc_copy_gm2ub(ub0, gm0, size0);
asc_sync_pipe(PIPE_MTE2);
asc_copy_gm2ub(ub1, gm1, size1);
```

If the result of the GM-to-UB move is subsequently read by PIPE_V, establish a dependency from PIPE_MTE2 to PIPE_V:

```c
asc_copy_gm2ub(ub0, gm0, size0);
asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
// Call the PIPE_V API that reads ub0 here.
```

The event ID is shared by the same pair of source and destination pipelines. The pipeline and event parameters of `asc_sync_notify` and `asc_sync_wait` must be exactly the same. For available pipeline combinations and event resources, see [Intra-Core Synchronization](../../sync/overview.md#intra-core-synchronization-principles).

## Address Overlap

Whether the valid source and destination move regions may overlap is determined by the specific API. In NPU architecture version 3510, the internal UB copy requires that the source and destination DataBlocks actually involved in the move do not overlap with each other. Even if the overall spans of the two address ranges may intersect, `asc_copy_ub2ub` cannot be used as a `memmove` that supports overlapping regions. When Reg instructions access overlapping UB regions and a read/write conflict exists, use [asc_mem_bar](../../reg_compute/reg_sync/asc_mem_bar.md) according to the corresponding API requirements.

## Initialization and Configuration State

- Kernel entry initialization is used to eliminate the impact of control state left over from preceding tasks: for versions earlier than CANN 9.3.0, it is recommended to call [asc_init](../../utils/sys_init/asc_init.md) first; for CANN 9.3.0 and later, the compiler manages initialization at the Kernel entry, so manual invocation is not required. `asc_init` should be called only at the Kernel entry and should not be used to reset state in the middle of a kernel.
- Configuration APIs such as Padding, loop, Nz format conversion, quantize, activation, and cube three-dimensional movement affect subsequent move instructions. Before reusing a configuration, confirm that all related fields have been updated for the current task.
- When multiple cores may read the same GM block and the data may be updated by other cores, refresh the NDDMA DataCache before NDDMA as required by [asc_ndim_copy_dci](../../vector_datamove/asc_ndim_copy_dci.md).

For storage space and general C API rules, see [General Description and Constraints](../../general_description_and_constraints.md).
