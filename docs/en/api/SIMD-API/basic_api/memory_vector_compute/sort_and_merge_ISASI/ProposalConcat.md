# ProposalConcat<a name="ZH-CN_TOPIC_0000001442977962"></a>

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:09:29.609Z pushedAt=2026-12-29T08:12:46.016Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: not supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/sort_and_merge_ISASI/ProposalConcat_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

Merges continuous elements into the corresponding positions within Region Proposals. Each iteration merges 16 continuous elements into the corresponding positions of 16 Region Proposals.

**Region Proposal description:**

The data types of Region Proposal include half and float. For the data types supported by each product, see [Data Type](#data-type).

Each Region Proposal occupies eight consecutive elements of the half/float type. The format is defined as follows:

```text
[x1, y1, x2, y2, score, label, reserved_0, reserved_1]
```

For the half data type, each Region Proposal occupies 16 bytes. Byte\[15:12\] is invalid data, and Byte\[11:0\] contains six half-type elements, where Byte\[11:10\] is defined as label, Byte\[9:8\] is defined as score, Byte\[7:6\] is defined as y2, Byte\[5:4\] is defined as x2, Byte\[3:2\] is defined as y1, and Byte\[1:0\] is defined as x1.

As shown in the following figure, there are 16 Region Proposals in total.

![](../../../../figures/image_0000001820284977.png)

For the float data type, each Region Proposal occupies 32 bytes. Byte\[31:24\] is invalid data, and Byte\[23:0\] contains six float-type elements, where Byte\[23:20\] is defined as label, Byte\[19:16\] is defined as score, Byte\[15:12\] is defined as y2, Byte\[11:8\] is defined as x2, Byte\[7:4\] is defined as y1, and Byte\[3:0\] is defined as x1.

As shown in the following figure, there are 16 Region Proposals in total.

![](../../../../figures/image_0000001820324937.png)

## Prototype<a name="section620mcpsimp"></a>

```cpp
template <typename T>
__aicore__ inline void ProposalConcat(const LocalTensor<T>& dst, const LocalTensor<T>& src, const int32_t repeatTime, const int32_t modeNumber)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameters

<a name="table4835205712588"></a>

| Parameter | Description |
| --- | --- |
| T | Data type of the operands. |

**Table 2**  Parameters

<a name="table62161631132810"></a>

| Parameter | Input/Output | Meaning |
| --- | --- | --- |
| dst | Output | Destination operand.<br>Of type [LocalTensor](../../data_structures/LocalTensor/LocalTensor.md), with supported TPosition of VECIN/VECCALC/VECOUT.<br>The starting address of LocalTensor must be 32-byte aligned. |
| src | Input | Source operand.<br>Of type [LocalTensor](../../data_structures/LocalTensor/LocalTensor.md), with supported TPosition of VECIN/VECCALC/VECOUT.<br>The starting address of LocalTensor must be 32-byte aligned.<br>The data type of the source operand must be the same as that of the destination operand. |
| repeatTime | Input | Number of repeated iterations, of type int32_t. After each iteration is complete, 16 elements are merged into 16 Region Proposals. The next iteration jumps to the adjacent next group of 16 Region Proposals and the next group of 16 elements. Value range: repeatTime∈[0,255]. |
| modeNumber | Input | Merge position parameter, of type int32_t. Value range: modeNumber∈[0, 5], limited to the following configurations: 0 – merge into x1<br>1 – merge into y1<br>2 – merge into x2<br>3 – merge into y2<br>4 – merge into score<br>5 – merge into label |

## Data Type

<!-- npu="910" id8 -->
Atlas training products support the half data type.
<!-- end id8 -->

<!-- npu="310p" id9 -->
Atlas inference products AI Core supports the half/float data types.
<!-- end id9 -->

## Return Value<a name="section1719311422244"></a>

None

## Constraints<a name="section633mcpsimp"></a>

- You must ensure that the number of proposals stored in dst is greater than or equal to the actual required number. Otherwise, a tensor out-of-bounds error occurs.
- You must ensure that the number of elements stored in src is greater than or equal to the actual required number. Otherwise, a tensor out-of-bounds error occurs.
- For operand address alignment requirements, see [General Address Alignment Constraints](../../../general_description_and_constraints.md#alignment_requirements).
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/sort_and_merge_ISASI/ProposalConcat_res.md#id2 -->

## Examples<a name="section642mcpsimp"></a>

For a detailed example, see [RegionProposalSort example](../../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/region_proposal_sort).

- API usage example

    ```cpp
    // repeatTime = 2, modeNumber = 4. Merge 32 numbers into the score field of 32 Region Proposals.
    AscendC::ProposalConcat(dstLocal, srcLocal, 2, 4);
    ```

    ```text
    Example result 
    Input data (src_gm):
    [ 33.3    67.56   68.5   -11.914  25.19  -72.8    11.79  -49.47   49.44
      84.4   -14.36   45.97   52.47   -5.387 -13.12  -88.9    54.    -51.62
     -20.67   59.56   35.72   -6.12  -39.4   -11.46   -7.066  30.23  -11.18
     -35.84  -40.88   60.9   -73.3    38.47 ]
    Output data (dst_gm):
    Because modeNumber is 4, the starting position of the first element 33.3 is 4. Each Region Proposal occupies 8 contiguous elements of type half/float. The type used here is half. Each subsequently inserted element is spaced 8 elements apart. repeat is 2, and each iteration completes 16 elements, for a total of 32 elements.
    [ 0.      0.      0.      0. 
      33.3    0.      0.      0.      0.      0.      0.      0.
      67.56   0.      0.      0.      0.      0.      0.      0.
      68.5    0.      0.      0.      0.      0.      0.      0.
      -11.914 0.      0.      0.      0.      0.      0.      0.
      25.19   0.      0.      0.      0.      0.      0.      0.
      -72.8   0.      0.      0.      0.      0.      0.      0.
      11.79   0.      0.      0.      0.      0.      0.      0.
      -49.47  0.      0.      0.      0.      0.      0.      0.
      49.44   0.      0.      0.      0.      0.      0.      0.
      84.4    0.      0.      0.      0.      0.      0.      0.
      -14.36  0.      0.      0.      0.      0.      0.      0.
      45.97   0.      0.      0.      0.      0.      0.      0.
      52.47   0.      0.      0.      0.      0.      0.      0.
      -5.387  0.      0.      0.      0.      0.      0.      0.
      -13.12  0.      0.      0.      0.      0.      0.      0.
      -88.9   0.      0.      0.      0.      0.      0.      0.
      54.     0.      0.      0.      0.      0.      0.      0.
      -51.62  0.      0.      0.      0.      0.      0.      0.
     -20.67   0.      0.      0.      0.      0.      0.      0.
     59.56    0.      0.      0.      0.      0.      0.      0.
     35.72    0.      0.      0.      0.      0.      0.      0.
     -6.12    0.      0.      0.      0.      0.      0.      0.
     -39.4    0.      0.      0.      0.      0.      0.      0.
     -11.46   0.      0.      0.      0.      0.      0.      0.
     -7.066   0.      0.      0.      0.      0.      0.      0.
     30.23    0.      0.      0.      0.      0.      0.      0.
     -11.18   0.      0.      0.      0.      0.      0.      0.
     -35.84   0.      0.      0.      0.      0.      0.      0.
     -40.88   0.      0.      0.      0.      0.      0.      0.
     60.9     0.      0.      0.      0.      0.      0.      0.
     -73.3    0.      0.      0.      0.      0.      0.      0.
     38.47    0.      0.      0. 
     ]
    ```

## See Also

| API | Description |
| --- | --- |
| [ProposalExtract](ProposalExtract.md) | The fields written to the Region Proposal by ProposalConcat can be extracted by ProposalExtract at the same field position. |
