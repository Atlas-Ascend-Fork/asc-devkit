# FlashAttention样例

## 概述

本样例使用Ascend C C API实现BF16因果FlashAttention，Q、K、V和O均采用连续`[B,N,S,128]`布局，其中B为批次数，N为注意力头数，S为序列长度，128为每个头的维度。支持运行时配置B、N和S，通过Cube核与Vector核协作分块完成计算，不在外部存储（Global Memory，GM）中保存完整注意力矩阵。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

本样例固定使用`dav-3510`架构，仅支持NPU和仿真运行模式。

## 目录结构

```text
attention
├── CMakeLists.txt                   # 编译工程文件
├── flash_attention.asc             # 公共辅助函数、AIC/AIV计算及Host入口
├── tiling.h                        # 共享类型、分核及片上存储布局
├── README.md
└── README_en.md
```

## 样例描述

本样例用于多头自注意力计算。Q、K、V分别表示查询、键和值，三者的批次数B、注意力头数N和序列长度S相同，每个头的维度固定为128。下文“一行Q”表示一个序列位置的128个查询分量。每行Q只关注同一批次、同一注意力头中当前位置及之前的K，不能关注未来位置。样例只输出O，不输出注意力权重或Softmax统计量。

输入输出均为BF16，矩阵乘累加、Softmax状态及输出累加使用FP32。scale默认为`1/sqrt(128)`，也支持其他非零有限FP32值，包括负值。序列长度不要求是128的整数倍，尾块在片上补齐并按有效行列计算，不要求Host给Q/K/V补齐。B、N、S必须为正整数，并满足`B*N*S≤131072`。不支持Q/K/V头数不同的分组查询注意力（GQA）和多查询注意力（MQA）、不同Q/K序列长度、非因果模式、额外注意力掩码、位置编码、分页注意力、量化、随机丢弃（Dropout）及反向计算。

对每个批次和注意力头，数学行为为：

$$
s_{i,j}=scale\cdot\sum_{d=0}^{127}Q_{i,d}K_{j,d},\qquad
p_{i,j}=\frac{\exp(s_{i,j})}{\sum_{k=0}^{i}\exp(s_{i,k})}\quad(0\leq j\leq i)
$$

$$
O_{i,d}=\sum_{j=0}^{i}p_{i,j}V_{j,d}
$$

实际计算以128行Q和128行K/V为块，分块更新Softmax和输出，不构造完整的`S×S`矩阵。块内指数值在参与第二次矩阵乘前转换为BF16，分母仍由FP32指数值累加，最终结果经FP32除法后转为BF16，因此不保证与一次性高精度公式逐位一致。

**表1**  输入输出数据规格

| 数据 | 输入/输出 | 数据类型 | 默认Shape | 说明 |
| --- | --- | --- | --- | --- |
| Q、K、V | 输入 | BF16 | `[1,2,257,128]` | Host生成确定性数据，先舍入到BF16再上传。 |
| O | 输出 | BF16 | `[1,2,257,128]` | 与输入同shape，按BNSD紧密连续存放。 |
| scale | 参数 | FP32 | 标量 | 非零有限值，默认为`1/sqrt(128)`。 |
| 参考结果 | 校验 | double | 与O对应 | 使用实际BF16输入计算因果Softmax参考值，不参与核内计算。 |

### 计算流程与术语

每个Cube核（AIC）与两个Vector核（AIV）协作。一次任务处理128行Q，并分批读取它们能够关注的K/V，每批最多128行：

1. Cube核计算`Q*Kᵀ`，得到当前块的注意力分数；Vector核再乘以scale。
2. Vector核更新Softmax的最大值和指数和，并生成参与下一次矩阵乘的BF16指数值，代码中记为P。这里的P尚未除以Softmax分母，不等同于公式中的归一化权重p。
3. Cube核计算`P*V`；Vector核将结果累加到当前Q块的输出中。
4. 所有可见K/V块处理完后，Vector核将累加结果除以Softmax分母，转换为BF16并写回外部存储（Global Memory，GM）。

