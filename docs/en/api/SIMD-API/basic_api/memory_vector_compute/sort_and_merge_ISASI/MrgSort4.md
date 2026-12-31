# MrgSort4<a name="ZH-CN_TOPIC_0000001493137873"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:08:03.279Z pushedAt=2026-12-29T08:12:46.017Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/sort_and_merge_ISASI/MrgSort4_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

Arranges and merges up to 4 already-sorted Region Proposal queues into a single queue, with the result sorted by the score field from largest to smallest.

## Prototype<a name="section620mcpsimp"></a>

```cpp
template <typename T>
__aicore__ inline void MrgSort4(const LocalTensor<T>& dst, const MrgSortSrcList<T>& src, const MrgSort4Info& params)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameters

<a name="table4835205712588"></a>

| Parameter | Description |
| --- | --- |
| T | Data type of the operands. |

**Table 2** API parameters

<a name="table8955841508"></a>

| Parameter | Input/Output | Meaning |
| --- | --- | --- |
| dst | Output | Destination operand, which stores the sorted Region Proposals.<br>The type is [LocalTensor](../../data_structures/LocalTensor/LocalTensor.md), and the supported TPosition values are VECIN/VECCALC/VECOUT.<br>The start address of LocalTensor must be 16-byte aligned (for the half data type) or 32-byte aligned (for the float data type). |
| src | Input | Source operand, which consists of four Region Proposals queues, each of which is already sorted. The type is the MrgSortSrcList structure. See the following code for the structure definition.<br>The data type of the Region Proposals queues is consistent with that of the destination operand. The types of src1, src2, src3, and src4 are [LocalTensor](../../data_structures/LocalTensor/LocalTensor.md), and the supported TPosition values are VECIN/VECCALC/VECOUT.<br>The start address of LocalTensor must be 16-byte aligned (for the half data type) or 32-byte aligned (for the float data type). |
| params | Input | Parameters required for sorting. The type is the MrgSort4Info structure.<br>For the structure definition, refer to ${INSTALL_DIR}/asc/include/basic_api/kernel_struct_proposal.h. Replace ${INSTALL_DIR} with the file storage path after CANN software installation.<br>For the parameter description, refer to [Table 3](#table7515358184615). |

The MrgSortSrcList structure is defined as follows:

```cpp
template <typename T> struct MrgSortSrcList {
    __aicore__ MrgSortSrcList() {}
    __aicore__ MrgSortSrcList(const LocalTensor<T>& src1In, const LocalTensor<T>& src2In, const LocalTensor<T>& src3In,
        const LocalTensor<T>& src4In)
    {
        src1 = src1In[0];
        src2 = src2In[0];
        src3 = src3In[0];
        src4 = src4In[0];
    }
    LocalTensor<T> src1; // The first already sorted Region Proposals queue
    LocalTensor<T> src2; // The second already sorted Region Proposals queue
    LocalTensor<T> src3; // The third already sorted Region Proposals queue
    LocalTensor<T> src4; // The fourth already sorted Region Proposals queue
};
```

**Table 3**  MrgSort4Info Parameter Description

<a name="table7515358184615"></a>

| Parameter | Input/Output | Meaning |
| --- | --- | --- |
| elementLengths | Input | Lengths of the four source Region Proposals queues (number of Region Proposals). The type is a uint16_t array of length 4. Theoretically, each element ranges from 0 to 4095, but it cannot exceed the storage space of the Unified Buffer (UB). |
| ifExhaustedSuspension | Input | Whether the instruction needs to stop after a queue is exhausted. The type is bool, and the default value is false. |
| validBit | Input | Number of valid queues. The values are as follows: 3: the first two queues are valid<br>7: the first three queues are valid<br>15: all four queues are valid |
| repeatTimes | Input | Number of iterations. In each iteration, the source operand and the destination operand skip the total length of the four queues. Value range: repeatTimes∈[1,255].<br>The repeatTimes parameter takes effect only when all of the following four conditions are met simultaneously: the four source Region Proposals queues have the same length<br>the four source Region Proposals queues are stored consecutively<br>ifExhaustedSuspension = False<br>validBit=15 |

## Data Type

<!-- npu="910" id8 -->
Atlas training products support the half data type.
<!-- end id8 -->

<!-- npu="310p" id9 -->
Atlas inference products AI Core supports the half/float data types.
<!-- end id9 -->

## Constraints<a name="section633mcpsimp"></a>

- When the score values of proposal\[i\] and proposal\[j\] are the same, if i\>j, proposal\[j\] is selected first and placed ahead.
- For the operand address alignment requirements, refer to [General Address Alignment Constraints](../../../general_description_and_constraints.md#alignment_requirements).

- Address overlap between the source operand and the destination operand is not supported.
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/sort_and_merge_ISASI/MrgSort4_res.md#id2 -->

## Examples<a name="section642mcpsimp"></a>

For a detailed example, see [RegionProposalSort example](../../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/region_proposal_sort).

API usage example

```cpp
// Region Proposals are created as follows.
// AscendC::ProposalConcat(vconcatWorkLocal[0], srcLocal[0], repeat, mode);
// AscendC::RpSort16(vconcatWorkLocal[0], vconcatWorkLocal[0], repeat);

