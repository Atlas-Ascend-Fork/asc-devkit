# Tensor API Softmax 递进优化样例

## 概述

本样例介绍如何使用 Tensor API 的寄存器矢量计算接口对二维 ND Tensor 的每一行执行 Softmax 计算。输入和输出的 shape 均为 `[256, 2048]`，数据类型均为 `float`。样例通过7个场景展示如何拆分归约、调整数据搬运粒度和合并向量函数（VF）。

计算关系如下：

```text
m = max(x[row, :])
e = exp(x[row, :] - m)
y[row, :] = e / sum(e)
```

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── CMakeLists.txt              // 编译工程
├── README.md                   // 中文样例说明
├── README_en.md                // 英文样例说明
├── softmax_tensor.asc          // 算子Kernel与Host调用
└── scripts
    ├── gen_data.py             // 输入数据和真值数据生成脚本
    ├── scenarios.py            // 场景参数、输入形状和随机种子
    └── verify_result.py        // 结果校验脚本
```

## 样例描述

- 样例功能：

  通过 `SCENARIO_NUM` 选择场景。7个场景都沿最后一维计算相同的Softmax。建议按以下顺序对照运行，观察局部优化如何影响算子总耗时。

  1. **缩短归约依赖链（1 → 2 → 3）**。先从单行计算入手，把一行的归约拆成两条累积链，再让每条链各处理一行。对比Vector活跃时间和算子总耗时的变化。
  2. **调整数据搬运（3 → 4、3 → 5）**。场景3中，搬入流水（MTE2）的活跃时间已超过Vector。以场景3为共同基准，分别考察“何时搬”和“一次搬多少”。场景4提前预取，场景5只增大搬运粒度，不沿用场景4的预取。
  3. **权衡计算与存储开销（5 → 6 → 7）**。保持每次搬运4行，合并向量函数，再比较两种做法的开销，即归一化时重新计算指数，或从统一缓冲区（UB）读取已保存的指数。

  | 场景 | 对照场景 | 单次搬运行数 | 并行计算行数 | 实现方式 | 观察重点 |
  | --- | --- | ---: | ---: | --- | --- |
  | 1 | — | 2 | 1 | 每行依次调用 `max_vf`、`sum_vf`、`div_vf` | 理解求最大值、求指数和与归一化的依赖关系，记录基准耗时。 |
  | 2 | 1 | 2 | 1 | 将同一行的向量按编号奇偶分成两组，分别累积后合并 | 缩短依赖链的收益能否抵消额外的合并开销？ |
  | 3 | 2 | 2 | 2 | 两条累积链分别处理相邻两行，每行独立归约 | 省去组间合并、将VF调用次数减半后，Vector活跃时间如何变化？ |
  | 4 | 3 | 2 | 2 | 在计算当前数据块前下发下一块的搬入任务 | 提前预取能否稳定缩短算子耗时？ |
  | 5 | 3 | 4 | 2 | 每次搬入4行，分两组计算，每组2行 | 减少搬运次数能节省多少MTE2活跃时间？需要多占用多少UB空间？ |
  | 6 | 5 | 4 | 2 | 通过 `asc_vf_call` 调用合并后的VF，归一化时重新计算指数 | 减少VF调用的收益能否抵消重新计算指数的开销？ |
  | 7 | 6 | 4 | 2 | 直接调用合并后的VF，通过 `mem_bar` 同步后读取缓存的指数 | 同时改变调用方式和指数复用策略后，Vector活跃时间和算子总耗时如何变化？ |

  各组对照结果见下文“流水性能实测”。尤其注意场景4和6，提前下发搬入任务或减少VF调用次数都不一定能缩短算子总耗时。

- 样例规格：

  <table>
    <tr>
      <td align="center">样例类型（OpType）</td>
      <td colspan="4" align="center">softmax</td>
    </tr>
    <tr>
      <td rowspan="2" align="center">样例输入</td>
      <td align="center">name</td>
      <td align="center">shape</td>
      <td align="center">data type</td>
      <td align="center">layout</td>
    </tr>
    <tr>
      <td align="center">input</td>
      <td align="center">[256, 2048]</td>
      <td align="center">float</td>
      <td align="center">ND</td>
    </tr>
    <tr>
      <td rowspan="2" align="center">样例输出</td>
      <td align="center">name</td>
      <td align="center">shape</td>
      <td align="center">data type</td>
      <td align="center">layout</td>
    </tr>
    <tr>
      <td align="center">output</td>
      <td align="center">[256, 2048]</td>
      <td align="center">与输入类型一致</td>
      <td align="center">ND</td>
    </tr>
    <tr>
      <td align="center">样例Kernel名</td>
      <td colspan="4" align="center">softmax_tensor</td>
    </tr>
  </table>

  所有场景使用随机种子42，在区间 [-3, 3) 内生成相同的FP32输入。脚本使用FP64计算真值，再将结果保存为FP32。样例仅支持上述固定形状。

- 样例实现：

  - Kernel关键步骤

    1. 启动32个Vector Block，每个Block处理连续8行。使用 `asc::te::make_mem_ptr`、`asc::te::make_layout` 和 `asc::te::make_tensor` 将连续存储的二维数据映射为GM和UB上的一维Tensor。
    2. 使用 `asc::te::mutex` 协调MTE2、Vector和MTE3流水。输入和输出各使用两个交替切换的UB缓冲区，通过 `asc::te::copy` 将输入从GM搬运到UB。场景1～4每次搬入2行，场景5～7每次搬入4行。
    3. 在 `row_max` 中，使用 `asc::te::experimental::load` 每次加载64个FP32元素，通过 `max` 和 `reduce_max` 求行最大值，再用 `fill` 广播。场景2分别累积同一行的奇、偶编号向量，再合并结果。场景3～7同时处理相邻两行，分别归约。
    4. 在 `exp_sum` 中，使用 `exp_diff` 计算输入减去行最大值后的指数，再通过 `reduce_sum` 得到每行的指数和。场景1～5通过512字节的UB暂存区在三个VF之间传递广播后的归约结果。场景6和7将三个步骤合并到 `merged_vf` 中，归约结果保留在寄存器中。
    5. 在 `normalize` 中，将各元素的指数除以对应行的指数和，通过 `asc::te::experimental::store` 写入UB。场景6重新计算指数，其他场景复用缓存在UB中的指数。最后使用 `asc::te::copy` 将结果从UB搬运回GM。

    每个向量容纳64个FP32元素，每行共32个向量。场景2的两次加载相隔64个元素，循环步长为128个元素。场景3～7的两次加载相隔2048个元素，循环步长为64个元素。

    场景6和7的核心计算代码如下。场景7通过 `mem_bar` 保证向量存储的指数对后续加载可见。

    ```cpp
    auto m0 = ex::fill(-3.402823466e+38F, ex::all_mask<float>());
    auto m1 = m0;
    row_max(x, base, m0, m1);
    auto s0 = ex::fill(0.0F, ex::all_mask<float>());
    auto s1 = s0;
    exp_sum(x, y, base, m0, m1, s0, s1);
    if constexpr (SCENARIO_NUM == 7) {
        ex::mem_bar<ex::mem_type::vec_store, ex::mem_type::vec_load>();
    }
    normalize(x, y, base, m0, m1, s0, s1);
    ```

## 归约与搬运流水

每行有32个向量，每个向量包含64个FP32元素。场景1中，`row_max` 每次更新最大值都要用到上一次的结果，`exp_sum` 累加指数时也有相同的依赖。场景2采用二路折叠（Binary fold），将同一行的向量按编号奇偶分成两组。

```text
v0, v2, ..., v30  -> a ─┐
                       ├─> max(a, b) 或 a + b -> reduce_max 或 reduce_sum
