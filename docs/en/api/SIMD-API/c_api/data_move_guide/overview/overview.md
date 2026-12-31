# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T14:59:05.046Z pushedAt=2026-12-29T08:12:46.116Z nl=2 -->

Data movement is one of the most fundamental and critical operations in operator development. In the hierarchical storage architecture of the AI Core, input data must be moved from Global Memory (GM) into on-chip storage, and computation results must also be moved back from on-chip storage to GM. When intermediate results are exchanged between cube computation and vector computation, data flow among L1 Buffer, L0 Buffer, Unified Buffer (UB), and registers is also involved.

The C API of NPU architecture version 3510 directly describes the source and destination storage units and the movement form through address space qualifiers and function parameters. The API must be selected based on the data path, and the address, length, stride, Padding, inline conversion, and pipeline synchronization must be explicitly configured. This chapter establishes the following unified understanding before reading the detailed description of each path:

- **Storage hierarchy and data paths:** The physical storage units contained in the AI Core, the directions in which data can flow, and the hardware pipeline that executes each path.
- **Address space and execution scope:** The physical storage corresponding to address spaces such as `__gm__`, `__cbuf__`, `__ca__`, `__cb__`, `__cc__`, and `__ubuf__`, and the effective scope of the API in AIC, AIV, or Vector Function.
- **Movement function classification:** Capabilities such as contiguous, high-dimensional splitting, multi-dimensional slicing, inline format conversion, inline quantization activation, unaligned, UB internal copy, cube fractal movement, NDDMA, and data exchange between Reg and UB.
- **Key parameter concepts:** The physical meanings and unit differences of `size`, `burst_count`, `burst_len`, `src_stride`, `dst_stride`, `src_gap`, `dst_gap`, and multi-dimensional loop parameters.
- **General constraints:** Address alignment, storage capacity, valid access scope, API execution core, configuration state, and synchronization rules.

## API Classification

**Table 1** API categories

| Classification | Main Execution Scope | Typical Path | API Directory |
| --- | --- | --- | --- |
| Vector data movement | AIV | GM and UB, UB to L1, UB internal | [Vector data movement](../../vector_datamove/vector_datamove.md) |
| Cube data movement | AIC | GM to L1, L1 to L0A/L0B, L0C move out, L1 to dedicated Buffer | [Cube computation movement](../../cube_datamove/cube_datamove.md) |
| Reg load/store | AIV Vector Function | Data exchange between the UB and vector data registers and mask registers | [Reg load](../../reg_compute/load/overview.md), [Reg store](../../reg_compute/store/overview.md) |

## Hardware Pipeline

**Table 2** Hardware pipeline

| Pipeline | Main movement direction in NPU architecture version 3510 |
| --- | --- |
| `PIPE_MTE1` | L1 to L0A/L0B, L1 to UB, L1 to BiasTable |
| `PIPE_MTE2` | GM to L1, GM to UB |
| `PIPE_MTE3` | UB to GM, UB to L1 |
| `PIPE_FIX` | L0C to GM/L1/UB, L1 to Fixpipe Buffer |
| `PIPE_V` | UB internal copy and vector computation |

Instructions in the same pipeline execute in order. However, when a later instruction starts executing, the previous instruction may not have completed all data reads and writes. When overwrite or read/write dependencies exist, call [asc_sync_pipe](../../sync/intra_core_sync/asc_sync_pipe.md) to wait for the previous instruction to complete. When the producer and consumer are in different pipelines, call the [synchronization control](../../sync/overview.md#synchronization-control-overview) API based on data dependencies. The pipeline to which an API belongs, the supported execution cores, and the synchronization method are subject to the specific API documentation.

## Further Reading

- [Data movement concepts](data_move_concept.md): Understand different movement modes and their applicable scenarios.
- [Data paths](data_path.md): Find APIs by source and destination storage units and hardware pipeline.
- [Overall constraints](overall_constraints.md): Check alignment, capacity, parameter units, and synchronization requirements before coding.
