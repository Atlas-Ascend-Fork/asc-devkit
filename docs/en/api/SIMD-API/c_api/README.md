# C APIs

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:42:41.787Z pushedAt=2026-12-28T11:33:30.505Z nl=2 -->

The C API exposes the complete programming capability of the chip. It supports [allocating memory in array mode](general_description_and_constraints.md#allocating-memory-as-an-array) and is generally based on pointer programming. It provides a C language programming experience consistent with industry practice.

## Positioning and Features

The C API is the **language extension layer SIMD API** among the three-tier gradient programming APIs of Ascend C. Positioned as the lowest-level C language API, it is based on pointer programming and provides complete C language programming capability. The C API can be directly mapped to NPU hardware instructions. You manage memory movement and synchronization on your own (unlike TPipe/TQue, which manage memory and synchronization automatically), which exposes all underlying hardware capabilities. Adapted to C language development habits, it suits operator development scenarios that demand high performance and controllability. It is the core path for pursuing ultimate performance and fully unleashing NPU hardware potential.

For details, see [C Programming Overview](../../../guide/programming_guide/programming_model/ai_core_simd_programming/c_pointer_programming/c_programming_overview.md).

## Required Header File

> [!NOTE]Note 
> Include the asc_simd.h file to call the corresponding C API. Unless otherwise specified, including this header file meets the API call requirements.
> If an API document contains special instructions, follow the specific instructions of that API.

```cpp
#include "c_api/asc_simd.h"
```

## API Types

- Computation of the first *n* data items: this type of API uses a "tightly packed" data reading method during computation, that is, starting from the initial position, it sequentially and continuously obtains the required data. For example, if *N* data items need to be processed, the data is obtained starting from position 0 of the source operand and continuing sequentially to position *N*-1.
- High-dimensional sharding computation: This type of API "skips some data" according to the configured rules. It is suitable for scenarios that require interval sampling and offers high flexibility, but additional parameters need to be configured.
- Synchronous computation: This type of API automatically inserts synchronization operations internally, making it easier to use.

## Keywords

**Table 1** Keyword list

|Name|Description|
|-----------------------|-----------------------|
|\_\_gm\_\_|Storage space definition modifier, indicating that the modified variable resides in the Global Memory address space.|
|\_\_ubuf\_\_|Storage space definition modifier, indicating that the modified variable resides in the Unified Buffer (UB) address space.|
|\_\_aicore\_\_|Execution space qualifier, indicating that the function can be executed only on the AI Core.|
|\_\_cbuf\_\_|Storage space definition modifier, indicating that the modified variable resides in the L1 Buffer address space.|
|\_\_simd\_callee\_\_|Execution space qualifier, indicating that the function can be executed only on the Reg.|

## Pipeline Type

The NPU contains different compute units. During computation, computation data often needs to be moved to the compute units. The computation process and data movement process on different compute units can be divided into different pipelines. Operations executed on the AI Core are assigned to different pipelines (PIPE) for execution, including the following:

- PIPE_S: Scalar pipeline, responsible for instruction dispatch and scalar computation.
- PIPE_V: Vector computation pipeline.
- PIPE_M: Cube computation pipeline.
- PIPE_MTE1: Movement operation. It includes movement operations from the L1 Buffer to the L0A Buffer or L0B Buffer, from the L1 Buffer to the UB, and initialization operations of the L0A Buffer or L0B Buffer.
- PIPE_MTE2: Movement operation. It includes movement operations from GM to the L1 Buffer, from GM to the L0A Buffer or L0B Buffer, from GM to the UB, and initialization operations of the L1 Buffer.
- PIPE_MTE3: Movement operation. It includes operations from the UB to GM, from the UB to the L1 Buffer, from the L1 Buffer to GM, and movement operations from the UB to the UB.
- PIPE_FIX: Fixpipe pipeline.
- PIPE_ALL: All pipelines.

You can use [synchronization control](sync/sync.md) APIs to control the execution order within the same pipeline and the execution order between different pipelines.

## API

|      Contents      |
|-----------------------|
| [Data Movement Guide](data_move_guide/data_move_guide.md) |
| [Basic Definitions](defs/overview.md) |
| [Utility APIs](utils/overview.md) |
| [Cube Computation](cube_compute/overview.md) |
| [Cube Data Movement](cube_datamove/overview.md) |
| [Memory Vector Computation](vector_compute/overview.md) |
| [Vector Data Movement](vector_datamove/overview.md) |
| [Reg Vector Computation](reg_compute/overview.md) |
| [Scalar Computation](scalar_compute/overview.md) |
| [Atomic Operations](atomic/overview.md) |
| [Cache Control](cache_ctrl/overview.md) |
| [Synchronization Control](sync/overview.md) |
| [Experimental APIs](experimental/overview.md) |
| [Special Register Access](spr/overview.md) |
| [Deprecated APIs](deprecated_interface/overview.md) |

## Reference Samples

For the C API samples of Atlas A3 products, see [C API Add sample](../../../../../examples/02_simd_c_api/00_introduction/01_add).
For the C API samples of Ascend 950PR&950DT products, see [C API Add sample](../../../../../examples/02_simd_c_api/00_introduction/04_reg_base_add_compute).
