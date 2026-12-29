# Tensor API MxFP4 Matmul 高性能样例（Ascend 950PR & 950DT）

## 概述

本文档说明本目录内 MXFP4 量化矩阵乘 Step 样例的组织方式：自 Step 0 基准出发，经各 Step 优化，依次交代各步的问题背景与优化思路。样例基于 Ascend C Tensor API 实现高性能 MxFP4 Matmul，并通过 `SCENARIO_NUM` 选择不同的优化方式：场景 0 为单缓冲基准实现，场景 1–7 依次引入 L1/L0 Double-Buffer、SWAT 多核调度、尾轮 Tile 负载均衡、UnitFlag 细粒度同步、L1 Bank 冲突消除、Scale 访存合并与 A 矩阵全载。每个场景的 tiling、Shape 与完整 kernel 独立放在 `steps/scenarioN_*.h` 中，`mmad_mx.asc` 负责 Host 侧流程与档位分派。

> **注意**：场景 1–6 在前一档基础上逐项叠加优化，其中 场景 6 在 场景 5 之上新增 Scale 合并，并把 tiling 调整为 `128/128/512` 以容纳放大后的 Scale 窗口。场景 7 面向 A 小 B 大的 Shape，从 场景 4 分叉，L1 布局改为 A 常驻区加 B/scaleB 双缓冲，不包含 场景 5 的 half L1 与 场景 6 的 Scale 合并。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构

```text
├── 01_matmul_mxfp4_high_performance_tutorial
│   ├── scripts
│   │   ├── gen_data.py         // 输入数据和真值数据生成脚本文件
│   │   └── verify_result.py    // 真值对比文件
│   ├── steps
│   │   ├── mx_matmul_common.h       // 公共常量、MatmulShape/Tile 等工具
│   │   ├── scenario0_baseline.h        // 场景 0 基准：单缓冲、列优先调度
│   │   ├── scenario1_double_buffer.h   // 场景 1 Double-Buffer：L1/L0 Ping-Pong
│   │   ├── scenario2_swat_schedule.h   // 场景 2 SWAT：M 向 4 行窗口 + N 向 Z 型
│   │   ├── scenario3_tail_balance.h    // 场景 3 尾轮 Tile 1×2 二次切分
│   │   ├── scenario4_unit_flag.h       // 场景 4 UnitFlag：MMAD/FIXPIPE 512B 同步
│   │   ├── scenario5_half_l1.h         // 场景 5 Ping/Pong 分居 L1 前后半区
│   │   ├── scenario6_scale_coalesce.h  // 场景 6 Scale 窗口覆盖 8 个 data chunk
│   │   └── scenario7_fullload.h        // 场景 7 A + scaleA 常驻 L1
│   ├── CMakeLists.txt          // 编译工程文件
│   ├── data_utils.h            // 数据读入写出函数
│   ├── figures                 // 图示
│   ├── mmad_mx.asc             // Host 侧与 SCENARIO_NUM 分派
│   ├── README.md               // 样例说明文档
│   └── README_en.md            // 英文样例说明文档
```

每个场景的配置、L1 布局、调度器和完整 kernel 实现都放在各自的头文件中，查看某个场景时直接打开对应的 `steps/scenarioN_*.h`，从上往下即可看到该档的 tiling、调度与数据通路。`steps/mx_matmul_common.h` 只保留各场景共用的常量和 `MatmulShape`/`Tile` 等类型定义；`mmad_mx.asc` 负责 Host 侧流程和 `SCENARIO_NUM` 分派。

## MxMatmul 介绍

普通 Matmul 只有两路矩阵输入：

$$
C = A * B
$$

MxMatmul 在此基础上额外引入两路 ScaleA/ScaleB 输入。A、B 为 MxFP4 低比特数据，ScaleA、ScaleB 为缩放因子：

$$
C = (\text{ScaleA} \otimes A) \times (\text{ScaleB} \otimes B)
$$

在 MxMatmul 中，k 方向每 32 个元素共享一个 scale。

## 样例规格

每个场景使用固定的 tiling 与 Shape，定义在各自的 `steps/scenarioN_*.h` 中。`k` 按 64 向上取整补零，输出数据类型为 `bfloat16_t`。

### 输入输出

| 输入/输出 | 逻辑形状 | 数据类型 | 数据排布类型 | 说明 |
|------|------|----------|------|------|
| A | `[m, k_pad]` | `fp4x2_e1m2_t` | ND | 左矩阵，每个字节打包 2 个 fp4 元素（低 nibble 在前） |
| ScaleA | `[m, scale_k]` | `fp8_e8m0_t` | ND | A 的缩放因子，k 方向每 32 个元素共享一个 scale |
| B | `[n, k_pad]` | `fp4x2_e1m2_t` | DN | 右矩阵，按 `[n, k_pad]` 形式输入 kernel |
| ScaleB | `[n, scale_k]` | `fp8_e8m0_t` | DN | B 的缩放因子，按 N 主序存放，设备侧以 `scaleb_dn_layout_ptn(scale_k, n)` 读取 |
| C | `[m, n]` | `bfloat16_t` | ND | 输出矩阵 |

