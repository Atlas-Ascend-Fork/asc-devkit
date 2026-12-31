# Cube Programming (C API)

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T03:42:16.783Z pushedAt=2026-12-28T11:32:46.798Z nl=2 -->

> [!NOTE] Note
> This document describes cube multiplication programming using the C API in decoupled mode for NPU architecture version 3510. The example includes the header file `"c_api/asc_simd.h"`.

For [decoupled mode](../../programming_guide/advanced_programming/hardware_implementation/basic_architecture.md#section1574769433), due to differences in hardware architecture, the implementation of cube multiplication operators using the C API differs:

- In decoupled mode, the Cube compute unit and the Vector compute unit are deployed separately. Each core has its own Scalar unit and can independently load its own code segment. When writing a kernel function, you can use the function type qualifier **\_\_cube\_\_** to identify that the kernel function is executed on the Cube compute unit of the AI Core on the device side.
- Decoupled mode supports Fixpipe hardware acceleration, which supports directly moving data from the L0C Buffer to the L1 Buffer/Global Memory/Unified Buffer (UB) while completing functions such as quantization, dequantization, and data layout format conversion.

Following the development process of operator analysis, kernel function definition, and operator class implementation, the following uses the Matmul operator as an example to provide the code framework of the Matmul operator in decoupled mode.

## Operator Analysis

The Matmul operator performs cube multiplication on cube a of shape \[m, k\] and cube b of shape \[k, n\] to obtain cube c of shape \[m, n\]. For simplicity, m = k = n = 32 is used here. The inputs and outputs, computation logic, and the Ascend C APIs to be called for the Matmul operator are listed in the following table.

**Table 1** Ascend C Matmul operator design specifications

| Item | Content |
|------|------|
| Operator type (OpType) | Matmul |
| Operator input a | shape: (m, k) = (32, 32); data type: half; format: [ND](../../technical_appendix/concepts_and_terms/neural_networks_and_operators/data_layout.md) |
| Operator input b | shape: (k, n) = (32, 32); data type: half; format: [ND](../../technical_appendix/concepts_and_terms/neural_networks_and_operators/data_layout.md) |
| Operator output c | shape: (m, n) = (32, 32); data type: half; format: [ND](../../technical_appendix/concepts_and_terms/neural_networks_and_operators/data_layout.md) |
| Kernel function name | mmad_custom |
| Main APIs used | [asc_copy_gm2l1_nd2nz](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md): data movement from Global Memory to L1 Buffer + ND-to-NZ format conversion API<br>[asc_copy_l12l0a](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md), [asc_copy_l12l0b_transpose](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md): data movement from L1 Buffer to L0 Buffer + NZ-to-NZ/ZN format conversion APIs<br>[asc_mmad](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad.md): cube multiplication computation API<br>[asc_copy_l0c2gm](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md): data move-out from L0C Buffer to Global Memory + NZ-to-ND format conversion + precision conversion API |

Before moving data from GM to L1 Buffer, use [asc_set_gm2l1_nz_para](../../../api/SIMD-API/c_api/cube_datamove/cube_load_aux_config/asc_set_gm2l1_nz_para.md) to configure the target stride for ND-to-NZ conversion. Before moving data from L0C Buffer to GM, use [asc_set_l0c_copy_nz_para](../../../api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_nz_para.md) to configure the NZ conversion parameters.

## Kernel Function Definition

Define the kernel function according to the rules described in [Kernel Function](../../programming_guide/programming_model/ai_core_simd_programming/kernel_function.md). The kernel function is named mmad\_custom and has three parameters: **a**, **b**, and **c**, where **a** and **b** are input memories and **c** is the output memory. The function type qualifier \_\_global\_\_ is used to identify it as a kernel function that can be called by <<<\>\>\>. The function type qualifier \_\_cube\_\_ is used to identify that the kernel function is executed on the Cube core of the AI Core on the device side.

In the kernel function, the Init function of the operator class completes the memory initialization-related work, and the Process function completes the core logic of the operator implementation. The kernel function calls `asc_init()` at the beginning to initialize the hardware state, and calls `asc_sync()` at the end to wait for all instructions to complete.

```cpp
template <uint32_t M, uint32_t K, uint32_t N>
__global__ __cube__ void mmad_custom(__gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ uint8_t* c)
{
    asc_init();
    KernelMatmul<M, K, N> op;
    op.Init(a, b, c);
    op.Process();
    asc_sync();
}
```

> [!NOTE] Note
> The kernel function uses template parameters to pass the cube dimension information, so that the number of loops can be determined at compile time, which facilitates compiler optimization. M, K, and N are the total cube dimensions.

## Operator Class Implementation

In decoupled mode, the implementation of a Matmul cube multiplication operator consists of the following four pipeline stages.

1. CopyIn task (Global Memory --> L1 Buffer)  
    Use the [asc_copy_gm2l1_nd2nz](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md) API to move data from Global Memory to L1 Buffer and convert the ND format to the NZ format.

2. Split task (L1 Buffer --> L0 Buffer)    
    Use the [asc_copy_l12l0a](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md) and [asc_copy_l12l0b_transpose](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md) APIs to move data from L1 Buffer to L0A Buffer/L0B Buffer, and simultaneously complete the NZ-to-NZ/ZN format conversion.

3. Compute task (cube multiplication)    
    Use the [asc_mmad](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad.md) API to complete the cube multiplication computation, with the result stored in L0C Buffer.

4. CopyOut task (L0C Buffer--> Global Memory)    
    Use the [asc_copy_l0c2gm](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md) API to directly move the result from L0C Buffer to Global Memory, and simultaneously use the Fixpipe in-path format conversion functionality to convert the NZ format back to the ND format.

A typical code framework of a Matmul operator class is as follows.

```cpp
template <uint32_t M, uint32_t K, uint32_t N>
class KernelMatmul {
public:
    __aicore__ inline KernelMatmul() {}
    __aicore__ inline void Init(__gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ uint8_t* c)
    {
        aGM = (__gm__ half*)a;
        bGM = (__gm__ half*)b;
        cGM = (__gm__ half*)c;
    }

    __aicore__ inline void Process()
    {
        __cbuf__ half a1Local[M * K];
        __ca__ half a2Local[M * K];
        __cbuf__ half b1Local[K * N];
        __cb__ half b2Local[K * N];
        __cc__ float cLocal[M * N];

        CopyInA(a1Local);
        CopyInB(b1Local);

        asc_sync();

        DataLoadA(a1Local, a2Local);
        DataLoadB(b1Local, b2Local);

        asc_sync();

        Compute(cLocal, a2Local, b2Local);

        asc_sync();
        CopyOut(cLocal);
    }

private:
    // Move-in function. Complete the CopyIn task of moving cube A from GM to L1 Buffer.
    __aicore__ inline void CopyInA(__cbuf__ half* a1Local)
    {
        asc_set_gm2l1_nz_para(1, 1, M, 0);
        asc_copy_gm2l1_nd2nz(a1Local, aGM, K * sizeof(half),
            asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
    }
    // Move-in function. Complete the CopyIn task of moving cube B from GM to L1 Buffer.
    __aicore__ inline void CopyInB(__cbuf__ half* b1Local)
    {
        asc_set_gm2l1_nz_para(1, 1, K, 0);
        asc_copy_gm2l1_nd2nz(b1Local, bGM, N * sizeof(half),
            asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, K, N, 0, false);
    }
    // Move-in function. Complete the Split task of moving cube A from L1 Buffer to L0A Buffer.
    __aicore__ inline void DataLoadA(__cbuf__ half* a1Local, __ca__ half* a2Local)
    {
        asc_copy_l12l0a(a2Local, a1Local, 0, 0, M / 16, K / 16, M / 16, M / 16);
    }
    // Move-in function. Complete the Split task of moving cube B from L1 Buffer to L0B Buffer.
    __aicore__ inline void DataLoadB(__cbuf__ half* b1Local, __cb__ half* b2Local)
    {
        asc_copy_l12l0b_transpose(b2Local, b1Local, 0, 0, K / 16, N / 16, K / 16, N / 16);
    }
    // Computation function. Complete the computation task on L0.
    __aicore__ inline void Compute(__cc__ float* cLocal, __ca__ half* a2Local, __cb__ half* b2Local)
    {
        asc_mmad(cLocal, a2Local, b2Local, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
    }
    // Move-out function. Complete the CopyOut task of moving cube C from L0C Buffer to GM.
    __aicore__ inline void CopyOut(__cc__ float* cLocal)
    {
        asc_set_l0c_copy_nz_para(1, 0, 0);
        asc_copy_l0c2gm(cGM, cLocal, N, M, N, M,
            asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, asc_unit_flag_mode::DISABLE,
            QuantMode_t::F322F16, asc_relu_pre_mode::NONE, false, true, false, false);
    }

private:
    // Private member variables
    __gm__ half *aGM, *bGM, *cGM;
};
```

> [!NOTE] Note
> The operations of the four stages CopyIn, Split, Compute, and CopyOut are executed on different hardware pipelines. To ensure correct data dependencies—that is, the data read by each stage must have been written by the previous stage—a synchronization barrier must be set between stages. The global pipeline synchronization [asc_sync](../../../api/SIMD-API/c_api/sync/intra_core_sync/asc_sync.md) is used here.

This example uses the APIs of NPU architecture version 3510 and includes the header file `"c_api/asc_simd.h"`. In the actual source file, KernelMatmul must be defined before the kernel function entry and instantiated with M=K=N=32. All four stages retain explicit data paths: GM->L1 Buffer, L1 Buffer->L0A Buffer/L0B Buffer, cube multiplication computation, and L0C Buffer->GM. L0A Buffer uses NZ, L0B Buffer uses ZN, and the external input/output remains in half and ND format. The move-out uses F322F16 to complete the float-to-half conversion.