// vconcatWorkLocal contains the four Region Proposals that have been created and sorted, with 16 Region Proposals in each.
// The input data first passes through ProposalConcat to merge consecutive elements into the corresponding positions in the Region Proposals, and then through RpSort16 to sort the score field in the Region Proposals, producing each vconcatWorkLocal.

struct MrgSortSrcList<half> srcList(vconcatWorkLocal[0], vconcatWorkLocal[1], vconcatWorkLocal[2], vconcatWorkLocal[3]);
// The four source Region Proposals queues each have a length of 16.
uint16_t elementLengths[4] = {16, 16, 16, 16};
// false means that the instruction does not need to stop after a queue is exhausted. 15 means that all four queues are valid. repeat=1, one iteration.
struct MrgSort4Info srcInfo(elementLengths, false, 15, 1);
AscendC::MrgSort4(dstLocal, srcList, srcInfo);
```

```text
Example result
Input data (src_gm):
[-38.1    82.7   -40.75  -54.62   21.67  -58.53   25.94  -79.5   -61.44
  26.7   -27.45   48.78   86.75  -18.1   -58.8    62.38   46.38  -78.94
 -87.7   -13.81  -13.25   46.94  -47.8   -50.44   34.16   20.3    80.1
 -94.1    52.4   -42.75   83.4    80.44  -66.8   -82.7   -91.44  -95.6
  66.2   -30.97  -36.53   61.66   24.92  -45.1    38.97  -34.62  -69.8
  59.1    34.22   11.695 -33.47   52.1    -4.832  46.88   56.78   71.4
  13.29  -35.78   52.44  -46.03   83.8    83.56   71.3    -9.086 -65.06
  46.25 ]

// The input data first passes through ProposalConcat to merge consecutive elements into the corresponding positions in the Region Proposal, and then passes through RpSort16 to sort the score field in the Region Proposals, producing four vconcatWorkLocal buffers. The four buffers are merged to form the output.

