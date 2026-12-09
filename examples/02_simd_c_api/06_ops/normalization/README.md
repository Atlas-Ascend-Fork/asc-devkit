# LayerNorm样例

## 概述

本样例使用Ascend C C API实现FP32 LayerNorm，对输入的连续尾部维度进行归一化，并通过gamma和beta执行逐元素仿射变换，输出归一化结果y、均值mean和标准差倒数rstd。

样例采用先计算均值、再计算中心化方差的两遍归约，支持运行时多维shape、参数常驻、多核按行切分、核内动态分批及Ping/Pong Double Buffer流水。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

本样例固定使用`dav-3510`架构，仅支持NPU和仿真运行模式。

## 目录结构

```text
normalization
├── scripts
│   ├── gen_data.py                  # 生成输入数据和真值数据
│   └── verify_result.py             # 校验输出结果
├── CMakeLists.txt                   # 编译工程文件
├── layer_norm.asc                  # 常量、VF计算、Kernel及Host侧实现
├── tiling.h                        # Shape校验、分核及UB容量计算
├── README.md
└── README_en.md
```

## 样例描述

本样例适用于多行FP32数据分别进行LayerNorm的场景。每行先求均值，再将每个元素减去均值，对差值的平方求平均，得到总体方差，不进行无偏校正。方差加上epsilon后计算平方根倒数，再将中心化后的输入乘以该倒数和对应位置的gamma，最后加上beta。gamma和beta在所有行间共享，且二者都必须提供。除y外，每行还输出一个mean和一个rstd；不输出variance。

归一化可以覆盖最后一维，也可以覆盖连续的多个尾部维度，gamma、beta的shape必须与这些维度逐维一致。例如，输入为`[batch, sequence, hidden]`、参数shape为`[hidden]`时，每个`[batch, sequence]`位置独立处理一行；参数shape为`[sequence, hidden]`时，每个batch独立处理一行。将归一化维度展开为长度R，其余前缀维度展开为行数A，得到逻辑矩阵`[A,R]`。参数shape与输入shape完全相同时，整个输入作为一行处理，mean和rstd各含一个元素。

每行支持1到9504个元素，每批加载完整的若干行，不将一行拆给多个核或跨批次分段加载。行数不要求是核数或批次大小的整数倍，行长也不要求按向量长度对齐；末核、末批和尾列按有效范围处理。x、gamma、beta及全部输出均为FP32，不支持混合精度、缺省gamma/beta或超出整行UB容量的输入。epsilon默认为`1e-5`，必须为正的有限FP32值。

计算公式为：

$$
\mu_i=\frac{1}{R}\sum_{j=0}^{R-1}x_{i,j},\qquad
v_i=\frac{1}{R}\sum_{j=0}^{R-1}(x_{i,j}-\mu_i)^2
$$

$$
rstd_i=\frac{1}{\sqrt{v_i+\varepsilon}},\qquad
y_{i,j}=((x_{i,j}-\mu_i)\cdot rstd_i)\cdot\gamma_j+\beta_j
$$

中间计算使用FP32。均值和方差归约采用二的幂次缩放，方差直接归约中心化平方，不使用`E[x²]-E[x]²`。rstd使用除法、平方根、牛顿迭代及残差修正；仿射变换使用融合乘加指令。独立参考结果使用Torch的float64计算后保存为float32，校验时考虑FP32误差及均值舍入对归一化结果的影响。

**表1**  输入输出数据规格

| 数据 | 输入/输出 | 数据文件 | 数据类型 | 默认Shape | 说明 |
| --- | --- | --- | --- | --- | --- |
| x | 输入 | `data/input/x.bin` | float32 | `[13,1000]` | 支持运行时多维shape。 |
| gamma | 输入 | `data/input/gamma.bin` | float32 | `[1000]` | 与归一化尾部维度逐维匹配。 |
| beta | 输入 | `data/input/beta.bin` | float32 | `[1000]` | 与gamma同shape。 |
| y | 输出 | `data/output/y.bin` | float32 | `[13,1000]` | 与x同shape，紧密连续存放。 |
| mean | 输出 | `data/output/mean.bin` | float32 | `[13]` | Shape为输入的前缀维度，连续保存A个元素。 |
| rstd | 输出 | `data/output/rstd.bin` | float32 | `[13]` | 与mean同shape。 |
| golden | 真值 | `data/output/golden_{y,mean,rstd}.bin` | float32 | 与对应输出一致 | 独立Torch参考结果。 |

### 多核切分与UB布局

**按行分核。** 只沿A维切分，R维保持完整，各核不需要交换归约结果。`coreCount`默认取硬件可用Vector Core数，也可指定不超过硬件核数的正整数。Host先计算`blockFactor=ceil(A/coreCount)`，再计算实际启动核数`usedCores=ceil(A/blockFactor)`，不启动空核，因此实际核数可能少于指定核数。第k核从第`k*blockFactor`行开始，处理`min(blockFactor,A-k*blockFactor)`行，对应GM元素起点为`k*blockFactor*R`；核索引从0开始。各核覆盖连续、互不重叠的行区间。

**核内分批。** Host为所有核计算相同的批次容量B，即`a_factor`。每核在自己的行区间内顺序执行`ceil(本核行数/B)`批，第t批从本核第`t*B`行开始，处理`min(B,本核行数-t*B)`行。偶数批使用Ping槽，奇数批使用Pong槽。gamma和beta每核仅搬入一次，跨行、跨批次复用。x/y以及mean/rstd各有两份槽，variance仅有一份当前批次工作区。

