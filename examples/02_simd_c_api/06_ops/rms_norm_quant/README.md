# RmsNormQuant标量量化样例

## 概述

本样例使用Ascend C C API实现RMSNorm与INT8标量量化融合计算。输入、gamma和scale为half类型，按gamma对应的尾部维度归一化，再乘标量scale并加INT8标量zeroPoint，输出INT8结果。

样例面向按尾部维度进行RMS归一化、并使用全局共享标量参数生成单路INT8输出的场景，采用参数复用、多核切分和Ping/Pong Double Buffer流水。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

本样例固定使用`dav-3510`架构，仅支持NPU和仿真运行模式。

## 目录结构

```text
rms_norm_quant
├── scripts
│   ├── gen_data.py                  # 生成输入数据和真值数据
│   └── verify_result.py             # 校验输出结果
├── CMakeLists.txt                   # 编译工程文件
├── rms_norm_quant.asc               # 共享常量、VF计算、Kernel及Host侧实现
├── tiling.h                         # Shape校验、分核及UB布局
├── data_utils.h                     # 二进制数据读写工具
├── README.md
└── README_en.md
```

## 样例描述

本样例适用于将多行FP16数据分别归一化后量化为INT8的场景。每行先计算平方均值，加上epsilon并求平方根倒数，再依次乘以该行输入、对应位置的gamma和标量scale，最后加上标量zeroPoint并转换为INT8。gamma在所有行间共享，同一组scale和zeroPoint用于整个输入；输出仅包含量化结果，不单独输出rstd。

归一化可以覆盖输入的最后一维，也可以覆盖连续的多个尾部维度，但gamma的shape必须与这些尾部维度逐维一致。例如，输入为`[batch, sequence, hidden]`、gamma为`[hidden]`时，每个`[batch, sequence]`位置独立处理一行；gamma为`[sequence, hidden]`时，每个batch独立处理一行。将这些尾部维度展开为长度R，将其余前缀维度展开为行数A，得到逻辑矩阵`[A,R]`。若gamma与输入shape完全相同，则整个输入作为一行处理。

每行长度支持1到16384，必须能够连同所需参数和临时空间放入UB。输入行数、行长不要求是核数、批次大小或向量长度的整数倍，末核、末批及末尾不足一个向量的数据均按实际有效范围处理。每批加载完整的若干行，不将同一行拆给多个核或多次分段加载。本样例不支持beta加法、第二路输出、逐通道scale或zeroPoint，也不支持用scale做除法。计算公式为：

$$
v_i=\frac{1}{R}\sum_{j=0}^{R-1}x_{i,j}^{2}+\varepsilon,\qquad
rstd_i=\frac{1}{\sqrt{v_i}}
$$

$$
q_{i,j}=((x_{i,j}\cdot rstd_i)\cdot\gamma_j)\cdot scale+zeroPoint
$$

$$
y_{i,j}=\operatorname{asc\_half2int8\_rn}
\left(\operatorname{asc\_float2half\_ro}(q_{i,j})\right)
$$

中间计算使用FP32。rstd按`Div → Sqrt → 牛顿迭代`顺序进行精度修正，方差为`+Inf`时选择`0`，为`0`时选择`+Inf`，不额外添加`max(v,0)`。量化乘加按公式顺序执行，不合并为FMA；FP32转FP16使用`asc_float2half_ro`，FP16转INT8使用`asc_half2int8_rn`，不添加显式clamp或改用截断舍入。

本样例使用默认的全局饱和配置（`USE_GLOBAL`且CAST饱和开启，参见[饱和策略](../../../../docs/zh/api/SIMD-API/c_api/spr/asc_set_saturation_strategy.md)及[饱和开关](../../../../docs/zh/api/SIMD-API/c_api/spr/asc_set_saturation_flag.md)），因此`asc_half2int8_rn`的指令选项`NO_SAT`不等于实际执行整数回绕。`dav-3510`设备验证中，有限溢出值限制到`[-128,127]`，`+Inf/-Inf/NaN`分别得到`127/-128/0`。数据生成脚本中的`np.clip`模拟该转换结果，Kernel没有额外执行clamp。

