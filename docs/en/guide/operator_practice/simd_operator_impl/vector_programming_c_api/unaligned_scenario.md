# Unaligned Scenarios

<!-- md-trans-meta sourceCommit=3b78762bab82ce009434e52e4196ad27dc29b8fe translatedAt=2026-12-28T12:11:58.772Z pushedAt=2026-12-29T02:20:27.157Z nl=2 -->

This section describes more ways to handle data that is not 32-byte aligned, including data copy-in, compute, and copy-out. When developing operators, you can flexibly handle unaligned scenarios by referring to the following solution descriptions and operator samples.

## Alignment Requirements for Data Movement and Vector Computation

> [!NOTE] Note
> When performing data movement and vector computation, the following alignment requirements apply to the moved data length and the start address of the operands:
>
> - This section uses the NPU architecture version 3510 API. The length moved between GM and UB must meet the byte alignment requirement of the data type, and does not need to be a multiple of 32 bytes. The UB start address must meet the constraints of the specific API. For unaligned move in that is not 32-byte aligned, UB must reserve space after padding up to 32 bytes.
> - Generally, during vector computation, the start address of the operands must be 32-byte aligned. For the specific alignment requirements, see the corresponding API reference.

In the following description, Global refers to data in Global Memory, and Local refers to data in Local Memory. In the C API, they are accessed through GM pointers and UB pointers, respectively.

The following are some examples of unaligned movement and compute.

- **Unaligned copy-in**

    When 11 half values need to be copied from Global to Local, if the move length is actively padded to 32 bytes, asc_copy_gm2ub can be used to copy 16 half (32B) data elements to Local, Local\[11\]\~Local\[15\] filled with dummy data.

    **Figure 1**  Unaligned move in    

    ![Unaligned move in](../../../figures/unaligned_in_c_api.svg)

- **Unaligned copy-out**

    When 11 half values need to be copied from Local to Global, if the move length is actively padded to 32 bytes, asc_copy_ub2gm can be used to copy 16 half (32B) data elements to Global, Global\[11\]\~Global\[15\] filled with dummy data.

    **Figure 2**  Unaligned move out    

    ![Unaligned move out](../../../figures/unaligned_out_c_api.svg)

- **Error example of a vector compute start address that is not 32-byte aligned**

    During vector computation, ensure that the start address is 32-byte aligned. In the following example, the computation starts from Local1\[7\], that is, the 8th element of the UB array. The start address is not 32-byte aligned, so this is an incorrect example.

    **Figure 3**  Incorrect example of a vector computation start address that is not 32-byte aligned    

    ![Incorrect example of a vector computation start address that is not 32-byte aligned](../../../figures/vec_addr_err_c_api.svg)

## Unaligned Handling Solutions

The [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) and [asc_copy_ub2gm_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) APIs provide unaligned move functionality. If the operator is developed on a product that supports these APIs (see the product support status), these APIs can be used directly to solve the move problem in unaligned scenarios.

For scenarios that use the aligned movement API, refer to the following movement solutions.

First, use the asc_copy_gm2ub and asc_copy_ub2gm aligned data movement APIs to perform data movement. If the copy-in length of each row is actively padded up to 32 bytes, in the case of a non-32-byte-aligned data length, the Tensor data is moved from Global to Local row by row, and each row in Local contains redundant random data. When the move length is padded to 32 bytes, both the GM and UB buffers must cover the actual access scope after padding.

After the data is moved in, the redundant data can be handled in the following ways during vector compute:

- **Redundant data participates in compute**. This is generally used in elewise compute scenarios. Even if the redundant data participates in compute, it does not affect the final result, as shown in the following figure:

    **Figure 4**  Redundant data participating in computation    

    ![Redundant data participating in computation](../../../figures/redundant_calc_c_api.svg)

- **Mask out the redundant data using the mask parameter**. This is generally used in scenarios such as axis reduction computation. As shown in the following figure, minimum reduction is performed only on the first four half data elements. The redundant data can be masked out by setting the mask parameter:

    **Figure 5**  Mask out dirty data using mask    

    ![Mask out dirty data using mask](../../../figures/mask_dirty_c_api.svg)

    The example snippet is as follows:

    ```cpp
    __simd_vf__ inline void MaskMinVF(__ubuf__ half* output, __ubuf__ half* input)
    {
        vector_half value, result;
        uint32_t count = 4;
        auto mask = asc_update_mask_b16(count); // Only the first 4 elements participate in the operation
        asc_loadalign(value, input);
        asc_reduce_min(result, value, mask);
        count = 1;
        asc_storealign(output, result, asc_update_mask_b16(count));
    }
    // Call in the kernel function:
    asc_vf_call<MaskMinVF>(output, input);
    ```

- **Clear row by row using asc_duplicate_scalar**. Before computation, for each row of data, call the C API [asc_duplicate_scalar](../../../../api/SIMD-API/c_api/reg_compute/reg_broadcast/asc_duplicate_scalar.md) to fill 0 into the redundant data positions. Use unaligned store to specify that only the last 5 element positions are valid, and fill the redundant data with 0, as shown in the following figure:

    **Figure 6**  Clear row by row using asc_duplicate_scalar    

    ![Clear row by row using asc_duplicate_scalar](../../../figures/dup_clear_c_api.svg)

    The example snippet is as follows:

    ```cpp
    __simd_vf__ inline void ClearRowsVF(__ubuf__ half* input)
    {
        auto zero = asc_duplicate_scalar(static_cast<half>(0));
        for (uint32_t row = 0; row < 16; ++row) {
            vector_store_unalign writer;
            asc_storeunalign(input + row * 16 + 11, writer, zero, 5);
            asc_storeunalign_post(input + row * 16 + 11, writer, 5);
            asc_mem_bar(VST_VST); // Wait for the store of this row to complete, and keep the execution order of row-by-row clearing
        }
    }
    asc_vf_call<ClearRowsVF>(input);
    ```

