# Transferring Larger Data Blocks in One Batch If Possible<a name="ZH-CN_TOPIC_0000001893771813"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:16:42.044Z pushedAt=2026-12-29T02:20:27.166Z nl=2 -->

[Priority] High

[Description] When transferring data blocks of different sizes, the bandwidth utilization (effective bandwidth/theoretical bandwidth) differs. Based on actual test experience, when the data length of a single transfer reaches 16 KB or above, optimal bandwidth performance can usually be achieved. Therefore, for a single transfer, data blocks as large as possible should be transferred. The following figures show the actual variation in bandwidth under different single transfer data volumes measured on a certain AI processor.

>[!NOTE] Note 
>The test data is related to the processor model, and slight fluctuation may occur during actual testing. The specific bandwidth values may not be strictly consistent with the test data below.

**Figure 1**  UB-\>GM actual bandwidth occupancy variation under different single transfer data volumes in different directions<a name="fig925755124312"></a><br>
![](../../../figures/ub_gm_bw.png "Actual bandwidth occupancy variation under different single transfer data volumes in the UB->GM direction")

**Figure 2**  GM-\>UB actual bandwidth occupancy variation under different single transfer data volumes in different directions<a name="fig859712315453"></a>  
![](../../../figures/gm_ub_bw.png "Actual bandwidth occupancy variation under different single transfer data volumes in the GM->UB direction")
