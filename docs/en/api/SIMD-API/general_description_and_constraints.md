# General Description and Constraints<a id="simd_api_general_description_constraints"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T12:17:47.469Z pushedAt=2026-12-29T08:12:45.885Z nl=2 -->

This document is intended for SIMD API developers. It describes the general descriptions and constraints that need to be considered when using the four categories of APIs: [C API](c_api/c_api.md), [Tensor API](tensor_api/tensor_api.md), [basic API](basic_api/basic_api.md), and [advanced API](adv_api/adv_api.md).

**Table 1** Basic programming models and reference documentation of each API category

| API Type | Programming Model | Reference Documentation |
| --- | --- | --- |
| C API | Pointer-based programming in C, where you manage local memory and synchronization. | [C Programming Overview](../../guide/programming_guide/programming_model/ai_core_simd_programming/c_pointer_programming/c_programming_overview.md) |
| Tensor API | Programming based on extended tensors that carry layout information. | [C++ Tensor Programming Overview](../../guide/programming_guide/programming_model/ai_core_simd_programming/cpp_tensor_programming/cpp_tensor_programming_overview.md) |
| Basic API | Programming based on C++ basic tensors. You can manage local memory and synchronization, or use TPipe and TQue to manage resources and pipeline synchronization. | [C++ Tensor Programming Overview](../../guide/programming_guide/programming_model/ai_core_simd_programming/cpp_tensor_programming/cpp_tensor_programming_overview.md)<br>[TPipe and TQue Programming Paradigm](../../guide/programming_guide/programming_model/ai_core_simd_programming/tpipe_tque_programming/tpipe_tque_paradigm.md) |
| Advanced API | Programming based on C++ tensors, typically used with the TPipe and TQue programming paradigm. | [TPipe and TQue Programming Paradigm](../../guide/programming_guide/programming_model/ai_core_simd_programming/tpipe_tque_programming/tpipe_tque_paradigm.md) |

## General Constraints

### General Address Alignment Constraints<a id="alignment_requirements"></a>

