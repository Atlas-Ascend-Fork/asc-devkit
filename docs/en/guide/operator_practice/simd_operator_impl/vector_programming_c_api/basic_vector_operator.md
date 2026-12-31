# Basic Vector Operator

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:05:07.223Z pushedAt=2026-12-28T11:32:46.822Z nl=2 -->

The following figure shows the process of implementing the basic vector operator kernel function based on Ascend C through the C API.

**Figure 1**  Vector operator kernel function implementation process    

![](../../../figures/vec_op_impl_c_api.svg "Vector operator kernel function implementation process")

- Operator analysis: Analyze the mathematical expression, input, output, and computation logic of the operator, and identify the C APIs to be called.
- Kernel function definition: Define the entry function of the Ascend C operator.
- Implement the operator class through the C API and explicit synchronization: Complete the internal implementation of the kernel function, including three basic tasks: CopyIn, Compute, and CopyOut.

The following uses the Add operator as an example to describe the preceding steps in detail. The operator takes half data type as input, the last dimension of its shape is 32-byte aligned, and it runs on a single core and completes the computation at one time.

## Operator Analysis<a id="basic_vector_analysis"></a>

The operator analysis procedure is as follows:

1. Clarify the mathematical expression and computation logic of the operator.

    The mathematical expression of the Add operator is:

    ```text
    z = x + y
    ```

    The computation logic is as follows: The [vector computation API](../../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_add.md) provided by the C API accesses the operation elements in the UB through register load, compute, and store APIs. The input data must first be moved from external storage (Global Memory) to the Unified Buffer (UB), and then the computation API is used to add the two input parameters to obtain the final result, which is then moved out to external storage. The computation logic of the Ascend C Add operator is shown in the following figure.

    **Figure 2**  Operator computation logic    
    ![](../../../figures/op_logic.png "Operator computation logic")

2. Clarify the inputs and output.

   - The Add operator has two inputs: x and y, and one output: z.

   - In this sample, the operator input supports the half (float16) data type, and the output data type is the same as the input data type.

   - The operator input supports the shape (1, 2048), and the output shape is the same as the input shape.

   - The [format](../../../technical_appendix/concepts_and_terms/neural_networks_and_operators/data_layout.md) supported by the operator input is ND.

3. Determine the name and parameters of the kernel function.

   - You can customize the name of the kernel function. In this example, the kernel function is named **vector\_add\_custom**.

   - Based on the analysis of the operator input and output, determine that the kernel function has three parameters: **x**, **y**, and **z**. **x** and **y** are the memory addresses of the inputs in Global Memory, and **z** is the memory address of the output in Global Memory.

4. Determine the APIs required for operator implementation.

   - The implementation involves data movement between external storage and internal storage. View the data movement APIs in the Ascend C API reference. The [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) and [asc_copy_ub2gm_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) APIs are required to implement data movement.

   - This example involves only the addition operation of vector computation. View the [vector computation](../../../../api/SIMD-API/c_api/reg_compute/reg_compute.md) APIs in the Ascend C API reference. Preliminary analysis shows that the basic arithmetic Add API [asc_add](../../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_add.md) can be used to implement x+y.

   - Use explicitly declared UB arrays to manage the data used in the computation, and use APIs such as [asc_sync_notify](../../../../api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../../../../api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_wait.md) to complete cross-pipeline synchronization.

Based on the preceding analysis, the design specifications of the Ascend C Add operator are as follows:

- Operator type (OpType): Add
- Operator input/output:

    **Table 1**  Add operator input/output specification

    | Name | Shape | Data Type | Format |
    | --- | --- | --- | --- |
    | x (input) | (1, 2048) | half | ND |
    | y (input) | (1, 2048) | half | ND |
    | z (output) | (1, 2048) | half | ND |

- Kernel function name: vector\_add\_custom
- Main APIs used:

  - asc_copy_gm2ub_align, asc_copy_ub2gm_align: data movement APIs

  - asc_add: vector basic arithmetic API

  - asc_sync_notify, asc_sync_wait, and other APIs: cross-pipeline synchronization APIs

  - asc_init: in-core control state initialization API

  - asc_sync: in-core full-pipeline synchronization API

- Operator implementation file name: **vector\_add.asc**

## Kernel Function Definition

Define the kernel function according to the rules described in [Kernel Function](../../../programming_guide/programming_model/ai_core_simd_programming/kernel_function.md).

