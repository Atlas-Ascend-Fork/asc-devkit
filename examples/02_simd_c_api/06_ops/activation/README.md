# Activation样例

## 概述

本样例使用Ascend C 语言扩展层 C API实现bfloat16_t（BF16）类型的SiLU、GELU、SwiGLU和GeGLU逐元素激活。支持运行时指定激活类型和1～4维连续输入，由多个Vector核（AIV）各自处理一段数据；核内通过双缓冲衔接数据搬运与矢量计算。GELU和GeGLU按Erf公式计算，不使用tanh近似。SwiGLU和GeGLU接收两个独立且shape相同的张量，核函数不拆分输入的最后一维。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

本样例固定使用`dav-3510`架构，仅支持NPU和仿真运行模式。

## 目录结构

```text
activation
├── scripts
│   ├── gen_data.py          # 可选：生成BF16输入和PyTorch参考结果
│   └── verify_result.py     # 可选：校验二进制输出文件
├── CMakeLists.txt           # 编译工程文件
├── activation.asc           # 寄存器计算、核函数和Host入口
├── tiling.h                 # 参数解析、多核切分与分块配置
├── README.md
└── README_en.md
```

## 样例描述

输入按连续存储顺序展平成一串元素，每个元素独立计算，输出保持输入shape和顺序。单输入模式将输入记为g；门控模式接收gate（g）和up（u），先对g计算激活，再逐元素乘u。不支持up广播、非连续输入、矩阵乘、偏置或反向计算。

**表1**  输入输出数据规格

| 数据 | 输入/输出 | 数据类型 | 默认Shape | 说明 |
| --- | --- | --- | --- | --- |
| g / gate | 输入 | bfloat16_t | `[32,128]` | 四种激活都使用。 |
| up | 输入 | bfloat16_t | 与gate相同 | 仅SwiGLU和GeGLU参与计算。 |
| output | 输出 | bfloat16_t | 与gate相同 | 逐元素结果，不改变布局。 |
| 参考结果 | 校验 | double计算后舍入为bfloat16_t | 与output相同 | Host根据实际BF16输入生成，不参与Device计算。 |

shape可为1～4维，各维必须为正整数，总元素数E必须满足`1≤E≤INT32_MAX`。每个核要求至少104 KiB UB，其中96 KiB为静态数据缓冲区，另预留8 KiB。默认运行`silu`，Host生成输入、启动计算并校验全部输出，无需准备数据文件。

### 计算公式与BF16舍入

令sigmoid和四种激活的数学公式为：

$$
\operatorname{sigmoid}(g)=\frac{1}{1+\exp(-g)}
$$

$$
\begin{aligned}
\operatorname{SiLU}(g)&=g\cdot\operatorname{sigmoid}(g),\\
\operatorname{GELU}(g)&=\frac{g}{2}\left(1+\operatorname{erf}\left(\frac{g}{\sqrt{2}}\right)\right),\\
\operatorname{SwiGLU}(g,u)&=\operatorname{SiLU}(g)\cdot u,\\
\operatorname{GeGLU}(g,u)&=\operatorname{GELU}(g)\cdot u.
\end{aligned}
$$

实际实现将BF16输入转换为FP32后计算，但不仅在最终输出时舍入。以下中间舍入也是本样例的数值行为，不保证与全程FP32计算后仅转换一次的结果逐位一致：

- SiLU和SwiGLU：FP32计算sigmoid，将sigmoid结果按最近偶数舍入转为BF16，再转回FP32与g相乘；SwiGLU继续乘u，最后才将输出转为BF16。
- GELU和GeGLU：先计算`g*0.7071067811865476f`，转为BF16后再转回FP32；计算Erf，再做一次相同舍入；随后依次计算`erf+1`、`g*0.5`及两者的乘积。GeGLU继续乘u，最后将输出转为BF16。
- Erf分段计算：按输入绝对值与`0x1.00c1fcp+0f`（FP32位模式`0x3F8060FE`）比较，选择两个多项式计算路径之一。两个路径都在寄存器中计算，由比较掩码和`asc_select`选取结果。代码保留乘法和加法顺序，不改写为融合乘加或tanh公式。

