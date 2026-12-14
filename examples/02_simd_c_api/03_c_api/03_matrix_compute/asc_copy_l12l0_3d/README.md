# 矩阵乘法中的3D数据搬运示例

## 概述

本样例介绍如何使用C API`asc_copy_l12l0a`和`asc_copy_l12l0b`的3D重载，将二维矩阵从L1 Buffer搬运到L0A/L0B Buffer，用于计算`C = A × B`，其中A和B分别为矩阵乘法的左、右输入矩阵。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```
asc_copy_l12l0_3d
├── scripts
│   ├── gen_data.py            // 输入数据和真值数据生成脚本
│   └── verify_result.py       // 输出数据和真值数据校验脚本
├── CMakeLists.txt             // 编译工程文件
├── data_utils.h               // 数据读入写出函数
├── asc_copy_l12l0_3d.asc      // C API算子实现及调用样例
├── README.md                  // 中文说明文档
└── README_en.md               // 英文说明文档
```

## 算子描述

表1 3D搬运接口场景对照表

| `SCENARIO_NUM` | 输入类型 | A在GM中的形状 | B在GM中的形状 | L1到L0A | L1到L0B | 输出类型 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `half` | M × K | K × N | 3D，不转置 | 3D，自动转置 | `float` |
| 2 | `half` | K × M | K × N | 3D，转置 | 3D，自动转置 | `float` |
| 3 | `float` | M × K | K × N | 3D，不转置 | 3D，自动转置 | `float` |
| 4 | `float` | K × M | K × N | 3D，转置 | 3D，自动转置 | `float` |
| 5 | `int8_t` | M × K | N × K | 3D，不转置 | 2D，不转置 | `int32_t` |

- **GM到L1**。用`asc_copy_gm2l1_nd2nz`将GM中的行优先矩阵从ND转成Nz。L1行数向上对齐至16的倍数，列数向上对齐至`32 / sizeof(输入类型)`的倍数。用`asc_fill_l1`将Nz中每个C0列末尾的补齐行清零。
- **L1到L0A/L0B**。将Nz矩阵视为高为1、宽为L1对齐行数的特征图，通道数为L1对齐列数。卷积核为1 × 1，步长和膨胀系数均为1，四周padding为 0。A侧和B侧的3D搬运均将`f_matrix_ctrl`设为`false`，由`asc_set_l13d_fmatrix`、`asc_set_l12l0a_3d_padding`和`asc_set_l13d_rpt`配置左寄存器组，搬运B前更新特征图宽度和目的步长。重复次数为1，A侧目的步长为`ceil(M / 16)`，B侧为 `ceil(N / 16)`，单位均512字节分形。
- **搬运范围**。`k_extension`取L1对齐列数，`m_extension`通常取L1对齐行数。场景4的A侧以两个FP32 C0块组成一个K向16元素的转置单元，因此`m_extension`将K从40补齐到48。场景5中，B输入已按N × K存放，调用`asc_copy_l12l0b`的2D重载逐个C0列搬运。
- **矩阵乘法与回写**。用`asc_mmad`按实际M、K、N计算并初始化累加值为0，随后用`asc_copy_l0c2gm`将L0C的Nz结果转成GM中的行优先ND矩阵。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。
- 配置环境变量  
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

- 样例执行

    ```bash
  SCENARIO_NUM=4
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;    # 编译工程，默认npu模式
  python3 ../scripts/gen_data.py -scenarioNum=$SCENARIO_NUM   # 生成测试输入数据
  ./demo                           # 执行编译生成的可执行程序，执行样例
  python3 ../scripts/verify_result.py -scenarioNum=$SCENARIO_NUM output/output.bin output/golden.bin   # 验证输出结果是否正确，确认算法逻辑正确
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;
  ```

  > **注意：** 切换编译模式前需清理 cmake 缓存，可在 build 目录下执行 `rm CMakeCache.txt` 后重新 cmake。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | Ascend 950PR&950DT系列产品对应的NPU架构 |
  | `SCENARIO_NUM` | `1`、`2`、`3`、`4`（默认）、`5` | 场景编号 |

- 执行结果

  执行结果如下，说明精度对比成功。

  ```text
  test pass!
  ```
