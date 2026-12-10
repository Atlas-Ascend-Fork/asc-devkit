# 矢量计算多核Tiling切分策略样例

## 概述

本样例以两个一维Tensor相加`z = x + y`为例，演示Host侧的多核与核内Tiling切分。Host根据数据量计算切分参数、选择对应的Tiling结构体并调用模板核函数`add_custom`，Device使用Ascend C C API完成计算。

样例固定启动8个逻辑Vector block，核内主块包含3200个`half`元素。一个32B DataBlock包含16个`half`元素。四种数据量均按DataBlock对齐。

## 支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构

```text
00_vector_tiling_strategy/
├── scripts/
│   ├── gen_data.py                // 生成输入和golden数据
│   └── verify_result.py           // 校验输出数据
├── CMakeLists.txt                 // 编译配置
├── data_utils.h                   // 输入输出文件工具
├── vector_tiling_strategy.asc     // 样例实现和调用入口
├── README.md                      // 中文说明文档
└── README_en.md                   // 英文说明文档
```

## 场景详细说明

输入`x`、`y`和输出`z`均为ND格式、`half`类型。通过编译选项`SCENARIO_NUM`选择四种数据量场景。以下长度均以`half`元素计。

<a name="scenario0-main-tile-only"></a>

### 场景0：主块均分

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `x` | `[1, 256000]` | `half` |
| 输入 | `y` | `[1, 256000]` | `half` |
| 输出 | `z` | `[1, 256000]` | `half` |

8个核各处理32000个元素，即10个主块，无尾块。

<a name="scenario1-main-tile-tail-block"></a>

### 场景1：尾块均分

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `x` | `[1, 260096]` | `half` |
| 输入 | `y` | `[1, 260096]` | `half` |
| 输出 | `z` | `[1, 260096]` | `half` |

8个核各处理32512个元素，即10个主块和512个元素的尾块。

<a name="scenario2-main-tile-tail-core"></a>

### 场景2：尾核切分

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `x` | `[1, 256064]` | `half` |
| 输入 | `y` | `[1, 256064]` | `half` |
| 输出 | `z` | `[1, 256064]` | `half` |

前4个整核各处理32016个元素，即10个主块和16个元素的尾块；后4个尾核各处理32000个元素，即10个主块，无尾块。

<a name="scenario3-tail-block-tail-core"></a>

### 场景3：尾核尾块切分

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `x` | `[1, 258112]` | `half` |
| 输入 | `y` | `[1, 258112]` | `half` |
| 输出 | `z` | `[1, 258112]` | `half` |

前4个整核各处理32272个元素，即10个主块和272个元素的尾块；后4个尾核各处理32256个元素，即10个主块和256个元素的尾块。

## Host侧Tiling计算过程

Host以`totalLength`为输入，依次计算主块数量、尾块长度和整核、尾核的切分参数。

1. 将总长度按DataBlock对齐。

   ```cpp
   totalLengthAligned = AlignUp(totalLength, alignNum);
   ```

2. 先在所有核上分配相同数量的主块。若`mainTileRemainder`为0，构造`MainTileOnlyTiling`，进入场景0。

   ```cpp
   mainTileNum = totalLengthAligned / (numBlocks * mainTileLength);
   mainTileRemainder = totalLengthAligned % (numBlocks * mainTileLength);
   ```

3. 将剩余数据按DataBlock分配给各核，形成等长基础尾块。

   ```cpp
   tailBlockNumEachCore = mainTileRemainder / (numBlocks * alignNum);
   remainingTailLength = mainTileRemainder % (numBlocks * alignNum);
   baseLastTileLength = tailBlockNumEachCore * alignNum;
   baseLength = mainTileNum * mainTileLength + baseLastTileLength;
   ```

4. 若`remainingTailLength`为0，所有核处理`baseLength`个元素，构造`MainTileWithTailBlockTiling`，进入场景1。

5. 将最后剩余的DataBlock分配给前`formerNum`个整核，每个整核比尾核多处理一个DataBlock。

   ```cpp
   formerNum = remainingTailLength / alignNum;
   formerLength = baseLength + alignNum;
   tailLength = baseLength;
   ```

6. 根据基础尾块是否存在选择结构体。`tailBlockNumEachCore`为0时，构造`MainTileWithTailCoreTiling`，进入场景2；否则构造`TailBlockAndTailCoreTiling`，进入场景3。若整核尾块长度恰好达到一个主块，则合并为主块并将该尾块长度置0。

Host将选定的结构体传给对应模板实例的`add_custom`。均分时，核`b`的GM起始偏移为`b * blockLength`；非均分时，整核偏移为`b * formerLength`，尾核偏移为`formerNum * formerLength + (b - formerNum) * tailLength`。偏移均以元素为单位。Device根据Tiling参数定位各核数据，依次处理主块和尾块。

## 编译与运行

### 配置环境变量

请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

### 运行样例

在样例根目录执行以下命令。

```bash
SCENARIO_NUM=0  # 设置场景编号
mkdir -p build && cd build  # 创建并进入build目录
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=npu -DSCENARIO_NUM=${SCENARIO_NUM}  # 配置NPU运行模式
make -j  # 编译工程
python3 ../scripts/gen_data.py -scenarioNum=${SCENARIO_NUM}  # 生成测试输入数据和golden数据
./demo  # 执行样例
python3 ../scripts/verify_result.py output/output.bin output/golden.bin -scenarioNum=${SCENARIO_NUM}  # 验证输出结果是否正确
```

使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数，示例如下：

> **注意：** 切换编译模式前需清理CMake缓存，可在build目录下执行`rm CMakeCache.txt`后重新运行CMake。

```bash
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=sim -DSCENARIO_NUM=${SCENARIO_NUM}  # 配置NPU仿真模式
make -j  # 编译工程
```

### 编译选项

| 选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | 指定NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 选择NPU运行或NPU仿真模式。 |
| `SCENARIO_NUM` | `0`、`1`、`2`、`3` | 选择编译场景，默认为`0`。 |

## 运行结果

输出结果与golden数据一致时，校验脚本输出如下信息：

```bash
test pass!
```
