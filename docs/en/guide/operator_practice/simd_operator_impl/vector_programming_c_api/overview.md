# Overview

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:07:43.661Z pushedAt=2026-12-28T11:32:46.823Z nl=2 -->

This section uses the Add operator as an example to guide you through quickly building an Ascend C vector operator program and to introduce the typical scenarios and processing methods of vector operator development. The scenarios covered include:

- [Basic Vector Operator](basic_vector_operator.md): Develop a simple Add vector operator.
- [Multi-Core Tiling Split](multi_core_tiling/overview.md): When an operator needs multi-core parallel computation or supports dynamic shapes, split the input data, perform block-based computation, and distribute different data blocks to multiple AI Cores for processing.
  - [Main Block Equal Division](multi_core_tiling/main_block_even_split.md): The operator runs on multiple cores of an AI processor, and the data size computed by each core is equal and 32-byte aligned.
  - [Tail Block Equal Division](multi_core_tiling/tail_block_even_split.md): The operator runs on multiple cores of an AI processor, and the data size computed by each core is equal. On each core, except for the last data block (tail block), the data size of the remaining data blocks is equal, and each core needs to process the computation of the tail block data.
  - [Tail Core Split](multi_core_tiling/tail_core_split.md): The operator runs on multiple cores of an AI processor, and the data cannot be evenly distributed to each core. All cores are divided into multiple whole cores and multiple tail cores. The data size computed by each whole core is equal, and the data size computed by each tail core is equal.
  - [Tail Core Tail Block Split](multi_core_tiling/tail_core_tail_block_split.md): The operator runs on multiple cores of an AI processor, and the data cannot be evenly distributed to each core. In addition, the data in each core cannot be evenly divided. Except for the last data block (tail block), the data size of the remaining data blocks is equal, and each core needs to separately process the computation of the tail block data.
- [DoubleBuffer Scenario](double_buffer_scenario.md): Enable double buffer so that multiple pipelines in the operator execute in parallel.
- [Broadcast Scenario](broadcast_scenario.md): When the shapes of the two inputs in the operator are not equal, one input shape needs to be broadcast before the computation is executed.
- [Unaligned Scenario](unaligned_scenario.md): Processing solutions for more scenarios where data is not 32-byte aligned.

> [!NOTE] Note
>
> When moving data and performing Vector computation, the following alignment requirements apply to the length of the moved data and the start address of the operands:
>
> - When using a move API that requires 32-byte alignment to move data, the length of the moved data and the start address of the operands in the Unified Buffer (UB) must be 32-byte aligned.
> - Generally, when performing Vector computation, the aligned load and store addresses in the UB must meet the alignment requirements of the corresponding API. For unaligned APIs, their own constraints prevail.

## Usage Notes<a id="c_api_usage"></a>

The following examples use the Reg vector C API of NPU architecture version 3510 and include the header file `"c_api/asc_simd.h"`. The kernel function calls `asc_init()` at the beginning and `asc_sync()` at the end. The vector computation function is defined with `__simd_vf__` and called through `asc_vf_call` from the `__global__ __vector__` entry. The move length is set in bytes, and the compute length is set in elements. For the support of specific products and data types, the corresponding C API documentation prevails.

A full VL load requires reserving 256 bytes of access space for upward alignment of the input UB array. The mask only controls valid computation and storage and cannot replace legal memory. The vector function definition of each page must precede its call location in the actual source file.
