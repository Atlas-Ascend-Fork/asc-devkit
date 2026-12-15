# 标量原子操作样例

## 概述

本样例基于[`asc_atomic_add`](../../../../../docs/zh/api/SIMD-API/c_api/atomic/scalar_atomic/asc_atomic_add.md)和[`asc_atomic_cas`](../../../../../docs/zh/api/SIMD-API/c_api/atomic/scalar_atomic/asc_atomic_cas.md)接口，介绍在Global Memory（GM）地址上进行标量原子加和标量原子比较交换的实现流程。原子操作将对同一GM地址的读取、计算和写回作为不可分割的操作，避免多个核同时更新该地址时丢失更新。

标量原子操作属于标量流水（`PIPE_S`），GM到UB的数据搬运属于搬运流水（`PIPE_MTE2`）。根据标量原子操作接口的约束，即使开启编译器自动同步，当标量原子操作与搬运单元访问GM并存在数据依赖时，编译器仍无法自动插入所需同步，开发者需要手动处理。本样例的场景3仅启动一个核，通过`asc_sync_notify(PIPE_S, PIPE_MTE2, EVENT_ID0)`和配对的`asc_sync_wait`，确保原子更新完成后再将同一GM区域的数据搬入UB。

> **接口提示：** [其他标量原子操作接口](../../../../../docs/zh/api/SIMD-API/c_api/atomic/overview.md)的二元运算调用方式与`asc_atomic_add`一致，只需替换函数名即可切换；参数类型和约束参见各接口资料。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```text
├── scalar_atomic_operations
│   ├── scripts
│   │   ├── gen_data.py              // 输入数据和真值数据生成脚本
│   │   └── verify_result.py         // 输出数据与真值数据校验脚本
│   ├── CMakeLists.txt                        // 编译工程文件
│   ├── data_utils.h                          // 数据读入写出函数
│   ├── scalar_atomic_operations.asc          // 样例实现及主机侧调用
│   ├── README.md                             // 中文样例说明文档
│   └── README_en.md                          // 英文样例说明文档
```

## 场景详细说明

本样例通过编译参数`SCENARIO_NUM`来切换不同的场景：

**场景1：`asc_atomic_add`原子加操作**
三个核并行执行，每个核对`output`指针指向的GM地址原子加1。最终`output[0]`的值为初始值加3。

**场景2：`asc_atomic_cas`原子比较交换操作**
三个核并行执行，每个核检查`output`指针指向的GM地址中的值是否等于`CAS_EXPECTED`值1；若相等，则替换为`CAS_REPLACEMENT`值2，否则不修改。

**场景3：单核标量原子操作与搬运同步**
仅启动一个核，对`output`指针指向的GM地址执行`asc_atomic_add`。标量原子操作属于`PIPE_S`，与后续`PIPE_MTE2`上的GM到UB搬运存在数据依赖；即使开启编译器自动同步，也需要手动调用`asc_sync_notify(PIPE_S, PIPE_MTE2, EVENT_ID0)`和配对的`asc_sync_wait`，确保原子更新完成后再搬入数据。本场景不引入多核访问竞争。

| scenarioNum | 原子操作接口 | 输出Shape | 数据类型 | 并行block数 | 说明 |
| --- | --- | --- | --- | --- | --- |
| 1 | `asc_atomic_add` | [1, 256] | uint32_t | 3 | 三个核并行对`output`指针指向的GM地址进行原子加1操作 |
| 2 | `asc_atomic_cas` | [1, 256] | uint32_t | 3 | 三个核并行对`output`指针指向的GM地址进行原子比较交换（如果值为1则替换为2） |
| 3 | `asc_atomic_add`、`asc_sync_notify`、`asc_sync_wait` | [1, 256] | uint32_t | 1 | 单核执行原子加，并演示原子操作与GM到UB搬运之间的核内同步 |

## 样例描述

### 样例规格

<table border="1">
<tr><td rowspan="2" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
<tr><td align="center">input_y</td><td align="center">[1, 256]</td><td align="center">uint32_t</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">样例输出</td><td align="center">output</td><td align="center">[1, 256]</td><td align="center">uint32_t</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">核函数名</td><td colspan="4" align="center">scalar_atomic_operations_custom</td></tr>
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

  在本样例目录下执行如下命令，`SCENARIO_NUM`取值为1、2或3：

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py -scenarioNum ${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin -scenarioNum ${SCENARIO_NUM}
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..; make -j;
  ```

  > **注意：** 切换编译模式或场景前，在build目录下删除`CMakeCache.txt`后重新配置。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真。 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU架构，对应Ascend 950PR&950DT系列产品。 |
  | `SCENARIO_NUM` | `1`（默认）、`2`、`3` | 场景编号：1（多核原子加）、2（多核原子比较交换）、3（单核原子加与搬运同步）。 |

- 执行结果

  执行成功时，结果校验脚本输出如下：

  ```text
  test pass!
  ```
