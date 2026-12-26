# 避免Bank冲突（NPU架构版本9201）

【优先级】高

>[!NOTE]说明
>该性能优化建议适用于如下产品型号：
><!-- npu="960" id1 -->
>- Ascend 960DT系列产品
><!-- end id1 -->

SIMT编程模式下，一个Warp内的多个线程可能在同一条UB访问指令中同时访问Unified Buffer（UB），同时访问可能会产生bank冲突，降低UB访问效率。在介绍Bank冲突前，先简单介绍UB的内部结构。Ascend 960DT系列产品的UB总大小为384KB，包含8个bank group，每个bank group包含4个bank；每个bank大小为12KB，由384行组成，每行长度为32B。SIMT编程模式下，每个bank的每行进一步按16B粒度划分为2个subbank。

**图1** bank结构示意图

![](../../../../figures/9201_bank_structure.svg "bank结构示意图")

NPU架构版本9201的UB地址采用低位地址交织的编址方式。地址编码格式为：

```text
UB_ADDR[18:0] = {BANK_DEPTH[8:0], BANK[1:0], BG[2:0], SUBBANK[0:0], SUBBANK_WIDTH[3:0]}
```

其中BANK_DEPTH[8:0]为bank内的行号，取值范围为0～383；BANK[1:0]为bank group内的bank编号，取值范围为0～3；BG[2:0]为bank group编号，取值范围为0～7；SUBBANK[0]为bank内的subbank编号，取值范围为0～1；SUBBANK_WIDTH[3:0]为subbank内的字节偏移，取值范围为0～15。

如下图所示，连续地址按32B粒度映射到32个bank：第1个32B地址段映射到bank group0的bank0，第2个映射到bank group1的bank0，依次类推；第32个映射到bank group7的bank3，第33个映射回bank group0的bank0的下一行。

**图2** bank内存排布示意图

![](../../../../figures/9201_bank_memory_layout.svg "bank内存排布示意图")

## subbank冲突的典型场景

若同一个Warp内多个线程在同一条UB访问指令中访问同一个bank group的相同编号subbank，硬件需要排队处理，从而形成subbank冲突并增加访问延迟；如果这些访问数据属于同一个subbank的同一16B行内，硬件会将这些请求合并处理，不会形成subbank冲突。NPU架构版本9201中，每个bank group单拍最多支持2个subbank访问。subbank冲突主要有以下两类：

- **写写冲突**：多个写操作同时访问同一个bank group的相同编号subbank。
- **读读冲突**：多个读操作同时访问同一个bank group的相同编号subbank。

假设线程1与线程2属于同一个Warp，将两个线程访问的UB地址按上述位域划分后，冲突情况分析如下：

**表1** 同一Warp内两线程的UB访问冲突示例

| 序号 | 线程1访问的地址 | 线程2访问的地址 | bank group | bank | subbank | 结论 |
|------|---------------|---------------|------------|------|---------|------|
| 示例1 | 0x0000 | 0x0000 | 均为bank group 0 | 均为bank0 | 同为subbank0，起始地址相同 | 两个线程访问同一subbank的同一起始地址，硬件合并为一次访问，无冲突。 |
| 示例2 | 0x0000 | 0x0008 | 均为bank group 0 | 均为bank0 | 同为subbank0，同一16B行内不同偏移 | 两个线程访问同一subbank同一16B行内的不同偏移，硬件合并为一次访问，无冲突。 |
| 示例3 | 0x0000 | 0x0010 | 均为bank group 0 | 均为bank0 | subbank0与subbank1 | 两个线程访问同一bank的不同subbank，无冲突。 |
| 示例4 | 0x0000 | 0x0020 | bank group 0与bank group 1 | 均为bank0 | - | 两个线程访问不同bank group，无冲突。 |
| 示例5 | 0x0000 | 0x0100 | 均为bank group 0 | bank0与bank1 | 同为subbank0 | 两个线程访问同一bank group内不同bank（bank0与bank1）的相同编号subbank，存在冲突。 |
| 示例6 | 0x0000 | 0x0400 | 均为bank group 0 | 均为bank0 | 同为subbank0，行号0与行号1 | 两个线程访问同一subbank的不同行，存在冲突。 |

**注意：subbank冲突的场景与UB的规格密切相关，规格的变化通常会导致冲突场景的变化。**

## 如何避免Bank冲突

避免subbank冲突的方法如下：

- 让Warp内线程的访问两两合并到同一subbank行。

  NPU架构版本9201中，每个bank group单拍最多支持2个subbank访问，全UB共16个subbank访问资源。32线程的Warp要在单拍内无冲突地完成一条UB访问指令，需要线程的访问地址两两落在同一subbank的同一16B行内（包括行内不同偏移），由硬件合并为一次访问。

- 避免集中访问相同编号subbank。

  同一bank group内不同bank的相同编号subbank之间也会冲突。例如Warp内多个线程以512B（`0x0200`）为步长访问UB时，地址的bank编号变化而subbank编号不变，会集中访问同一bank group内多个bank的相同编号subbank。可通过调整访问步长，使线程访问分布到不同bank group或同一bank的不同subbank。

- 通过padding、调整行跨度或重排数据打散subbank分布。

  对于使用UB中转做转置、重排等操作的算子，若同一个Warp沿列方向访问二维UB数组，且行跨度容易让访问集中到相同编号subbank，可通过增加padding、调整行跨度或重新排布数据，将访问分散到不同bank group的不同subbank。矩阵转置场景中通过padding缓解bank冲突的实践可参考[matrix_transpose_practice样例](../../../../../../../examples/03_simt_api/03_best_practices/00_memory_optimizations/matrix_transpose_practice)。

更多的UB Bank冲突场景分析可参考[bank_conflict_9201样例](../../../../../../../examples/03_simt_api/02_features/01_api_features/00_memory_access/bank_conflict_9201)。