其中 `k_pad = ceil(k/64) x 64`，`scale_k = k_pad/32`。K 非 64 倍数时，A/B 尾部补 0，Scale 尾部补 127（E8M0 的 1.0）；golden 只累加有效 K，补齐部分不贡献结果。

### 关键参数

各档共用的常量：

| 参数 | 值 | 说明 |
|------|----|------|
| `scale_group_k` | `32` | k 方向每 32 个元素共享 1 个 scale |
| `mx_k_align` | `64` | k 方向对齐粒度，MMAD 要求 k 为 64 的倍数 |
| `c0_element_b4` | `64` | A/B 在 L1/L0 的分形 c0 大小 |
| `c0_element_scale` | `2` | Scale 的分形 c0 大小（32 字节分形 = 16x2） |
| `c0_element_l0c` | `16` | L0C 的分形 c0 大小 |
| `l1_capacity` | `512KB` | L1 容量，用于布局与容量校验 |
| `small_mmad_threshold` | `10` | `(m/16) x (n/16) < 10` 时在非首次 MMAD 前同步 PIPE_M |
| `window_len` | `4` | SWAT 调度的 M 方向窗口长度 |
| `tail_m_tile` / `tail_n_tile` | `1` / `2` | 尾轮 Tile 二次切分比例（场景 7 为 1x1） |

各档 Tiling：

| `SCENARIO_NUM` | 场景 | baseM/baseN/baseK | stepK | scale_reuse | 优化内容 |
| --- | --- | --- | --- | --- | --- |
| 0 | 基准 | 256/256/256 | 1 | 1 | 单缓冲、列优先调度 |
| 1 | Double-Buffer | 256/256/256 | 2 | 1 | L1/L0 Ping-Pong |
| 2 | SWAT 调度 | 256/256/256 | 2 | 1 | M 向 4 行窗口 + N 向 Z 型 |
| 3 | 尾轮负载均衡 | 256/256/256 | 2 | 1 | 尾轮 1x2 二次切分 |
| 4 | UnitFlag | 256/256/256 | 2 | 1 | MMAD/FIXPIPE 512B 粒度同步 |
| 5 | L1 Bank 冲突 | 256/256/256 | 2 | 1 | Ping/Pong 分居 L1 前后半区 |
| 6 | Scale 访存合并 | 128/128/512 | 2 | 8 | Scale 窗口覆盖 16 个 L0 迭代 |
| 7 | A 全载 | 128/512/128 | 2 | 1 | A + scaleA 常驻 L1 |

场景 1–6 逐项叠加前一步的优化。场景 6 继承 场景 5 的全部优化（含 half L1 布局），新增 Scale 合并，并把 tiling 从 `256/256/256` 调整为 `128/128/512`。场景 7 面向 A 小 B 大的场景，从 场景 4 分叉，保留 SWAT 调度、尾轮均衡与 UnitFlag，L1 布局改为 A 常驻区加 B/scaleB 双缓冲，不包含 场景 5 的 half L1 与 场景 6 的 Scale 合并。

## 样例实现

整个 kernel 的过程为：多核切分后，每个核负责若干输出 Tile；每个 Tile 内按 Scale 窗口 -> data chunk -> L0 迭代三级循环，把 A/B 与 ScaleA/ScaleB 搬入 L1，再加载到 L0A/L0B 与 L0ScaleA/L0ScaleB，完成 Cube 累加，最后把结果写回 GM。

### 数据流路径

```text
物理地址                               流水
  GM
  |  A:copy_gm_to_l1 / ScaleA:copy_gm_to_l1   MTE2
  |  B:copy_gm_to_l1 / ScaleB:copy_gm_to_l1   MTE2
  v
  L1
  |  A:copy_l1_to_l0a / ScaleA:copy_l1_to_l0scalea        MTE1
  |  B:copy_l1_to_l0b / ScaleB:copy_l1_to_l0scaleb        MTE1
  v
  L0A / L0B / L0ScaleA / L0ScaleB
  |
  |  mmad                              MMAD
  v
  L0C
  |
  |  copy_l0c_to_gm: float -> bfloat16       FIX
  v
  GM
```

MxFP4 量化矩阵乘的数据搬运与计算流程如下图所示：