The storage units on the AI Core are used to store the source operands and destination operands of vector computation and cube computation. The alignment requirements of various storage units are shown in [Table 2](#alignment_requirements_table). Therefore, the start address alignment requirements of Ascend C API operands should be consistent with the alignment requirements of these storage units. **Note that if an API explicitly specifies the start address alignment requirement of the operand, the description in the specific API shall prevail.**

**Table 2** Common alignment requirements of different storage units

<a id="alignment_requirements_table"></a>

| Storage Location | Common Alignment Requirement |
| --- | --- |
| Global Memory | No alignment requirement |
| UB | 32-byte alignment |
| L1 Buffer | 32-byte alignment |
| L0A Buffer/L0B Buffer | 512-byte alignment |
| L0C Buffer | 64-byte alignment |
| BiasTable Buffer | 64-byte alignment |
| Fixpipe Buffer | 64-byte alignment |

> [!NOTE] Note
> The address alignment requirements in the preceding table are applicable to the general case. Specific APIs may have different requirements. The following lists some special cases (the APIs involved use the C API as an example):
>
> - Global Memory: When the data type of [asc_ndim_copy_gm2ub](c_api/vector_datamove/asc_ndim_copy_gm2ub.md) is b16 or b32, the GM source address requires 2-byte or 4-byte alignment, respectively.
> - UB: The UB destination address of [asc_ndim_copy_gm2ub](c_api/vector_datamove/asc_ndim_copy_gm2ub.md) requires only 1-byte alignment.
> - L0C Buffer: [asc_mmad](c_api/cube_compute/mmad_compute/asc_mmad.md) on NPU architecture version 3510 requires 1024-byte alignment for the L0C result address.
> - Fixpipe Buffer: [asc_copy_l12fb](c_api/cube_datamove/cube_compute_load/asc_copy_l12fb_arch_3510.md) on NPU architecture version 3510 requires 128-byte alignment for the in-band Vector quantization parameter address.

### General Address Overlap Constraints<a id="address_overlap_constraints"></a>

When using high-dimensional tiled computation APIs, to save address space, the source operand and the destination operand can use the same storage space. When using address overlap, the following constraints must be satisfied:

- Within a single iteration, the source operand and the destination operand must overlap completely. Partial overlap is not supported.
- Across multiple iterations, overlap between the destination operand of a preceding iteration and the source operand of a subsequent iteration is not supported. For example, when the destination operand of the Nth iteration is the source operand of the (N+1)th iteration, the Nth iteration may overwrite the source data that the subsequent iteration still needs to read, causing the computation result to not meet expectations.
- For some binary computation APIs, when the data type is half, int32_t, or float, overlap between the destination operand of a preceding iteration and the source operand of a subsequent iteration can be supported if the API-specific conditions are satisfied. This overlap is limited to the overlap between the destination operand and the second source operand, and `src1RepStride` or `dstRepStride` must be 0. For the specific supported APIs, refer to the corresponding API documentation.
- Across multiple iterations, overlap between the destination operand of a preceding iteration and the destination operand of a subsequent iteration is not supported. The data written by the preceding iteration may be overwritten by the subsequent iteration, causing the computation result to not meet expectations.

**Figure 1** Address overlap example (not supported)<a id="address_overlap_example"></a>    
![](../figures/address_overlap_unsupported.png "Address overlap example (not supported)")

> [!NOTE] Note
> The general address overlap constraints described in this section apply to general cases of the C API and basic API. If the API reference contains additional special descriptions, the description in the specific API shall prevail.
> If an API does not describe the address overlap constraint, address overlap for tensor high-dimensional tiled computation is considered not supported, and the computation result may not meet expectations when addresses overlap.

### Atomic Operations

Atomic operations are used in scenarios where multiple execution units or multiple cores concurrently access the same Global Memory location. Normal writes may cause read-modify-write overwrites: multiple execution units read the same old value in sequence and then write back their results separately, and the result written later overwrites the result written earlier. An atomic operation treats the read-modify-write process at a specified location as an indivisible operation, preventing concurrent updates from overwriting each other.

Atomic operations include the following two types:

- Data movement with inline atomic operation: applies to the data movement that subsequently writes to Global Memory.
- Scalar atomic operation: directly performs addition, subtraction, maximum, minimum, exchange, or compare-and-exchange on a specified Global Memory address.

When the four categories of APIs involve concurrent updates to Global Memory data, the atomic operation APIs that can be used and their descriptions are shown in Table 3.

**Table 3** Atomic operation APIs and usage

| API Category | Atomic Operation APIs and Usage |
| --- | --- |
| C API | <br>&bull; Data movement with inline atomic operation:<br>[asc_set_atomic_add](c_api/atomic/datamove_atomic/asc_set_atomic_add.md), [asc_set_atomic_max](c_api/atomic/datamove_atomic/asc_set_atomic_max.md), [asc_set_atomic_min](c_api/atomic/datamove_atomic/asc_set_atomic_min.md), [asc_disable_dma_atomic](c_api/atomic/datamove_atomic/asc_disable_dma_atomic.md)<br>&bull; Scalar atomic operation:<br>[asc_atomic_add](c_api/atomic/scalar_atomic/asc_atomic_add.md), [asc_atomic_min](c_api/atomic/scalar_atomic/asc_atomic_min.md), [asc_atomic_max](c_api/atomic/scalar_atomic/asc_atomic_max.md), [asc_atomic_exch](c_api/atomic/scalar_atomic/asc_atomic_exch.md), [asc_atomic_cas](c_api/atomic/scalar_atomic/asc_atomic_cas.md) |
| Tensor API | <br>&bull; Data movement with inline atomic operation:<br>[set_atomic_add](tensor_api/atomic/set_atomic_add.md), [set_atomic_max](tensor_api/atomic/set_atomic_max.md), [set_atomic_min](tensor_api/atomic/set_atomic_min.md), [disable_dma_atomic](tensor_api/atomic/disable_dma_atomic.md)<br>&bull; Scalar atomic operation:<br>[atomic_add](tensor_api/atomic/atomic_add.md), [atomic_sub](tensor_api/atomic/atomic_sub.md), [atomic_min](tensor_api/atomic/atomic_min.md), [atomic_max](tensor_api/atomic/atomic_max.md), [atomic_inc](tensor_api/atomic/atomic_inc.md), [atomic_dec](tensor_api/atomic/atomic_dec.md), [atomic_and](tensor_api/atomic/atomic_and.md), [atomic_or](tensor_api/atomic/atomic_or.md), [atomic_xor](tensor_api/atomic/atomic_xor.md), [atomic_exch](tensor_api/atomic/atomic_exch.md), [atomic_cas](tensor_api/atomic/atomic_cas.md) |
| Basic API | <br>&bull; Data movement with inline atomic operation:<br>[SetAtomicAdd](basic_api/atomic_operations/SetAtomicAdd.md), [SetAtomicMax](basic_api/atomic_operations/SetAtomicMax_ISASI.md), [SetAtomicMin](basic_api/atomic_operations/SetAtomicMin_ISASI.md), [DisableDmaAtomic](basic_api/atomic_operations/DisableDmaAtomic.md)<br>&bull; Scalar atomic operation:<br>[AtomicAdd](basic_api/atomic_operations/AtomicAdd.md), [AtomicMin](basic_api/atomic_operations/AtomicMin.md), [AtomicMax](basic_api/atomic_operations/AtomicMax.md), [AtomicExch](basic_api/atomic_operations/AtomicExch.md), [AtomicCas](basic_api/atomic_operations/AtomicCas.md) |
| Advanced API | The Matmul API can enable AtomicAdd, AtomicMax, or AtomicMin operations through the `enAtomic` parameter of [GetTensorC](adv_api/cube_compute/Matmul_Kernel/GetTensorC.md). Whether other advanced APIs support atomic operations is subject to the description of the specific API. When an API does not provide the related capability, the atomic operation APIs of the basic API can be used. |

When using atomic accumulation, an explicit execution order must be established between the initial value write and subsequent atomic updates to prevent normal writes from overwriting atomic updates that have not yet completed. An atomic operation guarantees the indivisibility of a single update but does not guarantee that multiple atomic updates complete in source code order. Floating-point accumulation may also produce numerical differences due to different execution orders. When the execution order needs to be determined, the applicable intra-core or inter-core synchronization API must still be used.

For the specific requirements of deterministic computation, refer to [Atomic Operation Feature Description](basic_api/atomic_operations/key_features.md) of the basic API and [Atomic Operation Feature Description](c_api/atomic/key_features.md) of the C API.

### Data Dependency and Synchronization

Data movement, vector computation, and cube computation on the AI Core are executed by different hardware pipelines. Instructions within the same core across different pipelines and between different cores may execute asynchronously. For example, data moved from GM to UB is typically written by the MTE2 pipeline and subsequently read by the Vector pipeline for vector computation. Different cores may also exchange data through Global Memory or on-chip storage. Even if the related APIs are called in order in the source code, a subsequent operation may start executing before the preceding data write completes. Therefore, there are two types of synchronization:

- When a data dependency exists between different pipelines within the same AI Core, intra-core synchronization is required to establish the execution order.
- When a data dependency exists between different cores, inter-core synchronization is required to establish the execution order.

The synchronization APIs that the four categories of APIs can use in intra-core pipeline dependency scenarios are as follows:

**Table 4** Intra-core synchronization APIs

| API Category | Synchronization Between Different Pipelines | Synchronization Within the Same Pipeline |
| --- | --- | --- |
| C API | Pipeline event synchronization:<br>&bull; [asc_sync_notify](c_api/sync/intra_core_sync/asc_sync_notify.md)/[asc_sync_wait](c_api/sync/intra_core_sync/asc_sync_wait.md)<br>&bull; Ascend 950PR&950DT products can also use [asc_lock](c_api/sync/intra_core_sync/asc_lock.md)/[asc_unlock](c_api/sync/intra_core_sync/asc_unlock.md) | Use [asc_sync_pipe](c_api/sync/intra_core_sync/asc_sync_pipe.md) to wait for the preceding instructions of a specified pipeline to complete. |
| Tensor API | Use the `lock`/`unlock` member functions of [mutex](tensor_api/sync/mutex.md) to manage resource handover between pipelines, or use [lock_guard](tensor_api/sync/lock_guard.md) to manage the scope of the lock. | Use [sync_pipe](tensor_api/sync/sync_pipe.md) to wait for the preceding instructions of a specified pipeline or all pipelines to complete. |
| Basic API | Pipeline event synchronization:<br>&bull; [SetFlag/WaitFlag](basic_api/sync_control/intra_core_sync/SetFlag_WaitFlag_ISASI.md)<br>&bull; The member functions of the same name in the [TQueSync](basic_api/sync_control/intra_core_sync/TQueSync.md) class<br>&bull; Ascend 950PR&950DT products can also use [Lock](basic_api/sync_control/intra_core_sync/Lock.md)/[Unlock](basic_api/sync_control/intra_core_sync/Unlock.md) of [Mutex](basic_api/sync_control/intra_core_sync/Mutex_ISASI.md) | Use [PipeBarrier](basic_api/sync_control/intra_core_sync/PipeBarrier_ISASI.md) to wait for the preceding instructions of a specified pipeline to complete. |
| Advanced API | Some APIs of the advanced API provide an explicit synchronization mode or matching wait APIs:<br>&bull; The Matmul API distinguishes synchronous and asynchronous modes through the `sync` parameter. In asynchronous mode, the matching wait API must be called.<br>&bull; The [Fill](adv_api/tensor_transform/Fill.md) documentation explicitly requires the caller to insert synchronization in specific pipeline dependency scenarios. | Use [PipeBarrier](basic_api/sync_control/intra_core_sync/PipeBarrier_ISASI.md) to wait for the preceding instructions of a specified pipeline to complete. |

When an execution order requirement exists between different AI Cores, inter-core synchronization APIs must be used. The inter-core synchronization APIs of the four categories of APIs are as follows:

**Table 5** Inter-core synchronization APIs

| API Category | Inter-core Synchronization APIs |
| --- | --- |
| C API | Use four types of inter-core synchronization APIs:<br>&bull; [asc_sync_block_arrive](c_api/sync/inter_core_sync/asc_sync_block_arrive.md)/[asc_sync_block_wait](c_api/sync/inter_core_sync/asc_sync_block_wait.md)<br>&bull; [asc_sync_inter_arrive](c_api/sync/inter_core_sync/asc_sync_inter_arrive.md)/[asc_sync_inter_wait](c_api/sync/inter_core_sync/asc_sync_inter_wait.md)<br>&bull; [asc_sync_intra_arrive](c_api/sync/inter_core_sync/asc_sync_intra_arrive.md)/[asc_sync_intra_wait](c_api/sync/inter_core_sync/asc_sync_intra_wait.md)<br>&bull; [asc_sync_subblock_arrive](c_api/sync/inter_core_sync/asc_sync_subblock_arrive.md)/[asc_sync_subblock_wait](c_api/sync/inter_core_sync/asc_sync_subblock_wait.md) |
| Tensor API | Use the [block, intra, inter, and subblock synchronization](tensor_api/sync/block_sync.md) APIs:<br>&bull; `sync_block_arrive`/`sync_block_wait`<br>&bull; `sync_intra_arrive`/`sync_intra_wait`<br>&bull; `sync_inter_arrive`/`sync_inter_wait`<br>&bull; `sync_subblock_arrive`/`sync_subblock_wait` |
| Basic API | Hardware synchronization:<br>&bull; [CrossCoreSetFlag](basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md)/[CrossCoreWaitFlag](basic_api/sync_control/inter_core_sync/CrossCoreWaitFlag_ISASI.md)<br>&bull; [SyncAll](basic_api/sync_control/inter_core_sync/SyncAll.md) (hardware synchronization scenario)<br>Software synchronization:<br>&bull; [IBSet](basic_api/sync_control/inter_core_sync/IBSet.md)/[IBWait](basic_api/sync_control/inter_core_sync/IBWait.md)<br>&bull; [SyncAll](basic_api/sync_control/inter_core_sync/SyncAll.md) (software synchronization scenario)<br>&bull; [InitDetermineComputeWorkspace](basic_api/sync_control/inter_core_sync/InitDetermineComputeWorkspace.md), [NotifyNextBlock](basic_api/sync_control/inter_core_sync/NotifyNextBlock.md), [WaitPreBlock](basic_api/sync_control/inter_core_sync/WaitPreBlock.md) (the three APIs must be used in combination) |
| Advanced API | The inter-core synchronization of the advanced API is determined by the specific API scenario:<br>&bull; Matmul may internally use [CrossCoreSetFlag](basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md)/[CrossCoreWaitFlag](basic_api/sync_control/inter_core_sync/CrossCoreWaitFlag_ISASI.md). When using a Matmul object, avoid flagId conflicts.<br>&bull; For cross-core dependencies of HCCL APIs, use [SyncAll](basic_api/sync_control/inter_core_sync/SyncAll.md) or other inter-core synchronization APIs according to the API description. |

## General Description

### Required Header Files and Library Files<a id="header_and_library_requirements"></a>

Include the public header file according to the API category used. If a specific API has additional header file or linking requirements, follow the description of that API. APIs in the header file that are not disclosed in the API documentation must not be used as external APIs.

**Table 6** Header file and linking description of each API category

| API Category | Common Entry Header File | Description |
| --- | --- | --- |
| C API | `${INSTALL_DIR}/asc/include/c_api/asc_simd.h` | Except for experimental APIs, APIs can be included through this entry. For the finest-grained public header files, see [C API List](c_api/c_api.md). |
| Tensor API | `${INSTALL_DIR}/asc/include/tensor_api/tensor.h` | For the unified entry and how it works with the C API, see [Tensor API Overview](tensor_api/tensor_api.md). |
| Basic API | `${INSTALL_DIR}/asc/include/kernel_operator.h` | The API header files are located in the `basic_api` directory of the installation path. |
| Advanced API | `${INSTALL_DIR}/asc/include/kernel_operator.h` | The API header files are located in the `adv_api` and `tiling` directories of the installation path.<br>When using the matching Host Tiling APIs, link `libtiling_api.a`. |

> [!NOTE] Note
> Replace `${INSTALL_DIR}` with the actual storage path of the CANN software after installation. For example, when installed by the root user, the default storage path after installation is `/usr/local/Ascend/cann`.

### How Data Storage Locations Are Described

This section describes how each category of API describes data storage locations, in the order of C API, Tensor API, basic API, and advanced API:

- The C API directly expresses the location through address space qualifiers such as `__gm__`, `__ubuf__`, `__cbuf__`, `__ca__`, `__cb__`, and `__cc__`.
- The Tensor API determines the access granularity through the `location` of the tensor, the layout, and the movement atomic object.
- The basic API typically describes the location and range through `LocalTensor`, `GlobalTensor`, or layout. The caller must still ensure that the underlying address satisfies the hardware requirements.
- The advanced API typically describes the location and range based on the tensors and layouts of the basic API. For details, refer to the API description.

#### C API: Address Space Qualifiers

The C API typically directly uses pointers with address space qualifiers to express the storage location of operands.

**Table 7** Common address space qualifiers of the C API

| Address Space Qualifier | Physical Storage Location | Description |
| --- | --- | --- |
| `__gm__` | Global Memory | The main memory on the device side and the external storage of the AI Core. It is used to store large-scale data, but access patterns need to be optimized to improve performance. |
| `__ubuf__` | Unified Buffer (UB) | Internal storage unit of the AI Core, mainly used for vector computation. |
| `__cbuf__` | L1 Buffer | A physical storage unit inside the AI Core with a relatively large space, usually used to cache the input data of cube computation. The input of cube computation generally needs to be moved from GM to the L1 Buffer, and then moved to the L0A Buffer and L0B Buffer respectively. |
| `__ca__` | L0A Buffer | A physical storage unit inside the AI Core, usually used to store the left cube for cube computation. |
| `__cb__` | L0B Buffer | A physical storage unit inside the AI Core, usually used to store the right cube for cube computation. |
| `__cc__` | L0C Buffer | A physical storage unit inside the AI Core, usually used to store the results of cube computation. |
| `__fbuf__` | Fixpipe Buffer | A physical storage unit inside the AI Core, usually used to store data such as the quantization parameters required during Fixpipe transfer. |

#### Tensor API: location

As shown in Table 8, the Tensor API marks the physical storage location of a tensor or pointer through the `location` enumeration.

**Table 8** Physical storage locations of the Tensor API

| location | Physical Storage Location | Description |
| --- | --- | --- |
| `location::gm` | Global Memory | The main memory on the device side and the external storage of the AI Core. It is used to store large-scale data, but access patterns need to be optimized to improve performance. |
| `location::ub` | Unified Buffer (UB) | Internal storage unit of the AI Core, mainly used for vector computation. |
| `location::l1` | L1 Buffer | A physical storage unit inside the AI Core with a relatively large space, usually used to cache the input data of cube computation. The input of cube computation generally needs to be moved from GM to the L1 Buffer, and then moved to the L0A Buffer and L0B Buffer respectively. |
| `location::l0a` | L0A Buffer | A physical storage unit inside the AI Core, usually used to store the left cube for cube computation. |
| `location::l0b` | L0B Buffer | A physical storage unit inside the AI Core, usually used to store the right cube for cube computation. |
| `location::l0c` | L0C Buffer | A physical storage unit inside the AI Core, usually used to store the results of cube computation. |
| `location::bias` | BiasTable Buffer | Bias storage, a physical storage unit inside the AI Core, usually used to store the bias data required for cube computation. |
| `location::fixbuf` | Fixpipe Buffer | A physical storage unit inside the AI Core, usually used to store data such as the quantization parameters required during Fixpipe transfer. |

#### basic API and advanced API: TPosition

`TPosition` is the logical storage location type used by the basic API and some advanced APIs. Common values and their physical mappings are shown in Table 9. The physical mapping of the same logical location may differ on different products.

**Table 9** Mapping relationship between TPosition and physical memory

<a id="tposition_memory_mapping"></a>

| TPosition | Physical Storage Location |
| --- | --- |
| GM | Global Memory |
| VECIN | UB |
| VECCALC | UB |
| VECOUT | UB |
| A1 | L1 Buffer |
| A2 | L0A Buffer |
| B1 | L1 Buffer |
| B2 | L0B Buffer |
| C1 | <!-- npu="950" id1 -->Ascend 950PR&950DT products, L1 Buffer.<br><!-- end id1 --><!-- npu="910" id2 -->Atlas training products, Unified Buffer (UB).<br><!-- end id2 --><!-- npu="310p" id3 -->Atlas inference products AI Core, UB.<br><!-- end id3 --><!-- npu="910b" id4 -->Atlas A2 products, L1 Buffer.<br><!-- end id4 --><!-- npu="A3" id5 -->Atlas A3 products, L1 Buffer.<br><!-- end id5 --><!-- npu="310b" id6 -->Atlas 200I/500 A2 inference products, UB.<!-- end id6 --> |
| C2 | <!-- npu="950" id7 -->Ascend 950PR&950DT products, BiasTable Buffer.<br><!-- end id7 --><!-- npu="910" id8 -->Atlas training products, L0C Buffer.<br><!-- end id8 --><!-- npu="310p" id9 -->Atlas inference products AI Core, L0C Buffer.<br><!-- end id9 --><!-- npu="910b" id10 -->Atlas A2 products, BiasTable Buffer.<br><!-- end id10 --><!-- npu="A3" id11 -->Atlas A3 products, BiasTable Buffer.<br><!-- end id11 --><!-- npu="310b" id12 -->Atlas 200I/500 A2 inference products, BiasTable Buffer.<!-- end id12 --> |
| CO1 | L0C Buffer |
| CO2 | <!-- npu="950" id13 -->Ascend 950PR&950DT products, Global Memory.<br><!-- end id13 --><!-- npu="910" id14 -->Atlas training products, UB.<br><!-- end id14 --><!-- npu="310p" id15 -->Atlas inference products AI Core, UB.<br><!-- end id15 --><!-- npu="910b" id16 -->Atlas A2 products, Global Memory.<br><!-- end id16 --><!-- npu="A3" id17 -->Atlas A3 products, Global Memory.<br><!-- end id17 --><!-- npu="310b" id18 -->Atlas 200I/500 A2 inference products, Global Memory.<!-- end id18 --> |
| TSCM | L1 Buffer |
| SPM | <!-- npu="950" id19 -->Ascend 950PR&950DT products, Global Memory.<br><!-- end id19 --><!-- npu="910" id20 -->Atlas training products, L1 Buffer.<br><!-- end id20 --><!-- npu="310p" id21 -->Atlas inference products AI Core, L1 Buffer.<br><!-- end id21 --><!-- npu="910b" id22 -->Atlas A2 products, Global Memory.<br><!-- end id22 --><!-- npu="A3" id23 -->Atlas A3 products, Global Memory.<!-- end id23 --> |
| C2PIPE2GM | <!-- npu="950" id24 -->Ascend 950PR&950DT products, Fixpipe Buffer.<br><!-- end id24 --><!-- npu="910b" id25 -->Atlas A2 products, Fixpipe Buffer.<br><!-- end id25 --><!-- npu="A3" id26 -->Atlas A3 products, Fixpipe Buffer.<!-- end id26 --> |
