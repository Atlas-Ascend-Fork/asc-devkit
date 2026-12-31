# Overview

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:12:08.802Z pushedAt=2026-12-28T11:32:46.827Z nl=2 -->

The Ascend C kernel function is a parallel function executed on the Device side. To improve operator execution efficiency, multi-core parallel computation is usually adopted, where input data is tiled and allocated to different logical cores for processing. In addition, because the Local Memory capacity of a single core is limited and cannot hold the complete input and output data of an operator at once, data must be moved in batches for computation. This process of tiling input data and computing in blocks is called **Tiling**.

The algorithm for tiling data is called the Tiling algorithm or Tiling strategy. The program that computes tiling-related parameters (such as the block size moved each time and the number of loops) based on information such as the operator shape is called the **Tiling implementation**, also known as the Tiling Function. The [Basic Vector Operator](../basic_vector_operator.md) example runs on a single core and does not involve Host-side Tiling implementation.

Because the Tiling implementation performs only scalar computation, which AI Core is not good at, it is usually separated and executed on the Host side. For dynamic-shape operators, tiling parameters cannot be determined at compile time and also need to be computed on the Host side.

Developers need to analyze and design Tiling parameters and define the Tiling structure. On the Host side, the input and output shape information is obtained through the context, and Tiling parameters are computed based on the shape information and set into the corresponding Tiling structure. The Tiling information is then passed into the kernel function through the kernel function entry parameters. Inside the kernel function, the Tiling structure passed from the Host side is parsed, and the data movement in and out of Local Memory is controlled based on the Tiling information to complete the computation logic.

An operator implementation consists of two parts: the kernel function implementation on the Device side and the Tiling implementation on the Host side. The kernel function implementation is responsible for completing data movement, vector computation, memory management, and task synchronization on the Device side. The Tiling implementation is used to compute the tiling parameters required by the kernel function on the Host side based on information such as the input shape before the kernel function is executed. For simple operators with fixed input and output shapes and a fixed tiling strategy, the Host-side Tiling implementation can be omitted. For dynamic-shape or multi-core parallel scenarios, parameters such as the data size processed by each core and the number of intra-core blocks usually need to be computed on the Host side and passed to the kernel function for use.

The following principles should be followed when tiling input data:

1. Use DataBlock as the minimum tiling unit. In this example, data is actively tiled by 32-byte DataBlocks so that the UB addresses of each core and each block meet the subsequent alignment loading requirements. This is not a unified length limit for all data movement APIs. The size of one DataBlock is 32 bytes. When the input data does not meet the DataBlock size alignment requirement, it must be aligned upward to the DataBlock size.

2. Make full use of the UB space. Performance overhead occurs when AI Core interacts with external storage, and frequent data movement causes performance bottlenecks. Therefore, the UB space should be fully utilized as much as possible to reduce the number of times data is moved from Global Memory.

3. Use multi-core computing capability in a balanced manner. The AI processor contains multiple AI Cores. Computation should be allocated to each core in a balanced manner to fully leverage the advantages of multi-core parallelism.

This chapter is based on the [Vector Computation Multi-core Tiling Strategy Example](../../../../../../../examples/01_simd_cpp_api/02_features/02_tiling_selector/vector_tiling_strategy/README_en.md) and uses the Add vector operator that adds two one-dimensional Tensors as an example to describe typical multi-core Tiling scenarios. The example implementation file is [vector_tiling_strategy.asc](../../../../../../../examples/01_simd_cpp_api/02_features/02_tiling_selector/vector_tiling_strategy/vector_tiling_strategy.asc).

**Figure 1** Multi-core Tiling schematic diagram    

![Multi-core Tiling schematic diagram](../../../../figures/vector_tiling_intro.png "Multi-core Tiling schematic diagram")

As shown in the preceding figure, the operator input with a length of `totalLength` is allocated to multiple cores for computation. The Host-side Tiling first aligns the input data size to the DataBlock, then allocates the same number of main blocks to each core based on the main block length `mainTileLength`, and subsequently distributes the remaining data to each core as evenly as possible using DataBlock as the minimum unit. When the remaining data can be evenly divided among each core, the data size processed by each core is the same. When it cannot be evenly divided, the data size processed by each core falls into two categories: whole cores that process more data and tail cores that process less data, where the number of whole cores is recorded as `formerNum`. For the computation data of a single core, the core first processes `tileNum` main blocks of length `mainTileLength` intra-core. If the remaining data length at the end is less than one main block, the tail block length is recorded through `lastTileLength`. After Tiling is completed, the preceding parameters are encapsulated into the Tiling structure and passed to the kernel function side through the kernel function entry. On the kernel function side, the Global Memory offset of the input data to be processed by the current core is computed based on `block_idx` and the Tiling parameters, and data movement in, computation, and data movement out are completed in a loop according to `tileNum` and `lastTileLength`.

This chapter involves the following concepts:

- Main block: the maximum data block processed by a single core at once, determined based on the available Local Memory space. The main block length is represented by `mainTileLength` and must be aligned to 32 bytes.
- Tail block: the last data block within a single core whose length is less than `mainTileLength`. The tail block length is represented by `lastTileLength`.
- Whole core: when data cannot be evenly divided among cores, the core that processes more data.
- Tail core: when data cannot be evenly divided among cores, the core that processes less data.

Based on the data tiling conditions, there are the following scenarios:

1. [Main Block Even Division](main_block_even_split.md): The input data can be evenly tiled according to the number of cores participating in computation and the main block length. After main block allocation, there is no remaining data, the data size processed by each core is the same, and each core contains only main blocks.
2. [Tail Block Even Division](tail_block_even_split.md): There is remaining data after main block allocation, but the remaining data can be evenly allocated to each core using DataBlock as the minimum unit. The data size processed by each core is the same, and in addition to main blocks, each core also contains tail blocks of equal length.
3. [Tail Core Tiling](tail_core_split.md): There is remaining data after main block allocation, but the remaining data is not enough to allocate one DataBlock to each core and can only be allocated to some cores using DataBlock as the minimum unit. The cores that obtain additional DataBlocks are whole cores, and the rest are tail cores. Tail cores contain only main blocks.
4. [Tail Core Tail Block Tiling](tail_core_tail_block_split.md): There is remaining data after main block allocation. Each core can be allocated several DataBlocks, but a small number of DataBlocks can still only be allocated to some cores. In this case, there are whole cores that process more data, and tail cores also need to process tail blocks.

This chapter retains the Host-side tiling algorithm of the original basic API example. The Device side switches to the GM pointers, UB arrays, and explicit synchronization of the C API. The original example link is used for comparison with the Tiling algorithm.
