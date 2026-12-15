# 数据搬运随路原子操作样例

## 概述

本样例基于[`asc_set_atomic_add`](../../../../../docs/zh/api/SIMD-API/c_api/atomic/datamove_atomic/asc_set_atomic_add.md)和[`asc_set_atomic_max`](../../../../../docs/zh/api/SIMD-API/c_api/atomic/datamove_atomic/asc_set_atomic_max.md)原子操作接口，介绍UB向GM搬运时执行原子累加和原子最大值比较的实现流程。注意，在调用原子操作接口完成相关操作后，需要调用[`asc_disable_dma_atomic`](../../../../../docs/zh/api/SIMD-API/c_api/atomic/datamove_atomic/asc_disable_dma_atomic.md)关闭原子操作，避免影响后续数据搬运。

> **接口提示：** 除本样例使用的`asc_set_atomic_add`和`asc_set_atomic_max`接口外，C API还提供[`asc_set_atomic_min`](../../../../../docs/zh/api/SIMD-API/c_api/atomic/datamove_atomic/asc_set_atomic_min.md)接口，用于配置从UB到GM搬运时执行原子最小值比较。其调用方式与`asc_set_atomic_max`一致，只需替换函数名即可切换。

## 本样例支持的产品及CANN软件版本

| 产品                       | CANN软件版本 |
| -------------------------- | ------------ |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```text
├── data_movement_with_atomic_operations
│   ├── scripts
│   │   ├── gen_data.py              // 输入数据和真值数据生成脚本
│   │   └── verify_result.py         // 输出数据与真值数据校验脚本
│   ├── CMakeLists.txt                        // 编译工程文件
│   ├── data_utils.h                          // 数据读入写出函数
│   ├── data_movement_with_atomic_operations.asc // 样例实现及主机侧调用
│   ├── README.md                             // 中文样例说明文档
│   └── README_en.md                          // 英文样例说明文档
```

## 场景详细说明

本样例通过编译参数`SCENARIO_NUM`来切换不同的场景：

| scenarioNum | 原子操作接口                   | 输入Shape                     | 输出Shape | 数据类型 | 说明                                       |
| ----------- | ------------------------------ | ----------------------------- | --------- | -------- | ------------------------------------------ |
| 1           | `asc_set_atomic_add_float16` | [1, 256]（三个核读取相同）    | [1, 256]  | half     | 三个核读取相同输入，执行原子累加操作       |
| 2           | `asc_set_atomic_max_float16` | [1, 256]×3（三个核读取不同） | [1, 256]  | half     | 三个核读取不同输入，执行原子最大值比较操作 |

**场景1：`asc_set_atomic_add`原子累加操作（三个核读取相同输入）**

- 输入shape：`input=[1, 256]`（三个核同时读取`input_x`），`output=[1, 256]`（`input_y`作为GM上的初始值）。
- 输出shape：`output=[1, 256]`。
- 数据类型：`half`。
- 说明：三个核同时读取相同输入，通过`asc_set_atomic_add_float16`开启原子累加模式，将各自数据累加到共享输出缓冲区，结果为`input_y + input_x * 3`。

**场景2：`asc_set_atomic_max`原子最大值比较操作（三个核读取不同输入）**

- 输入shape：`input_x0=[1, 256]`、`input_x1=[1, 256]`、`input_x2=[1, 256]`（三个核分别读取`input_x0`、`input_x1`、`input_x2`）。
- 输出shape：`output=[1, 256]`。
- 数据类型：`half`。
- 说明：三个核根据[`block_idx`](../../../../../docs/zh/guide/programming_guide/language_extension/simd_builtin_keywords.md#内置变量)读取各自输入。`input_y`先作为GM上的初始值写入输出缓冲区；开启`asc_set_atomic_max_float16`后，每个输出元素更新为三个输入和初始值中的最大值。

通过调用`asc_sync_notify`和`asc_sync_wait`，确保GM到UB的数据搬入完成后再执行UB到GM的数据搬出，解决`PIPE_MTE2`与`PIPE_MTE3`之间的数据依赖。

调用`asc_disable_dma_atomic`关闭原子操作，避免影响后续数据搬运指令。

## 样例描述

### 样例规格

<table border="1">
<tr><td rowspan="5" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
<tr><td rowspan="1" align="center">input_x / input_x0</td><td align="center">[1, 256]</td><td align="center">half</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">input_x1</td><td align="center">[1, 256]</td><td align="center">half</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">input_x2</td><td align="center">[1, 256]</td><td align="center">half</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">input_y</td><td align="center">[1, 256]</td><td align="center">half</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">样例输出</td><td align="center">output</td><td align="center">[1, 256]</td><td align="center">half</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">核函数名</td><td colspan="4" align="center">data_movement_with_atomic_operations_custom</td></tr>
<tr><td rowspan="1" align="center">并行block数</td><td colspan="4" align="center">3</td></tr>
</table>

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。

- 样例执行

  在本样例目录下执行如下命令，`SCENARIO_NUM`取值为1或2：

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py -scenarioNum ${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..; make -j;
  ```

  > **注意：** 切换编译模式或场景前，在build目录下删除`CMakeCache.txt`后重新配置。

- 编译选项说明

  | 选项                        | 可选值                   | 说明                                           |
  | --------------------------- | ------------------------ | ---------------------------------------------- |
  | `CMAKE_ASC_RUN_MODE`      | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真。                   |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`             | NPU架构，对应Ascend 950PR&950DT系列产品。      |
  | `SCENARIO_NUM`            | `1`（默认）、`2`     | 场景编号：1（原子累加）、2（原子最大值比较）。 |

- 执行结果

  执行成功时，结果校验脚本输出如下：

  ```text
  test pass!
  ```