Output data (dst_gm):
[
0.0       0.0       0.0       0.0       86.75     0.0       0.0       0.0
0.0       0.0       0.0       83.8      0.0       0.0       0.0       0.0
0.0       0.0       83.56     0.0       0.0       0.0       0.0       0.0
0.0       83.4      0.0       0.0       0.0       0.0       0.0       0.0
82.7      0.0       0.0       0.0       0.0       0.0       0.0       80.44
0.0       0.0       0.0       0.0       0.0       0.0       0.0       80.1
0.0       0.0       0.0       0.0       0.0       0.0       71.4      0.0
0.0       0.0       0.0       0.0       0.0       71.3      0.0       0.0
0.0       0.0       0.0       0.0       66.2      0.0       0.0       0.0
0.0       0.0       0.0       62.38     0.0       0.0       0.0       0.0
0.0       0.0       61.66     0.0       0.0       0.0       0.0       0.0
0.0       59.1      0.0       0.0       0.0       0.0       0.0       0.0
56.78     0.0       0.0       0.0       0.0       0.0       0.0       52.44
0.0       0.0       0.0       0.0       0.0       0.0       52.4      0.0
0.0       0.0       0.0       0.0       0.0       52.1      0.0       0.0
0.0       0.0       0.0       0.0       0.0       48.78     0.0       0.0
0.0       0.0       0.0       0.0       46.94     0.0       0.0       0.0
0.0       0.0       0.0       46.88     0.0       0.0       0.0       0.0
0.0       0.0       46.38     0.0       0.0       0.0       0.0       0.0
0.0       46.25     0.0       0.0       0.0       0.0       0.0       0.0
38.97     0.0       0.0       0.0       0.0       0.0       0.0       34.22
0.0       0.0       0.0       0.0       0.0       0.0       34.16     0.0
0.0       0.0       0.0       0.0       0.0       26.7      0.0       0.0
0.0       0.0       0.0       0.0       25.94     0.0       0.0       0.0
0.0       0.0       0.0       24.92     0.0       0.0       0.0       0.0
0.0       0.0       21.67     0.0       0.0       0.0       0.0       0.0
0.0       20.3      0.0       0.0       0.0       0.0       0.0       0.0
0.0       13.29     0.0       0.0       0.0       0.0       0.0       0.0
11.695    0.0       0.0       0.0       0.0       0.0       0.0       -4.832
0.0       0.0       0.0       0.0       0.0       0.0       -9.086    0.0
0.0       0.0       0.0       0.0       0.0       -13.25    0.0       0.0
0.0       0.0       0.0       0.0       -13.81    0.0       0.0       0.0
0.0       0.0       0.0       -18.1     0.0       0.0       0.0       0.0
0.0       0.0       0.0       -27.45    0.0       0.0       0.0       0.0
0.0       0.0       -30.97    0.0       0.0       0.0       0.0       0.0
0.0       -33.47    0.0       0.0       0.0       0.0       0.0       0.0
-34.62    0.0       0.0       0.0       0.0       0.0       0.0       -35.78
0.0       0.0       0.0       0.0       0.0       0.0       -36.53    0.0
0.0       0.0       0.0       0.0       0.0       -38.1     0.0       0.0
0.0       0.0       0.0       0.0       -40.75    0.0       0.0       0.0
0.0       0.0       0.0       -42.75    0.0       0.0       0.0       0.0
0.0       0.0       -45.1     0.0       0.0       0.0       0.0       0.0
0.0       -46.03    0.0       0.0       0.0       0.0       0.0       0.0
-47.8     0.0       0.0       0.0       0.0       0.0       0.0       0.0
-50.44    0.0       0.0       0.0       0.0       0.0       0.0       -54.62
0.0       0.0       0.0       0.0       0.0       0.0       -58.53    0.0
0.0       0.0       0.0       0.0       0.0       -58.8     0.0       0.0
0.0       0.0       0.0       0.0       -61.44    0.0       0.0       0.0
0.0       0.0       0.0       -65.06    0.0       0.0       0.0       0.0
0.0       0.0       -66.8     0.0       0.0       0.0       0.0       0.0
0.0       -69.8     0.0       0.0       0.0       0.0       0.0       0.0
-78.94    0.0       0.0       0.0       0.0       0.0       0.0       -79.5
0.0       0.0       0.0       0.0       0.0       0.0       -82.7     0.0
0.0       0.0       0.0       0.0       0.0       -87.7     0.0       0.0
0.0       0.0       0.0       0.0       -91.44    0.0       0.0       0.0
0.0       0.0       0.0       -94.1     0.0       0.0       0.0       0.0
0.0       0.0       0.0       -95.6     0.0       0.0       0.0       0.0
]
```