<div align="center">
  <img src="figures/mx-quant-matmul-data-movement-overview.png" width="100%" alt="MxFP4 量化矩阵乘数据搬运总览图" />
</div>

### 存储层次与流水组件

| 层级 | 功能 |
| --- | --- |
| Global Memory（GM） | 存放完整的 A、B、scaleA、scaleB 与输出 C，所有核共用 |
| L1 Buffer | GM 与 L0 之间的片上缓冲，存放 A/B 数据块与 Scale，各核独立，容量 512KB |
| L0A / L0B Buffer | L1 与 MMAD 之间的缓冲，存放当前迭代参与计算的 A/B 分形，各核独立，各 64KB |
| L0A_MX / L0B_MX | 存放 ScaleA / ScaleB，容量各 4KB，与 L0A/L0B 按 `address / 16` 映射 |
| L0C Buffer | 存放 MMAD 的累加结果，容量 256KB，各核独立 |

| 组件 | 功能 | 对应本样例的操作 |
| --- | --- | --- |
| MTE2 | GM -> L1 | `copy_gm_to_l1`，搬 A/B 数据块与 Scale |
| MTE1 | L1 -> L0 | `copy_l1_to_l0a/l0b` 搬数据，`copy_l1_to_l0scalea/l0scaleb` 搬 Scale |
| MMAD | MXFP4 反量化与矩阵乘累加 | `asc_mmad_mx`，K 方向多次累加到同一 L0C |
| FIXPIPE | L0C -> GM | `copy_l0c_to_gm`，NZ -> ND 写回 |

符号约定：`baseM/baseN` 为单个 Tile 的 M/N 大小，`baseK` 为一次 MMAD 的 K 长度；`data chunk` 为一次 GM->L1 搬运覆盖的 K 方向数据块，包含 `stepK` 个 baseK 分块（`k_l1 = baseK x stepK`）；`scale chunk` 为一次 Scale 搬运覆盖的 K 区间（`scale_k_l1 = baseK x stepK x scale_reuse`）；`round` 为 Tile 按 `blockNum` 分批的一轮。

### 场景 0 基础实现

#### 0.1 问题背景

实现一个可运行的 MxFP4 Matmul 基准：按列优先顺序遍历输出 Tile，每个 Tile 内依次完成 GM→L1、L1→L0、MMAD 累加、L0C→GM。L1、L0A、L0B 均只有一块 Buffer，前一条指令必须等后一条指令所需数据就绪，四条流水完全串行。本步不针对特定 Shape，作为后续所有优化的对照组。

#### 0.2 实现总结

本章节实现 MXFP4 类型矩阵乘的极简版本，提供**标准搬运、MMAD 流水、L1 和 L0 单 Buffer 与通用列优先 block 调度策略**，并给出可复现的参考实现：Host 启动、列优先 Block 调度和 Block 内数据搬运计算时序，构成后续各章节的**对照组**。

单 Tile 的指令时序为 MTE2 → MTE1 → MMAD → FIXPIPE。由于 L0A/L0B 只有 64KB，K 方向无法一次性载入 L0，因此需要多次迭代；每次迭代都要重复“MTE1 等 MTE2、MMAD 等 MTE1”的串行过程。

#### 0.3 典型 Shape

不限定。推荐 `m=8448, k=4096, n=12288`，与 场景 1 使用同一 Shape 便于对比。

#### 0.4 示例 Case 与流水分析

- **Case**：`m=8448, k=4096, n=12288`

`baseM=baseN=256` 时 `totalCnt = 33 × 48 = 1584`（`totalCnt` 为输出矩阵划分出的 Tile 总数，等于 `m_cnt × n_cnt`），32 核分 50 轮（`round=50`，尾轮 16 个 Tile）。单 Tile 内 K 方向 16 次 MMAD，MTE2 与 MTE1 均无法与计算重叠。下图为输出一个 Tile 块的时序图（数据搬运与计算存在先后依赖，K 方向需多次迭代，图中以 2 个 MMAD 示意）。

<div align="center">
  <img src="figures/base-demo-flowchart.png" width="100%" alt="场景 0 基准数据流时序图" />
</div>

#### 0.5 代码索引

- **样例代码**：[scenario0_baseline.h](steps/scenario0_baseline.h)

---

### 场景 1 Double-Buffer

#### 1.1 问题背景

场景 0 中 GM→L1 搬运与 L1→L0 搬运及 MMAD 计算完全串行。根本原因是 L1、L0A、L0B 上只有一块 Buffer：MTE1 读 L1 时 MTE2 不能写，MMAD 读 L0A/L0B 时 MTE1 不能写，各流水必须互等以避免数据被覆盖。

#### 1.2 优化思路

在 L1 与 L0 同时开启 Ping-Pong：

