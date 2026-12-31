# UB Bank冲突场景验证与分析(架构9201)

## UB内存结构介绍

![UB Architecture](./figures/9201_ub_layout.drawio.svg)

- 在NPU架构9201中，UB空间大小为384KB；
- 共有32个 **bank**，组成8个 **bank group**，每个bank group包含4个bank（`bank_id` = 0, 1, 2, 3）；
- 每个bank由384行组成（`BANK_DEPTH = 384`），每行长度为32B（`BANK_WIDTH = 32B`），即每个bank大小为12KB；
- 每个bank group最多支持两读或者两写或者一读一写。
- bank_id相同代表是同一个bank；bank_group_id相同代表是同一个bank group。

特别的，每个bank（32B宽）分为2个subbank，各16B宽 × 384行深度，**subbank内存结构只有在使用离散与聚合API时需要关注**。

![UB SubBank Layout](./figures/9201_subbank.drawio.svg)

## UB地址编码规则

NPU架构9201的UB 19位地址采用**低位交织**编码规则：

`UB_ADDR[18:0] = { DEPTH[8:0], BANK[1:0], BG[2:0], SUBBANK[0:0], SUBBANK_WIDTH[3:0] }`

| 位域 | DEPTH[8:0] | BANK[1:0] | BG[2:0] | SUBBANK[0:0] | SUBBANK_WIDTH[3:0] |
| --- | --- | --- | --- | --- | --- |
| 位数 | 9 bits | 2 bits | 3 bits | 1 bit | 4 bits |
| 含义 | row_id（bank内行号） | bank_id（bank group内bank编号） | bank_group_id | subbank_id（subbank编号） | offset（subbank行内偏移） |

![UB Address](./figures/9201_ub_addr.drawio.svg)

**解码示例**：地址 `0x4100`

将地址转为19位二进制，按位域划分：`0000 0100 0001 0000 0000`

| 位域 | 二进制值 | 十进制 | 含义 |
| --- | --- | --- | --- |
| DEPTH[8:0] | `000010000` | 16 | row_id = 16 |
| BANK[1:0] | `01` | 1 | bank_id = 1 |
| BG[2:0] | `000` | 0 | bank_group_id = 0 |
| SUBBANK[0:0] | `0` | 0 | subbank_id = 0 |
| SUBBANK_WIDTH[3:0] | `0000` | 0 | offset = 0 |

## bank冲突类型

根据内存结构，bank冲突主要分为以下三种类型：

- **读写冲突**：读操作和写操作同时尝试访问同一个bank，或者两个读操作和一个写操作同时尝试访问同一个bank group。
- **写写冲突**：两个写操作同时尝试访问同一个bank，或者两个以上写操作同时尝试访问同一个bank group。
- **读读冲突**：两个读操作同时尝试访问同一个bank，或者两个以上读操作同时尝试访问同一个bank group。

**特别的，对于使用离散与聚合API时，需要注意subbank冲突规则**：

- 离散数据属于同subbank的同起始地址，无冲突（硬件合并为一次读）。

- 离散数据属于同bank的不同subbank，无冲突，例如下图的data1和data2不发生冲突。

    ```text
    bank0：
    ┌─────────────────────────┬───────────────────────┐
    │ sub0                    │ sub1                  │
    │ data1                   │ data2                 │
    └─────────────────────────┴───────────────────────┘
    ```

- 离散数据属于同subbank的同depth地址，无冲突，例如下图的data1和data2不发生冲突。

    ```text
    bank0：
    ┌─────────────────────────┬───────────────────────┐
    │ sub0                    │ sub1                  │
    │ data1      data2        │                       │
    └─────────────────────────┴───────────────────────┘
    ```

- 离散数据属于同subbank的不同depth地址，发生冲突。例如下图的data1和data2会发生冲突。

    ```text
    bank0：
    ┌─────────────────────────┬───────────────────────┐
    │ sub0                    │ sub1                  │
    │ data1                   │                       │
    │ data2                   │                       │
    └─────────────────────────┴───────────────────────┘
    ```

