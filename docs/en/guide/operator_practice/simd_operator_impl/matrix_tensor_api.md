# Cube Programming (Tensor API)

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T03:42:13.248Z pushedAt=2026-12-28T11:32:46.797Z nl=2 -->

> [!NOTE] Note
> This section provides programming guidance for matrix multiplication using the Tensor API in decoupled mode.

For [decoupled mode](../../programming_guide/advanced_programming/hardware_implementation/basic_architecture.md#section1574769433), due to differences in hardware architecture, the implementation of matrix multiplication operators using the Tensor API differs:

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
| Main APIs used | [copy (GM to L1)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_gm_to_l1.md): data movement from Global Memory to L1 Buffer + ND-to-NZ format conversion API<br>[copy (L1 to L0A)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0a.md), [copy (L1 to L0B)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0b.md): data movement from L1 Buffer to L0 Buffer + NZ-to-NZ/ZN format conversion APIs<br>[mmad](../../../api/SIMD-API/tensor_api/matrix_compute/mmad_compute/mmad.md): matrix multiplication computation API<br>[copy (L0C to GM)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_store/copy_l0c_to_gm.md): data movement from L0C Buffer to Global Memory + NZ-to-ND format conversion + precision conversion API |

## Kernel Function Definition

Define the kernel function according to the rules described in [Kernel Function](../../programming_guide/programming_model/ai_core_simd_programming/kernel_function.md). The kernel function is named mmad\_custom and has three parameters: a, b, and c, where a and b are input memories and c is the output memory. The function type qualifier \_\_global\_\_ is used to identify it as a kernel function that can be called by <<<\>\>\>. The function type qualifier \_\_cube\_\_ is used to identify that the kernel function is executed on the Cube core of the AI Core on the device side.

In the kernel function, the Init function of the operator class performs memory initialization, and the Process function implements the core logic of the operator. At the beginning, the kernel function calls `asc::te::init_soc_state()` to initialize the hardware state, and at the end, it calls `asc::te::sync_pipe(pipe_t::PIPE_ALL)` to wait for all instructions to complete.

```cpp
template <uint32_t M, uint32_t K, uint32_t N>
__global__ __cube__ void mmad_custom(__gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ uint8_t* c)
{
    asc::te::init_soc_state();
    KernelMatmul<M, K, N> op;
    op.Init(a, b, c);
    op.Process();
    asc::te::sync_pipe(pipe_t::PIPE_ALL);
}
```

> [!NOTE] Note
> The kernel function uses template parameters to pass the cube dimension information, so that the number of loops can be determined at compile time, which facilitates compiler optimization. M, K, and N are the total cube dimensions.

## Operator Class Implementation

In decoupled mode, the implementation of a Matmul cube multiplication operator consists of the following four pipeline stages.

1. CopyIn task (Global Memory --> L1 Buffer)  
    Use the [copy (GM to L1)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_gm_to_l1.md) API to move data from Global Memory to L1 Buffer and convert the ND format to the NZ format.

2. Split task (L1 Buffer --> L0 Buffer)    
    Use the [copy (L1 to L0A)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0a.md) and [copy (L1 to L0B)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0b.md) APIs to move data from L1 Buffer to L0A Buffer/L0B Buffer, and complete the NZ-to-NZ/ZN format conversion at the same time.

3. Compute task (cube multiplication)    
    Use the [mmad](../../../api/SIMD-API/tensor_api/matrix_compute/mmad_compute/mmad.md) API to perform matrix multiplication, and store the result in L0C Buffer.

4. CopyOut task (L0C Buffer--> Global Memory)    
    Use the [copy (L0C to GM)](../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_store/copy_l0c_to_gm.md) API to directly move the result from L0C Buffer to Global Memory, and use the Fixpipe on-the-fly format conversion to convert the NZ format back to the ND format.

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
        using namespace asc::te;
        __cbuf__ half a1Local[M * K], b1Local[K * N];
        __ca__ half a2Local[M * K];
        __cb__ half b2Local[K * N];
        __cc__ float cLocal[M * N];
        auto a1 = make_tensor(make_mem_ptr(a1Local), make_frame_layout<nz_layout_ptn, half>(M, K));
        auto b1 = make_tensor(make_mem_ptr(b1Local), make_frame_layout<nz_layout_ptn, half>(K, N));
        auto a2 = make_tensor(make_mem_ptr(a2Local), make_frame_layout<nz_layout_ptn, half>(M, K));
        auto b2 = make_tensor(make_mem_ptr(b2Local), make_frame_layout<zn_layout_ptn, half>(K, N));
        auto result = make_tensor(make_mem_ptr(cLocal), make_frame_layout<nz_layout_ptn, 16>(M, N));
        CopyInA(a1);
        CopyInB(b1);
        sync_pipe(pipe_t::PIPE_ALL);
        DataLoadA(a1, a2);
        DataLoadB(b1, b2);
        sync_pipe(pipe_t::PIPE_ALL);
        Compute(result, a2, b2);
        sync_pipe(pipe_t::PIPE_ALL);
        CopyOut(result);
    }
private:
    template <typename Tensor>
    __aicore__ inline void CopyInA(Tensor a1)
    {
        using namespace asc::te;
        auto source = make_tensor(make_mem_ptr<location::gm>(aGM), make_frame_layout<nd_layout_ptn>(M, K));
        copy(a1, source);
    }
    template <typename Tensor>
    __aicore__ inline void CopyInB(Tensor b1)
    {
        using namespace asc::te;
        auto source = make_tensor(make_mem_ptr<location::gm>(bGM), make_frame_layout<nd_layout_ptn>(K, N));
        copy(b1, source);
    }
    template <typename L1Tensor, typename L0Tensor>
    __aicore__ inline void DataLoadA(L1Tensor a1, L0Tensor a2)
    {
        asc::te::copy(a2, a1);
    }
    template <typename L1Tensor, typename L0Tensor>
    __aicore__ inline void DataLoadB(L1Tensor b1, L0Tensor b2)
    {
        asc::te::copy(b2, b1);
    }
    template <typename CTensor, typename ATensor, typename BTensor>
    __aicore__ inline void Compute(CTensor c, ATensor a, BTensor b)
    {
        using namespace asc::te;
        auto atom = make_mmad(mmad_operation{}).with(
            asc::te::mmad_params{M, N, K, unit_flag_mode::disable, true});
        asc::te::mmad(atom, c, a, b);
    }
    template <typename Tensor>
    __aicore__ inline void CopyOut(Tensor c)
    {
        using namespace asc::te;
        auto destination = make_tensor(make_mem_ptr<location::gm>(cGM),
            make_frame_layout<nd_layout_ptn>(M, N));
        copy(make_copy(copy_l0c_to_gm{}), destination, c);
    }
    __gm__ half *aGM, *bGM, *cGM;
};
```

> [!NOTE] Note
> The CopyIn, DataLoad, Compute, and CopyOut stages are executed on different hardware pipelines. To ensure correct data dependency, that is, the data read by each stage must have been written by the previous stage, synchronization barriers must be set between stages. The global pipeline synchronization [sync_pipe](../../../api/SIMD-API/tensor_api/sync/sync_pipe.md) is used here.

The example in this section uses the Tensor API of NPU architecture version 3510 to perform data movement, matrix computation, initialization, and synchronization control. Capabilities not covered by the Tensor API (such as querying some system variables) can be used together with the C API. For the API layering and capability scope, see [Tensor API Overview](../../../api/SIMD-API/tensor_api/tensor_api.md).
