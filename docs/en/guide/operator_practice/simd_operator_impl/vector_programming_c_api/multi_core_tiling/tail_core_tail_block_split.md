# Tail Core Tail Block Split

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:14:22.043Z pushedAt=2026-12-28T11:32:46.829Z nl=2 -->

In this scenario, after the main blocks are evenly divided, there is remaining data `mainTileRemainder`. The remaining data can be evenly allocated to each core with DataBlock as the minimum unit, but a small number of DataBlocks still cannot be evenly divided (`remainingTailLength` is not 0) and can only be allocated to some cores. The cores that obtain the extra DataBlocks are whole cores, and the rest are tail cores. The whole cores process more data. Because `tailBlockNumEachCore` is not 0, each core is allocated a basic tail block; the whole core processes one more DataBlock than the tail core. When no tail block merging occurs, both the whole core and the tail core contain a tail block; if the tail block length of the whole core reaches the main block length, it is merged into a main block. At this point, the whole core contains only main blocks, while the tail core still contains a tail block. After data tiling, the first `formerNum` cores are whole cores, each processing `formerLength` elements; the remaining cores are tail cores, each processing `tailLength` elements.

For the complete code of the original basic API sample in this scenario, see [Scenario 3: Tail Block Tail Core](../../../../../../../examples/01_simd_cpp_api/02_features/02_tiling_selector/vector_tiling_strategy/README.md#scenario3-tail-block-tail-core). In the sample, 8 cores are used, the main block length `mainTileLength` is 3200 `half` elements, and the total data length is 258112 `half` elements. After the data is aligned by DataBlock, the first 4 cores each process 32272 elements, and the last 4 cores each process 32256 elements; the whole core contains 10 main blocks and a tail block of 272 elements, and the tail core contains 10 main blocks and a tail block of 256 elements. The data tiling diagram is shown in the following figure.

**Figure 1** Data tiling diagram    

![Data tiling schematic diagram](../../../../figures/tailblock_tailcore.png "Data tiling schematic diagram")

In this scenario, the number of elements processed and the tail block length differ between whole cores and tail cores, while the number of main blocks depends on whether the tail block of the whole core is merged into a main block. Therefore, the tiling parameters of the two types of cores need to be recorded separately. Compared with [tail core split](tail_core_split.md), since tail blocks also exist in tail cores, the tiling parameters add `tailLastTileLength` on top of `former*` and `tail*` to record the number of tail block elements of the tail core. The tiling structure contains the following members:

- **formerNum**: number of cores allocated more data, that is, the number of whole cores.
- **formerLength**: element count processed by a whole core.
- **formerTileNum**: number of main blocks in a whole core.
- **formerLastTileLength**: element count of the tail block in a whole core.
- **tailLength**: element count computed by the tail core.
- **tailTileNum**: number of main blocks in the tail core.
- **tailLastTileLength**: element count of the tail block in the tail core.

## Tiling Implementation

The tiling structure is defined as follows:

```cpp
struct TailBlockAndTailCoreTiling {
    uint32_t formerNum;            // Number of whole cores
    uint32_t formerLength;         // Number of elements processed by the whole core
    uint32_t formerTileNum;        // Number of main blocks in the whole core
    uint32_t formerLastTileLength; // Number of tail block elements in the whole core
    uint32_t tailLength;           // Number of elements processed by the tail core
    uint32_t tailTileNum;          // Number of main blocks in the tail core
    uint32_t tailLastTileLength;   // Number of tail block elements in the tail core
};
```

The host-side tiling follows the DataBlock alignment, main block allocation, base tail block compute, and whole core/tail core division in [tail core split](tail_core_split.md), yielding the number of whole cores `formerNum`, the element count processed by each whole core `formerLength`, the element count processed by each tail core `tailLength`, the element count of the base tail block of each core `baseLastTileLength`, the number of main blocks in a whole core `formerTileNum`, and the number of main blocks in the tail core `tailTileNum`. When both `remainingTailLength` and `tailBlockNumEachCore` are not 0, the tail core splitting branch does not hold, and the tail core tail block splitting scenario is entered. In this case, a whole core processes one more DataBlock than a tail core, and the whole core tail block length `formerLastTileLength` is the sum of the base tail block length `baseLastTileLength` and `alignNum` (the number of `half` elements contained in one DataBlock). If the sum equals `mainTileLength`, it is merged into one main block (`formerTileNum` is incremented by 1 and `formerLastTileLength` is set to 0). The tail core tail block length `tailLastTileLength` directly takes `baseLastTileLength`.

```cpp
uint32_t formerLastTileLength = baseLastTileLength + alignNum;
if (formerLastTileLength == mainTileLength) {
    formerTileNum += 1U;
    formerLastTileLength = 0U;
}
uint32_t tailLastTileLength = baseLastTileLength;
TailBlockAndTailCoreTiling tiling{
    formerNum,  formerLength, formerTileNum, formerLastTileLength,
    tailLength, tailTileNum,  tailLastTileLength};
add_custom<TailBlockAndTailCoreTiling><<<numBlocks, 0, stream>>>(xDevice, yDevice, zDevice, tiling);
```

After the input data with the shape `(1, 258112)` is computed, the values of the variables in the tiling structure are as follows:

```cpp
TailBlockAndTailCoreTiling tiling{
    4,     // formerNum: the first 4 cores are whole cores
    32272, // formerLength: the whole core calculates 32272 half elements
    10,    // formerTileNum: the whole core contains 10 main blocks
    272,   // formerLastTileLength: the whole core contains a tail block of 272 half elements
    32256, // tailLength: the tail core calculates 32256 half elements
    10,    // tailTileNum: the tail core contains 10 main blocks
    256    // tailLastTileLength: the tail core contains a tail block of 256 half elements
};
```

## Operator Class Implementation

The kernel-side operator uses the C API and manages data through GM pointers and explicit UB arrays. Compared with [tail core split](tail_core_split.md), in this scenario the tail core also contains a tail block, while the tail block of the whole core may be merged into a main block. The `Init` function determines whether the current core is a whole core or a tail core based on `block_idx`, and sets the Global Memory offset, `tileNum`, and `lastTileLength` respectively; when tail block merging occurs in the whole core, `formerTileNum` has already been incremented by 1, and `formerLastTileLength` is 0.

The whole core uses `formerLength`, `formerTileNum`, and `formerLastTileLength`, which are computed as follows:

```cpp
uint32_t offset = tiling.formerLength * blockIdx;
InitGm(x, y, z, offset, tiling.formerLength);
```

The tail core uses `tailLength`, `tailTileNum`, and `tailLastTileLength`. The Global Memory offset of the tail core needs to be computed after all whole core data, as shown in the following code:

```cpp
uint32_t offset = tiling.formerLength * tiling.formerNum + tiling.tailLength * (blockIdx - tiling.formerNum);
InitGm(x, y, z, offset, tiling.tailLength);
```

The complete implementation of the `Init` function is as follows:

```cpp
__aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z,
                            TailBlockAndTailCoreTiling tiling)
{
    uint32_t blockIdx = block_idx;
    if (blockIdx < tiling.formerNum) {
        uint32_t offset = tiling.formerLength * blockIdx;
        InitGm(x, y, z, offset, tiling.formerLength);
        this->tileNum = tiling.formerTileNum;
        this->lastTileLength = tiling.formerLastTileLength;
    } else {
        uint32_t offset =
            tiling.formerLength * tiling.formerNum + tiling.tailLength * (blockIdx - tiling.formerNum);
        InitGm(x, y, z, offset, tiling.tailLength);
        this->tileNum = tiling.tailTileNum;
        this->lastTileLength = tiling.tailLastTileLength;
    }
}
```

After `Init` is complete, the `Process` function processes the main blocks according to `tileNum`, and appends one round of tail block processing only when `lastTileLength` is greater than 0. When no tail block merging occurs, both the whole core and the tail core process main blocks and a tail block; after merging, the whole core processes only main blocks, while the tail core still processes main blocks and a tail block. The loop logic is the same as the `Process` function in [tail block even split](tail_block_even_split.md), and is not elaborated here.