L1、L0A、L0B和L0C Buffer（缓冲区）服务于矩阵计算；Unified Buffer（UB）存放矢量计算的中间数据；向量函数（Vector Function，VF）在寄存器上完成矢量计算。下文的存储、双缓冲和同步说明沿用Ascend C文档用语，可结合[内存层级](../../../../docs/zh/guide/programming_guide/programming_model/ai_core_simd_programming/c_pointer_programming/c_programming_overview.md#内存层级)及[基于Mutex实现多流水同步](../../../../docs/zh/guide/programming_guide/advanced_programming/advanced_kernel_programming/intra_core_sync/mutex_multi_pipeline_sync.md)阅读。

### 多核切分与Cube核、Vector核分工

**每个任务计算一个Q块的完整输出。** Q块高`br=128`，K/V块高`bc=128`，每个批次、每个注意力头包含`tr=ceil(S/128)`个Q块，任务总数为`T=B*N*tr`。请求核数为0或未指定时使用硬件可用Cube核数；否则使用指定值且不能超过硬件核数。实际使用`C=min(T,请求或硬件核数)`个Cube核，不分配无任务的核。核函数通过`__mix__(1,2)`配置每个Cube核与两个Vector核协作，下面以Cube核编号说明任务分配。

编号为k的Cube核及与其协作的两个Vector核处理任务`k,k+C,k+2C,...`，不是处理一个连续区间。任务编号先按批次、注意力头展开，再按Q块展开，代码中的索引关系为：

```cpp
const uint32_t batchHeadIdx = taskId / data.tr;
const uint32_t tileIdx = taskId % data.tr;
const uint32_t kvTileCount = GetKvTileCount<CAUSAL_MASK>(data, tileIdx);
```

其中`batchHeadIdx=b*N+n`，Q/O元素起点为`((b*N+n)*S+tileIdx*128)*128`。从0开始编号的第q个Q块只读取K/V块`0..q`，即`q+1`块；后面的整块都对应未来位置，可以直接跳过。越靠后的Q块要处理的K/V块越多，因此采用间隔分配，让不同Cube核分别承担较早和较晚的Q块，减轻工作量不均衡，但不保证任意shape下各核耗时相同。

例如，默认`[1,2,257,128]`的每个注意力头有3个Q块，共6个任务。若指定2个Cube核，第0个核处理任务0、2、4，即第0个注意力头的Q块0、2，以及第1个注意力头的Q块1；第1个核处理任务1、3、5。两者各处理6个K/V块。序列末块仅有1行有效Q，仍按固定块进行矩阵乘，但只由第一个Vector核写回1行，第二个Vector核不写回无效行。

**两个Vector核各负责64行Q。** Cube核完成`Q*Kᵀ`后，通过FIX流水搬运矩阵乘结果，分别送入两个Vector核的UB，每个Vector核负责64行Q。每个FP32向量寄存器的64个元素分别对应这64行Q；循环读取K的各行时，同时更新64行Q的最大值和指数和，不必逐行执行向量内归约。两个Vector核分别生成P并写入L1，供Cube核计算`P*V`；计算结果仍按相同的64行划分交给两个Vector核累加，各自维护输出，不需要与其他Cube核负责的任务合并结果。

### 片上存储与UB布局

每份缓冲区是一段固定大小的存储空间。双缓冲表示为同一类数据分配两份空间，交替用于搬运和计算；需要等待较晚阶段读取的数据则分配更多份，按编号循环复用。这里的份数表示实际分配的空间数量，不是计算轮数。随S增长只增加任务和K/V块数量，不扩大每个核使用的缓冲区。所有地址由`tiling.h`计算，Host检查容量后启动计算。

**表2**  每个Cube核的矩阵存储

| 存储 | 区域与缓冲区份数 | 实际占用 | 用途 |
| --- | --- | --- | --- |
| L1 | P五份160 KiB、K双缓冲64 KiB、Q双缓冲64 KiB、V五份160 KiB | 448 KiB | Q只搬入一次；P和V保留到对应的第二次矩阵乘完成读取。 |
| L0A | 双缓冲 | 64 KiB | 两次矩阵乘的左操作数。 |
| L0B | 双缓冲 | 64 KiB | 两次矩阵乘的右操作数。 |
| L0C | 四份 | 256 KiB | 交错存放`Q*Kᵀ`和`P*V`的FP32结果，通过FIX流水搬出。 |

L1按P、K、Q、V顺序排布，对应起始偏移为0、160、224、288 KiB。L0A/L0B以矩阵乘操作序号除以2的余数选择缓冲区，L0C以同一序号除以4的余数选择缓冲区。这里不能直接用K/V块号代替矩阵乘操作序号，因为每个K/V块都涉及两次矩阵乘，且两类矩阵乘交错执行。

Q/K/V通过MTE2数据搬运流水从GM搬入L1，同时由连续的ND格式转换为矩阵计算需要的NZ分形格式；不足128行时在L1补零。Q每任务仅搬入一次，供所有K/V块复用；K使用双缓冲接续搬入，V使用五份缓冲区，保留到对应的`P*V`计算读取它。L1到L0的搬运按矩阵乘需要使用转置接口，不另在GM中生成转置副本，减少额外搬运和中间存储。

**表3**  每个Vector核的UB布局（区域名对应代码变量）

| 区域 | 字节偏移 | 容量 | 用途 |
| --- | --- | --- | --- |
| S双缓冲 | 0 | 65536字节 | 每份`128×64`个FP32分数；同一行K对应的64行Q分数连续存放。此处S是代码中的分数缓冲区名，不是序列长度。 |
| deltaO双缓冲 | 65536 | 65536字节 | 每份`64×128`个FP32值，保存当前K/V块的`P*V`结果。 |
| OAcc双缓冲 | 131072 | 65536字节 | 每份`64×128`个FP32值，累加已处理K/V块的输出，最终复用为BF16输出。 |
| PWork双缓冲 | 196608 | 33024字节 | 每份可容纳`64×129`个BF16值，保存P及格式转换所需的补齐空间。 |
| m | 229632 | 256字节 | 64行Q各一个FP32最大值。 |
| l | 229888 | 256字节 | 64行Q各一个FP32 Softmax分母。 |
| alpha五份 | 230144 | 1280字节 | 每份保存一个K/V块对应的64个FP32缩放系数，保留到该块的输出累加完成。 |

每个Vector核合计使用231424字节，即226 KiB；m和l按Q行数存储，不为每行输出的128个分量重复保存。资源约束为至少512 KiB L1、64 KiB L0A、64 KiB L0B、256 KiB L0C、248 KiB UB；其中Host查询L1和UB，L0布局按目标架构固定容量检查。Q、K、V、O之外不分配GM工作区。

### 分块更新Softmax与数值稳定性

**读入一块K/V，就更新一次已有结果。** 这种逐块更新Softmax的方式也称为在线Softmax。对新K块的有效分数s，每行Q保存三个状态：已处理分数的最大值m、指数和l，以及尚未除以分母的输出累加值A（代码中为OAcc）：

$$
m'=\max(m,\max_j s_j),\quad \alpha=\exp(m-m'),\quad
E_j=\exp(s_j-m')
$$

$$
l'=\alpha l+\sum_j E_j,\qquad
A'=\alpha A+\operatorname{BF16}(E)V,\qquad O=A/l
$$

首块直接初始化状态，不读取旧m、l和A；后续块用alpha缩放之前累积的分母和输出，再加入当前块的结果。这样即使新块出现更大的分数，也能继续使用之前的计算结果。指数计算前减去当前最大值，避免直接对很大的正数求指数。实现用`asc_madd`完成分母和输出的乘加更新，每次处理两行Q的输出，复用控制和加载操作。该方法减少中间矩阵的GM读写及存储，不代表注意力计算量变为线性。

**同时处理四行K，减少连续更新同一变量的等待。** 最大值和指数和各使用四组独立变量，一次循环处理四行K，最后合并结果；不足四行的尾部单独处理。首块与后续块、对角块与非对角块在进入向量函数前选择对应模板，避免在每次矢量计算中重复判断。只有Q和K处于相同序列块的对角块需要逐元素判断未来位置，更早的整块无需这种判断。尾K块只处理`validBc`行，其余P位置清零。

对角块的Q/K起点相同，且块大小均为128，因此mask比较块内下标：Q为`subAivIdx*64+lane`，K为`keyRow`。两边共同的全局块偏移相消，不能只给Q下标加上`qTileIdx*128`。

### 流水并行与缓冲区复用

**计算后面的块时，继续处理前面块的结果。** 一个Q块通常需要读取多个K/V块。为减少Cube核等待Vector核的时间，代码不要求一个K/V块的所有步骤结束后才开始下一个块，而是交错执行不同块的矩阵计算、矢量计算和数据搬运。

具体到代码中的循环计数`epoch`：第j个K/V块在Cube侧第j轮计算`Q*Kᵀ`，在第`j+4`轮计算`P*V`；Vector侧在第`j+1`轮计算Softmax并准备P，在第`j+5`轮累加`P*V`结果。这些数字是各侧循环的位置，不是固定的硬件时钟间隔，实际读写顺序仍由同步接口保证。循环额外执行5轮，完成最后几个块尚未结束的计算和搬运。

P、V和alpha需要保留到后续步骤读取，因此分别分配五份缓冲区；S、deltaO和PWork使用双缓冲，L0C使用四份缓冲区。以下代码中的`Slot`表示所选缓冲区的编号；例如五份缓冲区按0、1、2、3、4、0的顺序复用：

```cpp
const uint32_t cvPipelineSlot = kvTile % CV_PIPELINE_SLOT_NUM;
const uint32_t sSlot = kvTile % DB_SLOT_NUM;
const uint32_t l0cSlot = mmadOpIdx % L0C_QUEUE_DEPTH;
```

K/V块超过5个时，第6个块开始复用第1个块的缓冲区，复用前必须确认旧数据已被读取。短序列或仅有一个K/V块时也执行相同流程，但开始和结束阶段可重叠的工作较少，不能据此宣称所有shape都有同样收益。

**核内同步控制不同流水，核间同步通知数据何时可用。** 核内通过`asc_lock`和`asc_unlock`协调数据搬运流水与计算流水，保证同一缓冲区先完成写入再读取、完成读取后再覆盖。核间通过通知和等待传递两类信息：“数据已写好”和“缓冲区已读完”。对于S和deltaO，Cube核必须等两个Vector核都读完，才能覆盖对应缓冲区；对于P，必须等UB到L1的数据搬运完成后再通知Cube核，不能在向量函数刚生成P时就通知。相应代码为：

```cpp
CopyPWorkToL1(pSliceL1Local, pWorkSlotUBLocal, halfBr, bc);
asc_unlock(PIPE_MTE3, pWorkMutexId);
SetAivToAic<PIPE_MTE3>(SlotFlagId(FLAG_P_READY_BASE, cvPipelineSlot));
```

其中MTE3是执行UB到L1搬运的数据搬运流水。上板运行使用`asc_sync_block_arrive`和`asc_sync_block_wait`实现一个Cube核与两个Vector核之间的同步；仿真路径也显式覆盖两个Vector核。Q和OAcc的双缓冲在相邻任务间交替使用，允许前一任务输出搬出与后续任务计算重叠。核入口调用`asc_init`初始化状态，核末尾调用`asc_sync`完成收尾。构建启用`-O3`和`--cce-auto-sync=off`，由代码显式安排核内和核间同步，不能只删除同步来追求重叠。

### 合并数据格式转换，复用输出存储空间

**计算指数时，一并完成BF16转换和NZ格式准备。** 在求得最大值后的第二遍读取中，同一个向量函数完成指数计算、BF16类型转换、将有效16位数据集中到寄存器低半部分，以及按指定间隔存储。不先生成普通连续格式的P再单独做一次转置。每16行Q对应128个32字节数据块，额外留出1个数据块用于补齐；因此每份PWork的容量为`4×129×32=16512`字节，可容纳`64×129`个BF16值。UB到L1搬运时跳过这些补齐位置，得到矩阵计算需要的NZ格式。关键操作为：

```cpp
asc_exp_sub(exp0, s0, max0, all);
asc_float2bfloat16_rna_sat(bf16_0, exp0, all, ASC_POSITION_EVEN);
asc_pack_to_low(
    reinterpret_cast<vector_uint16_t&>(packed0), reinterpret_cast<vector_uint32_t&>(bf16_0));
asc_storealign_postupdate(pDstAddr, packed0, groupStrideBlocks, 1, b16HalfMask);
```

**最终输出覆盖已不再使用的FP32累加结果。** 所有K/V块处理完后，向量函数将OAcc中交错存放的两组数据分开读取，分别除以对应行的分母l，再转换并合并为BF16输出。这些操作在同一个向量函数中完成。由于BF16占用空间是FP32的一半，结果写入当前OAcc缓冲区的前半段，无需另分配输出UB；仅转换和搬出有效Q行，避免尾块越界。

## 编译运行

配置CANN环境变量：

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。

在本样例目录编译并运行，无需另外生成数据或执行校验脚本：

```bash
mkdir -p build && cd build
cmake ..
make -j
./demo
```

默认运行`[1,2,257,128]`，Host自动生成输入并逐元素校验O。改变shape无需重新编译：

```bash
./demo 1,2,257,128 2
./demo 1,3,769,128 1
./demo 1,2,769,128 1 4
./demo 1,2,513,128 1 0 -0.25
./demo --sampled 2,64,1024,128
```

在构建目录运行因果mask回归，覆盖128行块边界、两个Vector核、多个注意力头及流水缓冲区复用；所有输出均使用Host独立参考完整校验：

```bash
bash ../tests/causal_mask_test.sh ./demo
```

参数顺序为`[--sampled] [B,N,S,128 [cores [pattern [scale]]]]`。cores为0或省略时自动选择。pattern仅控制Host生成的数据，不切换核函数算法：0为确定性三角函数输入，1为放大Q/K，2为全零，3为Q/K全零而V非零，4为跨K块递增分数。

未使用`--sampled`时，Host以实际BF16输入计算double参考，检查全部输出满足`abs(actual-reference)≤0.003+0.008*abs(reference)`。使用该选项时仍计算并检查整个输出有限、GM前后各128字节哨兵完整，但仅为块边界、序列中部和末行等选定query行计算参考，适合大规模输入，不等同于全部输出的数值验证。设置`FLASH_ATTENTION_DUMP_PATH=/tmp/output.bin`可导出本次BF16结果，不含哨兵。

### 编译选项与仿真

| 编译选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | 支持的NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | NPU运行或仿真；不支持CPU孪生调试模式。 |

在样例根目录配置并运行独立的仿真构建：

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
./build/sim/demo 1,1,17,128 1
```

仿真构建定义`SIM_COMPATIBLE`，选择AIC/AIV配对同步路径。两种模式均使用Device 0。优化说明仅解释实现机制，不提供未经测量的加速比，仿真耗时不能作为硬件性能测量结果。