**行对齐与临时空间。** FP32向量长度`V=64`，UB block为32字节、可容纳8个float。GM中的行紧密存放R个元素，UB行步长为`S=ceil(R/8)*8`。统计区容量按`T=ceil(B/8)*8`对齐。UB中顺序存放gamma、beta、x Ping/Pong、y Ping/Pong、mean Ping/Pong、rstd Ping/Pong和variance；gamma、beta、x双槽区、y双槽区之后各保留V个float的向量访问保护空间。

gamma和beta共占`2*S`个float，x/y四个槽共占`4*B*S`个float，mean/rstd四个槽加variance共占`5*T`个float，四处保护空间共占`4*V`个float。因此，UB精确占用为：

```text
usedBytes = 4 * (2*S + 4*B*S + 5*T + 4*V)
```

**确定批次容量。** 静态UB池固定为224 KiB，另预留8 KiB，要求硬件UB不少于232 KiB。Host在`1..min(blockFactor,65535)`范围内二分搜索满足上述容量条件的最大B；若B=1也无法容纳则报错，不切换为分段归约。计算A和R时分别检查维度乘积的uint32溢出，分配GM时另检查总字节数溢出。二维DMA仅搬运有效的R列，尾列由mask处理，UB对齐及保护空间不写回GM。y、mean、rstd在GM中各有64个float的尾部保护区，保存结果前检查保护区是否被覆盖，输出文件本身不包含保护区。

例如，输入为`[97,1000]`、gamma/beta为`[1000]`，指定3核时，得到`blockFactor=33`、`usedCores=3`。三个核分别处理第0–32行、第33–65行、第66–96行，行数为33、33、31。此时`S=1000`，二分搜索得到`B=13`、`T=16`，UB占用217344字节；B增加到14时需要233344字节，超过224 KiB。每核均执行3批，前两核的批次行数为13、13、7，最后一核为13、13、5。默认`[13,1000]`输入在可用核数不少于13时启动13核，每核仅处理1行、执行1批。

### 归约与Double Buffer流水

**表2**  归约分支

| R范围 | 计算路径 |
| --- | --- |
| 1–64 | 单向量求均值，再归约中心化平方。 |
| 65–128 | 两向量配对归约，尾部使用mask。 |
| 129–9504 | 以不大于R的最大2次幂为主段，将尾段折叠后按128元素配对生成局部和，再进行末级归约。 |

三种路径在VF外分发。长行按双向量尾折叠、单向量尾折叠及纯主段划分独立循环，最多64个局部和，循环内不判断归约模式。局部和临时复用当前y的UB区域，均值和方差先后使用该空间，并通过`VST_VLD`屏障保证可见性，归一化时再覆盖为最终y。归一化将前后半批行配对，共用gamma/beta寄存器加载，奇数尾行单独处理。

MTE2预取下一批输入与当前批计算重叠，`MTE2 → V`保证输入就绪，`V → MTE2`保护输入槽复用，`V → MTE3`保证输出可搬出，`MTE3 → V`保护y、mean和rstd槽复用。每核末尾执行全流水同步。常量、VF、Kernel和Host入口统一放在`layer_norm.asc`中，`tiling.h`通过显式`LayerNormConfig`接收配置，可独立包含。

## 编译运行

配置CANN环境变量，Python依赖为NumPy和CPU可用的Torch，不要求torch_npu：

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。数据脚本默认禁用Torch设备后端自动加载。

在本样例目录编译并运行：

```bash
mkdir -p build && cd build
cmake ..
make -j
python3 ../scripts/gen_data.py
./demo
python3 ../scripts/verify_result.py
```

默认生成并验证`[13,1000]`输入及y、mean、rstd三个输出。改变shape无需重新编译，例如指定3核执行上述分批示例：

```bash
python3 ../scripts/gen_data.py --shape 97,1000 --normalized-shape 1000
./demo 97,1000 1000 1e-5 data/input/x.bin data/input/gamma.bin data/input/beta.bin data/output/y.bin data/output/mean.bin data/output/rstd.bin 3
python3 ../scripts/verify_result.py
```

自定义参数顺序为`shape normalized_shape epsilon x.bin gamma.bin beta.bin y.bin mean.bin rstd.bin [cores]`，不指定cores时使用硬件核数。生成数据与执行时的shape、epsilon和文件路径应一致；数据脚本还支持`--pattern`、`--seed`和`--data-dir`，校验脚本可接收对应的数据目录。

### 编译选项与仿真

| 编译选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | 支持的NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | NPU运行或仿真；不支持CPU孪生调试模式。 |

仿真时，在样例根目录配置独立构建目录：

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
```

在`build/sim`中生成数据、运行`./demo`并校验结果，脚本路径分别使用`../../scripts/gen_data.py`和`../../scripts/verify_result.py`。两种模式均使用Device 0；仿真耗时不能作为硬件性能测量结果。

### 结果校验

Host检查y、mean和rstd的尾部保护区；数值精度须另行运行校验脚本，`guards=PASS`不代表精度校验通过。全部输出必须为有限值。mean使用`atol=rtol=2e-5`，rstd使用`atol=rtol=1e-4`；y在`atol=rtol=1e-4`的基础上增加均值舍入的条件误差项，具体计算见`scripts/verify_result.py`。校验失败时脚本返回非零退出码。
