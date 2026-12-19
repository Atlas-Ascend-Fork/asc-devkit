# 基于Tensor API实现Matmul入门样例

## 概述

本样例基于Tensor API实现矩阵乘计算，使用`make_tensor`、`make_frame_layout`和`slice`描述各级数据，通过`copy`完成GM→L1→L0A/L0B的数据搬运，通过`mmad`完成矩阵乘加，最后通过`copy`将L0C结果搬运到GM。

样例规模为M=256、K=64、N=256，按`singleCoreM=128`在M方向分为2个Cube核；每个核处理一个128×256的输出块。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── matmul
│   ├── CMakeLists.txt      // 编译工程文件
│   ├── matmul.asc          // Tensor API样例实现与调用
│   ├── data_utils.h        // 数据读入写出函数
│   ├── scripts             // 数据生成与校验脚本
│   │   ├── gen_data.py
│   │   └── verify_result.py
│   └── README.md           // 样例说明文档
```

## 样例实现

| 步骤 | Tensor API | 功能 |
| :--- | :--- | :--- |
| 1 | `make_tensor` + `slice` | 创建GM张量并切片获取当前核的A/B/C数据块 |
| 2 | `copy(copy_gm_to_l1)` | 将A/B从GM搬运到L1，并完成ND→NZ格式转换 |
| 3 | `copy(copy_l1_to_l0a/l0b)` | 将A/B从L1搬运到L0A/L0B（L0A为NZ，L0B为ZN） |
| 4 | `mmad` | 完成矩阵乘加计算，结果写入L0C |
| 5 | `copy(copy_l0c_to_gm)` | 将L0C结果搬运到GM，并完成NZ→ND格式转换 |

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
