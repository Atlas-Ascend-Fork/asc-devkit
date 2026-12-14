# Mmad UnitFlag特性样例

## 概述

本样例介绍了如何在矩阵计算时，使用unitFlag功能。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```
├── mmad_unitflag
│   ├── scripts
│   │   ├── gen_data.py             // 输入数据和真值数据生成脚本
│   │   └── verify_result.py        // 验证输出数据和真值数据是否一致的验证脚本
│   ├── CMakeLists.txt              // 编译工程文件
│   ├── data_utils.h                // 数据读入写出函数
│   ├── mmad_unitflag.asc           // C API算子实现及调用代码
│   ├── README_en.md                // 英文样例说明文档
│   └── README.md                   // 样例说明文档
```

## 样例描述

unitFlag用于协调矩阵计算和矩阵搬出指令对L0C中各分形的写入和读取。沿K轴累加时，前几轮保留分形的单元标志位，最后一轮写完一个分形后才将其标记为可读，搬出指令据此逐分形读取最终结果。

本样例的A矩阵形状为`[128, 512]`，B矩阵形状为`[512, 256]`，输入均为FP16。K轴分为8轮，每轮处理64个元素。A的输入文件`x1_gm.bin`按`[8, 128, 64]`连续存放，B的输入文件`x2_gm.bin`按`[512, 256]`行主序存放，每轮直接读取相应的K分块。

每轮调用`asc_copy_gm2l1_nd2nz`接口将A、B分块从GM搬入L1并转换为Nz。随后调用`asc_copy_l12l0a`接口将A搬入L0A并保持Nz，调用`asc_copy_l12l0b_transpose`接口将B以Zn格式搬入L0B。首轮`asc_mmad`将C初始化为零，后续各轮在同一块L0C上累加。

开启unitFlag时，`asc_set_mmad_direction_n`接口使结果分形按行生成，与Nz转ND的搬出顺序一致。前7轮`asc_mmad`使用`ENABLE_KEEP`，最后一轮`asc_mmad`和`asc_copy_l0c2gm`均使用`ENABLE_UPDATE`。关闭unitFlag时，两条指令均使用`DISABLE`，通过`PIPE_M`到`PIPE_FIX`的显式同步等待最后一轮计算完成。两种模式均输出形状为`[128, 256]`的行主序FP32矩阵。搬出结束后，开启分支演示如何用`asc_set_l0c_copy_config(0, 0, true)`清零L0C的全部单元标志位。

**表1 unitFlag取值说明**

| `asc_unit_flag_mode` | 指令行为 | 样例实现 |
|----------------------|----------|----------|
| `DISABLE` | 关闭unitFlag | - |
| `ENABLE_KEEP` | 指令结束后保持单元标志位 | 前7轮`asc_mmad`保持分形可写 |
| `ENABLE_UPDATE` | 指令结束后更新单元标志位 | 最后一轮`asc_mmad`写完后将分形标记为可读，`asc_copy_l0c2gm`读取后将标志位清零 |

## 编译运行

在本样例根目录下执行如下步骤，编译并执行算子。
- 配置环境变量  
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

- 样例执行

  ```bash
  mkdir -p build && cd build       # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DENABLE_UNITFLAG=1 ..;make -j;  # 编译工程，默认npu模式
  python3 ../scripts/gen_data.py   # 生成测试输入数据
  ./demo                           # 执行编译生成的可执行程序，执行样例
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin   # 验证输出结果是否正确，确认算法逻辑正确
  ```

  将 `-DENABLE_UNITFLAG=1` 改为 `-DENABLE_UNITFLAG=0`，可运行关闭unitFlag的分支。

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DENABLE_UNITFLAG=1 ..;make -j;
  ```

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | 对应 Ascend 950PR&950DT系列产品 |
  | `ENABLE_UNITFLAG` | `0`、`1`（默认） | 是否开启unitFlag |

- 执行结果

  执行结果如下，说明精度对比成功。

  ```bash
  test pass!
  ```
