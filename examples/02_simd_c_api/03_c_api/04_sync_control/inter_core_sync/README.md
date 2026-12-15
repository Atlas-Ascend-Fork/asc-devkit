# 核间同步样例

## 概述

本样例介绍核间同步接口的模式0、模式1、模式2和模式4，并通过纯Vector计算以及Cube与Vector融合计算场景说明各模式的使用方法。其中模式4仅支持Ascend 950PR&950DT系列产品。各模式分别使用以下接口：

- 模式0：[`asc_sync_inter_arrive`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_inter_arrive.md)和[`asc_sync_inter_wait`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_inter_wait.md)。
- 模式1：[`asc_sync_subblock_arrive`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_subblock_arrive.md)和[`asc_sync_subblock_wait`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_subblock_wait.md)。
- 模式2：[`asc_sync_block_arrive`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_block_arrive.md)和[`asc_sync_block_wait`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_block_wait.md)。
- 模式4：[`asc_sync_intra_arrive`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_arrive.md)和[`asc_sync_intra_wait`](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_wait.md)。

<p align="center">
  <img src="figures/sync_control_mode_diagram.png" width="100%">
</p>
<p align="center">
图1：同步控制模式示意图
</p>

| 同步控制模式 | 说明 |
| --- | --- |
| mode 0（inter） | 对于AIC场景，同步所有AIC，直到所有AIC的前序指定流水操作完成并执行`asc_sync_inter_arrive`，`asc_sync_inter_wait`指定流水的后续指令才会执行。 |
| mode 0（inter） | 对于AIV场景，同步所有AIV，直到所有AIV的前序指定流水操作完成并执行`asc_sync_inter_arrive`，`asc_sync_inter_wait`指定流水的后续指令才会执行。 |
| mode 1（subblock） | 单个AI Core内部AIV之间同步。两个AIV均完成指定流水操作并执行`asc_sync_subblock_arrive`后，`asc_sync_subblock_wait`指定流水的后续指令才会执行。 |
| mode 2（block） | AIC完成指定流水操作并执行`asc_sync_block_arrive`之后，两个AIV上`asc_sync_block_wait`指定流水的后续指令才会继续执行。 |
| mode 2（block） | 两个AIV均完成指定流水操作并执行`asc_sync_block_arrive`后，AIC上`asc_sync_block_wait`指定流水的后续指令才能执行。 |
| mode 4（intra） | 单个AI Core内部，AIC与指定AIV之间同步；AIV0和AIV1通过不同的`flagId`映射分别与AIC同步。 |

## 本样例支持的产品及CANN软件版本

| 产品                       | CANN软件版本 |
| -------------------------- | ------------ |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```text
├── inter_core_sync
│   ├── scripts
│   │   ├── gen_data.py              // 输入数据和真值数据生成脚本
│   │   └── verify_result.py         // 输出数据与真值数据校验脚本
│   ├── CMakeLists.txt                        // 编译工程文件
│   ├── data_utils.h                          // 数据读入写出函数
│   ├── figures                                // 同步模式图示
│   ├── inter_core_sync.asc                   // 样例实现及主机侧调用
│   ├── inter_core_sync.h                     // 设备侧函数和核函数
│   ├── README.md                             // 中文样例说明文档
│   └── README_en.md                          // 英文样例说明文档
```

## 样例描述

| SCENARIO_NUM取值 | 业务场景 | 使用的同步模式 |
| --- | --- | --- |
| 0 | 纯Vector计算场景（16个AIV） | mode 0（AIV全核同步，inter） |
| 1 | 纯Vector计算场景（2个AIV） | mode 1（subblock） |
| 2 | Cube与Vector融合计算场景 | mode 2（AIC等AIV、AIV等AIC，block）、mode 0（AIC全核同步，inter） |
| 3 | Cube与Vector融合计算场景 | mode 4（AIC分别与AIV0、AIV1同步，intra） |

本样例通过`SCENARIO_NUM`控制执行分支：

- 本样例面向Ascend 950PR&950DT系列产品，因此必须配置NPU架构`dav-3510`。
- 场景3使用模式4，仅启动1个AI Core。

### 计算公式与样例规格

#### `SCENARIO_NUM=0`（纯Vector计算场景，模式0）

- 计算公式：

  $$
  z = \sum_{i=0}^{15} (x \times i)
  $$

  - `x`为输入向量，全为1。
  - `i`为每个AIV的`aiv_index`（取值范围0-15）。
  - `z`为所有AIV计算结果的累加值。