- 离散数据属于同一bank group的同编号subbank（不同bank），发生冲突。例如下图的data1和data2会发生冲突。

    ```text
    bank0：
    ┌─────────────────────────┬───────────────────────┐
    │ sub0                    │ sub1                  │
    │ data1                   │                       │
    └─────────────────────────┴───────────────────────┘
   bank1：
    ┌─────────────────────────┬───────────────────────┐
    │ sub0                    │ sub1                  │
    │ data2                   │                       │
    └─────────────────────────┴───────────────────────┘
    ```

## 测试场景概览

本文围绕连续对齐搬入/搬出、离散与聚合、非连续对齐搬入/搬出三类API的bank冲突场景展开验证分析。所有场景的输入数据类型为 `float`（离散与聚合场景的index为 `uint32_t`），VF重复执行1000次以放大性能差异。

> **性能说明**：下表"打点性能"为VF连续执行1000次的总cycles数（使用`GetSystemCycle`打点），数值越低性能越好。"LDU冲突率"和"STU冲突率"来自 `msprof --aic-metrics=Default` 采集的 `ResourceConflictRatio` 指标，分别表示向量单元的load单元冲突比例和store单元冲突比例（单位：%）。

### 连续对齐搬入/搬出的bank冲突场景（Case 1-8）

| case | 计算公式 | 场景描述 | bank冲突情况 | src0首地址 | src1首地址 | dst首地址 | 单次VF计算数据量(B) | 打点性能(cycles) | LDU冲突率(%) | STU冲突率(%) | 备注 |
| --- | --- | --- | --- | --- | --- | --- | --- | ---  | --- | --- | --- |
| 1 | dst = src0 + src1 | src0/src1同Bank(BANK0)，dst不同Bank(BANK1) | 读读Bank冲突 | 0x0000 | 0x5000 | 0xA100 | 16384 | | | | LDU冲突显著 |
| 2 | dst = src0 + src1 | src0/dst同Bank(BANK0)，src1不同Bank(BANK1) | 读写Bank冲突 | 0x0000 | 0x5100 | 0xA000 | 16384 |  | | | STU冲突率高 |
| 3 | dst = src0 + src1 | src0与dst地址重叠(BANK0)，src1不同Bank | 读写Bank冲突 | 0x0000 | 0x5100 | 0x0000 | 16384 |  | | | 对比case2，地址重叠未改善STU冲突 |
| 4 | dst = src0 + src1 | src1/dst同Bank(BANK1)，src0不同Bank(BANK0) | 读写Bank冲突 | 0x0000 | 0x5100 | 0xA100 | 16384 |  | | | STU冲突率高 |
| 5 | dst = src0 + src1 | src0/src1/dst全同Bank(BANK0)，无循环展开 | 读读+读写Bank冲突 | 0x0000 | 0x5000 | 0xA000 | 16384 |  | | | STU冲突显著 |
| 6 | dst = src0 + src1 | src0/src1/dst全同Bank(BANK0)，**循环展开** | 读读+读写Bank冲突 | 0x0000 | 0x5000 | 0xA000 | 16384 |  | | | 对比case5，性能提升 |
| 7 | dst = src0 + src1 | 地址同Case5，kernel增加大量计算，变为计算bound | 读读+读写Bank冲突 | 0x0000 | 0x5000 | 0xA000 | 16384 |  | | | 计算bound下冲突消失 |
| 8 | dst = src0 + src1 | src0/src1/dst分别在不同Bank(BANK0/BANK1/BANK2) | **无Bank冲突** | 0x0000 | 0x5100 | 0xA200 | 16384 |  | | | 两读一写超出BG访问上限冲突 |

### 离散与聚合场景（Case 9-10）

**注：subbank冲突属于更低层级的存储冲突，不被LDU/STU冲突率指标捕获**

| case | 计算公式 | 场景描述 | subbank冲突情况 | index地址 | data地址 | index模式 | 单次VF计算数据量(B) | 打点性能(cycles) | LDU冲突率(%) | STU冲突率(%) | 备注 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 9 | Gather + Add + Scatter | Gather数据索引[0..255]连续 | 跨bank分散，无冲突 | 0x0000 | 0x0400 | 索引[0..255]连续 | 1024 |  | NA | NA |  数据分散到不同bank group的不同sub bank中，冲突率低 |
| 10 | Gather + Add + Scatter | Gather数据索引0、128交替重复 | 同subbank ID冲突 | 0x0000 | 0x0400 | 索引0、128交替 | 1024 |  | NA | NA |  同BG同subbank ID不同Bank |

