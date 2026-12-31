# Overview

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:02:34.026Z pushedAt=2026-12-28T11:32:46.818Z nl=2 -->

The Ascend C kernel function is a parallel function executed on the Device side. To improve operator execution efficiency, multi-core parallel computation is usually adopted, where input data is tiled and allocated to different logical cores for processing. In addition, because the Local Memory capacity of a single core is limited, it cannot accommodate the entire input and output data of an operator at once, so data needs to be moved in batches for computation. This process of tiling input data and performing block-based computation is called **Tiling**.

The algorithm for tiling data is called the Tiling algorithm or Tiling strategy. The program that computes tiling-related parameters (such as the block size moved each time and the loop count) according to information such as the operator shape is called the **Tiling implementation**, also known as the Tiling function. The [basic vector operator](../basic_vector_operator.md) and [TBuf usage](../tbuf_usage.md) samples both run on a single core and do not involve Host-side Tiling implementation.

Because the Tiling implementation performs only scalar computation, which AI Core is not good at, it is usually separated and executed on the Host side. For dynamic-shape operators, tiling parameters cannot be determined at compile time and also need to be computed on the Host side.

Developers need to analyze and design Tiling parameters and define the Tiling structure. On the Host side, the input and output shape information is obtained through the context, and Tiling parameters are computed according to the shape information and set into the corresponding Tiling structure. The Tiling information is then passed into the kernel function through the kernel function entry parameters. Inside the kernel function, the Tiling structure passed from the Host side is parsed, and the data movement in and out of Local Memory is controlled according to the Tiling information, and the computation logic is completed.

**Figure 1**  Operator implementation components    

![Operator implementation components](../../../../figures/operator_implementation_components.png "Operator implementation components")

As shown in the figure above, the operator implementation is composed of two parts: the kernel function implementation on the Device side and the Tiling implementation on the Host side. The kernel function implementation is responsible for completing logic such as data movement, vector computation, memory management, and task synchronization on the Device side. The Tiling implementation is used to compute, on the Host side, the tiling parameters required by the kernel function according to information such as the input shape before the kernel function is executed. For simple operators with fixed input and output shapes and a fixed tiling strategy, the Host-side Tiling implementation can be omitted. For dynamic-shape or multi-core parallel scenarios, parameters such as the data size processed by each core and the number of intra-core blocks usually need to be computed on the Host side and then passed to the kernel function for use.

The following principles should be followed when tiling input data:

1. Use DataBlock as the smallest tiling unit. Due to hardware limitations, when performing Unified Buffer (UB)-related data movement and vector computation, the length of the moved data and the start address of the operands must both be 32-byte aligned, that is, operations are performed in units of DataBlock, and the size of one DataBlock is 32 bytes. When the input data does not meet the DataBlock size alignment requirement, it needs to be aligned upward to the DataBlock size.

2. Fully utilize the UB space. Performance overhead occurs when AI Core interacts with external storage, and frequent data movement causes performance bottlenecks. Therefore, the UB space should be utilized as fully as possible to reduce the number of times data is moved from Global Memory.

3. Balance the utilization of multi-core computing capability. The AI processor contains multiple AI Cores, and computation should be evenly allocated to each core to fully leverage the multi-core parallel advantage.

This chapter is based on the [vector computation multi-core Tiling strategy sample](../../../../../../../examples/01_simd_cpp_api/02_features/02_tiling_selector/vector_tiling_strategy/README_en.md), and uses the Add vector operator that adds two one-dimensional Tensors as an example to describe typical scenarios of multi-core Tiling. The sample implementation file is [vector_tiling_strategy.asc](../../../../../../../examples/01_simd_cpp_api/02_features/02_tiling_selector/vector_tiling_strategy/vector_tiling_strategy.asc).

**Figure 2**  Multi-core Tiling schematic diagram<a name="fig-2"></a>    

![Multi-core Tiling schematic diagram](../../../../figures/vector_tiling_intro.png "Multi-core Tiling schematic diagram")

As shown in the figure above, the operator input with a length of `totalLength` is allocated to multiple cores for computation. The Host-side Tiling first aligns the input data size to DataBlock, then allocates the same number of main blocks on each core according to the main block length `mainTileLength`, and then distributes the remaining data to each core as evenly as possible using DataBlock as the smallest unit. When the remaining data can be evenly divided among all cores, the data size processed by each core is the same. When it cannot be evenly divided, the data size processed by each core falls into two categories: whole cores that process more data and tail cores that process less data, where the number of whole cores is recorded as `formerNum`. For the computation data of a single core, the core first processes `tileNum` main blocks of length `mainTileLength` intra-core. If the length of the final remaining data is less than one main block, the tail block length is recorded through `lastTileLength`. After Tiling is completed, the above parameters are encapsulated into the Tiling structure and passed into the kernel function side through the kernel function entry. The kernel function side computes the Global Memory offset of the input data to be processed by the current core according to `GetBlockIdx()` and the Tiling parameters, and loops according to `tileNum` and `lastTileLength` to complete data movement in, computation, and movement out.

This chapter involves the following concepts:

- Main block: the largest data block processed by a single core at one time, determined based on the available Local Memory space. The main block length is represented by `mainTileLength` and needs to be 32-byte aligned.
- Tail block: the last data block within a single core whose length is less than `mainTileLength`. The tail block length is represented by `lastTileLength`.
- Whole core: when data cannot be evenly divided among cores, the core that processes more data.
- Tail core: when data cannot be evenly divided among cores, the core that processes less data.

According to the data tiling situation, there are the following scenarios:

1. [Main block even split](main_block_even_split.md): the input data can be evenly tiled according to the number of cores participating in computation and the main block length. After main block allocation, there is no remaining data, the data size processed by each core is the same, and each core contains only main blocks.
2. [Tail block even split](tail_block_even_split.md): there is remaining data after main block allocation, but the remaining data can be evenly allocated to each core using DataBlock as the smallest unit. The data size processed by each core is the same, and in addition to main blocks, each core also contains tail blocks of equal length.
3. [Tail core split](tail_core_split.md): there is remaining data after main block allocation, but the remaining data is insufficient to allocate one DataBlock to each core, and can only be allocated to some cores using DataBlock as the smallest unit. The cores that obtain additional DataBlocks are whole cores, and the rest are tail cores. Tail cores contain only main blocks.
4. [Tail core tail block split](tail_core_tail_block_split.md): there is remaining data after main block allocation, and each core can be allocated several DataBlocks, but a small number of DataBlocks can still only be allocated to some cores. In this case, whole cores that process more data exist, and tail cores also need to process tail blocks.
