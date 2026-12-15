# Mutex核内流水同步样例

## 概述

本样例演示[`asc_lock`](../../../../../docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_lock.md)和[`asc_unlock`](../../../../../docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_unlock.md)核内流水同步接口的使用方法。`asc_lock`根据`mutex_id`获取Mutex，必要时阻塞指定流水的后续指令，直到具有相同`mutex_id`的前序Mutex均被释放；`asc_unlock`在指定流水的前序指令执行完成后释放对应Mutex。样例在单个Vector核上循环处理数据，为双缓冲的两组本地缓冲区分别分配固定的MutexID，解决`PIPE_MTE2`、`PIPE_V`和`PIPE_MTE3`之间的数据依赖，并保持两组缓冲区的流水处理相互独立。

## 本样例支持的产品及CANN软件版本

| 产品                       | CANN软件版本 |
| -------------------------- | ------------ |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```text
├── mutex
│   ├── scripts
│   │   ├── gen_data.py              // 输入数据和真值数据生成脚本
│   │   └── verify_result.py         // 输出数据与真值数据校验脚本
│   ├── CMakeLists.txt                        // 编译工程文件
│   ├── data_utils.h                          // 数据读入写出函数
│   ├── mutex.asc                             // 样例实现及主机侧调用
│   ├── README.md                             // 中文样例说明文档
│   └── README_en.md                          // 英文样例说明文档
```

## 样例描述

- 样例功能：
  本样例演示使用`asc_lock`和`asc_unlock`完成核内流水同步的流程：

  1. 输入数据量为`1024 * 1024`，无法一次性放入UB，因此按tile切分处理。
  2. 每个tile包含256个元素，循环处理4096次。
  3. 在循环中使用双缓冲，交替使用两组本地缓冲区和对应的MutexID。
  4. 每个tile依次对搬入、计算、搬出三个任务加锁和解锁，保证`PIPE_MTE2`、`PIPE_V`、`PIPE_MTE3`之间的数据依赖。

  两组本地缓冲区分别对应两个固定的MutexID，使每组缓冲区的同步控制相互独立，支持双缓冲流水并行。

  所有输入元素均为1，输出为`x + y`。通过互斥锁确保数据搬入、计算、搬出三个任务按正确顺序执行。

- 样例规格：

  | 项目               | 规格                    |
  | ------------------ | ----------------------- |
  | 样例类型（OpType） | Mutex                   |
  | 样例输入x          | [1024, 1024]，float，ND |
  | 样例输入y          | [1024, 1024]，float，ND |
  | 样例输出z          | [1024, 1024]，float，ND |
  | 核函数名           | mutex_custom            |

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}`为CANN包安装目录；root用户默认为`/usr/local/Ascend`，非root用户默认为`${HOME}/Ascend`。

- 样例执行

  在本样例目录下执行如下命令：

  ```bash
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  ```

  > **注意：** 切换编译模式或场景前，在build目录下删除`CMakeCache.txt`后重新配置。

- 编译选项说明

  | 选项                        | 可选值                   | 说明                                      |
  | --------------------------- | ------------------------ | ----------------------------------------- |
  | `CMAKE_ASC_RUN_MODE`      | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真。              |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`             | NPU架构，对应Ascend 950PR&950DT系列产品。 |

- 执行结果

  执行成功时，结果校验脚本输出如下：

  ```text
  test pass!
  ```
