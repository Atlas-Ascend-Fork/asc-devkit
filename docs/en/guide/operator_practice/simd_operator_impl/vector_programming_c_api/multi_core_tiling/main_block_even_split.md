# Main Block Even Split

<!-- md-trans-meta sourceCommit=3b78762bab82ce009434e52e4196ad27dc29b8fe translatedAt=2026-12-28T12:10:59.396Z pushedAt=2026-12-29T02:20:27.155Z nl=2 -->

Input data of length `totalLength` can be evenly split based on the number of cores involved in the computation and the main block length `mainTileLength`. After the main block even split, no residual data remains. Each core processes the same amount of data, with each core processing `tileNum` main blocks, and the core contains only main blocks.

**Figure 1** Data tiling diagram    

![Data tiling schematic diagram](../../../../figures/maintile_even.png "Data tiling schematic diagram")

For the complete code of the original basic API sample in this scenario, see [Scenario 0: Main Block Even Split](../../../../../../../examples/01_simd_cpp_api/02_features/02_tiling_selector/vector_tiling_strategy/README.md#scenario0-main-tile-only). The sample uses eight cores, with a main block length `mainTileLength` of 3200 `half` elements and a total data length of 256000 `half` elements. The data is evenly distributed across the eight cores for processing, with each core computing 32000 elements. Each core is split into 10 main blocks, with no tail block or tail core processing involved.

## Tiling Implementation

Based on the tiling strategy described in this section, tiling needs to define the following parameters:

- **blockLength**: length of data processed by each core, in elements.
- **tileNum**: number of main blocks that each core needs to compute.

Accordingly, the `MainTileOnlyTiling` structure is defined as follows:

```cpp
struct MainTileOnlyTiling {
    uint32_t blockLength; // Number of elements processed by each core
    uint32_t tileNum;     // Number of main blocks
};
```

Next, the tiling parameters are computed. The main variables involved include: the number of logical cores `numBlocks`, the number of bytes in one DataBlock `dataBlockSize`, the number of bytes in one `half` element `halfSize`, the number of `half` elements contained in one DataBlock `alignNum`, and the number of `half` elements contained in one main block `mainTileLength`. The steps are as follows:

1. Compute `alignNum` based on `dataBlockSize` and `halfSize`. In this sample, `alignNum` is 16. `totalLength` is the total number of input data elements. Align it upward by `alignNum` to obtain the aligned total element count `totalLengthAligned`.

    ```cpp
    constexpr uint32_t dataBlockSize = 32;
    constexpr uint32_t halfSize = 2;
    constexpr uint32_t alignNum = dataBlockSize / halfSize;
    
    uint32_t totalLengthAligned = AlignUp(totalLength, alignNum);
    ```

2. Divide `totalLengthAligned` by `numBlocks * mainTileLength` to obtain the number of main blocks evenly distributed to each core `mainTileNum`, and take the remainder to obtain the number of remaining elements after the main block even split `mainTileRemainder`. Then multiply `mainTileNum` by `mainTileLength` to obtain the number of elements already allocated to each core `baseLength`, and set `baseTileNum` directly to `mainTileNum`.

    ```cpp
    constexpr uint32_t numBlocks = 8;
    constexpr uint32_t mainTileLength = 3200;
    
    uint32_t mainTileNum = totalLengthAligned / (numBlocks * mainTileLength);
    uint32_t mainTileRemainder = totalLengthAligned % (numBlocks * mainTileLength);
    uint32_t baseLength = mainTileNum * mainTileLength;
    uint32_t baseTileNum = mainTileNum;
    ```

3. When `mainTileRemainder` is 0, it indicates that all data can be evenly distributed to each core by main blocks. In this case, the `MainTileOnlyTiling` structure is used to pass the tiling information.

    ```cpp
    if (mainTileRemainder == 0U) {
        MainTileOnlyTiling tiling{baseLength, baseTileNum};
        add_custom<MainTileOnlyTiling><<<numBlocks, 0, stream>>>(xDevice, yDevice, zDevice, tiling);
        return;
    }
    ```

## Operator Class Implementation

The kernel function side operator uses the C API and manages data through GM pointers and explicit UB arrays. Memory management and synchronization management are completed through explicit address spaces and C API synchronization interfaces. This section focuses on the calculation of the GM address of each core and the loop processing flow of the main block data.

- The kernel entry receives the tiling structure passed from the host side, and calls the `Init` and `Process` functions of the operator class in sequence to complete initialization and computation. In the main block even split scenario, the structure type passed in is `MainTileOnlyTiling`.

    ```cpp
    template <typename TilingData>
    __vector__ __global__ void add_custom(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z, TilingData tiling)
    {
        asc_init();
        KernelAdd op;
        op.Init(x, y, z, tiling);
        op.Process();
        asc_sync();
    }
    ```

- Because the data is allocated to multiple cores for processing, the Global Memory address range accessed by each core differs. The `Init` function obtains the number of elements processed by each core through `tiling.blockLength`, and computes the starting offset `offset` of the data processed by the current core in Global Memory in combination with `block_idx`. It then passes the offset and length to `InitGm` to complete the GM address setting. At the same time, it saves `tiling.tileNum` to a member variable for use by the `Process` function.

    ```cpp
    __aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z,
                                MainTileOnlyTiling tiling)
    {
        uint32_t offset = block_idx * tiling.blockLength;
        InitGm(x, y, z, offset, tiling.blockLength);
        this->tileNum = tiling.tileNum;
        this->lastTileLength = 0U;
    }
    ```

- The `InitGm` function sets the Global Memory addresses for the input `xGm`, `yGm`, and output `zGm` by assigning GM pointers. Taking input x as an example, `(__gm__ half*)x + offset` is the starting address of the data processed by the current core in Global Memory, and `length` is the number of elements processed by the core.

    ```cpp
    __aicore__ inline void InitGm(
        __gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z, uint32_t offset, uint32_t length)
    {
        xGm = (__gm__ half*)x + offset;
        yGm = (__gm__ half*)y + offset;
        zGm = (__gm__ half*)z + offset;
    }
    ```

- The `Process` function loops over the main block data based on the member variable `tileNum`. `xLocal`, `yLocal`, and `zLocal` are explicitly allocated UB arrays. The number of loop iterations is computed using the general form `tileNum + (lastTileLength > 0U ? 1U : 0U)`. In the main block even split scenario, `lastTileLength` is 0, so the number of iterations equals `tileNum`. In each iteration, `mainTileLength` is used as the element count of the current main block, and the intra-core offset `startElement` is computed through `loopIdx * mainTileLength`, completing input loading, Add computation, and output storing in sequence.

    ```cpp
    __aicore__ inline void Process()
    {
        __ubuf__ half xLocal[mainTileLength];
        __ubuf__ half yLocal[mainTileLength];
        __ubuf__ half zLocal[mainTileLength];
    
        uint32_t totalLoop = this->tileNum + (this->lastTileLength > 0U ? 1U : 0U);
        for (uint32_t loopIdx = 0; loopIdx < totalLoop; loopIdx++) {
            uint32_t curLen = (loopIdx < this->tileNum) ? mainTileLength : this->lastTileLength;
            uint32_t startElement = loopIdx * mainTileLength;
            asc_copy_gm2ub_align(xLocal, xGm + startElement, curLen * sizeof(half));
            asc_copy_gm2ub_align(yLocal, yGm + startElement, curLen * sizeof(half));
            asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
            asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
            asc_vf_call<AddVF<half>>(zLocal, xLocal, yLocal, curLen);
            asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
            asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
            asc_copy_ub2gm_align(zGm + startElement, zLocal, curLen * sizeof(half));
            // Wait for all reads and writes of this iteration to complete before reusing the same group of UB in the next iteration.
            asc_sync();
        }
    }
    ```

The above code snippet belongs to the same `KernelAdd` class. The class needs to save the GM addresses of the input and output data, as well as the complete number of blocks and the tail block length, and defines the main block length as a class constant. When using it, the C API header file must be included, and the operator class must be defined before the kernel function entry. The example serially reuses UB. For cross-block pipeline overlap, see [DoubleBuffer scenario](../double_buffer_scenario.md). After the host aligns up to 16 half elements, GM space must be reserved for the aligned portion.

## Reg Vector Function Implementation

The above computation calls the following vector function through asc_vf_call. In the actual source file, this definition is placed before the call site. The input UB array must be reserved after aligning up by a complete VL (256 bytes), while the transfer still processes only the actual data length.

```cpp
#include "c_api/asc_simd.h"

template <typename T>
__simd_vf__ inline void AddVF(__ubuf__ T* dst, __ubuf__ T* x, __ubuf__ T* y, uint32_t count)
{
    uint32_t remain = count;
    for (uint32_t i = 0; i < count; i += 256 / sizeof(T)) {
        vector_bool mask;
        if constexpr (sizeof(T) == 2) {
            mask = asc_update_mask_b16(remain);
        } else {
            mask = asc_update_mask_b32(remain);
        }
        auto a = asc_loadalign(x + i);
        auto b = asc_loadalign(y + i);
        auto result = asc_add(a, b, mask);
        asc_storealign(dst + i, result, mask);
    }
}
```
