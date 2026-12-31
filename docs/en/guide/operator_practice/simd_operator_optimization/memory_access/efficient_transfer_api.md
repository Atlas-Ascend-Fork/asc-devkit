# Efficient Use of the Transfer API

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:14:53.660Z pushedAt=2026-12-29T02:20:27.161Z nl=2 -->

[Priority] High

> [!NOTE] Note
> The optimization recommendations introduced in this document do not depend on a specific API. For ease of understanding, the "Optimization Principle" section uses the APIs and terms of the Basic API for description. For the specific implementation under different APIs, see [implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

[Description] When using the transfer API, configure the transfer control parameters to implement contiguous transfer or fixed-interval transfer as much as possible, and avoid using a for loop, because the efficiency difference between the two is significant. In the following example, each row of the image is 16 KB, and the first 2 KB of each row needs to be transferred. In this scenario, if a for loop is used to traverse each row, only **2** KB can be transferred each time. If blockCount, blockLen, srcStride, and dstStride of DataCopyParams are directly configured, the transfer can be completed in one submission, with **32** KB transferred each time. For the relationship between the amount of transferred data and the actual bandwidth introduced in [transfer a larger data block at a time](transfer_larger_data_blocks.md), it is recommended to complete the transfer in one submission.

**Figure 1** Data layout to be transferred    
![](../../../figures/pending_data.png "Data layout to be transferred")

[Negative example]

Transfer the first 2 KB of data from each 16 KB row on the GM, for a total of 16 rows. Use a for loop to submit the transfer row by row, transferring 2 KB each time, for a total of 16 submissions.

[Positive example]

Pass the block count of 16 rows, the valid length of 2 KB per row, and the step size between rows to the transfer API, submit the transfer once, and store 32 KB of data contiguously in the UB.

## Implementation Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id1 -->

> [!NOTE] Note
> The C API implementation applies only to Ascend 950PR&950DT products.

### C API

Transfer data via [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md), explicitly configuring the block count, block length, and source and destination step sizes. `tensorGM` points to a GM input of at least 16 rows with 4096 floats per row, `tensorIn` accommodates at least 8192 floats, and the UB start address is 32-byte aligned.

[Negative example]

Transfer one row of valid data each time, and submit 16 transfers in a loop.

```cpp
#include "c_api/asc_simd.h"

__aicore__ inline void CopyRowsCBad(__ubuf__ float* tensorIn, __gm__ float* tensorGM)
{
    constexpr uint32_t copyWidth = 2 * 1024 / sizeof(float);
    constexpr uint32_t imgWidth = 16 * 1024 / sizeof(float);
    constexpr uint32_t imgHeight = 16;
    for (uint32_t i = 0; i < imgHeight; ++i) {
        asc_copy_gm2ub_align(tensorIn + i * copyWidth, tensorGM + i * imgWidth,
            copyWidth * sizeof(float));
    }
    asc_sync_pipe(PIPE_ALL);
}
```

[Positive example]

Submit 16 data blocks in one submission, with 2048 bytes per block; the source row start spacing is 16384 bytes, and the destination row start spacing is 2048 bytes.

```cpp
__aicore__ inline void CopyRowsCGood(__ubuf__ float* tensorIn, __gm__ float* tensorGM)
{
    constexpr uint32_t copyWidth = 2 * 1024 / sizeof(float);
    constexpr uint32_t imgWidth = 16 * 1024 / sizeof(float);
    constexpr uint32_t imgHeight = 16;
    asc_copy_gm2ub_align(tensorIn, tensorGM, imgHeight, copyWidth * sizeof(float),
        0, 0, false, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM,
        imgWidth * sizeof(float), copyWidth * sizeof(float));
    asc_sync_pipe(PIPE_ALL);
}
```

When using this method, note the following:

- In this section, the length and step size of the 950 API are both in bytes. The step size indicates the spacing between the start addresses of adjacent blocks, not the inter-block gap.
- The UB accommodates at least 32KB of valid data. The block count, block length, and step size must satisfy the API range.
- Before using the transfer result, you need to ensure that the transfer is complete; wait for the pipeline to complete at the end of the fragment.

<!-- end id1 -->

### Basic API

Transfer data via DataCopy, and configure the block count, block length, and inter-block interval with DataCopyParams. `tensorGM` is already associated with the GM input, and `tensorIn` has allocated at least 8192 floats with a 32-byte-aligned start address. The following fragment uses the `kernel_operator.h` and `AscendC` namespace.

[Negative example]

Transfer one row of valid data each time, and submit DataCopy 16 times in a loop.

```cpp
constexpr int32_t copyWidth = 2 * 1024 / sizeof(float);
constexpr int32_t imgWidth = 16 * 1024 / sizeof(float);
constexpr int32_t imgHeight = 16;
for (int32_t i = 0; i < imgHeight; ++i) {
    DataCopy(tensorIn[i * copyWidth], tensorGM[i * imgWidth], copyWidth);
}
```

[Positive example]

Submit the transfer of 16 rows in one submission via DataCopyParams.

```cpp
constexpr int32_t copyWidth = 2 * 1024 / sizeof(float);
constexpr int32_t imgWidth = 16 * 1024 / sizeof(float);
constexpr int32_t imgHeight = 16;
DataCopyParams copyParams;
copyParams.blockCount = imgHeight;
copyParams.blockLen = copyWidth / 8; // The unit is 32 bytes, and each block contains 8 floats.
copyParams.srcStride = (imgWidth - copyWidth) / 8; // Inter-block gap of the source, in units of 32 bytes.
copyParams.dstStride = 0; // Destination data blocks are arranged contiguously.
DataCopy(tensorIn, tensorGM, copyParams);
```

When using this method, note the following:

- Here, the block length and inter-block interval of DataCopyParams are in units of 32 bytes, and the byte step size of the 950 C API cannot be copied directly.
- The source and destination parameter order is the destination LocalTensor first and the source GlobalTensor last.
- Before using the transfer result, you need to ensure that the transfer-in is complete via a queue or event.
