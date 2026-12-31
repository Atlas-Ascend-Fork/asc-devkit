# Accompanying ReLU

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:37:50.573Z pushedAt=2026-12-28T11:33:30.602Z nl=2 -->

## Feature Description

The accompanying ReLU capability is supported during the move-out process of cube computation. The following accompanying ReLU capabilities are currently supported.

Accompanying activation processes values when results are moved out. The C API entry points are [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm.md) and [asc_copy_l0c2l1](../cube_compute_store/asc_copy_l0c2l1.md).
<!-- npu="950" id2 -->
The Ascend 950PR&950DT products also includes [asc_copy_l0c2ub](../cube_compute_store/asc_copy_l0c2ub.md). The following table uses the [asc_relu_pre_mode](../../defs/enum/asc_relu_pre_mode.md) name of the Ascend 950PR&950DT products.
<!-- end id2 -->

<!-- npu="A3,910b" id3 -->
The `relu_pre` of the Atlas A3 products and the Atlas A2 products uses an integer parameter, which must be configured according to the supported range of the corresponding API of the Atlas A3 products and the Atlas A2 products. The configuration override dedicated to the Ascend 950PR&950DT products cannot be directly applied.
<!-- end id3 -->

<!-- npu="950" id4 -->
The `asc_relu_pre_mode` enumeration and its configuration API in the following table apply to the Ascend 950PR&950DT products.

| `asc_relu_pre_mode` Enumeration Value | Encoding | Function and Configuration |
| --- | --- | --- |
| `NONE` | 0 | Disables activation. |
| `NORMAL` | 1 | Normal ReLU, with the negative half-axis coefficient set to 0. |
| `SCALAR` | 2 | Shares the activation coefficient across the entire cube. Configure it using [asc_set_l0c_copy_relu_alpha](../cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md). |
| `VECTOR` | 3 | Uses an independent activation coefficient for each N channel. Move the coefficients in first, and then configure `relu_pre_addr` using [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md). |
<!-- end id4 -->

For details about the combination with real-time quantization, refer to [Combination of Real-time Quantization and Accompanying ReLU Scenarios](accompanying_quantization_and_relu_scenario_combination.md).

Vector activation parameters must be moved into the activation parameter area of the Fixpipe Buffer through [asc_copy_l12fb](../cube_compute_load/asc_copy_l12fb.md), and then `relu_pre_addr` is configured through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md). The activation area and the quantization area are independent. For the unit and capacity limits of the configured address, refer to the corresponding API.

<!-- npu="950" id1 -->
The move-out API of the Ascend 950PR&950DT products also provides `enable_clip_relu_pre`, whose use must be combined with Normal ReLU and the quantization mode. It cannot be enabled by setting only a single switch while omitting the supporting conditions. For the supported combinations and parameter requirements, refer to the parameter and constraint descriptions in [asc_copy_l0c2gm (Ascend 950PR&950DT products)](../cube_compute_store/asc_copy_l0c2gm_arch_3510.md). For the related Scalar configuration APIs, refer to [asc_set_l0c_copy_relu_alpha](../cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md) and [asc_set_l0c_copy_lrelu_alpha](../cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md).
<!-- end id1 -->

For the complete move-out call of Normal ReLU, refer to scenario 6 in the [asc_copy_l0c2gm example](../../../../../../../examples/02_simd_c_api/03_c_api/03_matrix_compute/asc_copy_l0c2gm/README.md).
