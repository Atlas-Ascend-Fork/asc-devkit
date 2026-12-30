# Prefetch L2 Cache预取样例

## 概述

本样例演示[Prefetch](../../../../../docs/zh/api/SIMD-API/basic_api/cache_control/Prefetch.md)在GM（Global Memory）到UB（Unified Buffer）分块搬运计算场景下的使用方法：在向量Add逐块搬入、计算、搬出的过程中，利用Prefetch在当前数据块计算期间提前将下一数据块的输入数据预取到L2 Cache，提高L2 Cache命中率，减少DataCopy搬入等待时间，提升性能。

样例处理两个输入tensor `x`、`y`，输出`z = x + y`，通过编译选项`SCENARIO_NUM`选择运行场景。

**本样例为测试验证场景，并非实际算子使用场景。**

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 960DT系列产品 | >= CANN 9.2.0 |

## 目录结构介绍

```text
├── prefetch_add
│   ├── scripts
│   │   ├── gen_golden.py             // 输入数据和真值数据生成脚本
│   │   └── verify_result.py          // 验证输出数据和真值数据是否一致的验证脚本
│   ├── CMakeLists.txt                // 编译工程文件
│   ├── data_utils.h                  // 数据读入写出函数
│   ├── prefetch_add.asc              // Ascend C样例实现 & 调用样例
│   ├── README.md                     // 样例说明文档
│   └── README_en.md                  // 样例说明文档（英文）
```

## 样例描述

本样例通过编译选项`SCENARIO_NUM`选择执行分支，该变量的不同取值对应是否使用Prefetch。两个场景使用相同的数据规模、数据块大小和Add计算逻辑。

| SCENARIO_NUM取值 | 业务场景 | 说明 |
|-----------------|---------|------|
| 1 | Vector Add Baseline | 每个数据块依次执行DataCopy（GM→UB）→ Add → DataCopy（UB→GM） |
| 2 | Vector Add Prefetch | 当前数据块搬入UB后、执行Add前，对下一数据块的`x`、`y`发起Prefetch预取到L2 Cache |

### 计算公式与样例规格

两个场景的计算公式相同，均为逐元素向量加：

$$
z[i] = x[i] + y[i], \quad 0 \le i < 131072
$$

- `x`、`y`为131072个随机`float32`元素的数据，大小均为512KB。
- 核函数将输入切分为16个数据块，每个数据块8192个元素（32KB）。
- 每个数据块的处理流程：DataCopy将`x`、`y`中对应数据块从GM搬入UB → Add在UB中完成计算 → DataCopy将结果从UB搬回GM。
- 基线场景中，下一数据块的输入数据由DataCopy首次读入，需等待GM→L2 Cache搬移，L2读命中率低。
- 通过`Prefetch`在当前数据块计算期间提前将下一数据块的`x`、`y`预取到L2 Cache（仅预取到L2 Cache，不写入UB），使下一轮DataCopy搬入命中L2 Cache，与当前数据块的计算、搬出形成流水线。

#### SCENARIO_NUM=1（Vector Add Baseline）

样例类型（OpType）：VectorAddWithoutPrefetch

| name | size | data type | 描述 |
|------|------|-----------|------|
| x | [131072] | float32 | 输入数据，512KB |
| y | [131072] | float32 | 输入数据，512KB |
| z | [131072] | float32 | 输出数据（样例输出），512KB |

核函数名：add_without_prefetch

#### SCENARIO_NUM=2（Vector Add Prefetch）

样例类型（OpType）：VectorAddWithPrefetch

| name | size | data type | 描述 |
|------|------|-----------|------|
| x | [131072] | float32 | 输入数据，512KB |
| y | [131072] | float32 | 输入数据，512KB |
| z | [131072] | float32 | 输出数据（样例输出），512KB |

核函数名：add_with_prefetch

## 样例实现

### SCENARIO_NUM=1（Baseline）

`add_without_prefetch`核函数实现：

1. 创建`GlobalTensor<float>`绑定GM上的`x`、`y`、`z`，并在VECCALC位置创建`LocalTensor<float>`作为单个数据块在UB上的输入、输出缓冲：

    ```cpp
    AscendC::GlobalTensor<float> xGm;
    AscendC::GlobalTensor<float> yGm;
    AscendC::GlobalTensor<float> zGm;
    xGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(x), kDataCount);
    yGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(y), kDataCount);
    zGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(z), kDataCount);

    AscendC::LocalTensor<float> xLocal(AscendC::TPosition::VECCALC, kXAddr, kTileLength);
    AscendC::LocalTensor<float> yLocal(AscendC::TPosition::VECCALC, kYAddr, kTileLength);
    AscendC::LocalTensor<float> zLocal(AscendC::TPosition::VECCALC, kZAddr, kTileLength);
    ```

2. 循环中每个数据块依次执行DataCopy（GM→UB）→ Add → DataCopy（UB→GM），通过`SetFlag/WaitFlag`维护MTE2、V、MTE3之间的同步：

    ```cpp
    for (uint32_t tile = 0; tile < kTileCount; ++tile) {
        uint32_t offset = tile * kTileLength;
        AscendC::DataCopy(xLocal, xGm[offset], kTileLength);    // x数据块搬入UB
        AscendC::DataCopy(yLocal, yGm[offset], kTileLength);    // y数据块搬入UB
        AscendC::Add(zLocal, xLocal, yLocal, kTileLength);      // UB中完成Add
        AscendC::DataCopy(zGm[offset], zLocal, kTileLength);    // 结果搬回GM
    }
    ```

