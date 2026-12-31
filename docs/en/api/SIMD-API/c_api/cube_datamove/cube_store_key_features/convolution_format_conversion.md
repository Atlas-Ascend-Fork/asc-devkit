# Convolution Format Conversion

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:55:49.156Z pushedAt=2026-12-29T08:12:46.108Z nl=2 -->

In convolution operations, the data stored in the L0C Buffer is in NC1HWC0 format. Through the [Nz2ND](NZ2ND.md) capability, the Fixpipe instruction supports converting the data in the L0C Buffer to NHWC format output. The conversion diagram is as follows:

**Figure 1** NC1HWC0 to NHWC format conversion

![](../../../../figures/Fixpipe_NC1HWC0_NHWC.png)

<!-- npu="950" id1 -->
In particular, for Ascend 950PR&950DT products, the Fixpipe instruction also supports converting the data in the L0C Buffer to NCHW format output through the [Nz2DN](NZ2DN.md) capability. The conversion diagram is as follows:

**Figure 2** NC1HWC0 to NCHW format conversion

![](../../../../figures/Fixpipe_NC1HWC0_NCHW.png)
<!-- end id1 -->

For the relationship between the im2col input of convolution, matrix computation, and result output, see the convolution scenario in [Matrix Computation Process](../../cube_compute/overview.md#conv2d-forward-propagation-flow). The C API result output entry is [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm.md). After selecting the current architecture version, set the format conversion parameters according to the target layout.
