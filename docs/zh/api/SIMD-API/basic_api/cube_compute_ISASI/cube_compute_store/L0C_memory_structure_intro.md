---
type: API
title: L0C Buffer内存结构介绍
description: 为提升数据访问效率和吞吐量，L0C Buffer采用了等容量的内存模块（Bank）结构设计。内存空间被划分为多个Bank，并以Bank为单位进一步分组形成多个Bank
  Group（BG）；每个Bank Group包含若干Bank，每个Bank都是一个可独立操作的存储单元子模块。
tags:
- task.lookup
- topic.programming_model.execution_unit.cube
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_store/L0C_memory_structure_intro.md
  role: primary
created_at: '2026-09-03T08:52:46Z'
updated_at: '2026-10-20T07:46:54Z'
platforms: []
---

# L0C Buffer内存结构介绍<a id="ZH-CN_TOPIC_0000002538071268"></a>

为提升数据访问效率和吞吐量，L0C Buffer采用了等容量的内存模块（Bank）结构设计。内存空间被划分为多个Bank，并以Bank为单位进一步分组形成多个Bank Group（BG）；每个Bank Group包含若干Bank，每个Bank都是一个可独立操作的存储单元子模块。

<!-- npu="A3,910b" id1 -->
以如下产品型号为例：
<!-- npu="A3" id2 -->
Atlas A3系列产品
<!-- end id2 -->
<!-- npu="910b" id3 -->
Atlas A2系列产品
<!-- end id3 -->
L0C Buffer的总容量为128K字节，由16个Bank组成。每个Bank的容量为8K字节，由128行组成，每行的宽度为64字节。这16个Bank被进一步组织为16个Bank Group。每个Bank Group包含1个Bank。

L0C Buffer的内存结构如[图1](#zh-cn_topic_0000002555148561_fig1715315610160)所示，L0C Buffer的地址编码格式及其bit位对应的含义说明如下：

```text
L0C_ADDR[16:0] = { BANK_DEPTH[6:0], BANK[3:0], BANK_WIDTH[5:0] }    // bit位顺序为从高位到低位，共17位
// BANK_DEPTH表示地址在Bank中的行数，占用7位bit位，取值范围为[0, 127]
// BANK表示地址所在Bank的编号，占用4位bit位，取值范围为[0, 15]
// BANK_WIDTH表示地址在Bank一行上的偏移量，占用6位bit位，取值范围为[0, 63]
```

**图1** L0C Buffer内存结构图（[NPU架构版本2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="zh-cn_topic_0000002555148561_fig1715315610160"></a>  

![](../../../../figures/L0C_Memory_Structure.png)
<!-- end id1 -->

<!-- npu="950,960" id4 -->
<!-- npu="960" id5 -->
以Ascend 960DT系列产品为例，L0C Buffer总容量为256K字节，由8个Bank组成。每个Bank的容量为32K字节，由256行组成，每行的宽度为128字节。这8个Bank被进一步组织为8个Bank Group。每个Bank Group包含1个Bank。
<!-- end id5 -->

<!-- npu="950" id6 -->
以Ascend 950PR&950DT系列产品为例，L0C Buffer总容量为256K字节，由8个Bank组成。每个Bank的容量为32K字节，由256行组成，每行的宽度为128字节。这8个Bank被进一步组织为8个Bank Group。每个Bank Group包含1个Bank。
<!-- end id6 -->

L0C Buffer的内存结构如[图2](#fig179810301543)所示，L0C Buffer的地址编码格式及其bit位对应的含义说明如下：

```text
L0C_ADDR[17:0] = { BANK_DEPTH[7:0], BANK[2:0], BANK_WIDTH[6:0] }    // bit位顺序为从高位到低位，共18位
// BANK_DEPTH表示地址在Bank中的行数，占用8位bit位，取值范围为[0, 255]
// BANK表示地址所在Bank的编号，占用3位bit位，取值范围为[0, 7]
// BANK_WIDTH表示地址在Bank一行上的偏移量，占用7位bit位，取值范围为[0, 127]
```

**图2** L0C Buffer内存结构图（[NPU架构版本3510/9201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="fig179810301543"></a>

![](../../../../figures/L0C_Memory_Structure_950.png)
<!-- end id4 -->
