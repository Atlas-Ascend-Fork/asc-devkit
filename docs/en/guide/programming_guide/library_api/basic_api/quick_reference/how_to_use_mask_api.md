# How to Use Mask Operation APIs<a name="ZH-CN_TOPIC_0000002305974105"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T13:00:48.290Z pushedAt=2026-12-29T02:20:27.225Z nl=2 -->

Mask is used to control the number of elements involved in vector computation. It supports the following working modes and configuration methods:

**Table 1** Mask working modes<a name="zh-cn_topic_0000002267504584_table414483923116"></a>

| Working Mode | Description |
|--|--|
| Normal mode | Default mode. Supports the Mask capability within a single iteration. Developers need to configure the number of iterations and additionally calculate the tail block.<br>**In Normal mode, Mask is used to control the number of elements involved in the calculation within a single iteration.**<br>Call SetMaskNorm to set Normal mode. |
| Counter mode | Simplified mode. Directly pass in the amount of data to be calculated, and the number of iterations is automatically inferred. Developers do not need to perceive the number of iterations or handle the operation of non-aligned tail blocks. However, it does not support the Mask capability within a single iteration.<br>**In Counter mode, Mask indicates the number of elements involved in the entire vector computation.**<br>Call SetMaskCount to set Counter mode. |

**Table 2** Mask configuration methods<a name="zh-cn_topic_0000002267504584_table642464733119"></a>

| Configuration Method | Description |
|--|--|
| API parameter passing (default) | Directly pass the Mask value through the input parameters of the vector computation API. The template parameter isSetMask (supported only by some APIs) of the vector computation API is used to control whether API parameter passing or external API configuration is used. The default value is true, which indicates API parameter passing. Mask corresponds to the mask/mask[] parameter in the high-dimensional sharding computation API or the calCount parameter in the first n data calculation API of a tensor. |
| External API configuration | Call the SetVectorMask API to set the Mask value, set the template parameter isSetMask of the vector computation API to false, and the Mask parameter in the API input parameters (corresponding to the mask/mask[] parameter in the high-dimensional sharding computation API or the calCount parameter in the first n data calculation API of a tensor) does not take effect. This method applies to the scenario where the Mask parameter is the same and is reused multiple times. There is no need to repeatedly set it inside the vector computation API, which provides a certain performance advantage. |

The mask operation is used as follows:

**Table 3**  Usage of mask operations<a name="zh-cn_topic_0000002267504584_table1957843418427"></a>

| Configuration Method | Working Mode | First n Data Computation API | High-Dimensional Sharding Computation API |
|--|--|--|--|
| API parameter passing | Normal mode | Not involved. | Set the isSetMask template parameter to true, pass in Mask through the API input parameters, and configure the dataBlockStride, repeatStride, and repeatTime parameters based on the usage scenario. |
| API parameter passing | Counter mode | Set the isSetMask template parameter to true and pass in Mask through the API input parameters. | &nbsp;&nbsp;&bull; Set the isSetMask template parameter to true and pass in Mask through the API input parameters.<br>&nbsp;&nbsp;&bull; Configure the dataBlockStride and repeatStride parameters based on the usage scenario. For repeatTime, just pass a fixed value. It is recommended to uniformly set to 1, and this value does not take effect. |
| External API configuration | Normal mode | Not involved. | Call SetVectorMask to set Mask, and then call the high-dimensional sharding computation API.<br>&nbsp;&nbsp;&bull; Set the isSetMask template parameter to false, and set the mask value in the API input parameters to the placeholder MASK_PLACEHOLDER for placeholder purposes, which has no actual meaning.<br>&nbsp;&nbsp;&bull; Configure the repeatTime, dataBlockStride, and repeatStride parameters based on the usage scenario. |
| External API configuration | Counter mode | Call SetVectorMask to set Mask, and then call the first n data calculation API. Set the isSetMask template parameter to false. It is recommended to set the calCount in the API input parameters to 1. | Call SetVectorMask to set Mask, and then call the high-dimensional sharding computation API.<br>&nbsp;&nbsp;&bull; Set the isSetMask template parameter to false. Set the mask value in the API input parameters to MASK_PLACEHOLDER for placeholder purposes, which has no actual meaning.<br>&nbsp;&nbsp;&bull; Configure the dataBlockStride and repeatStride parameters based on the usage scenario. For repeatTime, just pass a fixed value. It is recommended to uniformly set to 1, and this value does not take effect. |

The following shows usage examples of typical scenarios:

- Scenario 1: Normal mode + external API configuration + high-dimensional sharding computation API

    ```cpp
    AscendC::LocalTensor<half> dstLocal;
    AscendC::LocalTensor<half> src0Local;
    AscendC::LocalTensor<half> src1Local;
    
    // 1. Set Normal mode
    AscendC::SetMaskNorm();
    // 2. Set Mask
    AscendC::SetVectorMask<half, AscendC::MaskMode::NORMAL>(0xffffffffffffffff, 0xffffffffffffffff);  // bit-by-bit mode
    // SetVectorMask<half, MaskMode::NORMAL>(128);  // continuous mode
    
    // 3. Call the vector computation API multiple times, set the isSetMask template parameter to false, and set the mask value in the API input parameter to the placeholder MASK_PLACEHOLDER, which is used only as a placeholder and has no actual meaning
    // Configure the repeatTime, dataBlockStride, and repeatStride parameters based on the scenario
    // dstBlkStride, src0BlkStride, src1BlkStride = 1, data is read and written continuously within a single iteration
    // dstRepStride, src0RepStride, src1RepStride = 8, data is read and written continuously between adjacent iterations
    AscendC::Add<half, false>(dstLocal, src0Local, src1Local, AscendC::MASK_PLACEHOLDER, 1, { 1, 1, 1, 8, 8, 8 });
    AscendC::Sub<half, false>(src0Local, dstLocal, src1Local, AscendC::MASK_PLACEHOLDER, 1, { 1, 1, 1, 8, 8, 8 });
    AscendC::Mul<half, false>(src1Local, dstLocal, src0Local, AscendC::MASK_PLACEHOLDER, 1, { 1, 1, 1, 8, 8, 8 });
    // 4. Restore the Mask value to the default value
    AscendC::ResetMask();
    ```

- Scenario 2: Counter mode + external API configuration + high-dimensional sharding computation API

    ```cpp
    AscendC::LocalTensor<half> dstLocal;
    AscendC::LocalTensor<half> src0Local;
    AscendC::LocalTensor<half> src1Local;
    int32_t len = 128;  // Number of elements involved in the computation
    // 1. Set the Counter mode
    AscendC::SetMaskCount();
    // 2. Set the mask
    AscendC::SetVectorMask<half, AscendC::MaskMode::COUNTER>(len);
    // 3. Call the vector computation API multiple times. Set the isSetMask template parameter to false. Set the mask value in the API input parameter to MASK_PLACEHOLDER, which is used as a placeholder and has no actual meaning.
    // Configure the dataBlockStride and repeatStride parameters correctly based on the usage scenario. Pass a fixed value to repeatTime. It is recommended to set it to 1, as this value does not take effect.
    AscendC::Add<half, false>(dstLocal, src0Local, src1Local, AscendC::MASK_PLACEHOLDER, 1, { 1, 1, 1, 8, 8, 8 });
    AscendC::Sub<half, false>(src0Local, dstLocal, src1Local, AscendC::MASK_PLACEHOLDER, 1, { 1, 1, 1, 8, 8, 8 });
    AscendC::Mul<half, false>(src1Local, dstLocal, src0Local, AscendC::MASK_PLACEHOLDER, 1, { 1, 1, 1, 8, 8, 8 });
    // 4. Restore the working mode
    AscendC::SetMaskNorm();
    // 5. Restore the mask value to the default value
    AscendC::ResetMask();
    ```

- Scenario 3: Counter mode + external API configuration + first-n data computation API

    ```cpp
    AscendC::LocalTensor<half> dstLocal;
    AscendC::LocalTensor<half> src0Local;
    half num = 2; 
    // 1. Set the mask
    AscendC::SetVectorMask<half, AscendC::MaskMode::COUNTER>(128); // The number of elements involved in the computation is 128
    // 2. Call the first-n-data computation API. Set the isSetMask template parameter to false. It is recommended to set calCount in the API input parameter to 1.
    AscendC::Adds<half, false>(dstLocal, src0Local, num, 1);
    AscendC::Muls<half, false>(dstLocal, src0Local, num, 1);
    // 3. Restore the working mode.
    AscendC::SetMaskNorm();
    // 4. Restore the Mask value to the default value.
    AscendC::ResetMask();
    ```

> [!NOTE] Note
>
> - The first n data calculation APIs internally set the working mode to Counter mode. Therefore, when the first n data calculation APIs are used in conjunction with Counter mode, there is no need to manually call [SetMaskCount](../../../../../api/SIMD-API/basic_api/memory_vector_compute/mask_operations/SetMaskCount.md) to set Counter mode.
> - In all scenarios where Counter mode is manually used, call [SetMaskNorm](../../../../../api/SIMD-API/basic_api/memory_vector_compute/mask_operations/SetMaskNorm.md) to restore the working mode after use.
> - After calling [SetVectorMask](../../../../../api/SIMD-API/basic_api/memory_vector_compute/mask_operations/SetVectorMask.md) to set the mask, call [ResetMask](../../../../../api/SIMD-API/basic_api/memory_vector_compute/mask_operations/ResetMask.md) to restore the mask value to the default value after use.
> - When the high-dimensional sharding computation APIs are used in conjunction with Counter mode, they add interval-based calculation compared with the first n data calculation APIs, and support the dataBlockStride and repeatStride parameters.