- **Clear all at once using asc_duplicate_scalar**. Before computation, for multiple rows of data, register load, asc_duplicate_scalar, and unaligned store can be combined in a single VF call to clear the redundant data of multiple rows in batches, keeping 6 valid half per row and filling the remaining 10 positions with 0.

    **Figure 7**  Clear all at once using asc_duplicate_scalar    

    ![Clear all at once using asc_duplicate_scalar](../../../figures/pad_clear_c_api.svg)

    The example snippet is as follows:

    ```cpp
    __simd_vf__ inline void ClearPaddingVF(__ubuf__ half* output, __ubuf__ half* input)
    {
        vector_store_unalign writer;
        auto zero = asc_duplicate_scalar(static_cast<half>(0));
        for (uint32_t row = 0; row < 16; ++row) {
            vector_half value;
            asc_loadalign(value, input + row * 16);
            asc_storeunalign(output + row * 16, writer, value, 6);
            asc_storeunalign(output + row * 16 + 6, writer, zero, 10);
        }
        asc_storeunalign_post(output, writer, 256);
    }
    asc_vf_call<ClearPaddingVF>(outputLocal, inputLocal);
    ```

Finally, use the asc_copy_ub2gm aligned data movement API to move data out. If the move-out length is actively padded to 32 bytes and the UB start address requirement is met, the redundant data can be removed or moved out together with the redundant data during move out. There are the following methods:

- **Use register load and unaligned store to remove redundant data and then move out**. When the total length of valid data to be moved out is 32-byte aligned, [asc_storeunalign](../../../../api/SIMD-API/c_api/reg_compute/store/asc_storeunalign.md) can be used to extract the first 6 half of each row to remove the redundant data and move out completely. As shown in the following figure:

    **Figure 8**  Use register load and unaligned store to remove redundant data and then move out    

    ![Use register load and unaligned store to remove redundant data and then move out](../../../figures/unpad_copy_c_api.svg)

    The example snippet is as follows:

    ```cpp
    __simd_vf__ inline void CompactRowsVF(__ubuf__ half* output, __ubuf__ half* input)
    {
        vector_store_unalign writer;
        for (uint32_t row = 0; row < 16; ++row) {
            vector_half value;
            asc_loadalign(value, input + row * 16);
            asc_storeunalign(output + row * 6, writer, value, 6);
        }
        asc_storeunalign_post(output, writer, 96);
    }
    // Each row has 16 half values, only the first 6 are valid; 16 rows total 96 valid half values.
    asc_vf_call<CompactRowsVF>(outputLocal, inputLocal);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm(dstGlobal, outputLocal, 96 * sizeof(half));
    ```

- **Use register load and unaligned store to collect valid data and then move out**. When the total length of valid data to be moved out is greater than or equal to 32 bytes, [asc_storeunalign](../../../../api/SIMD-API/c_api/reg_compute/store/asc_storeunalign.md) can be used to re-collect the valid data, ensuring that the start address and data length of the moved-out valid data are 32-byte aligned. As shown in the following figure:

    **Figure 9**  Use register load and unaligned store to collect valid data and then move out.    

    ![Use register load and unaligned store to collect valid data and then move out](../../../figures/gather_mask_c_api.svg)
    
    The example snippet is as follows:

    ```cpp
    __simd_vf__ inline void CollectRangeVF(__ubuf__ half* tail, __ubuf__ half* input)
    {
        vector_load_unalign reader;
        vector_store_unalign writer;
        vector_half value;
        asc_loadunalign_pre(reader, input + 3);
        asc_loadunalign(value, reader, input + 3); // Load 128 half values at index positions 3 to 130, and store only the first 16 half values subsequently.
        asc_storeunalign(tail, writer, value, 16);
        asc_storeunalign_post(tail, writer, 16);
    }
    asc_vf_call<CollectRangeVF>(tailLocal, outputLocal);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm(dstGlobal, outputLocal, 16 * sizeof(half));
    asc_sync_pipe(PIPE_MTE3);
    asc_copy_ub2gm(dstGlobal + 3, tailLocal, 16 * sizeof(half)); // Overwrite the data at Global index positions 3-18
    ```

The source buffer must cover the actual read scope of the entire register load. The Reg register is 256 bytes long and can hold 128 half values. The source buffer space requirements for each snippet are as follows:

- `MaskMinVF` starts loading 128 half values from index 0, and at least 128 half values must be reserved.
- `ClearPaddingVF` and `CompactRowsVF` start loading 128 half values from index 240 in the last round, and at least 368 half values must be reserved.
- `CollectRangeVF` starts loading 128 half values from index 3; considering the 32-byte read boundary, the source buffer must reserve at least 144 half values, and the start address must be 32-byte aligned.

For general requirements, see [Overview](overview.md#c_api_usage).