1. Define the function prototype.

    In this example, the function is named vector\_add\_custom (the kernel function name can be customized). According to the analysis of the operator input/output in [Operator Analysis](#basic_vector_analysis), three parameters x, y, and z are determined, where x and y are input memory and z is output memory. According to the rules of the [kernel function](../../../programming_guide/programming_model/ai_core_simd_programming/kernel_function.md#zh-cn_topic_0000001447989210_section1915102519220), the function prototype is defined as follows: The \_\_global\_\_ function type qualifier is used to identify it as a kernel function that can be called by <<<\>\>\>; the \_\_vector\_\_ function type qualifier is used to identify that the kernel function is executed on the Vector Core of the device-side aicore.

    ```cpp
    __global__ __vector__ void vector_add_custom(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z)
    {
    }
    ```

2. Call the **Init** and **Process** functions of the operator class.

    The Init function of the operator class completes memory initialization-related work, and the Process function completes the core logic of the operator implementation. For details, see [Operator Class Implementation](#basic_vector_class).

    ```cpp
    __global__ __vector__ void vector_add_custom(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z)
    {
        asc_init();
        __ubuf__ half xLocal[TOTAL_LENGTH];
        __ubuf__ half yLocal[TOTAL_LENGTH];
        __ubuf__ half zLocal[TOTAL_LENGTH];
        KernelAdd op;
        op.Init(x, y, z, xLocal, yLocal, zLocal);
        op.Process();
        asc_sync();
    }
    ```

3. According to [Kernel Function Definition and Call](../../../programming_guide/programming_model/ai_core_simd_programming/kernel_function.md#zh-cn_topic_0000001447989210_section1915102519220), when calling the kernel function, in addition to the parameters **x**, **y**, and **z**, you also need to pass **numBlocks** (the number of cores on which the kernel function runs), the dynamic UB size (set to 0 when no dynamic UB is required), and stream (the stream that maintains the execution order of asynchronous operations in the application) to specify the execution configuration of the kernel function.

    ```cpp
    vector_add_custom<<<numBlocks, 0, stream>>>(xDevice, yDevice, zDevice);
    ```

## Operator Class Implementation<a id="basic_vector_class"></a>

As described in the previous section, the kernel function calls the Init and Process functions of the operator class. This section describes how to implement the operator class through the C API and explicit synchronization.

The design of the Add operator implementation process through the C API and explicit synchronization is as follows. After the design is complete, the resulting Add operator implementation flowchart is shown in [Figure 3 Add operator implementation process](#basic_vector_stages):

- The implementation process of the Add operator consists of three basic tasks: CopyIn, Compute, and CopyOut. The CopyIn task copies the input pointers xGm and yGm from Global Memory to Local Memory and stores them in xLocal and yLocal, respectively. The Compute task performs the addition operation on xLocal and yLocal and stores the result in zLocal. The CopyOut task copies the output data from zLocal to the output pointer zGm in Global Memory.
- The CopyIn and Compute tasks are synchronized through the MTE2-to-V notify/wait events, and the Compute and CopyOut tasks are synchronized through the V-to-MTE3 notify/wait events.
- The memory used for inter-task interaction and the memory of temporary variables are managed through explicitly declared UB arrays, and the operator class saves their addresses.

**Figure 3**  Add operator implementation process<a id="basic_vector_stages"></a>    

![Add operator implementation process](../../../figures/add_op_c_api.svg)

The operator class mainly implements the above process, including the public Init function and the core processing function Process. The Process function calls the three basic tasks in the above figure. It also includes some private members used in the operator implementation, such as the GM pointers (xGm, yGm, zGm) and UB pointers (xLocal, yLocal, zLocal) in the above figure. The specific members of the KernelAdd operator class are as follows:

```cpp
#include <cstdint>
#include "c_api/asc_simd.h"

constexpr int32_t TOTAL_LENGTH = 1 * 2048;  // Total data length
constexpr uint32_t TOTAL_BYTES = TOTAL_LENGTH * sizeof(half);  // Number of bytes to move

class KernelAdd {
public:
    __aicore__ inline KernelAdd() {}
    // Initialization function, completes memory address initialization-related operations
    __aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z,
        __ubuf__ half* xBuffer, __ubuf__ half* yBuffer, __ubuf__ half* zBuffer);
    // Core processing function, implements the operator logic, and calls the private member functions CopyIn, Compute, and CopyOut to complete the three-stage pipeline operation of the vector operator
    __aicore__ inline void Process()
    {
        CopyIn();
        Compute();
        CopyOut();
    }

private:
    // Move-in function, completes the CopyIn phase processing, and is called by the core Process function
    __aicore__ inline void CopyIn();
    // Compute function, completes the Compute phase processing, and is called by the core Process function
    __aicore__ inline void Compute();
    // Move-out function, completes the CopyOut phase processing, and is called by the core Process function
    __aicore__ inline void CopyOut();

private:
    __gm__ half* xGm;  // Input/output Global Memory address, where xGm and yGm are inputs and zGm is the output
    __gm__ half* yGm;
    __gm__ half* zGm;
    __ubuf__ half* xLocal;  // UB array address of input x
    __ubuf__ half* yLocal;  // UB array address of input y
    __ubuf__ half* zLocal;  // UB array address of output z
};
```

The initialization function mainly performs the following:

- Set the Global Memory addresses of the input/output pointers.

    The allocation scheme in this example is as follows: The total data length TOTAL\_LENGTH is 1 \* 2048. The starting address of Global Memory on the core is set through pointer conversion, and TOTAL_LENGTH is used to record the data length.

    ```cpp
    xGm = reinterpret_cast<__gm__ half*>(x);
    ```

- Allocate memory for the input/output through the explicitly declared UB arrays in the kernel function, and save their addresses in Init.

    For example, saving the UB array address of input x can be implemented through the following code segment:

    ```cpp
    xLocal = xBuffer;
    ```

The specific initialization function code is as follows:

```cpp
__aicore__ inline void KernelAdd::Init(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z,
    __ubuf__ half* xBuffer, __ubuf__ half* yBuffer, __ubuf__ half* zBuffer)
{
    // Set the starting address and length of Global Memory, where the length is recorded by TOTAL_LENGTH
    xGm = reinterpret_cast<__gm__ half*>(x);
    yGm = reinterpret_cast<__gm__ half*>(y);
    zGm = reinterpret_cast<__gm__ half*>(z);

    // Save the input/output UB array addresses allocated in the kernel function
    xLocal = xBuffer;
    yLocal = yBuffer;
    zLocal = zBuffer;
}
```

Through the C API and explicit synchronization, the implementation of the kernel function is divided into three basic tasks: CopyIn, Compute, and CopyOut. Then, according to the above algorithm analysis, the entire computation is split into three stages. The user writes the code for each stage separately. The three-stage process diagram is shown in [Figure 3](#basic_vector_stages), and the specific process is as follows:

1. Stage 1: CopyIn implementation.

   1. Use the [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) API to copy GM data to the UB array.
   2. Use asc_sync_notify and asc_sync_wait to establish the MTE2-to-V dependency to ensure that computation can only be performed after the move-in is complete.

    ```cpp
    __aicore__ inline void KernelAdd::CopyIn()
    {
        // Copy Global Memory data to the UB array
        asc_copy_gm2ub_align(xLocal, xGm, TOTAL_BYTES);
        asc_copy_gm2ub_align(yLocal, yGm, TOTAL_BYTES);
        // Wait for the input data move-in to complete
        asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    }
    ```

2. Stage2: Compute implementation.

   1. Use the UB input arrays whose move-in is complete.
   2. Use the C API [asc_add](../../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_add.md) to complete the vector computation.
   3. Use asc_sync_notify and asc_sync_wait to establish the V-to-MTE3 dependency to ensure that the move-out can only be performed after the computation is complete.
   4. The input UB arrays are no longer used after this computation. Their space is retained until the end of the kernel function, and no release API needs to be called.

    ```cpp
    __aicore__ inline void KernelAdd::Compute()
    {
        // Call the Add operator to perform computation
        asc_vf_call<AddVF<half>>(zLocal, xLocal, yLocal, TOTAL_LENGTH);
        // Wait for the computation to complete before moving out the result
        asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    }
    ```

3. Stage 3: CopyOut implementation.

   1. Use the UB output arrays whose computation is complete.
   2. Use the [asc_copy_ub2gm_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) API to copy UB data to GM.
   3. Before the kernel function exits, use asc_sync to wait for the move-out to complete, and then end the use of the UB arrays.

    ```cpp
    __aicore__ inline void KernelAdd::CopyOut()
    {
        // Copy the computation result from the UB array to Global Memory
        asc_copy_ub2gm_align(zGm, zLocal, TOTAL_BYTES);
        // In the kernel function, call asc_sync after Process returns to wait for the move-out to complete
    }
    ```

## Reg Vector Function Implementation

The above computation calls the following vector function through asc_vf_call. In the actual source file, this definition is placed before the call location; the input UB arrays must be reserved with upward alignment to the full VL (256 bytes), while the movement still processes only the actual data length.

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