中间舍入通过以下函数完成，使用[asc_float2bfloat16_rn](../../../../docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_float2bfloat16.md)转换后再扩展：

```cpp
asc_float2bfloat16_rn(rounded, value, mask, ASC_POSITION_EVEN);
asc_bfloat162float(value, rounded, mask, ASC_POSITION_EVEN);
```

内置输入及数据脚本覆盖g的`[-16,16]`、零附近和Erf分段边界附近数据，u覆盖`[-4,4]`。不承诺上述范围之外以及NaN、Inf输入的精度或特殊值语义；结果校验要求输出为有限值。

### 多核切分与尾核处理

**每个Vector核处理一个连续区间。** Host读取硬件Vector核数，也可由运行参数指定不超过硬件数量的正整数核数C。为避免小输入启动过多核，先按每4096个元素分配一个核，再将每核区间长度向上对齐到64个元素。具体计算为：

```text
wanted = min(C, ceil(E / 4096))
vectors = ceil(E / 64)
block = ceil(vectors / wanted) * 64
used = ceil(E / block)
tile = min(block, 8192)
```

实际启动used个核。编号k从0开始，负责从`k*block`起的`min(block,E-k*block)`个元素；只有最后一个核可能不足block。核内按tile分批，最后一批只处理剩余元素。尾核有效长度直接由E和核起点计算，不额外传递可推导的尾核参数。

例如，E为10001、指定C为4时，wanted为3，vectors为157，block为3392，实际启动3个核。三个核分别处理`[0,3392)`、`[3392,6784)`、`[6784,10001)`，有效元素数为3392、3392和3217，tile均为3392。最后17个元素由向量掩码控制，不转成逐元素标量计算。

每次向量函数（Vector Function，VF）迭代处理64个FP32元素，独立的remaining计数用于更新有效元素掩码；最后不足64个元素时，只写回有效位置。GM与UB之间也只搬运有效字节，Host无需对输入文件或输出shape补齐。

### UB布局与双缓冲

数据经过外部存储（Global Memory，GM）、Unified Buffer（UB）和寄存器三个层级。MTE2数据搬运流水负责GM到UB，矢量计算流水V执行向量函数，MTE3数据搬运流水负责UB到GM。相关定义见[Reg矢量计算编程](../../../../docs/zh/guide/programming_guide/programming_model/ai_core_simd_programming/c_pointer_programming/reg_vector_computation.md)。

**gate、up和output各分配两份缓冲区，交替使用。** 设每份容纳t个BF16元素，`t=tile`，则每份占`2*t`字节。每个核的UB起始布局如下：

**表2**  每核UB数据布局

| 区域 | 字节偏移 | 两份缓冲区总容量 | 用途 |
| --- | --- | --- | --- |
| gate | 0 | `4*t`字节 | 当前批和下一批输入。 |
| up | `4*t` | `4*t`字节 | 门控激活的第二路输入；单输入模式保留空间但不搬运up。 |
| output | `8*t` | `4*t`字节 | 当前批和前一批输出。 |

每类区域中，第0份从区域起点开始，第1份位于起点后`2*t`字节处。t最大8192，六份共`12*8192=98304`字节，即96 KiB。默认shape有4096个元素，t为4096，实际布局使用前48 KiB，但静态数组仍分配96 KiB；t随每核任务量变化，不根据UB容量动态扩大。

**先发起下一批输入搬运，再计算当前批。** 首批输入先搬入第0份缓冲区；处理第j批时，使用编号`j%2`的缓冲区，并预先发起第j+1批输入搬运。这样在处理多批数据时，MTE2可以与当前批矢量计算和输出搬运重叠，不必每批都先完成全部搬运再开始计算。

缓冲区复用依赖[核内同步](../../../../docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md)，不需要不同Vector核之间同步：

- MTE2到V：输入搬入完成，才允许当前向量函数读取。
- V到MTE3：输出计算完成，才允许搬出。
- MTE3到MTE2：复用同一编号前，等待之前输出搬完，避免覆盖仍在使用的数据。