- 样例规格：

  <table border="1" align="center">
  <tr><td rowspan="1" align="center">样例类型（OpType）</td><td colspan="4" align="center"><code>InterCoreSyncMode0</code></td></tr>
  <tr><td rowspan="2" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
  <tr><td align="center">x</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">样例输出</td><td align="center">z</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">核函数名</td><td colspan="4" align="center">inter_core_sync_custom</td></tr>
  </table>

#### `SCENARIO_NUM=1`（纯Vector计算场景，模式1）

- 计算公式：

  $$
  z = (x \times 2) + (x \times 3)
  $$

  - `x`为输入向量，全为1。
  - 仅`aiv_index=2`和`aiv_index=3`的AIV参与计算。
  - `z`为这两个AIV计算结果的累加值。

- 样例规格：

  <table border="1" align="center">
  <tr><td rowspan="1" align="center">样例类型（OpType）</td><td colspan="4" align="center"><code>InterCoreSyncMode1</code></td></tr>
  <tr><td rowspan="2" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
  <tr><td align="center">x</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">样例输出</td><td align="center">z</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">核函数名</td><td colspan="4" align="center">inter_core_sync_custom</td></tr>
  </table>

#### `SCENARIO_NUM=2`（Cube与Vector融合计算场景）

- 计算公式：

  $$
  C = \text{LeakyRelu}(Cast(A) \times Cast(B))
  $$

  - `A`为左矩阵，形状为`[M, K]`，数据类型为`uint8`。
  - `B`为右矩阵，形状为`[K, N]`，数据类型为`uint8`。
  - 首先将`A`和`B`数据类型从`uint8`转换为`half`。
  - 然后执行矩阵乘：`A × B`。
  - 最后对结果执行`LeakyRelu`运算。
  - `C`为最终结果，形状为`[M, N]`，数据类型为`float32`。

- 样例规格：

  <table border="1" align="center">
  <tr><td rowspan="1" align="center">样例类型（OpType）</td><td colspan="5" align="center"><code>InterCoreSyncMode2</code></td></tr>
  <tr><td rowspan="3" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td><td align="center">isTrans</td></tr>
  <tr><td align="center">a</td><td align="center">[32, 32]</td><td align="center">uint8</td><td align="center">ND</td><td align="center">false</td></tr>
  <tr><td align="center">b</td><td align="center">[32, 64]</td><td align="center">uint8</td><td align="center">ND</td><td align="center">false</td></tr>
  <tr><td rowspan="1" align="center">样例输出</td><td align="center">c</td><td align="center">[32, 64]</td><td align="center">float32</td><td align="center">ND</td><td align="center">-</td></tr>
  <tr><td rowspan="1" align="center">核函数名</td><td colspan="5" align="center">inter_core_sync_custom</td></tr>
  </table>

#### `SCENARIO_NUM=3`（Cube与Vector融合计算场景，模式4）

场景3的数学计算公式、输入输出规格与场景2相同，但计算组织方式不同：

- 场景2将K维切分给多个AIC计算，各AIC的部分矩阵乘结果需要在GM上原子累加。
- 场景3仅启动1个AI Core，由单个AIC处理完整K维，因此该AIC已经得到完整矩阵乘结果，不使用模式0的AIC全核同步，也不进行多AIC分块结果的原子累加。AIV0和AIV1分别完成A、B矩阵的精度转换，并通过`asc_sync_intra_arrive`独立通知AIC；矩阵乘结果由`asc_copy_l0c2gm`搬至GM，再由两个AIV分别搬入各自的UB，执行`LeakyRelu`并写回对应GM区域。

模式4下AIV1与AIC的`flagId`存在偏移映射：

- AIV1使用0~15时，AIC侧对应16~31。
- AIC使用16~31时，AIV1侧对应0~15。

