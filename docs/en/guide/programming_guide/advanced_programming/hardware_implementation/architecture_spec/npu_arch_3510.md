# NPU Architecture Version 3510<a name="ZH-CN_TOPIC_0000002468380701"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:40:53.034Z pushedAt=2026-12-29T02:20:27.197Z nl=2 -->

This section introduces the hardware architecture with version number [3510](../../../language_extension/simd_builtin_keywords.md#npu-arch) and its function description.

## Hardware Architecture Diagram<a name="section2189135013710"></a>

As shown in the following figure, in this architecture, the AI Core is divided into two independent cores, AIC and AIV, which are used for cube computation and vector computation respectively. The ratio of AIC cores to AIV cores is 1:2. Each core has its own Scalar unit and can independently load its own code segment.

![](../../../../figures/npu_3510_hw_arch.png)

The key features of this architecture are as follows:

- Add the data path from L0C Buffer -\> UB and from UB <-\> L1 Buffer.
- Delete the data path from Global Memory -\> L0A Buffer and from Global Memory -\> L0B Buffer.
- Delete the data path from L1 Buffer-\> Global Memory.
- SSBuffer is used for inter-core communication between AIC and AIV.
- Add the SIMD Register File storage hierarchy. In SIMD programs, data is moved from the Unified Buffer (UB) to registers for computation, and the intermediate results generated can be computed directly in registers without being moved back to the UB.
- Add SIMT-related hardware units. The SIMT-related hardware units are described as follows:<a name="table45836437171"></a>

    <table><thead align="left"><tr id="row1558324391711"><th class="cellrowborder" valign="top" width="18.85%" id="mcps1.1.3.1.1"><p id="p558318431177"><a name="p558318431177"></a><a name="p558318431177"></a>SIMT Hardware Unit Name</p>
    </th>
    <th class="cellrowborder" valign="top" width="81.15%" id="mcps1.1.3.1.2"><p id="p3583443191718"><a name="p3583443191718"></a><a name="p3583443191718"></a>Description</p>
    </th>
    </tr>
    </thead>
    <tbody><tr id="row358314316175"><td class="cellrowborder" valign="top" width="18.85%" headers="mcps1.1.3.1.1 "><p id="p1158311438177"><a name="p1158311438177"></a><a name="p1158311438177"></a>SIMT DCache</p>
    </td>
    <td class="cellrowborder" valign="top" width="81.15%" headers="mcps1.1.3.1.2 "><p id="p658313438176"><a name="p658313438176"></a><a name="p658313438176"></a>SIMT access to GM must go through the SIMT DCache. SIMT supports a maximum 128KB Data Cache. The Data Cache directly reuses the UB as the Cache Line. All external memory access by SIMT is performed at a granularity of 128B.</p>
    </td>
    </tr>
    <tr id="row97402054191814"><td class="cellrowborder" valign="top" width="18.85%" headers="mcps1.1.3.1.1 "><p id="p17741125491813"><a name="p17741125491813"></a><a name="p17741125491813"></a>Warp Scheduler</p>
    </td>
    <td class="cellrowborder" valign="top" width="81.15%" headers="mcps1.1.3.1.2 "><p id="p1974115414186"><a name="p1974115414186"></a><a name="p1974115414186"></a>Implements hardware multithread scheduling.</p>
    <p id="p129229500325"><a name="p129229500325"></a><a name="p129229500325"></a>Each AIV in SIMT has 4 Warp Schedulers.</p>
    </td>
    </tr>
    <tr id="row1943773001919"><td class="cellrowborder" valign="top" width="18.85%" headers="mcps1.1.3.1.1 "><p id="p104371530101917"><a name="p104371530101917"></a><a name="p104371530101917"></a>SIMT Register File</p>
    </td>
    <td class="cellrowborder" valign="top" width="81.15%" headers="mcps1.1.3.1.2 "><p id="p74371930131917"><a name="p74371930131917"></a><a name="p74371930131917"></a>Provides an ultra-large register with a total capacity of 128KB for SIMT applications. The number of registers available to each thread is related to the number of threads, and the correspondence is as follows:</p>
    <a name="ul3236101542314"></a><a name="ul3236101542314"></a><ul id="ul3236101542314"><li>1025 to 2048 threads: 16 registers.</li><li>513 to 1024 threads: 32 registers.</li><li>257 to 512 threads: 64 registers.</li><li>1 to 256 threads: 127 registers.</li></ul>
    </td>
    </tr>
    </tbody>
    </table>

## Compute Unit<a name="section8490181519513"></a>

**Cube compute unit and vector compute unit deployed separately**

In this architecture, the Cube compute unit and the Vector compute unit are deployed on the AIC core and the AIV core respectively. Each core has its own Scalar unit and can independently load its own code segment.

**Vector compute unit**

- The Vector compute unit supports the U8, U16, U32, S8, S16, S32, BF16, FP16, and FP32 data types.
- The Vector compute unit can process 256 bytes of data per cycle.
- The data processed by the Vector compute unit comes from registers.
- In this architecture version, the mask value passed in through the high-dimensional splitting API is converted into MaskReg and passed to the Vector compute unit, whereas in [NPU Architecture Version 2201](../../../language_extension/simd_builtin_keywords.md#npu-arch), the mask value is read from a special mask register.

    **Figure 1**  High-dimensional splitting in NPU Architecture Version 2201<a name="fig7285103215410"></a>
    <img src="../../../../figures/npu_arch_2201_high_dim_split.png" alt="High-dimensional splitting in NPU Architecture Version 2201" width="920px" height="445px">

    **Figure 2**  High-dimensional splitting in this architecture version<a name="fig7787845174216"></a>  
    <img src="../../../../figures/high_dim_split.png" alt="High-dimensional splitting in this architecture version" width="920px" height="436px">

**Cube compute unit**

- The Cube compute unit supports FP32/FP16/BF16/HiF8/FP8\_E4M3/FP8\_E5M2/U8/S8. It completes a 16x16 by 16x16 matrix multiplication of the float16 data type per cycle; for the int8\_t data type, it completes a 16\*32 by 32\*16 matrix multiplication per cycle.
- The storage units that the Cube compute unit can access are the L0A Buffer, L0B Buffer, and L0C Buffer, where the L0A Buffer stores the left matrix, the L0B Buffer stores the right matrix, and the L0C Buffer stores the result and intermediate result of the matrix multiplication.

**Scalar unit**

- The Scalar unit supports the U16/S16/U32/S32/U64/S64/FP64 data types.
- In the Regbase architecture, the Aux Scalar compute unit separately processes the Scalar computation inside the SIMD\_VF function, and the Scalar compute unit processes the Scalar computation outside the SIMD\_VF function.

## Storage Units<a name="section6500173264510"></a>

**Obtaining the Memory Space Size of a Storage Unit**

Developers can query the memory space size of each storage unit through the [platform information](../../../../../api/Utils-API/platform_info/platform_info.md) API.

**Parameter Specifications of Each Storage Unit**<a name="table12348145512210"></a>

| Storage Unit Name | Storage Space Size | Alignment Requirement | Kernel-Side Constant Name and Size (Unit: Byte) |
| --- | --- | --- | --- |
| Global Memory | - | 1-byte alignment | - |
| UB | 256KB | 32-byte alignment | ASC_UB_SIZE = 248 × 1024 + BISHENG_VF_STACK + ASC_UB_RESERVE,<br>where BISHENG_VF_STACK and ASC_UB_RESERVE are constants with a default value of 0. After the [compile options](#compile-options-description) are enabled, they are 6K and 2K respectively. |
| L1 Buffer | 512KB | 32-byte alignment | ASC_L1_SIZE = 512 * 1024 |
| L0A Buffer | 64KB | 512-byte alignment | ASC_L0A_SIZE = 64 * 1024 |
| L0B Buffer | 64KB | 512-byte alignment | ASC_L0B_SIZE = 64 * 1024 |
| L0C Buffer | 256KB | 64-byte alignment | ASC_L0C_SIZE = 256 * 1024 |
| BiasTable Buffer | 4KB | 64-byte alignment | ASC_BT_SIZE = 4 * 1024 |
| Fixpipe Buffer | 4KB | 64-byte alignment | - |

**Parameter Specifications of Each Register**

| Register Name | Register Size | Maximum Number of Registers |
| --- | --- | --- |
| Vector data register | 256B | 32 |
| Mask register | 32B | 8 |
| Address Register | 4B | 8 |
| Unaligned load register | 32B | 4 |
| Unaligned store register | 32B | 4 |

> [!NOTE] Note<a id="compile-options-description"></a>
>
> The total UB capacity is 256KB, part of which may be reserved by the system or divided into Data Cache. Therefore, the UB space size available to users varies with the compile options and programming scenarios.
>
> Compile options:
>
> - When the [--cce-disable-vf-stack-reserved-ubuf](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461) option is enabled at compile time, the constant BISHENG_VF_STACK = 6K, and the originally reserved 6KB SIMD VF stack space can be used as normal UB space. This reserved space is used by the compiler to cache register spill data. After this option is enabled, the compiler can no longer use this space to cache register spill data, and developers must ensure that no register spill occurs.
> - When the [--cce-disable-asc-reserved-ubuf](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461) option is enabled at compile time, the constant ASC_UB_RESERVE = 2K, and the 2KB UB space originally used to support [some Ascend C APIs](../../../programming_model/ai_core_simd_programming/cpp_tensor_programming/static_tensor_programming.md#apis-using-the-reserved-ub-space) can be used as normal UB space. After this option is enabled, the preceding APIs are unavailable, and a compilation error is generated when they are called.
>
> Programming scenarios:
>
> - In the SIMD programming scenario, after the preceding two compile options are enabled, the actual UB space size available to users is: `248KB + 6KB + 2KB = 256KB`.
> 
> - In the SIMD and SIMT hybrid programming scenario, after the preceding two compile options are enabled, the maximum actual UB space size available to users is: `248KB + 6KB + 2KB - 32KB = 224KB`. This is because 32KB to 128KB needs to be divided from UB as Data Cache to cache data when SIMT threads access Global Memory.
>
> When using UB, users should calculate the available capacity according to the actual programming scenario and compile options, and ensure that the actually used UB space does not exceed this capacity.
>
> For more compile options, see [Common Compile Options](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461).

**Bandwidth of Different Data Paths**

| Source (SRC) | Destination (DST) | Pipeline | Bandwidth (Bytes/cycle) |
| --- | --- | --- | --- |
| L1 Buffer | L0A Buffer | PIPE_MTE1 | 256 |
| L1 Buffer | L0B Buffer | PIPE_MTE1 | 256 |
| L1 Buffer | UB | PIPE_MTE1 | 128 |
| UB | L1 Buffer | PIPE_MTE3 | 128 |
| L0C Buffer | UB | PIPE_FIX | 128 |
| L0C Buffer | L1 Buffer | PIPE_FIX | 128 |

**Recommended Data Layout Formats for Each Storage Unit**

- The following fractal formats are recommended for the L0A Buffer, L0B Buffer, and L0C Buffer respectively:

  - L0A Buffer: FRACTAL\_NZ (Due to hardware structure changes, the fractal of the L0A Buffer is changed to NZ in this architecture.)
  - L0B Buffer: FRACTAL\_ZN
  - L0C Buffer: FRACTAL\_NZ

    These formats are optimized for compute-intensive tasks such as matrix multiplication and can significantly improve compute efficiency.

- The FRACTAL\_NZ format is recommended for the L1 Buffer cache. When the L1 Buffer uses the NZ format, the format conversion overhead can be reduced when data is moved to the L0A/L0B Buffers (whose format requirements are NZ/ZN respectively).
- UB has no requirement on the data format.

**Access Conflicts of Storage Units**

The UB structure of this NPU architecture version is shown in the following figure. When multiple operations attempt to access the same bank or bank group of UB simultaneously, bank conflicts may occur, including read-write conflicts, write-write conflicts, and read-read conflicts. Such conflicts cause access queuing and degrade performance. Compared with NPU architecture version 2201, in this architecture version, the same bank group supports two read operations, or one read operation and one write operation, per cycle; it does not support completing two write operations on the same bank group per cycle. The related read/write constraints are as follows:

- **Read-write conflict**: A read operation and a write operation attempt to access the same bank simultaneously.
- **Write-write conflict**: Multiple write operations attempt to access the same bank group simultaneously.
- **Read-read conflict**: Two read operations attempt to access the same bank simultaneously, or more than two read operations attempt to access the same bank group simultaneously.

**Figure 3**  UB bank diagram of this architecture version<a name="fig59155716511"></a>  
![](../../../../figures/ub_bank.png "UB bank diagram of this architecture version")

**Registers**

- RegTensor

    RegTensor is used to store Reg vector compute data. The bit width of RegTensor is VL (Vector Length, 256 bytes).

- MaskReg

    MaskReg is used to indicate which elements participate in the computation, with a width of one-eighth of RegTensor (VL/8).

- UnalignRegForLoad & UnalignRegForStore

    UnalignRegForLoad and UnalignRegForStore are used as buffers to optimize the overhead of contiguous unaligned address access between UB and RegTensor. Before reading an unaligned address, UnalignRegForLoad and UnalignRegForStore should be initialized through the LoadUnalignPre API, and then the LoadUnalign API is used. When writing an unaligned address, the StoreUnalign API is used first, and then the StoreUnalignPost API is used for post-processing.

- AddrReg

    AddrReg is short for Address Register, a register used to store address offsets. AddrReg should be initialized through [CreateAddrReg](../../../../../api/SIMD-API/basic_api/reg_vector_compute/register_data_types/AddrReg.md), and then used within a loop to store address offsets. AddrReg increments by the configured stride in each loop iteration.

## Movement Unit<a name="section1073952984611"></a>

**Alignment Requirements for Data Movement**

Because the moved data is used for data computation, there are requirements on the size of the moved data. The size of data moved to the UB must be aligned by DataBlock, and data movement of other storage units must be performed according to the [fractal requirements](../../../../technical_appendix/concepts_and_terms/neural_networks_and_operators/data_layout.md). For example, when data is moved from the L1 Buffer to the L0A Buffer, the data format needs to be converted from NZ to ZN, and the size of the moved data must be aligned by the fractal size. If the remaining size of the L1 Buffer is less than one fractal, an exception occurs during hardware execution.

**MTE Hard Channel**

- AIV adds a hard channel between the UB and the L1 Buffer.
- Adds support for the Loop mode of GM-to-UB movement and UB-to-GM movement. In Loop mode, each loop can be in Normal mode or Compact mode. For details about Normal mode and Compact mode, see [DataCopyPad\(ISASI\)](../../../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_GMToUB.md).
  - A single loop moves in Normal mode

      If the length of a single data block is 32B-aligned, no Padding needs to be inserted, and multiple groups of data blocks can be moved through multiple Repeats.

      <img src="../../../../figures/loop_normal.png" alt="" width="920px" height="251px">

      If the length of a single data block is not 32B-aligned, Padding needs to be inserted after each data block to make it 32B-aligned before movement.

      <img src="../../../../figures/forloop.png" alt="" width="920px" height="264px">

  - A single loop moves in Compact mode

      Compact can move a group of data blocks at once. When the total length of these data blocks is 32B-aligned, no Padding needs to be inserted at the end.

      <img src="../../../../figures/loop_normal_19.png" alt="" width="920px" height="251px">

      When the length of a group of data blocks is not 32B-aligned, Padding needs to be inserted after this group of data blocks to make the total length 32B-aligned.

      <img src="../../../../figures/loop_comact.png" alt="" width="920px" height="228px">

**Support for Fixpipe Hardware Acceleration**

Fixpipe is an acceleration module in which the NPU hardens typical operations. It is located inside the AIC and cooperates with the Cube compute unit to complete inline computation. Its main functions are as follows:

- Quantization and dequantization, including S4/S8/S32/FP16/FP32/FP8\_E4M3/HiF8/BF16.
- Relu functions, including typical activation functions such as ReLu, PReLu, and Leaky ReLu.
- Data format conversion, including:
  - Through Channel merge and Channel split, fractal size conversion can be implemented to ensure that the fractal output to the L1 Buffer/GM meets the requirements.
  - Supports inline conversion of NZ2ND and NZ2DN for the L0C Source.

Channel merge supports the S8, U8, S4, and U4 data types, while Channel split supports the FP32 data type.

- Channel merge (S8 and U8 data types)

    For conversion to the S8 or U8 target data type, the fractal cube passes through hardware to convert from 16x16 to 16x32. If the number of output channels N is an even multiple of 16, every two adjacent 16x16 fractal cubes in the N direction will merge into one 16x32 fractal cube. If N is an odd multiple of 16, channels 1 to (N–16) are merged, and the last 16 channels remain unmerged.

    As shown in the following figure, the target data type is S8, M is 32, and N is 48. First, the first two columns of 16x16 fractal cubes are merged into one 16x32 cube, and then the remaining 16x16 fractal cube is directly moved into the L1 Buffer.

    ![](../../../../figures/fixpipe_i8_1.png)

- Channel merge (S4 and U4 data types):

    For conversion to the S4 or U4 target data type, the fractal cube passes through hardware to convert from 16x16 to 16x64. If the number of output channels N is a multiple of 64, every four adjacent 16x16 fractal cubes in the N direction will merge into one 16x64 fractal cube.

    For example, here the target data type is S4, M is 32, and N is 64. First, the 16x16 fractal cubes in row 1 are merged into one 16x64 cube, and then the 16x16 fractal cubes in row 2 are also merged.

    In this case, the configuration of N must be a multiple of 64.

    ![](../../../../figures/fixpipe_i4_1.png)

- FP32 Channel split:

    For the target type FP32, the fractal cube can pass through hardware to convert from 16x16 to 16x8. If Channel split is enabled, each 16x16 fractal cube will be split into two 16x8 fractal cubes.

    As shown in the following figure, here the target data type is FP32, M is 64, and N is 32. It will be split into 16 fractals of 16x8.

    ![](../../../../figures/fixpipe_f32_1.png)

## Instruction Queue Depth<a name="section1073952984688"></a>

The following table lists the instruction queue depths of the compute unit and the movement unit:

| Instruction Sequence | AIC Intra-core Queue Depth | AIV Intra-core Queue Depth |
| --- | --- | --- |
| Vector instruction sequence | 0 | 32 |
| Cube instruction sequence | 16 | 0 |
| MTE1 instruction sequence | 32 | 0 |
| MTE2 instruction sequence | 16 | 16 |
| MTE3 instruction sequence | 0 | 16 |
| FixPipe instruction sequence | 32 | 0 |

## AIC AIV Inter-core Communication<a name="section1965819584325"></a>

This architecture supports inter-core communication with an AIC:AIV ratio of 1:1 and 1:2. Inter-core communication is performed through the SSBuffer. This is different from the NPU220 architecture, in which inter-core communication is completed through the GM.

<img src="../../../../figures/fig_1b2.png" alt="" width="600px" height="331px">

## Synchronization Control<a name="section41753664816"></a>

- Intra-Core Synchronization

    Because the execution units inside the AI Core (such as the MTE2 data movement unit and the Vector compute unit) run in an asynchronous and parallel manner, data dependencies may exist when reading from and writing to Local Memory (such as the UB). To ensure data consistency and computation correctness, synchronization control is required to coordinate the operation timing.

    Take the process in which MTE2 moves data from GM to UB, the Vector compute unit performs the Abs computation, and then the data is moved back to GM as an example. The following synchronization conditions must be satisfied:

  1. Data movement and compute order
     - Start the Abs computation of the Vector unit only after the GM→UB movement completes (to avoid data loss caused by incomplete movement when the computation starts).
     - Perform the UB→GM data movement only after the Vector computation completes (to ensure that the result data is ready).

  2. Synchronization rules for the loop movement and compute scenario
     - Start a new movement only after the preceding computation completes: when the previous computation has not completed, new data movement must not be triggered (to prevent the old data in the UB from being overwritten).
     - Start a new computation only after the preceding data movement out completes: when the previous data has not been completely moved out of the UB, a new compute task must not be triggered (to avoid overwrite conflicts in the target memory area).

    The synchronization control process is shown in the following figure:

    <img src="../../../../figures/core_sync_final_23.png" alt="" width="920px" height="311px">

    In the preceding figure, ID1, ID2, ID3, ID4, ID5, and ID6 indicate event IDs (EventID). Each EventID corresponds to the movement status of a block of stored data, ensuring the correctness and consistency of data operations.

    Note the following points:

  - It is recommended to obtain the EventID through the [AllocEventID](../../../../../api/SIMD-API/basic_api/resource_management/TPipe/AllocEventID.md) or [FetchEventID](../../../../../api/SIMD-API/basic_api/resource_management/TPipe/FetchEventID.md) API to ensure its validity and effectiveness.
  - The number of EventIDs is limited. After use, call ReleaseEventID immediately to release the resource, to avoid EventID exhaustion that affects the normal running of the system.
  - SetFlag and WaitFlag must be used in pairs, and the parameters of SetFlag and WaitFlag must be completely consistent (including the template parameters and the event ID). If they do not match, it may cause a compute exception on the current core, or affect the operator execution on the next core, causing a timeout issue.

      For example, `SetFlag<HardEvent::S_MTE3>(1)` and `SetFlag<HardEvent::MTE3_MTE1>(1)` do not set the same EventID because their template parameters are different. Only when the template parameters and the event ID are completely consistent do they indicate the same EventID.

  - Setting the same EventID continuously is not allowed, because this may cause the event status to be confused or not processed correctly.
  - It is not recommended to manually insert TEventID. TEventIDs 6 and 7 must not be manually inserted, because they may be reserved by the system or used for special purposes.

    In addition to SetFlag/WaitFlag, this architecture also supports using Mutex to establish intra-core multi-pipeline synchronization relationships. For details about how to use Mutex to satisfy the forward data dependency and reverse data dependency in the double-buffer scenario and safely reuse the Buffer, see [Implementing Multi-Pipeline Synchronization Based on Mutex](../../advanced_kernel_programming/intra_core_sync/mutex_multi_pipeline_sync.md).

- Inter-Core Synchronization

    When different cores operate on the same block of global memory, data dependency issues such as read-after-write, write-after-read, and write-after-write may exist, and inter-core synchronization control is required.

    Inter-core synchronization control is divided into the following modes, as shown in the following figure:

  - Mode 0: Synchronization control between AI Cores. For the AIC scenario, synchronize all AIC cores. Only when all AIC cores have executed **CrossCoreSetFlag** will the subsequent instruction of **CrossCoreWaitFlag** execute. For the AIV scenario, synchronize all AIV cores. Only when all AIV cores have executed **CrossCoreSetFlag** will the subsequent instruction of **CrossCoreWaitFlag** execute.
  - Mode 1: Synchronization control between AIV cores within the AI Core. If both AIV cores have run **CrossCoreSetFlag**, the subsequent instruction of **CrossCoreWaitFlag** will execute.
  - Mode 2: Synchronization control between AIC and AIV within an AI Core (1:2). After the AIC core executes CrossCoreSetFlag, the instructions following CrossCoreWaitFlag on the two AIVs continue to execute. After both AIVs execute CrossCoreSetFlag, the instructions following CrossCoreWaitFlag on the AIC can be executed.
  - Mode 4: Synchronization control between AIC and AIV within an AI Core (1:1). AIV0 and AIV1 can separately trigger the AIC to wait. For example, after the AIC core executes CrossCoreSetFlag, the instructions following CrossCoreWaitFlag on AIV0 continue to execute. After AIV0 executes CrossCoreSetFlag, the instructions following CrossCoreWaitFlag on the AIC can be executed.

    <img src="../../../../figures/inter_core_sync.png" alt="" width="920px" height="223px">

    The following uses Mode 2 as an example to describe the synchronization process between the AIC and the AIVs within the same AI Core: after the AIC moves the computation result of L0C to GM, it calls `CrossCoreSetFlag<0x2, PIPE_FIX>(ID1)`. The two AIVs wait for the synchronization flag through `CrossCoreWaitFlag<0x2, PIPE_MTE2>(ID1)`, and then move the data from GM to UB. Here, `0x2` indicates Mode 2, `PIPE_FIX` and `PIPE_MTE2` indicate the pipeline types, and `ID1` is the synchronization flag ID. After the instructions of the PIPE_FIX pipeline before CrossCoreSetFlag complete, the instructions following CrossCoreWaitFlag in the MTE2 pipeline can be executed, and other pipelines are not blocked.

    ![](../../../../figures/inter_sync_1.png)

    The [CrossCoreSetFlag](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md) and [CrossCoreWaitFlag](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreWaitFlag_ISASI.md) APIs are used together. When using them, pass in the inter-core synchronization flag ID\(flagId\), that is, ID1 in the preceding figure. Each ID corresponds to a counter with an initial value of 0. After CrossCoreSetFlag is executed, the counter corresponding to the ID increases by 1. When CrossCoreWaitFlag is executed, if the corresponding counter value is 0, it blocks and does not execute. If the corresponding counter is greater than 0, the counter decreases by 1, and the subsequent instructions start to execute. For the value range of flagId, see [flagId Value Range Description](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md#flagid-value-range-description).

    Note the following points:

  - **Paired Use and Consistency Requirements**

      CrossCoreSetFlag and CrossCoreWaitFlag must be used in pairs. Otherwise, an operator timeout issue may occur. The parameter consistency requirements of the two APIs are as follows:

    - modeId: It is recommended to explicitly configure the same modeId for CrossCoreWaitFlag as that of CrossCoreSetFlag, so as to confirm that the synchronization modes of the two APIs match.
    - pipe: The pipe of CrossCoreSetFlag indicates the pipeline that must complete before this API is called, and the pipe of CrossCoreWaitFlag indicates the pipeline that needs to be blocked. They do not need to be consistent.
    - flagId: In Mode 0, Mode 1, and Mode 2, CrossCoreSetFlag and CrossCoreWaitFlag must use the same flagId. In Mode 4, the flagIds of the two APIs must conform to the corresponding relationship.

  - **Avoid Consecutive Setting**

      Setting the same flagId continuously is not allowed, to prevent the counter status from being confused.

  - **flagId Conflicts with Other APIs**

      Some APIs use CrossCoreSetFlag and CrossCoreWaitFlag in their internal implementation and occupy a part of the flagIds. When developers use these APIs together with CrossCoreSetFlag/CrossCoreWaitFlag, they must avoid flagId usage conflicts. For the complete description of the flagId occupation of each API (including the differences between NPU architecture versions), see [Inter-Core Synchronization flagId Occupation Description](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/key_features.md#inter_core_sync_flagid_usage).

  - **Counter Limit**

      The counter of the same flagId can be set at most 15 times.

  - **Default Values**

    - modeId: The default value is 0. It is recommended to explicitly configure the same modeId as that of CrossCoreSetFlag.
    - pipe: The default value is PIPE\_S, in which case the subsequent instructions of the PIPE\_S pipeline are blocked. When other pipelines need to be blocked, the corresponding pipe must be explicitly configured.
