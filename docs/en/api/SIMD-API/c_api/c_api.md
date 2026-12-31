# API List

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:42:07.023Z pushedAt=2026-12-28T11:33:30.506Z nl=2 -->

The C APIs are organized into the following categories by function. Click a category name to view its overview and API list. Except for experimental APIs, `c_api/asc_simd.h` can be included for overall use.

For the concepts, hardware paths, and selection guidance of data movement APIs, see [Data Movement Guide](data_move_guide/data_move_guide.md).

**Table 1** C API categories

| Category | Description |
| --- | --- |
| [Basic Definitions](defs/overview.md) | Provides unions, enums, register types, macros, and constants used by the C APIs. |
| [Utility APIs](utils/overview.md) | Provides APIs for system initialization, no-operation, and access to system resources and variables. |
| [Matrix Computation](cube_compute/overview.md) | Provides matrix multiply-accumulate computation and its auxiliary configuration APIs. |
| [Matrix Computation Data Movement](cube_datamove/overview.md) | Provides APIs for moving matrix data in, moving computation results out, and the auxiliary configuration APIs required during the movement. |
| [Memory Vector Computation](vector_compute/overview.md) | Provides vector computation APIs based on Unified Buffer (UB) data, covering arithmetic, logical, reduction, broadcast, comparison, layout transformation, sorting, aggregation, type conversion, and mask operations. |
| [Vector Data Movement](vector_datamove/overview.md) | Provides data movement APIs among Global Memory (GM), UB, and L1 Buffer, as well as auxiliary configuration APIs such as fill and multi-dimensional loop. |
| [Reg Vector Computation](reg_compute/overview.md) | Provides register-level vector computation APIs and data movement APIs between UB and registers, supporting autonomous control of the data movement and computation processes. |
| [Scalar Computation](scalar_compute/overview.md) | Provides scalar bitwise operations, type conversion, and APIs for moving scalar data in and out. |
| [Atomic Operations](atomic/overview.md) | Provides configuration APIs for atomic operations carried along with data movement, and scalar atomic operation APIs that perform atomic computation on a single element in GM. |
| [Cache Control](cache_ctrl/overview.md) | Provides APIs for prefetching, invalidation, and status query of data cache and instruction cache, as well as configuration of scalar memory access cache modes. |
| [Synchronization Control](sync/overview.md) | Provides intra-core pipeline synchronization, and notification and wait APIs between cores and sub-cores. |
| [Experimental APIs](experimental/overview.md) | Provides register computation, data movement, and instruction dispatch queue status query APIs in dual-return-value form. To use them, define the `CANN_ASC_USE_EXPERIMENTAL` macro and explicitly include the corresponding header file. |
| [Special Register Access](spr/overview.md) | Provides query and configuration APIs for control registers, saturation control state, and compression state. |
| [Deprecated APIs](deprecated_interface/overview.md) | Summarizes deprecated C APIs and overloads, and provides replacement APIs and migration descriptions. |