具体规则请参见[asc_sync_intra_arrive的flagId参数说明](../../../../../docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_arrive.md#sync_id_mapping)。

## 样例实现

### 1. Cube与Vector融合计算场景

#### 1.1 整体逻辑

本样例针对融合算子（配置`__mix__(1, 2)`）场景展开，每个AI Core内部有1个AIC和2个AIV。场景2配置逻辑核数`NUM_BLOCKS = 8`，对应8个AIC与16个AIV；场景3只启动1个AI Core。

整体计算逻辑分为三个核心阶段：精度转换阶段、分块矩阵乘与原子累加阶段、`LeakyRelu`运算与结果回写阶段。

#### 1.2 精度转换阶段（模式2，单个AI Core内部AIC等AIV）

由于GM上左右矩阵的数据类型为`uint8`，并不满足`asc_mmad`指令对输入数据类型的要求，需要先将GM上的数据搬运到AIV中进行精度转换后，才能在AIC中进行分块矩阵乘计算。因此，
每个AI Core内部，一个AIC需要等待该AI Core内部其它2个AIV完成数据精度转换后，才能开始分块矩阵乘计算。

具体来说：将GM中左矩阵（A矩阵）数据沿K轴切分8份，分配至全局AIV索引`aiv_index`为偶数的AIV中完成`uint8`到`half`的精度转换；将GM中右矩阵（B矩阵）数据沿K轴切分8份，分配至`aiv_index`为奇数的AIV中完成`uint8`到`half`的精度转换。根据以上描述，需要使用核间同步模式2。
`ConvertInput`函数实现如下：

```c
__aicore__ inline void ConvertInput(
    __gm__ uint8_t* input_gm, __gm__ half* output_gm, uint32_t element_count,
    __ubuf__ uint8_t* input_local, __ubuf__ half* cast_local)
{
    // 整寄存器加载会读取256字节，先初始化尾部填充，避免读取未初始化的数据。
    asc_vf_call<initialize_ub_bytes>(input_local, B_BLOCKS_LENGTH);
    asc_sync_notify(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_sync_wait(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_copy_gm2ub_align(input_local, input_gm, element_count * sizeof(uint8_t));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    // uint8_t每次加载256个元素，转换次数向上取整以覆盖尾块。
    // 每轮分别转换偶数、奇数位置，再交织存储为连续的half元素。
    const uint16_t repeat_time = static_cast<uint16_t>((element_count + 255U) / 256U);
    asc_vf_call<convert_u8_to_half>(cast_local, input_local, element_count, repeat_time);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output_gm, cast_local, element_count * sizeof(half));
}
```

核间同步接口的调用方式如下：

```c
__ubuf__ uint8_t input_local[B_BLOCKS_LENGTH];
__ubuf__ half cast_local[B_BLOCKS_LENGTH];
__ubuf__ float result_local[C_AIV_BLOCKS_LENGTH];
const uint32_t block = static_cast<uint32_t>(block_idx);
if (asc_get_sub_block_id() == 0U) {
    ConvertInput(a + block * A_BLOCKS_LENGTH, a_half + block * A_BLOCKS_LENGTH,
        A_BLOCKS_LENGTH, input_local, cast_local);
} else {
    ConvertInput(b + block * B_BLOCKS_LENGTH, b_half + block * B_BLOCKS_LENGTH,
        B_BLOCKS_LENGTH, input_local, cast_local);
}
asc_sync_block_arrive(PIPE_MTE3, SYNC_AIV_AIC_FLAG);
```

#### 1.3 分块矩阵乘与原子累加阶段（模式0，AIC全核同步）

每个AIC执行分块矩阵乘计算后，开启原子累加求和机制，将计算结果搬运至同一块GM区域，将8个AIC各自分块矩阵乘的结果在GM上进行累加，最终得到完整的C矩阵。为了获取正确的C矩阵，需要等待8个AIC都完成分块矩阵乘计算并且将结果通过`asc_copy_l0c2gm`搬运到GM上。根据以上描述，需要使用核间同步模式0（AIC全核同步）。上述描述对应的代码段如下：

$$
C = \sum_{i=1}^{8} A_i \cdot B_i
$$

```c
__cc__ float c_local[C0_SIZE];
asc_sync_block_wait(PIPE_MTE2, SYNC_AIV_AIC_FLAG);
ComputeMatrices(a_half, b_half, c_local);
asc_set_atomic_add_float();
CopyMatrixResult(c, c_local);
asc_disable_dma_atomic();
// 模式0在FIX流水上汇合全部AIC，再通过模式2通知各自的AIV。
asc_sync_inter_arrive(PIPE_FIX, SYNC_AIC_FLAG);
asc_sync_inter_wait(PIPE_FIX, SYNC_AIC_FLAG);
asc_sync_block_arrive(PIPE_FIX, SYNC_AIC_AIV_FLAG);
asc_sync_pipe(PIPE_ALL);
```

#### 1.4 LeakyRelu与结果回写阶段（模式2，2个AIV等AIC）

每个AI Core内部，2个AIV需等待AIC完成分块矩阵乘及原子累加操作后，才能对C矩阵分块执行`LeakyRelu`运算。
具体来说是对累加得到的C矩阵，沿M轴切分16份，分配至16个AIV中分别执行`LeakyRelu`运算。根据以上描述，需要使用核间同步模式2（单个AI Core内部2个AIV等一个AIC）。`PostProcess`函数实现如下：

```c
__aicore__ inline void PostProcess(__gm__ float* c, __ubuf__ float* result_local, uint32_t result_offset)
{
    asc_copy_gm2ub_align(result_local, c + result_offset, C_AIV_BLOCKS_LENGTH * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID1);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID1);
    asc_vf_call<leakyrelu_float>(result_local, result_local, C_AIV_BLOCKS_LENGTH);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID1);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID1);
    asc_copy_ub2gm_align(c + result_offset, result_local, C_AIV_BLOCKS_LENGTH * sizeof(float));
}
```

下面的代码演示等待AIC完成计算后，调用`PostProcess`完成数据搬入、`LeakyRelu`计算和结果回写等操作：

```c
asc_sync_block_wait(PIPE_MTE2, SYNC_AIC_AIV_FLAG);
const uint32_t aiv_index = static_cast<uint32_t>(block_idx) * 2U + asc_get_sub_block_id();
PostProcess(c, result_local, aiv_index * C_AIV_BLOCKS_LENGTH);
```

#### 1.5 同一AI Core内AIC与指定AIV同步阶段（模式4）

场景3将`FUSED_NUM_BLOCKS`设置为1，AIC侧的`AIC_K`等于完整K维度，因此单个AIC完成的矩阵乘结果与场景2经过多AIC分块累加后的完整结果一致。AIC通过`CopyMatrixResult`将结果写入GM，再分别通知同一AI Core内的AIV0和AIV1；两个AIV各自搬入一半结果并执行`LeakyRelu`，共同覆盖完整C矩阵。通过不同`flagId`分别控制两个AIV，展示模式4下同一AI Core内AIC与指定AIV之间同步的用法。

```c
// AIV0和AIV1分别通知AIC输入已准备完成，并等待本AIV的输出就绪。
asc_sync_intra_arrive(PIPE_MTE3, SYNC_MODE4_INPUT_FLAG);
asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_OUTPUT_FLAG);

// AIV1通知AIC使用基础flagId；AIC侧配对的等待使用基础flagId加16。
asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_INPUT_FLAG);
asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_INPUT_FLAG + SYNC_MODE4_AIV1_OFFSET);
ComputeMatrices(a_half, b_half, c_local);
CopyMatrixResult(c, c_local);
asc_sync_intra_arrive(PIPE_FIX, SYNC_MODE4_OUTPUT_FLAG);
asc_sync_intra_arrive(PIPE_FIX, SYNC_MODE4_OUTPUT_FLAG + SYNC_MODE4_AIV1_OFFSET);
```

### 2. 纯Vector计算场景

#### 2.1 模式0和模式1的对比

本样例设置`NUM_BLOCKS`为8（8个AI Core），每一个AI Core内AIC与AIV配比为1:2，即本样例总共起了8个AIC和16个AIV，AIV的全局索引`aiv_index = block_idx * 2 + asc_get_sub_block_id()`的范围为0~15。
本样例中模式0和模式1计算逻辑几乎相同，区别仅在于参与同步的AIV数目：模式0时，全部的16个AIV参与同步；模式1时，仅有第二个AI Core中的2个AIV（`aiv_index=2`和`aiv_index=3`）参与同步。因此，下一节将详细介绍模式0的整体逻辑，模式1就不再详细介绍。

#### 2.2 模式0的整体逻辑

本样例用到的GM分为2块，一块用于存储输入数据（`a`），一块用于存储所有AIV的累加结果（`b`）。
模式0的整体逻辑分为以下步骤：
1. 每个AIV均从`a`上搬运全为1的数据到UB上，即为`PIPE_MTE2`的流水操作。

2. 每个AIV对UB上的数据进行矢量计算：通过`asc_mul_scalar`指令乘以每个核对应的`aiv_index`，即为`PIPE_V`的流水操作。

3. 步骤3对应代码片段如下，`b`用于存储16个AIV全部搬运完成后的累加结果。通过调用`asc_sync_inter_arrive`与`asc_sync_inter_wait`接口，实现同步控制：确保16个AIV均完成`PIPE_MTE3`搬运指令后，方可执行`asc_sync_inter_wait`指定流水的后续指令。

```c
asc_set_atomic_add_float();
asc_copy_ub2gm_align(reinterpret_cast<__gm__ float*>(b), input_local, VECTOR_LENGTH * sizeof(float));
asc_disable_dma_atomic();
// 所有AIV的前序MTE3搬出均完成后，才允许MTE2回读最终结果。
asc_sync_inter_arrive(PIPE_MTE3, 0);
asc_sync_inter_wait(PIPE_MTE2, 0);
```

上述同步完成之后，此时`b`已经是16个AIV中矢量计算结果的累加值。
如果上一步骤的同步插入不正确，那么从`b`往AIV搬运的数据可能是部分AIV中矢量计算结果的累加值，导致结果不准确。

```c
if (aiv_index == 0U) {
    ReadBackVector(b, result_local);
}
```

## 注意事项

### 3.1 Cube与Vector融合计算场景

1. Cube与Vector融合计算场景中，融合算子配置`__mix__(1, 2)`，需要通过`ASC_IS_AIV`和`ASC_IS_AIC`隔离AIV和AIC核代码。
2. [`block_idx`](../../../../../docs/zh/guide/programming_guide/language_extension/simd_builtin_keywords.md#内置变量)是当前组合的索引。在`__mix__(1, 2)`场景中，一个组合包括一个AIC和两个AIV。本样例设置`NUM_BLOCKS=8`时，组合索引范围为0~7，AIV的全局索引通过`block_idx * 2 + asc_get_sub_block_id()`计算，范围为0~15。
3. 样例需要根据数据依赖手动插入核内同步，并调用`asc_init()`初始化全局状态寄存器。

### 3.2 核间同步接口约束

1. 核间同步四对接口必须配对使用。模式支持范围、Kernel类型、流水类型及`flagId`范围请参考各个接口的资料（概述部分点击后可以跳转）。
2. 模式4仅支持Ascend 950PR&950DT系列产品（对应NPU架构`dav-3510`），且Kernel必须配置为`__mix__(1, 2)`。
3. 模式2的Kernel必须使用`__mix__(1, 1)`或`__mix__(1, 2)`修饰。
4. 通知方的`pipe`指定需要完成的前序流水，等待方的`pipe`指定需要阻塞的后续流水，两者应按数据依赖选择，不要求相同。样例在MTE3完成输入转换搬出后通知、在MTE2搬入前等待；AIC全核同步则在FIX流水通知和等待。
5. 模式4中，AIV1与同一AI Core内的AIC配对同步时，两侧`flagId`相差16：AIV1通知使用基础ID（`0~15`），AIC等待使用基础ID加`SYNC_MODE4_AIV1_OFFSET`；反向同步时，AIC通知使用偏移后的ID（`16~31`），AIV1等待使用对应的基础ID（`0~15`）。

### 3.3 纯Vector计算场景

1. 使用核间同步接口时，即使是纯Vector计算场景，也不能使用`__vector__`修饰核函数。本样例采用`__mix__(1, 2)`，但纯Vector场景仅执行矢量计算，必须通过`ASC_IS_AIV`确保仅在AIV上运行，否则会使同步无法完成。
2. 模式1要求参与同步的两个AIV属于同一个AI Core，否则会使同步无法完成。本样例两个AIV的全局索引`aiv_index`为2和3，同属第2个AI Core（下标从1开始）；改为3和4时，两者属于不同的AI Core，无法正确完成同步。
3. 纯Vector场景同样需要手动插入核内同步，并调用`asc_init()`初始化全局状态寄存器。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。以下以场景3为例；场景0、1、2需将`SCENARIO_NUM`改为对应场景编号。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。

- 样例执行

  ```bash
  SCENARIO_NUM=3
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py -scenarioNum ${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```
  数据生成脚本的`scenarioNum`与`SCENARIO_NUM`保持一致。

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..; make -j;
  ```

  > **注意：** 切换编译模式或场景前，在build目录下删除`CMakeCache.txt`后重新配置。

- 编译选项说明

  | 选项                        | 可选值                     | 说明                                      |
  | --------------------------- | -------------------------- | ----------------------------------------- |
  | `CMAKE_ASC_RUN_MODE`      | `npu`（默认）、`sim`   | 运行模式：NPU运行、NPU仿真。              |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`               | NPU架构，对应Ascend 950PR&950DT系列产品。 |
  | `SCENARIO_NUM`            | `0`、`1`、`2`、`3` | 选择Vector同步、Cube与Vector融合场景。    |

- 执行结果

  执行成功时，所有场景均由结果校验脚本输出：

  ```text
  test pass!
  ```