每份缓冲区使用独立事件ID；核结束前调用`asc_sync`等待未完成操作。例如，E为65537并指定单核时，block为65600、t为8192，共处理9批，前8批各8192个元素，最后1批仅1个元素，反复交替使用两份缓冲区。单批小输入走相同代码，但没有后续批可供重叠，不能据此宣称同样的性能收益。

## 性能优化方式

- **整条表达式融合**：指数、倒数、Erf和可选的门控乘法在同一个向量函数（VF）中完成，中间结果驻留寄存器，避免将各步结果反复写入GM或UB。门控模式在激活后直接乘up，不额外生成激活中间张量。
- **编译期路径选择**：GELU/SiLU与门控/非门控由模板参数组合，分别编译为四条计算路径；VF向量循环内没有运行时激活类型判断，单输入模式不加载up。
- **多核连续分块**：根据总元素数和可用Vector核数计算连续区间，约每4096个元素增加一个核，避免小输入启用过多核；大输入由多个核共同处理。分核公式和尾核示例见“多核切分与尾核处理”。
- **双缓冲预取**：gate、up和output分开存储，各有两份缓冲区交替使用；在计算当前批之前发起下一批输入搬运，使多批数据的搬入、计算和搬出有机会重叠。显式关闭编译器自动同步，通过核内事件控制数据就绪和缓冲区复用；单批输入没有后续批可供重叠。具体布局和同步关系见“UB布局与双缓冲”。
- **按任务长度分块与尾部掩码**：每批长度随核任务量变化，按64个元素对齐，最大8192个元素；不足一个向量的尾部由有效元素掩码处理，不退化为逐元素标量计算。搬运和写回只覆盖有效字节，不要求Host补齐数据；静态UB分配仍为96 KiB，不随分块长度缩小。
- **便于生成硬件循环**：VF采用从0开始、每次加1的`uint16_t`计数，最多128次迭代（8192/64）；常量1及Erf使用的ln(2)在循环外生成，避免重复计算。这样的循环组织便于编译器生成硬件循环，但是否生成应以编译结果为准。

上述说明描述当前实现减少重复计算、搬运及等待的方式，不代表已测得特定加速比。

## 编译运行

配置CANN环境变量：

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}`通常为root用户的`/usr/local/Ascend`或非root用户的`${HOME}/Ascend`。

在样例目录执行，无需单独生成数据：

```bash
mkdir -p build && cd build
cmake ..
make -j
./demo
```

默认运行Device 0上的SiLU，shape为`[32,128]`。运行参数为`demo [activation shape [cores]]`，activation为`silu`、`gelu`、`swiglu`或`geglu`，shape用逗号分隔。cores可省略，指定时必须为正整数且不超过硬件Vector核数；实际用核数仍按输入大小计算。

```bash
./demo gelu 65
./demo swiglu 2,3,17,65
./demo geglu 65537 1
```

**表3**  编译选项

| 编译选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | 指定NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | NPU或仿真模式；仿真使用独立build目录配置。 |

仿真使用独立构建目录，在样例根目录执行：

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
./build/sim/demo
```

构建使用默认优化配置，并设置`--cce-auto-sync=off`，由代码显式安排同步。仿真耗时不能作为硬件性能结果。

### 执行结果

运行`./demo`后，程序自动生成输入和参考结果，并校验全部输出。执行结果如下，说明精度对比成功。校验失败时输出`test failed!`并返回非零退出码。

```text
test pass!
```

### 可选文件输入

如需使用文件输入，在安装CPU PyTorch和NumPy的环境中，于build目录执行：

```bash
python3 ../scripts/gen_data.py --activation geglu --shape 32,128 --data-dir data
./demo --files geglu 32,128 data/input/gate.bin data/input/up.bin data/output/output.bin
python3 ../scripts/verify_result.py data/output/output.bin data/output/golden.bin --shape 32,128
```

输入和输出文件均为连续BF16数据，长度须与shape一致；单输入模式也需提供up文件。数据生成脚本会创建所需目录，校验脚本显示`PASS`即表示通过。