**表1**  输入输出数据规格

| 数据 | 输入/输出 | 数据文件 | 数据类型 | 默认Shape | 说明 |
| --- | --- | --- | --- | --- | --- |
| x | 输入 | `input/x.bin` | half | `[13,8192]` | 支持运行时多维shape。 |
| gamma | 输入 | `input/gamma.bin` | half | `[8192]` | 必须匹配x的尾部维度。 |
| scale | 输入 | `input/scale.bin` | half | `[1]` | 标量量化系数，默认2.25。 |
| zeroPoint | 输入 | `input/zero_point.bin` | int8_t | `[1]` | 标量量化偏置，默认-3。 |
| y | 输出 | `output/y.bin` | int8_t | `[13,8192]` | 与x同shape，紧密连续存放。 |
| golden | 真值 | `output/golden.bin` | int8_t | `[13,8192]` | 独立NumPy参考结果。 |

### 多核切分与UB布局

FP32向量长度`V=64`，UB block为32字节。支持`1≤R≤4V²=16384`，且整行及参数必须通过UB容量检查；计算A和R时，分别检查对应维度乘积的uint32溢出。epsilon默认`1e-6`，直接作为FP32参与计算，不额外限制必须为正。

**按行分核。** 只沿A维切分，R维始终保持完整，各核之间没有跨核归约。`coreCount`默认取硬件可用Vector Core数，也可以指定不超过硬件核数的正整数。Host先用`ceil(A/coreCount)`确定每个普通核的行数`blockFactor`，再用`ceil(A/blockFactor)`确定实际启动核数`usedCores`，不启动没有数据的空核。因此，实际核数可能少于指定核数。核索引k从0开始，第k核从第`k*blockFactor`行开始，处理`min(blockFactor, A-k*blockFactor)`行；对应GM元素起点为`k*blockFactor*R`，所有核覆盖连续且互不重叠的行区间。

**表2**  分核和分批参数

| 参数 | 计算方式 | 说明 |
| --- | --- | --- |
| blockFactor | `ceil(A/coreCount)` | 每个非尾核分配的行数。 |
| usedCores | `ceil(A/blockFactor)` | 实际启动核数。 |
| blockTail | `A-(usedCores-1)*blockFactor` | 尾核实际行数。 |
| rAlign | `ceil(R/V)*V` | UB行步长，GM中无padding。 |
| fold | `2^floor(log2(ceil(R/16)*16-1))` | 二分归约折叠点，Host使用整数运算求取。 |
| B | 按UB容量反推并限制到每核行数 | 每批行数，最后一批按实际剩余行数处理。 |

**核内按批处理。** 每个核使用相同的批次容量B，在自己的行区间内顺序执行`ceil(本核行数/B)`批。第t批从本核第`t*B`行开始，实际行数为`min(B, 本核行数-t*B)`，最后一批不补齐逻辑行。批次0、2、4等使用Ping槽，批次1、3、5等使用Pong槽；每个槽最多容纳B条完整行。gamma、scale和zeroPoint在每核开始时各搬入一次，并在该核所有批次间复用。

**UB空间组成。** GM中的每行紧密存放R个元素，搬入UB后行步长向上对齐为`rAlign=ceil(R/V)*V`。各区按gamma、scale、zeroPoint、x Ping/Pong、y Ping/Pong、partial和rstd的顺序连续排布，起始地址均按32字节对齐。gamma占`2*rAlign`字节，scale和zeroPoint各预留32字节；两个FP16输入槽合计占`4*B*rAlign`字节，两个INT8输出槽合计占`2*B*rAlign`字节。partial和rstd是当前批次共享的FP32临时区，不各自设置Ping/Pong两份。令`P=ceil((fold/V)/V)*V`，当`R≤128`时不需要partial、P取0；其余情况下partial占`4*B*P`字节，rstd占`4*ceil(B/V)*V`字节。总占用为：

```text
usedBytes = 2*rAlign + 64 + 6*B*rAlign + 4*B*P + 4*ceil(B/V)*V
```