- **L1 级**：MTE1 读取 L1 的 ping 块时，MTE2 向 pong 块写入下一批数据；MTE1 读取 pong 块时，MTE2 再向 ping 块写入数据。由此，L1 级 Ping-Pong 使 MTE2 与 MTE1 重叠。
- **L0 级**：MMAD 读取 L0A/L0B 的 ping 块进行计算时，MTE1 向 pong 块写入下一批数据；MMAD 读取 pong 块时，MTE1 再向 ping 块写入数据。由此，L0 级 Ping-Pong 使 MTE1 与 MMAD 重叠。

本样例置 `stepK=2`，一个 L1 data chunk 覆盖 `2 × baseK = 512` 个 K（两次 L0 迭代），L1 ping/pong 交替；L0 按 `l0_counter_ & 1` 交替使用两套 L0A/L0B。Scale 与数据同步双缓冲，保证 MTE1 读到的 Scale 与 A/B 属于同一 K 区间。

未开启 Ping-Pong 和开启 Ping-Pong 的预期流水如下：

<div align="center">
  <img src="figures/double-buffer.png" width="100%" alt="双缓冲流水对比图" />
</div>

#### 1.3 典型 Shape

不限定。

#### 1.4 示例 Case 与流水分析

- **Case**：`m=8448, k=4096, n=12288`

使用 `msprof` 分析 `m=8448, k=4096, n=12288` 的基线性能和开启 Ping-Pong 后的性能。从 Task 时间来看，性能显著提高。

| 场景 | Task 时间 (us) | MTE2 时间 (us) | MTE2 占比 | Cube 时间 (us) | Cube 占比 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 基线 | 1131.416 | 914.542 | 0.809 | 544.746 | 0.482 |
| 开 Ping-Pong 后 | 571.419 | 533.100 | 0.935 | 501.495 | 0.879 |

#### 1.5 代码索引

- **样例代码**：[scenario1_double_buffer.h](steps/scenario1_double_buffer.h)

---

### 场景 2 SWAT 调度

#### 2.1 问题背景

场景 1 解决了单核内的流水重叠，但多核仍按列优先遍历 Tile：在同一调度轮次内，各核所访问的 Tile 在 M–N 平面上分布范围较大，影响首轮搬运与计算阶段的衔接。

#### 2.2 优化思路

保持 场景 1 的数据通路不变（不改 GM→L1→L0→MMAD 流水），仅替换调度：引入 M 向滑动窗口（`window_len=4`）与 N 向 Z 型往复，使同一轮多核对 Tile 的访问尽量集中于较规则的 M–N 子区域，从而提高空间局部性；同时使 MTE2 数据搬运与 MMAD 的时间重叠程度更高，从而提高 Cube 计算单元利用率。

其中 `m_cnt`（M 方向的 Tile 行数，`m_cnt = ceil(m / baseM)`）与 `n_cnt`（N 方向的 Tile 列数，`n_cnt = ceil(n / baseN)`）分别为输出矩阵在 M、N 方向划分出的 Tile 数。

以 `m=8192, n=1024`、`baseM=baseN=256` 为例：`m_cnt=32, n_cnt=4`，一个窗口覆盖 M 的 4 行 × N 的 4 列 = 16 个 Tile。32 个核在第一轮取满两个窗口，访问范围集中在 M 的 8 行、N 的 4 列内，相邻核读取的 A/B 数据块在 GM 上相邻，同一轮多核访问集中于较规则的 M–N 子区域，提高空间局部性，并使 MTE2 搬运与 MMAD 计算的时间重叠更充分，从而提高 Cube 利用率。

#### 2.3 典型 Shape

- `m_cnt × n_cnt` 较大，例如两者均不小于 4，使多核同一轮内 Tile 的空间分布对缓存与带宽行为敏感。
- K 适中或偏大，使单 Tile 内核内工作量足以支撑 MMAD 连续执行，从而放大首轮搬运对性能的影响。

#### 2.4 示例 Case 与流水分析

- **Case**：`m=8192, k=1024, n=1024`

每个 Tile 在 M 方向覆盖 `baseM=256` 行，因此 `m=8192` 的矩阵在 M 方向被切成 `m_cnt = ceil(8192/256) = 32` 行 Tile；同理，`n=1024` 在 N 方向被切成 `n_cnt = ceil(1024/256) = 4` 列 Tile。整个输出矩阵共切成 `totalCnt = m_cnt × n_cnt = 32 × 4 = 128` 个 Tile。

32 个核按轮处理这 128 个 Tile：每轮每个核取 1 个 Tile，即每轮处理 32 个 Tile，因此需要 `ceil(128/32) = 4` 轮。

