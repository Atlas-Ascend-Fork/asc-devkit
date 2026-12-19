# 基于Tensor API的Matmul与LeakyRelu融合样例

## 概述

本样例基于Tensor API实现Matmul与LeakyRelu融合计算，展示Cube与Vector协同（CV）编程模式。矩阵规格为M=512、K=128、N=128，按`singleCoreM=256`、`singleCoreN=128`分核后，2个Cube核完成矩阵乘，4个Vector核完成LeakyRelu激活（Cube:Vector=1:2）。

- Cube侧：`make_tensor`/`slice` + `copy` + `mmad` 完成矩阵乘，并将L0C结果搬运到GM。
- Vector侧：通过核间同步等待Cube结果，使用`copy_gm_to_ub`搬入UB，调用`experimental::leaky_relu`完成激活，再通过`copy_ub_to_gm`写回GM。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── matmul_leakyrelu
│   ├── CMakeLists.txt              // 编译工程文件
│   ├── matmul_leakyrelu.asc        // Tensor API样例实现与调用
│   ├── data_utils.h                // 数据读入写出函数
│   ├── scripts                     // 数据生成与校验脚本
│   │   ├── gen_data.py
│   │   └── verify_result.py
│   └── README.md                   // 样例说明文档
```

## 样例实现

| 步骤 | 执行单元 | Tensor API / 同步 | 功能 |
| :--- | :--- | :--- | :--- |
| 1 | Cube | `copy_gm_to_l1`、`copy_l1_to_l0a/l0b`、`mmad`、`copy_l0c_to_gm` | 完成一个256×128输出块的矩阵乘并写回GM |
| 2 | Cube→Vector | `sync_block_arrive/sync_block_wait` | Cube写回完成后通知对应Vector核 |
| 3 | Vector | `copy_gm_to_ub` | 将当前Vector核负责的半块结果搬入UB |
| 4 | Vector | `experimental::load` + `experimental::leaky_relu` + `experimental::store` | 在寄存器中完成LeakyRelu激活 |
| 5 | Vector | `copy_ub_to_gm` | 将激活结果写回GM |

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量

  请根据当前环境上CANN开发套件包的[安装方式](../../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

- 样例执行

  ```bash
  mkdir -p build && cd build;
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | NPU架构：dav-3510对应Ascend 950PR&950DT系列产品 |

- 执行结果

  执行成功时输出文件`output/output.bin`，可通过样例自带的数据校验流程确认结果。
