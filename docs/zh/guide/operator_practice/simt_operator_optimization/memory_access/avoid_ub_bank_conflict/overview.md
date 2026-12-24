# 概述

为了提高数据访问的效率和吞吐量，Unified Buffer（UB）采用了大小相等的内存模块（bank）结构设计。当多条访存指令同时访问UB时，由于硬件资源的限制，这些指令不能同时执行，需要排队等待资源，从而形成bank冲突。SIMT编程模式下，一个Warp内的多个线程执行同一条UB访问指令，bank冲突进一步细化到subbank粒度：若同一个Warp内多个线程访问同一个bank group的相同编号subbank，硬件需要排队处理，从而形成subbank冲突并增加访问延迟。对于使用UB中转做转置、重排等操作的算子，即使GM读写已经连续，仍需要分析UB访问模式，避免UB内部访问成为新的性能瓶颈。

<!-- npu="950" id1 -->
- 针对[NPU架构版本3510](../../../../programming_guide/language_extension/simt_builtin_keywords.md#npu-arch)

    ![](../../../../figures/3510_bank_structure.svg)

    UB总大小为256KB，包含8个bank group，每个bank group包含2个bank。每个bank大小为16KB，由512行组成，每行长度为32B。SIMT编程模式下，每个bank进一步划分为4个subbank，每个subbank宽度为8B。
<!-- end id1 -->

<!-- npu="960" id2 -->
- 针对[NPU架构版本9201](../../../../programming_guide/language_extension/simt_builtin_keywords.md#npu-arch)

    ![](../../../../figures/9201_bank_structure.svg)

    UB总大小为384KB，包含8个bank group，每个bank group包含4个bank。每个bank大小为12KB，由384行组成，每行长度为32B。SIMT编程模式下，每个bank进一步划分为2个subbank，每个subbank宽度为16B。
<!-- end id2 -->

由于同一个Warp内的线程执行同一条访存指令，读操作和写操作不会同时出现，因此SIMT编程模式下主要关注以下两类subbank冲突：

- **写写冲突**：多个写操作同时访问同一个bank group的相同编号subbank。
- **读读冲突**：多个读操作同时访问同一个bank group的相同编号subbank。

subbank冲突的场景与UB的规格密切相关，规格的变化通常会导致冲突场景的变化：两个架构版本中每个bank的subbank划分与地址交织规则均不同，判断是否冲突时需要结合对应架构版本的地址编码规则进行分析。

下文介绍不同硬件架构下如何避免Bank冲突。

<!-- npu="950" id3 -->
- [避免Bank冲突（NPU架构版本3510）](./avoid_bank_conflict_npu_arch_3510.md)
<!-- end id3 -->
<!-- npu="960" id4 -->
- [避免Bank冲突（NPU架构版本9201）](./avoid_bank_conflict_npu_arch_9201.md)
<!-- end id4 -->