一个 M 窗口覆盖 M 方向 4 行 Tile × N 方向全部 4 列 Tile，即 `4 × 4 = 16` 个 Tile。每轮处理的 32 个 Tile 正好填满两个完整的 M 窗口：第 1 轮覆盖第 0、1 两个窗口（对应 M 方向第 0~7 行 Tile），第 2 轮覆盖第 2、3 两个窗口，依此类推，第 4 轮覆盖第 6、7 两个窗口。该 Shape 理论上能突出列优先调度与 SWAT 调度的差异，SWAT 调度简化版图示如下图。

<div align="center">
  <img src="figures/swat-column-major-vs-adaptive-window.png" width="100%" alt="SWAT 调度对比图" />
</div>

#### 2.5 代码索引

- **样例代码**：[scenario2_swat_schedule.h](steps/scenario2_swat_schedule.h)

---

### 场景 3 尾轮 Tile 负载均衡

#### 3.1 问题背景

Tile 按 `blockNum` 分轮执行，最后一轮的 Tile 数往往少于核数。以 `m=8448, n=4096`、`baseM=baseN=256` 为例，`totalCnt = 33 × 16 = 528`，32 核分 17 轮，前 16 轮每轮 32 个 Tile，尾轮只有 16 个。若每个 Tile 仍整块分配，尾轮只有 16 个核工作，另外 16 个核空闲，尾轮吞吐量下降。

#### 3.2 优化思路

当尾轮 Tile 数 `tail_cnt = total_cnt % block_num` 满足 `tail_cnt × 2 ≤ block_num` 时，把尾轮 Tile 块进行二次切分，Tile 数翻倍，让更多核参与，提高并行度。非尾轮保持原 Tile 大小，避免增加调度与 MMAD 次数。

<div align="center">
  <img src="figures/tail-round-multicore-load-balance.png" width="100%" alt="尾轮负载均衡示意图" />
</div>

#### 3.3 典型 Shape

- 尾轮 Tile 数明显小于 `block_num`，且二切后不超过核数，例如 32 核下尾轮 16 个 Tile。

#### 3.4 示例 Case 与流水分析

- **Case**：`m=8448, k=4096, n=4096`

在 `baseM=baseN=256` 下，`totalCnt=33×16=528`。若 `blockNum=32`，则 `round=17`：前 16 轮每轮 32 个 Tile，尾轮剩余 16 个 Tile，每个 Tile 大小为 `[256, 256]`。若不做尾轮负载均衡，尾轮只有 16 个核计算、另外 16 个核空闲；开启尾轮负载均衡后（当前固定沿 N 方向切分为 2 块），这 16 个 Tile 被切分为 32 个 `[256, 128]` 子块，32 个核全部参与计算。

从下图可以看出，对尾轮 Tile 块进行拆分后，尾轮中 32 个核全部得到利用，负载更加均衡，最长耗时也相应下降。

<div align="center">
  <img src="figures/chart_tail_load_balance.png" width="100%" alt="尾轮负载均衡性能对比图" />
</div>

#### 3.5 代码索引

- **样例代码**：[scenario3_tail_balance.h](steps/scenario3_tail_balance.h)

---

### 场景 4 UnitFlag

#### 4.1 问题背景

场景 3 之前，FIXPIPE 必须等整个 Tile 的所有 MMAD 结束后才能搬出 L0C，MMAD 与 FIXPIPE 之间是“整段完成”依赖。L0C 只有 256KB，本样例的 Tile 已占满（`256×256×4 = 256KB`），无法再开 L0C 双缓冲，FIXPIPE 在 MMAD 期间持续等待。

#### 4.2 优化思路

开启 UnitFlag：MMAD 每算完 512B 结果，FIXPIPE 即可搬出对应数据块，两条流水按 512B 粒度同步。本样例中：

- 非最后一个 MMAD 用 `unit_flag_mode::enable_keep`，保留后续迭代继续累加的能力。
- 最后一个 MMAD 用 `enable_update`，通知 FIXPIPE 结果完整。
- FIXPIPE 写回也用 `enable_update`，与最后一个 MMAD 配对。
- 删除 场景 0–3 的软件 L0C mutex，`Process()` 中 K 循环与写回顺序执行。

<div align="center">
  <img src="figures/unitflag-mmad-fixpipe-parallel-compare.png" width="100%" alt="UnitFlag 下 MMAD 与 FIXPIPE 并行示意图" />
</div>

#### 4.3 典型 Shape

不限定，可与 场景 3 使用同一 Shape 对比。

#### 4.4 示例 Case 与流水分析

- **Case**：`m=8448, k=4096, n=4096`

开启 UnitFlag 后，FIXPIPE 可以按 512B 粒度与 MMAD 交替推进。