### 非连续搬运跨步对比（Case 11-14）

| case | 计算公式 | 场景描述 | src0首地址 | dst首地址 | 搬运方式 | 单次VF计算数据量(B) | 打点性能(cycles) | LDU冲突率(%) | STU冲突率(%) | 备注 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 11 | dst = src0 | 512元素按行计算，repeat内8个DataBlock连续排布 | 0x0000 | 0x4100 | DataBlock连续搬运 | 2048 |  | | | 无Bank冲突 |
| 12 | dst = src0 | 512元素按列计算，repeat内8个DataBlock间间隔256B | 0x0000 | 0x4100 | DataBlock非连续搬运 | 2048 |  | | | STU冲突率极高，性能劣化明显 |
| 13 | dst = src0 | 同一repeat内8个DataBlock均从同一起始地址读取 | 0x0000 | 0x4100 | DataBlock重复读取 | 2048 |  | | |  同地址合并，无额外开销 |
| 14 | dst = src0 | 8轮迭代，每次迭代数据从同一起始地址读取 | 0x0000 | 0x4100 | repeat重复读取 | 2048 |  | | |  同地址合并，无额外开销 |

**各case的详细分析见下文对应章节。**

## Case 1：二读一写，src0/src1同Bank

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| src1 | `0x5000` | `000010100 00 000 0 0000` | 0 | 0 |
| dst | `0xA100` | `000101000 01 000 0 0000` | 1 | 0 |

### UB读写示意

