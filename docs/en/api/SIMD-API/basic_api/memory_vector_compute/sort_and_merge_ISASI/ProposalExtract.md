# ProposalExtract<a name="ZH-CN_TOPIC_0000001492897985"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:09:35.099Z pushedAt=2026-12-29T08:12:46.018Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/sort_and_merge_ISASI/ProposalExtract_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

Performs the opposite of ProposalConcat. It extracts a single element from the corresponding position within each Region Proposal and rearranges them. Each iteration processes 16 Region Proposals, extracting 16 elements and arranging them contiguously.

## Prototype<a name="section620mcpsimp"></a>

```cpp
template <typename T>
__aicore__ inline void ProposalExtract(const LocalTensor<T>& dst, const LocalTensor<T>& src, const int32_t repeatTime, const int32_t modeNumber)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameters

<a name="table4835205712588"></a>

| Parameter | Description |
| --- | --- |
| T | Data type of the operands. |

**Table 2**  Parameters

<a name="table8955841508"></a>

| Parameter | Input/Output | Meaning |
| --- | --- | --- |
| dst | Output | Destination operand.<br>The type is [LocalTensor](../../data_structures/LocalTensor/LocalTensor.md), and the supported TPosition is VECIN/VECCALC/VECOUT.<br>The start address of LocalTensor must be 32-byte aligned. |
| src | Input | Source operand.<br>The type is [LocalTensor](../../data_structures/LocalTensor/LocalTensor.md), and the supported TPosition is VECIN/VECCALC/VECOUT.<br>The start address of LocalTensor must be 32-byte aligned.<br>The data type of the source operand must be the same as that of the destination operand. |
| repeatTime | Input | Number of repeated iterations, of the int32_t type. After each iteration, the element extraction of 16 Region Proposals is completed and arranged into 16 elements. The next iteration jumps to the adjacent next group of 16 Region Proposals and the next group of 16 elements. Value range: repeatTime∈[0,255]. |
| modeNumber | Input | Extraction position parameter. Value range: modeNumber∈[0, 5], of the int32_t type, limited to the following configurations: 0 – extract from x1<br>1 – extract from y1<br>2 – extract from x2<br>3 – extract from y2<br>4 – extract from score<br>5 – extract from label |

## Data Type

<!-- npu="910" id8 -->
Atlas training products support the following data type: half.
<!-- end id8 -->

<!-- npu="310p" id9 -->
Atlas inference products AI Core supports the following data types: half/float.
<!-- end id9 -->

## Return Value<a name="section1719311422244"></a>

None

## Constraints<a name="section633mcpsimp"></a>

- You must ensure that the number of proposals stored in src is greater than or equal to the number actually required; otherwise, a tensor out-of-bounds error occurs.
- You must ensure that the number of elements stored in dst is greater than or equal to the number actually required; otherwise, a tensor out-of-bounds error occurs.
- For operand address alignment requirements, see [General Address Alignment Constraints](../../../general_description_and_constraints.md#alignment_requirements).
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/sort_and_merge_ISASI/ProposalExtract_res.md#id2 -->

## Examples<a name="section642mcpsimp"></a>

For a detailed example, see [RegionProposalSort example](../../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/region_proposal_sort).

- API usage example

    ```cpp
    // repeatTime = 2, modeNumber = 4. Extract the score field elements from 32 Region Proposals and arrange them into 32 consecutive elements.
    AscendC::ProposalExtract(dstLocal, srcLocal, 2, 4);
    ```

    ```text
    Example result 
    Input data (src_gm):
    Because modeNumber = 4, the starting position of the first element 33.3 is 4. Each Region Proposal occupies 8 consecutive half/float elements. The type used here is half. Each subsequently extracted element is 8 elements apart. repeat is 2, and each iteration completes 16 elements, for a total of 32 elements.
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
    Output data (dst_gm):
    [ 33.3    67.56   68.5   -11.914  25.19  -72.8    11.79  -49.47   49.44
      84.4   -14.36   45.97   52.47   -5.387 -13.12  -88.9    54.    -51.62
     -20.67   59.56   35.72   -6.12  -39.4   -11.46   -7.066  30.23  -11.18
     -35.84  -40.88   60.9   -73.3    38.47 ]
    ```