<div align="center">
  <img src="figures/unitflag_compare.png" width="100%" alt="UnitFlag 优化前后流水对比图" />
</div>

#### 4.5 代码索引

- **样例代码**：[scenario4_unit_flag.h](steps/scenario4_unit_flag.h)

---

### 场景 5 解决 L1 Bank 冲突

#### 5.1 问题背景

场景 4 的 L1 布局是 `A_ping | A_pong | B_ping | B_pong | …`，ping 与 pong 相邻。MTE2 写 pong 时 MTE1 正在读 ping，若两者落在 L1 同一个 Bank，读带宽会因 Bank 冲突下降。芯片策略是优先写 L1，冲突时 MTE1 的读请求被推迟，表现为 LOAD 指令变慢。

#### 5.2 优化思路

L1 分为前后两个 Bank。把 ping 的整套缓冲（A、scaleA、B、scaleB）放在 L1 前半区（`mx_l1_half = 256KB`），pong 放在后半区，读写自然落在不同 Bank。

<div align="center">
  <img src="figures/L1-bankconflict-Graph.png" width="100%" alt="L1 Bank 冲突优化前后布局图" />
</div>

#### 5.3 典型 Shape

- `m=256, k=4096, n=256`

#### 5.4 示例 Case 与流水分析

- **Case**：`m=256, k=4096, n=256`

统计优化前后各 MTE1 指令的平均耗时，单位为 cycle：

| 场景 | LOAD_2Dv2 平均耗时 | LOAD_MX_2Dv2 平均耗时 | 次数 |
| --- | ---: | ---: | ---: |
| 解决 Bank 冲突前 | 261.2 | 320.0 | 32 |
| 解决 Bank 冲突后 | 252.0 | 307.2 | 32 |

可见在指令次数不变（均为 32）的前提下，两类 LOAD 的平均耗时在解决 Bank 冲突后均有下降，MTE1 搬运效率提高。

#### 5.5 代码索引

- **样例代码**：[scenario5_half_l1.h](steps/scenario5_half_l1.h)

---

### 场景 6 Scale 访存合并

#### 6.1 问题背景

在访存 bound 的 Shape 上，scaleA/scaleB 每 32 个 K 元素只有 1 字节，单次搬运量很小。以 `baseM=baseN=128, baseK=512` 为例，A/B 各 `128×512/2 = 32768B`，而 scaleA/scaleB 各只有 `128×(512/32) = 2048B`，远小于芯片友好的 20KB 搬运粒度，MTE2 效率低，且 MTE2 与后续 MTE1/MMAD 难以重叠。这类 Case 的流水表现为 MTE2 长时间连续占用，成为瓶颈。

<div align="center">
  <img src="figures/memory-bound-flowchat.png" width="100%" alt="Scale 未合并时的访存流水图" />
</div>

#### 6.2 优化思路

让 Scale 一次覆盖多个 data chunk：`scale_reuse=8`，一次 Scale 窗口覆盖 `8 × k_l1 = 8192` 个 K，scaleA/scaleB 各 `128×256 = 32KB`，达到芯片友好的搬运量。窗口内 8 个 data chunk 复用同一份 Scale，只有 A/B 继续滚动；窗口切换时才搬下一次 Scale。

`scale_k_l1 = base_k × stepK × scale_reuse = 8192`，即每 `stepK × scale_reuse = 16` 个 L0 迭代才触发一次 Scale 的 GM→L1 搬运；一个 Scale 窗口内的所有 L0 迭代都从 L1 中读取同一份 Scale。

<div align="center">
  <img src="figures/memory-bound-flowchat-co.png" width="100%" alt="Scale 访存合并后的流水图" />
</div>

#### 6.3 典型 Shape

- Shape：`m=128, k=8192, n=4096`。

#### 6.4 示例 Case 与流水分析

- **Case**：`m=128, k=8192, n=4096`

使用 msprof 工具采集 Scale 访存合并优化前后的性能。下表为同一 Case 下使能优化前后的 Task 时间、MTE2 时间与访存占比对照（时间单位 μs），通过调整 scaleL1 的大小实现。

| 配置 | scaleL1 | Task 时间 | MTE2 时间 | 访存占比 |
| --- | --- | ---: | ---: | ---: |
| 优化前 | 2×baseK（1024） | 71.001 | 50.154 | 0.715 |
| 优化后 | 16×baseK（8192） | 60.957 | 37.136 | 0.619 |

同样的数据量下，MTE2 时间从 `50.154 us` 降到 `37.136 us`，Task 时间从 `71.001 us` 降到 `60.957 us`。需要说明：场景 6 的 tiling 为 `128/128/512`，与场景 5 的 `256/256/256` 不同，对比时应保证两组都取各自的最优 tiling。

#### 6.5 代码索引

