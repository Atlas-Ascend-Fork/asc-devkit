# GroupBarrier

<!-- md-trans-meta sourceCommit=a986a96353685a65c2fa527df7d5cf4911ac2afc translatedAt=2026-12-09T06:44:59.791Z pushedAt=2026-12-28T11:34:27.501Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/inter_core_sync/GroupBarrier_res.md#id1 -->

## Description

The header file path is `"basic_api/core_mng/roc/kernel_operator_group_barrier_intf.h"`.

When a dependency exists between two AIV tasks in the same [CubeResGroupHandle](../../inter_core_communication/CubeResGroupHandle/CubeResGroupHandle.md), GroupBarrier can be used to control synchronization. Suppose that after one group of AIVs A completes task x, another group of AIVs B can begin subsequent operations. In this case, AIV group A is called the Arrive group, and AIV group B is called the Wait group.

GroupBarrier provides the following APIs:

- <a name="constructor"></a>**GroupBarrier**: Creates a GroupBarrier object. By setting the constructor parameters, the number of Blocks in the Arrive group and the number of Blocks in the Wait group are determined.
- <a name="arrive"></a>**Arrive**: Notifies other waiting AIVs that this AIV has completed the tasks it depends on.
- <a name="wait"></a>**Wait**: Blocks the current AIV until all AIVs in the Arrive group have completed their dependent tasks, and then starts executing subsequent tasks.
- <a name="get-workspace-len"></a>**GetWorkspaceLen**: Returns the size of the Global Memory message space occupied by the current GroupBarrier.

## Prototype

```cpp
template <PipeMode pipeMode>
class GroupBarrier {
public:
    __aicore__ inline GroupBarrier(GM_ADDR groupWorkspace, uint32_t arriveSizeIn, uint32_t waitSizeIn);
    __aicore__ inline void Arrive(uint32_t arriveIndex);
    __aicore__ inline void Wait(uint32_t waitIndex);
    __aicore__ inline uint64_t GetWorkspaceLen();
};
```

## Parameters

**Table 1** Class template parameters

| Parameter | Description |
| --- | --- |
| pipeMode | Execution unit used by GroupBarrier to send group synchronization messages. Only MTE3_MODE is supported. |

```cpp
enum class PipeMode : uint8_t {
    SCALAR_MODE = 0,
    MTE3_MODE = 1,
    MAX
};
```

**Table 2** Constructor and member function parameters

| API | Parameter | Input/Output | Description |
| --- | --- | --- | --- |
| GroupBarrier | groupWorkspace | Input | Start address of this GroupBarrier in GM, used to store group synchronization messages. It must be 512B-aligned. The user manages this Global Memory, including address alignment and clearing to zero. |
| GroupBarrier | arriveSizeIn | Input | Number of AIVs in the Arrive group. |
| GroupBarrier | waitSizeIn | Input | Number of AIVs in the Wait group. |
| Arrive | arriveIndex | Input | Index of this AIV in the Arrive group. The value range is [0, arriveSize - 1]. |
| Wait | waitIndex | Input | Index of this AIV in the Wait group. The value range is [0, waitSize - 1]. |

GetWorkspaceLen has no parameters.

## Return Value

| API | Return Value |
| --- | --- |
| GroupBarrier | GroupBarrier object instance. |
| Arrive | None |
| Wait | None |
| GetWorkspaceLen | The size of the Global Memory message space occupied by the current GroupBarrier. |

## Constraints

- The constraints on the GroupBarrier constructor are as follows:
  - When this constructor is used, the last 1600B of the Unified Buffer (UB) space is occupied.
  - It cannot be used together with the [REGIST\_MATMUL\_OBJ](../../../adv_api/cube_compute/Matmul_Kernel/REGIST_MATMUL_OBJ.md) API. When the resource management API is used, the user manages the inter-core communication of AIC and AIV. Inside REGIST\_MATMUL\_OBJ, the inter-core communication of AIC and AIV is managed by the framework. Using them together may cause exceptions such as communication message errors.

- Arrive and Wait: They can be used in loops. However, due to the multi-core communication efficiency requirement, the maximum number of loop iterations does not exceed 1,048,575.

## Examples

<a name="usage"></a>

The steps for using GroupBarrier-based group synchronization are as follows:

1. Create a GroupBarrier and allocate Global Memory space that meets the alignment requirement and is already cleared to zero for it.
2. The waited-on AIVs call Arrive, and the waiting AIVs call Wait.
3. Call GetWorkspaceLen to query the workspace size required by GroupBarrier.

In the following kernel example, Block 0 and Block 1 belong to the Arrive group, and Block 2 to Block 7 belong to the Wait group. The workspace is a 3072B space that is 512B-aligned and already cleared to zero, allocated by the caller.

```cpp
constexpr uint32_t ARRIVE_NUM = 2;
constexpr uint32_t WAIT_NUM = 6;

extern "C" __global__ __vector__ void GroupBarrierKernel(__gm__ uint8_t* workspace)
{
    AscendC::GroupBarrier<AscendC::PipeMode::MTE3_MODE> barrier(workspace, ARRIVE_NUM, WAIT_NUM);
    uint64_t workspaceLen = barrier.GetWorkspaceLen();
    (void)workspaceLen;

    uint32_t blockIdx = AscendC::GetBlockIdx();
    if (blockIdx < ARRIVE_NUM) {
        // Arrive-group vector operations go here.
        barrier.Arrive(blockIdx);
    } else if (blockIdx < ARRIVE_NUM + WAIT_NUM) {
        barrier.Wait(blockIdx - ARRIVE_NUM);
        // Wait-group vector operations go here.
    }
}
```

When this kernel is called, blockDim must be set to 8. The workspace size required by GroupBarrier is 3072B, which can be queried through GetWorkspaceLen. workspaceLen is the query result on the device side. The actual workspace allocation should be completed by the caller on the host side.

```text
workspaceLen = 3072
```

The result is as follows:

```text
The size of the occupied GlobalMemory space (offset) is: 3072
```
