# `asc_sync_notify`和`asc_sync_wait`核内流水同步样例

## 概述

本样例演示使用[`asc_sync_notify`](../../../../../docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md)和[`asc_sync_wait`](../../../../../docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_wait.md)接口实现核内不同流水之间的同步控制。`asc_sync_notify`在源流水的前序指令完成所有读写后设置事件标志，`asc_sync_wait`使目的流水等待对应事件后再执行后续指令。单个Vector核循环处理8个数据块，每块包含256个`float`元素；每轮完成两个输入向量搬入、矢量加法和结果搬出，并通过正向与反向同步控制本地缓冲区的复用。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```text
├── asc_sync_notify_wait
│   ├── CMakeLists.txt                        // 编译工程文件
│   ├── asc_sync_notify_wait.asc              // 样例实现及主机侧调用
│   ├── README.md                             // 中文样例说明文档
│   └── README_en.md                          // 英文样例说明文档
```

## 样例描述

### 样例功能

样例输入`input0`和`input1`均包含2048个元素，元素值分别为`1.25`和`2.75`。核函数每轮处理256个元素，共循环8轮，执行`output = input0 + input1`，因此输出元素均为`4.0`。

为保证循环计算正确并安全复用本地缓冲区，需要分别处理同一轮内的流水依赖和相邻轮次间的缓冲区依赖：

#### 正向同步（循环内依赖）

在同一轮循环中，Vector计算需要等待MTE2完成两个输入向量的搬入，MTE3搬出需要等待Vector完成加法。分别通过`asc_sync_notify`和`asc_sync_wait`配对设置`PIPE_MTE2`到`PIPE_V`、`PIPE_V`到`PIPE_MTE3`的同步，保证先搬入、再计算、最后搬出。

#### 反向同步（循环间依赖）

相邻两轮复用同一组UB缓冲区。下一轮MTE2搬入前，通过`PIPE_V`到`PIPE_MTE2`的同步等待上一轮Vector完成输入读取，避免覆盖仍在使用的输入；下一轮Vector计算前，通过`PIPE_MTE3`到`PIPE_V`的同步等待上一轮结果搬出，避免覆盖尚未搬出的输出。首轮不等待上一轮事件，末轮不再发送供下一轮使用的通知，确保通知和等待成对。

### 样例规格

| 项目 | 规格 |
| --- | --- |
| 输入`input0` | `[2048]`，`float`，ND |
| 输入`input1` | `[2048]`，`float`，ND |
| 输出`output` | `[2048]`，`float`，ND |
| 每个tile的元素数 | 256 |
| 循环次数 | 8 |
| 核函数名 | `asc_sync_notify_wait_custom` |
| 并行block数 | 1 |

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。

- 样例执行

  在本样例目录下执行如下命令。

  ```bash
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;    # 编译工程
  ./demo                           # 执行样例
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  ```

  > **注意：** 切换编译模式前，在build目录下删除`CMakeCache.txt`后重新配置。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  | --- | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | NPU运行或NPU仿真。 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | 对应Ascend 950PR&950DT系列产品。 |

- 执行结果

  本样例直接在主机内存生成输入和预期结果，不使用数据生成和校验脚本。主机侧检查全部输出元素，成功时打印：

  ```text
  test pass!
  ```