- **样例代码**：[scenario6_scale_coalesce.h](steps/scenario6_scale_coalesce.h)

---

### 场景 7 A 矩阵全载

#### 7.1 问题背景

上面各步优化的实现中，A 矩阵和 B 矩阵都需要在 K 方向切分，一块一块地搬入 L1/L0，完成 K 方向累加，最后将单个 Tile 的结果写回 GM，这种策略称为非全载策略。但如果 A 矩阵比较小而 B 矩阵特别大，仍采用这种策略就会导致 A 矩阵被重复搬运，可能造成性能劣化。以 `m=128, k=4096, n=81920` 为例，非全载策略下 A、scaleA、B、scaleB 每次载入一个切块到 L1/L0，并完成 K 方向累加。

以 `baseM=128`、`K=4096` 计算左矩阵所占空间：`Bytes_A = 128×4096×1/2 = 262144B`，而 L1 容量为 524288B，即 A 只占 L1 的一半空间，因此可以考虑将 A 全载入 L1。

<div align="center">
  <img src="figures/memory-bound-flowchat1.png" width="100%" alt="A 非全载策略流水图" />
</div>

#### 7.2 优化思路

引入 A 矩阵全载（A-Full-Load）策略，将左矩阵 A 常驻在 L1 中：A 按切块大小分次填满其在 L1 中的常驻区，scaleA 一次性载入 L1；B 与 scaleB 仍按切块大小一块一块地载入 L1，并以 Ping-Pong 双缓冲滚动。每计算一个输出 Tile，都复用驻留在 L1 中的 A/scaleA，从而最大限度地减少重复搬运。L1 布局为：B/scaleB 的 ping 块在前，常驻 A/scaleA 居中，B/scaleB 的 pong 块推入 L1 后半区，使 Ping-Pong 的读写落在不同 Bank。

实现上，A/scaleA 仅在 kernel 的首个 Tile 装入，后续所有 Tile 直接复用常驻的 A/scaleA。

<div align="center">
  <img src="figures/a-fullload-flowchart.png" width="100%" alt="A 全载策略流水图" />
</div>

#### 7.3 典型 Shape

- A 全 K 的 `baseM×K/2 + baseM×K/32` 能放入 L1，且 N 很大，例如 `m=128, k=4096, n=81920`。

#### 7.4 示例 Case 与流水分析

使用 msprof 工具采集非全载策略与全载策略下 Shape `[128, 4096, 81920]` 的性能数据。下表在 **`scaleKL1=KL1=256`** 相同切片设定下对比两种策略（时间单位 us）。

| 策略 | Task 时间 | MTE2 时间 | 访存占比 |
|------|-----------|-----------|----------|
| 非全载 | 189.1 | 182.7 | 0.97 |
| 全载 | 177.0 | 170.7 | 0.97 |

全载策略下 Task 与 MTE2 耗时均低于非全载，访存占比数值相同。下面估算两种策略下 **MTE2 等效搬运带宽**（字节/周期）。

**时间与周期换算**：芯片上 **1 us = 1650 cycle**。

单核在全局上负责的 **B** 与 **scaleB** 搬运量（整块问题、与 A 重复次数无关）为

`baseM=128，baseN=512，baseK=128，K=4096，blockNum=32，N=81920`：

- `Bytes_B = N×K×(1/2)/blockNum = 81920×4096×0.5/32 = 5242880 B`
- `Bytes_scaleB = (N/blockNum)×(K/32)×1 = (81920/32)×(4096/32) = 327680 B`

非全载时，左矩阵沿 **N** 按切块推进，单核在 **N** 方向需经历的 **块次数**（即 **A / scaleA 在全 K 上需重复搬运的次数**）为

`T = N/(blockNum×baseN) = 81920/(32×512) = 5`

**非全载**：A、scaleA 在每个 **N** 切块搬运时需要陪同搬运一次，故

- `Bytes_A = T×baseM×K×(1/2) = 5×128×4096×0.5 = 1310720 B`
- `Bytes_scaleA = T×baseM×K×(1/32) = 5×128×4096/32 = 81920 B`
- `Bytes_total = 5242880 + 327680 + 1310720 + 81920 = 6963200 B`
- `v_MTE2 = 6963200/(182.7×1650) ≈ 23.10 B/cycle`

**全载**：A、scaleA 各驻留 L1，**仅搬运一次**，故

- `Bytes_A = baseM×K×(1/2) = 128×4096×0.5 = 262144 B`
- `Bytes_scaleA = baseM×K×(1/32) = 128×4096/32 = 16384 B`
- `Bytes_total = 5242880 + 327680 + 262144 + 16384 = 5849088 B`
- `v_MTE2 = 5849088/(170.7×1650) ≈ 20.77 B/cycle`