v1, v3, ..., v31  -> b ─┘
```

两组各累积16次，可以交错执行。求最大值时对两组结果逐元素取最大值，求指数和时逐元素相加，最后再对向量内的64个元素做归约。这样缩短了单条依赖链，但多了一次组间合并。场景3把两条累积链分别用于相邻两行，每行独立求最大值和指数和，省去了组间合并。

每个数据块（Tile）依次经过搬入、计算和搬出。输入和输出各有两个交替使用的UB缓冲区。下图以T0～T3表示连续的数据块，展示不同数据块可能重叠的执行阶段，横向间隔不代表实测时长。

```text
                 阶段1      阶段2      阶段3      阶段4
MTE2 (GM -> UB)  搬入T0     搬入T1     搬入T2     搬入T3
Vector                      计算T0     计算T1     计算T2
MTE3 (UB -> GM)                        搬出T0     搬出T1
```

场景3在下发T0的搬出任务后才下发T1的搬入任务。场景4把T1的搬入提前到T0计算之前，给搬入和计算留出重叠的机会。`mutex` 保证缓冲区使用完毕后才能被覆盖。场景5回到场景3的下发顺序，单独考察增大搬运粒度的效果。

## 流水性能实测

在 Ascend950PR_9599 上使用 CANN 9.3.0 测试，7个场景使用相同的 `[256, 2048]` FP32输入（随机种子42），均通过精度校验。复现时，按下文步骤分别编译各场景的NPU版本并生成输入，在各自的构建目录中执行以下命令3次。

```bash
msprof op --aic-metrics=PipeUtilization ./demo
```

每次采集预热5次。算子耗时取 `OpBasicInfo.csv` 中 `Task Duration(us)` 的中位数，同时列出3次的最小值和最大值。各流水活跃时间取自 `PipeUtilization.csv` 的 `aiv_mte2_time(us)`、`aiv_vec_time(us)` 和 `aiv_mte3_time(us)`，每次先对32个Vector Block求平均，再取3次的中位数。表中时间单位均为微秒。各流水可以重叠执行，不能将活跃时间相加作为算子耗时。

| 场景 | 对照场景 | 算子耗时 | 最小值～最大值 | MTE2搬入 | Vector计算 | MTE3搬出 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | — | 5.195 | 5.187–5.203 | 2.772 | 2.017 | 0.972 |
| 2 | 1 | 4.823 | 4.811–4.957 | 2.726 | 1.279 | 0.981 |
| 3 | 2 | 4.686 | 4.676–4.826 | 2.807 | 1.100 | 0.996 |
| 4 | 3 | 4.747 | 4.729–4.906 | 2.839 | 1.101 | 0.989 |
| 5 | 3 | 4.330 | 4.306–4.352 | 1.777 | 1.212 | 0.717 |
| 6 | 5 | 4.395 | 4.354–4.397 | 1.781 | 1.284 | 0.730 |
| 7 | 6 | 4.144 | 4.106–4.309 | 1.725 | 1.045 | 0.728 |

- **场景1～3**　拆分单行依赖链后，再改为双行并行，Vector活跃时间从2.017降至1.279，再降至1.100微秒。双行并行还将每个Block的VF调用次数从24次减至12次。此时MTE2活跃时间长于Vector，因此接下来分别考察搬入时机和搬运粒度。
- **场景3与4**　预取改变了搬入任务的下发时机。算子耗时中位数从4.686变为4.747微秒，两组耗时范围重叠，未观察到稳定收益。仅凭活跃时间无法确定两条流水在哪些时段重叠。
- **场景3与5**　每次从搬运2行改为4行，每个Block的搬入和搬出由各4次减至各2次，总字节数不变。MTE2活跃时间从2.807降至1.777微秒，代价是UB占用从64.5 KiB增至128.5 KiB。
- **场景5与6**　合并三个VF后，每个Block的VF调用由12次减至4次，行最大值和指数和保留在寄存器中。归一化时重新计算指数，省去指数写入UB的操作，但增加了向量计算量。算子耗时中位数从4.330增加到4.395微秒。
- **场景6与7**　复用指数省去了第二次指数计算，代价是写入UB并执行存储到加载的同步。Vector活跃时间从1.284降至1.045微秒。由于VF调用方式也发生了变化，实测差异反映的是两项改动的综合效果。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行算子。运行数据生成和校验脚本需要Python 3.8及以上版本和NumPy。

- 配置环境变量

  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，默认值为 `/usr/local/Ascend`。如果安装了多个版本，请加载9.3.0或更高版本的环境脚本，例如 `source /usr/local/Ascend/cann-9.3.0/set_env.sh`。

- 样例执行

  下面以场景1为例：

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..
  make -j
  python3 ../scripts/gen_data.py --scenario=${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py --scenario=${SCENARIO_NUM}
  ```

  生成数据和校验结果时传入的 `--scenario` 必须与编译时的 `SCENARIO_NUM` 一致。运行其他场景时，将场景编号改为1至7之间的对应值。生成脚本将场景编号写入 `build/metadata.txt`。

  使用NPU仿真时，在 `build` 目录下用以下命令替换上述CMake命令，然后继续执行编译、数据生成、运行和校验步骤。

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..
  ```

  切换运行模式或场景时，建议清除 `build` 目录中的CMake缓存后重新配置。仿真用于功能验证，性能对比请在同一台设备上使用相同的输入和采集配置。

- 编译选项说明

  | 选项 | 说明 |
  | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | 算子执行模式，可选 `npu`、`sim`，默认值为 `npu`。 |
  | `CMAKE_ASC_ARCHITECTURES` | NPU芯片架构，仅支持 `dav-3510`，默认值为 `dav-3510`。 |
  | `SCENARIO_NUM` | 优化场景编号，取值范围为1至7，默认值为1。 |

- 执行结果

  校验脚本检查输出是否有限且非负，逐元素比较的相对容差为1e-5、绝对容差为1e-10。每行概率和与1的绝对误差不超过1e-5。场景1执行成功时，输出示例如下：

  ```text
  scenario 1: kernel completed
  Scenario 1 PASS, max_abs=4.66e-10, max_row_error=1.19e-07
  ```