3. 下一数据块的输入数据由DataCopy首次读入，需等待GM→L2 Cache搬移，L2读命中率接近0，访存延迟成为主要瓶颈。

### SCENARIO_NUM=2（Prefetch）

`add_with_prefetch`核函数实现：

1. 数据绑定与场景1相同。
2. 通过`PrefetchNextTile`发起对下一数据块的预取：以`PrefetchParams`描述连续段长度，调用`Prefetch`将下一数据块的`x`、`y`预取到L2 Cache：

    ```cpp
    __aicore__ inline void PrefetchNextTile(
        AscendC::GlobalTensor<float>& input, uint32_t offset, uint32_t length)
    {
        // PrefetchParams以字节为单位描述访问的连续数据段
        constexpr uint32_t kSegmentCount = 1;
        constexpr int64_t kStrideBytes = 0;
        AscendC::GlobalTensor<float> nextTile = input[offset];
        AscendC::PrefetchParams params(kSegmentCount, length * sizeof(float), kStrideBytes);
        AscendC::Prefetch(nextTile, params);
    }
    ```

3. 循环中：当前数据块搬入UB后、执行Add前，对下一数据块的`x`、`y`发起Prefetch，使预取与当前数据块的Vector计算并行执行：

    ```cpp
    for (uint32_t tile = 0; tile < kTileCount; ++tile) {
        uint32_t offset = tile * kTileLength;
        // ……（与场景1相同的DataCopy搬入搬出与事件同步）
        if (tile + 1 < kTileCount) {
            uint32_t nextOffset = offset + kTileLength;
            PrefetchNextTile(xGm, nextOffset, kTileLength);
            PrefetchNextTile(yGm, nextOffset, kTileLength);
        }
        AscendC::Add(zLocal, xLocal, yLocal, kTileLength);
    }
    ```

4. 下一数据块的DataCopy搬入命中L2 Cache，GM→L2 Cache搬移与当前数据块的计算、搬出形成流水线，有效隐藏GM访存延迟。

## 性能测试数据与分析

通过`msprof msprof --aic-metrics=L2Cache ./prefetch_demo`运行后，在采集数据`op_summary.csv`中可以查看两个核函数的执行时间和L2 Cache命中统计：

- `add_without_prefetch`：下一数据块的输入数据由DataCopy首次读入，L2读命中率接近0，GM访存延迟大。

- `add_with_prefetch`：通过提前预取下一数据块数据，后续DataCopy搬入命中L2 Cache，L2读命中率大幅提升。

### 性能对比数据

以下性能数据为排除单次执行的随机波动，取5次独立运行的中位值。

#### Ascend 960系列产品（dav-9201架构）

| 指标 | add_without_prefetch | add_with_prefetch | 优化效果 |
|------|----------------------|-------------------|---------|
| **Task Duration (us)** | 56.825 | 46.780 | **加速1.21x** |
| **aiv_time (us)** | 55.6 | 45.75 | **降低17.7%** |
| **aiv_read_local_l2_hit** | 1 | 2561 | — |
| **aiv_read_local_l2_miss** | 4101 | 2821 | **降低31.2%** |

指标说明：

- **Task Duration**：核函数端到端执行耗时，是最直观的性能指标。

- **aiv_time**：Vector Core执行耗时，包含MTE搬入搬出与Vector计算时间。

- **aiv_read_local_l2_hit**: L2 Cache本地读请求命中。

- **aiv_read_local_l2_miss**：L2 Cache本地读请求未命中次数，未命中时需等待GM→L2 Cache搬移。

### 分析结论

**Prefetch在GM→UB分块搬运计算场景下具有优化效果**，通过在当前数据块计算期间提前将下一数据块数据预取到L2 Cache，**可有效隐藏GM访存延迟，实现约1.2倍的性能加速**。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至`/usr/local/Ascend`下。

- 生成输入数据和真值数据

  ```bash
  mkdir -p build && cd build
  python3 ../scripts/gen_golden.py
  ```

- 编译并执行基线场景（SCENARIO_NUM=1）

  ```bash
  cmake .. -DSCENARIO_NUM=1
  make -j
  ./prefetch_demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

- 编译并执行预取场景（SCENARIO_NUM=2）

  ```bash
  cmake .. -DSCENARIO_NUM=2
  make -j
  ./prefetch_demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  两次运行复用同一组输入数据，并都将结果写入`output/output.bin`。可通过程序输出的`kernel launch-to-completion`时间对比两个编译场景的执行耗时。

  使用NPU运行模式时，将`CMAKE_ASC_RUN_MODE`设置为`npu`，并确保设备0可见且支持目标架构。

  > **注意：** 切换`SCENARIO_NUM`、`CMAKE_ASC_RUN_MODE`或`CMAKE_ASC_ARCHITECTURES`时，建议使用不同build目录，或清理原build目录下的CMake缓存后重新配置。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `SCENARIO_NUM` | `1`（默认）、`2` | 场景编号：1为基线场景，2为L2 Cache预取场景。 |
  | `CMAKE_ASC_RUN_MODE` | `npu`、`sim` | 运行模式：NPU运行、NPU仿真。本样例CMake默认值为`sim`。 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | NPU架构，本样例CMake默认值为`dav-9201`。 |

- 执行结果
  执行结果如下，说明精度对比成功。

  ```bash
  test pass!
  ```