非全载与全载的 **搬运速度** 同一量级；全载通过去掉 A、scaleA 的重复搬运，在 **总搬运量更小** 的前提下得到 **更短 MTE2 时间** 与 **更优端到端性能**。

#### 7.5 代码索引

- **样例代码**：[scenario7_fullload.h](steps/scenario7_fullload.h)

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

> **注意事项**：本样例使用的 `ml_dtypes` 库版本需不小于 `0.2.0`，`en_dtypes` 库版本需不小于 `0.0.4`（样例已在 `ml_dtypes 0.5.4`、`en_dtypes 0.0.4` 上验证）。安装命令为

```bash
python3 -m pip install "ml_dtypes>=0.2.0" "en_dtypes>=0.0.4"
```

### 配置环境变量

请根据当前环境上 CANN 开发套件包的安装方式配置环境变量。

```bash
source ${install_path}/cann/set_env.sh
```

### 样例执行

在本样例目录下执行如下命令，`SCENARIO_NUM` 取 0–7：

```bash
SCENARIO_NUM=3
mkdir -p build && cd build;  # 创建并进入 build 目录
cmake .. -DSCENARIO_NUM=$SCENARIO_NUM -DCMAKE_ASC_RUN_MODE=npu -DCMAKE_ASC_ARCHITECTURES=dav-3510; make -j;
python3 ../scripts/gen_data.py
./demo
python3 ../scripts/verify_result.py ./output/output.bin ./output/golden.bin
```

使用 NPU 仿真模式时，设置 `-DCMAKE_ASC_RUN_MODE=sim`：

```bash
cmake .. -DSCENARIO_NUM=$SCENARIO_NUM -DCMAKE_ASC_RUN_MODE=npu -DCMAKE_ASC_ARCHITECTURES=dav-3510; make -j; # NPU 模式
cmake .. -DSCENARIO_NUM=$SCENARIO_NUM -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510; make -j; # NPU 仿真模式
```

编译选项说明：

| 参数 | 可选值 | 说明 |
|------|--------|------|
| `CMAKE_ASC_RUN_MODE` | `npu` / `sim` | 运行模式：NPU 运行、NPU 仿真 |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | 目标 SoC 架构 |
| `SCENARIO_NUM` | `0`–`7` | 教程档位：0 基准、1 Double-Buffer、2 SWAT、3 尾轮均衡、4 UnitFlag、5 Bank 冲突、6 Scale 合并、7 A 全载 |

> **注意：** 切换 `CMAKE_ASC_RUN_MODE` / `CMAKE_ASC_ARCHITECTURES` / `SCENARIO_NUM` 前需重新配置 CMake；切换运行模式或架构时建议清理 `CMakeCache.txt`。

执行结果如下，说明精度对比成功。

```bash
test pass!
```

### NPU模式性能分析

#### msOpProf 工具介绍

msOpProf 工具是单算子性能分析工具，包含 msopprof 和 msopprof simulator 两种使用方式。该工具协助用户定位算子内存、算子代码以及算子指令的异常，实现全方位的算子调优。当前支持基于不同运行模式（上板或仿真）和不同文件形式（可执行文件或算子二进制 .o 文件）进行性能数据的采集和自动解析。

- **上板性能采集**：通过上板性能采集，可以直接测定算子在昇腾 AI 处理器上的运行时间。该方式适合在板环境中快速定位算子性能问题。

    基于可执行文件 demo 通过 msopprof 执行算子调优：

    ```text
    msopprof ./demo
    ```

    - **性能数据说明**：命令完成后，会在默认目录下生成以 `OPPROF_{timestamp}_XXX` 命名的文件夹，性能数据文件夹结构示例如下：

      ```bash
      ├──dump                       # 原始的性能数据，用户无需关注
      ├──ArithmeticUtilization.csv  # cube/vector指令cycle占比
      ├──L2Cache.csv                # L2 Cache命中率，影响MTE2，建议合理规划数据搬运逻辑，增加命中率
      ├──Memory.csv                 # UB，L1和主存储器读写带宽速率
      ├──MemoryL0.csv               # L0A，L0B，和L0C读写带宽速率
      ├──MemoryUB.csv               # Vector和Scalar到UB的读写带宽速率
      ├──OpBasicInfo.csv            # 算子基础信息
      ├──PipeUtilization.csv        # 采集计算单元和搬运单元耗时和占比
      ├──ResourceConflictRatio.csv  # UB上的bank group、bank conflict和资源冲突率在所有指令中的占比
      └──visualize_data.bin         # MindStudio Insight呈现文件
      ```

查看具体的性能分析结果：

```bash
cat ./OPPROF_*/PipeUtilization.csv
```