**根据容量确定B。** 可用容量C取`min(248 KiB, hardwareUB-8 KiB)`。Host先预估固定开销`F=2*rAlign+64+4*V`和每行开销`D=6*rAlign+4*P+4`，将`floor((C-F)/D)`、`blockFactor`和65535三者的最小值作为初始B，再按上面的精确布局检查；若仍超出C则逐行减小B。固定开销已超限或连一行都无法容纳时，报错而不启动计算。二维DMA仅在紧密GM行与对齐UB行之间搬运有效数据，向量尾列使用mask，UB中的padding不写回GM。

例如，输入为`[97,8192]`、gamma为`[8192]`，指定3核，硬件UB为256 KiB时，得到`A=97`、`R=8192`、`blockFactor=33`，实际启动3核。三个核分别处理第0–32行、第33–65行、第66–96行，行数为33、33、31。此时`rAlign=8192`、`fold=4096`、`P=64`，由UB容量得到`B=4`，总占用为214336字节。前两个核各执行9批，前8批每批4行、末批1行；最后一个核执行8批，前7批每批4行、末批3行。默认`[13,8192]`输入在可用核数不少于13时则启动13核，每核处理1行、执行1批。

### 归约与Double Buffer流水

**表3**  归约分支

| R范围 | 计算路径 |
| --- | --- |
| 1–64 | 单向量平方后ReduceSum。 |
| 65–128 | 两向量分别平方，尾部清零，相加后ReduceSum。 |
| 129–8192 | 二分折叠、局部和、单向量收尾。 |
| 8193–16384 | 二分折叠、局部和、两向量相加后收尾。 |

四种路径在VF外通过模板分发，局部和存取间使用`VST_VLD`同步。x/y各使用两套Buffer，MTE2预取下一批与当前批计算、搬出重叠，槽复用前通过`MTE3 → MTE2`事件保证生命周期。

共享常量、VF计算、Kernel及Host运行入口统一放在`rms_norm_quant.asc`。`tiling.h`独立定义tiling结构和Host计算函数，通过`RmsNormQuantConfig`显式接收向量宽度与UB限制，不依赖主文件中的全局常量或包含顺序。

## 编译运行

配置CANN环境变量，需要Python 3及NumPy：

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。

在本样例目录编译并运行：

```bash
mkdir -p build && cd build
cmake ..
make -j
python3 ../scripts/gen_data.py
./demo
python3 ../scripts/verify_result.py
```

在构建目录运行量化边界回归，覆盖四种归约分支、非对齐尾部、RINT舍入、有限溢出、Inf/NaN及零方差。定向用例要求输出完全一致：

```bash
python3 ../tests/quantization_test.py ./demo
```

默认使用`dav-3510`架构、NPU运行模式和Device 0。仿真使用独立构建目录，在样例根目录执行：

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
cd build/sim
python3 ../../scripts/gen_data.py
./demo
python3 ../../scripts/verify_result.py
```

仿真耗时不能作为硬件性能结果。以下动态shape命令在前述NPU构建目录`build`中执行。

动态shape示例，在build目录执行：

```bash
python3 ../scripts/gen_data.py --x-shape 2,3,16,32 --gamma-shape 16,32
./demo 2,3,16,32 16,32 input output 1 1e-6
python3 ../scripts/verify_result.py
```

运行参数为`demo [x_shape gamma_shape input_dir output_dir [cores [epsilon]]]`，shape使用逗号分隔。不指定核数时查询硬件核数，输入数据长度必须与shape一致，输出目录由数据生成脚本创建。

**表4**  编译选项

| 编译选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | 指定NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 选择NPU或NPU仿真模式。 |

校验脚本比较全部INT8输出并检查文件长度。随机用例仅允许转换前FP32值在`±2e-6*max(1,abs(q))`误差区间内引起的量化边界差异，数量不超过`max(1,N/10000)`并单独报告；定向用例要求完全一致。Host同时检查Device输出前后各256字节保护区。默认数据校验成功时输出：

```text
PASS: 106496 INT8 outputs; exact=106496, bounded reduction-boundary differences=0
```