![case1](./figures/case1.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- src0和src1起始地址同落在BANK0（不同DEPTH），存在**读读Bank冲突**。dst落在BANK1，与src0/src1不同Bank，无读写Bank冲突。
- 性能好于Case2/Case3，当同一repeat的读指令冲突后，由于读读之间无数据依赖，可以同时执行其它repeat不冲突的读指令，缓解读读冲突。

## Case 2：二读一写，src0/dst同Bank，src1不同Bank

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| src1 | `0x5100` | `000010100 01 000 0 0000` | 1 | 0 |
| dst | `0xA000` | `000101000 00 000 0 0000` | 0 | 0 |

### UB读写示意

![case2](./figures/case2.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- src0/dst同落在BANK0，src1落在BANK1，src0和dst发生读写冲突。

## Case 3：二读一写，src0与dst地址重叠

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| src1 | `0x5100` | `000010100 01 000 0 0000` | 1 | 0 |
| dst | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |

### UB读写示意

![case3](./figures/case3.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- src0与dst同落在BANK0，起始地址完全相同，src1落在BANK1，src0与dst发生读写冲突。

## Case 4：二读一写，src1/dst同Bank，src0不同Bank

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| src1 | `0x5100` | `000010100 01 000 0 0000` | 1 | 0 |
| dst | `0xA100` | `000101000 01 000 0 0000` | 1 | 0 |

### UB读写示意

![case4](./figures/case4.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- src1/dst同落在BANK1，src0在BANK0，性能与Case2接近，冲突模式不变。

## Case 5：二读一写，src0/src1/dst全同Bank，无循环展开

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| src1 | `0x5000` | `000010100 00 000 0 0000` | 0 | 0 |
| dst | `0xA000` | `000101000 00 000 0 0000` | 0 | 0 |

### UB读写示意

![case5](./figures/case5_6_7.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 三个操作数全落在BANK0。既存在src0/src1之间的**读读Bank冲突**，又存在src0/dst和src1/dst之间的**读写Bank冲突**。

## Case 6：二读一写，全同Bank，循环展开

### 地址解码

与Case 5一致。

### UB读写示意

与Case 5一致。

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 地址配置与 Case 6 完全相同，采用 2 路循环展开，前半段与后半段交替发射指令，使指令双发概率提高，指令并行释放了一部分存储流水的竞争压力。

## Case 7：二读一写，全同Bank，计算bound

### 地址解码

与Case 5一致。

### UB读写示意

与Case 5一致。

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 地址配置与Case 5完全相同，区别在于kernel内部额外增加了1000次`Adds`计算循环，使kernel由访存bound变为计算bound。
- 计算bound场景下，存储指令等待时间被大量计算指令稀释，Bank冲突几乎不可见。

## Case 8：二读一写，三操作数分别在不同Bank

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| src1 | `0x5100` | `000010100 01 000 0 0000` | 1 | 0 |
| dst | `0xA200` | `000101000 10 000 0 0000` | 2 | 0 |

### UB读写示意

![case8](./figures/case8.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- src0在BANK0，src1在BANK1，dst在BANK2，三个操作数分别落在不同的Bank。不存在同bank的访问冲突。但由于每个BankGroup存在两读/两写/一读一写的访问限制，此两读一写场景会出现超出访问上线的Bank冲突。

## Case 9：离散与聚合，Gather数据索引连续，跨bank分散

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| index (src0) | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| data (src1) | `0x0400` | `000000001 00 000 0 0000` | 0 | 0 |
| dst | `0x0400` | `000000001 00 000 0 0000` | 0 | 0 |

### UB读写示意

![case9](./figures/case9.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 索引取值[0..255]连续递增（共256个unique值），256个元素分散到不同BG/Bank/subbank的不同depth行，各元素跨bank分散，Gather读取和Scatter写入均无明显的subbank冲突。
- LDU/STU冲突率指标在此场景下失效，需通过打点性能差异对比诊断。

## Case 10：离散与聚合，Gather数据索引交替重复，同subbank ID冲突

### 地址解码

与Case 9一致。

### UB读写示意

![case10](./figures/case10.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 地址配置与Case 9完全相同，区别在于index模式为0、128交替重复。
- index=0 → data地址0x0000 → BG0-BANK0-SUBBANK0
- index=128 → data地址0x0200(512B) → BG0-BANK2-SUBBANK0
- 两者落在**同一BG（BG0）的同一subbank ID（SUBBANK0）**，但不同BANK（BANK0 vs BANK2），根据920R1冲突规则，同BG同subbank ID不同Bank → **subbank冲突**。
- 对比Case 9预期性能劣化，说明subbank同ID冲突对离散与聚合API性能有显著影响。
- 与3510对比：3510中index=0和index=128映射到同bank同subbank不同depth；920R1中映射到同BG不同Bank同subbank ID，冲突类型不同但均导致subbank冲突。

## Case 11：一读一写，按行搬运，DataBlock连续排布，无bank冲突

### 地址解码

| 操作数 | 首地址 | 19位二进制（DEPTH BANK BG SUBBANK WIDTH） | bank_id | bank_group_id |
| --- | --- | --- | --- | --- |
| src0 | `0x0000` | `000000000 00 000 0 0000` | 0 | 0 |
| dst | `0xA100` | `000101000 01 000 0 0000` | 1 | 0 |

### UB读写示意

![case11](./figures/case11.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 每个repeat内8个DataBlock间隔32B连续排布，沿UB地址递增，由于32B恰好是bank group轮转周期（每32B切换一个BG），8个DataBlock自然命中BG 0-7各一次。
- src0和dst分属不同Bank（BANK0 vs BANK1），且一读一写在Bank Group能力范围内（1R1W ≤ 上限），不存在Bank冲突和BG容量冲突。

## Case 12：一读一写，按列搬运，DataBlock非连续排布，Bank冲突

### 地址解码

与Case 11一致。

### UB读写示意

![case12](./figures/case12.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 每个repeat内8个DataBlock间隔8 × 32B = 256B，正好是8个bank group的完整轮转周期。8个DataBlock全部回到**同一个BG（BG0）**，但分布在**4个不同Bank**（BANK0~BANK3，每Bank各2个DataBlock）。
- 同一Bank内2个DataBlock竞争 → **Bank冲突**（2个读/写操作命中同一Bank）。
- 与3510对比：3510仅有2个Bank/BG，stride=8时4个DataBlock/Bank；920R1有4个Bank/BG，stride=8时仅2个DataBlock/Bank，**冲突程度减半**。

## Case 13：一读一写，repeat内同地址重复读取

### 地址解码

与Case 11一致。

### UB读写示意

![case13](./figures/case13.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 设置blockStride=0。同一repeat内8个DataBlock均从同一32B基地址读取，硬件自动检测到同一repeat内的相同地址读取请求，合并为单次UB读取。
- repeat内同地址重复读取无需额外优化，硬件自动合并避免冗余访问，与Case 11一致。

## Case 14：一读一写，repeat间首地址重复读取

### 地址解码

与Case 11一致。

### UB读写示意

![case14](./figures/case14.drawio.svg)

### 性能数据

- 打点性能：
- LDU冲突率：
- STU冲突率：

### 分析结论

- 所有repeat迭代均从同一首地址加载数据，dst按不同offset写入，硬件缓存命中，无额外UB访问开销。
- 与Case 11基准持平。

## 小结

1. DaVinciCoreV920R1上二读一写的BG容量冲突（2R1W > 2R或1R1W上限）不可避免，但通过将三个操作数分别放在不同Bank可**消除Bank冲突**（Case 8），这是920R1四Bank/BG架构相对于3510二Bank/BG架构的核心优势。
2. 使用离散与聚合API时，连续index跨subbank分散可减少冲突；同BG同subbank ID不同Bank的index模式会触发subbank冲突（Case 10）。
3. 循环展开可以优化Bank冲突，使读指令之间无数据依赖时同时执行其它不冲突的读指令。
4. 当读写指令之间存在大量Reg计算指令时，读写指令冲突减少（计算bound场景，Case 7）。
5. 优化建议：
   - 使用连续对齐搬入/搬出接口时，将src0、src1、dst分别放在不同Bank以消除Bank冲突（920R1支持4个Bank/BG）。
   - 使用非连续对齐搬入/搬出接口时，建议DataBlock落在不同的Bank中（stride=1时自然分散到不同BG，避免stride为8的倍数导致同Bank冲突）。
   - 使用离散与聚合接口时，数据分散到不同BG的不同subbank中。

## 目录结构

```text
├── bank_conflict.asc             // 算子host + device代码
├── CMakeLists.txt                // 编译工程
├── config.h                      // 14个Case的地址/数据类型配置
├── data_utils.h                  // 数据读写工具
├── figures/                      // 各Case UB内存分布图
├── README.md                     // 本文档
├── scripts/
│   ├── gen_data.py               // 测试数据生成
│   └── verify_result.py          // 精度验证
└── vf_func.h                     // vf函数实现
```

## 运行方式

### 环境准备

```bash
source /path/to/cann/set_env.sh
```

### 编译与运行

```bash
export SCENARIO_NUM=1          # 有效值: 1-14
mkdir -p build && cd build
cmake .. -DSCENARIO_NUM=${SCENARIO_NUM}
make -j
python3 ../scripts/gen_data.py --case ${SCENARIO_NUM}
./demo                     # 精度验证 + 打点性能（输出cycles计数到stdout）
python3 ../scripts/verify_result.py output/output_z.bin output/golden.bin
```

### CMake选项

| 选项 | 可选值 | 说明 |
|:----:|:------:|:----|
| `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | NPU架构版本 |
| `SCENARIO_NUM` | 1-14 | 切换测试场景 |
| `CMAKE_ASC_RUN_MODE` | `npu` | 上板运行模式 |

### 冲突性能采集

通过 `msopprof` 采集硬件性能计数器，量化bank冲突程度：

```bash
# 编译特定case后，在build目录执行
msopprof --aic-metrics=Default ./demo
```

监控结果保存在 `OPPROF_<timestamp>/` 目录下，关键指标如下：

#### ResourceConflictRatio.csv

| 指标 | 含义 | 说明 |
|------|------|------|
| `aiv_vec_ldu_cflt_ratio` | 向量Load单元冲突率 | 读操作因bank冲突被阻塞的时间比例，越高说明读取冲突越严重 |
| `aiv_vec_stu_cflt_ratio` | 向量Store单元冲突率 | 写操作因bank冲突被阻塞的时间比例，越高说明写入冲突越严重 |
