# Mmad GEMV样例

## 概述

本样例介绍如何使用Ascend C的C API在GEMV和非GEMV模式下计算M=1的矩阵乘法。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```
├── mmad_gemv
│   ├── figures                     // 本文中的插图文件
│   ├── scripts
│   │   ├── gen_data.py             // 输入数据和真值数据生成脚本
│   │   └── verify_result.py        // 验证输出数据和真值数据是否一致的验证脚本
│   ├── CMakeLists.txt              // 编译工程文件
│   ├── data_utils.h                // 数据读入写出函数
│   ├── mmad_gemv.asc               // C API算子实现及调用代码
│   ├── README.md                   // 中文样例说明文档
│   └── README_en.md                // 英文样例说明文档
```

## 样例描述

GEMV模式对应M=1的矩阵乘运算场景，形状为(1, K)的左矩阵A与形状为(K, N)的右矩阵B相乘。当M=1时，`asc_mmad`通过`disable_gemv`参数控制GEMV模式的开关。本样例的编译选项`DISABLE_GEMV`为0时传入`false`，开启GEMV。设为1时传入`true`，关闭 GEMV。

本样例取M=1、K=256、N=32，输入A、B的数据类型为half，输出C的数据类型为float。B在GM中以转置后的(N, K)行主序存储。两种模式都用`asc_copy_gm2l1_nd2nz`将B搬运到L1，再用`asc_copy_l12l0b`搬运到 L0B。计算完成后，`asc_copy_l0c2gm`将L0C中的有效结果转换为行主序 ND格式并写回GM。

- GEMV模式

  使用`asc_set_gm2l1_nz_para`接口将矩阵A的目标C0步长设为1个32字节数据块，使`asc_copy_gm2l1_nd2nz`接口搬运完成后在L1中形成连续存放1 × 256的向量。然后`asc_copy_l12l0a`接口按一个16 × 16分形将这段数据搬运到L0A，参数`m_step`和`k_step`均为1。计算时，`asc_mmad`将L0A中的矩阵A读取为连续向量，如图1所示。
  <p align="center">
  <img src="figures/开启gemv.png" width="600">
  </p>
  <p align="center">
  图1　GEMV模式下的矩阵乘法
  </p>

- 非GEMV模式

  使用`asc_set_gm2l1_nz_para`接口将矩阵A的目标C0步长设为16个32字节数据块。`asc_copy_gm2l1_nd2nz`将A的有效行写入L1中每个Nz分形的首行。`asc_copy_l12l0a`沿K方向搬运16个16 × 16分形，参数`m_step`为1，`k_step`为16。`asc_mmad`和结果搬出均使用有效行数`M=1`，因此分形中其余15行可留作对齐空间。L1到L0A的搬运量由GEMV模式的512字节增至8192字节，如图2所示。
  <p align="center">
  <img src="figures/关闭gemv.png" width="600">
  </p>
  <p align="center">
  图2　非GEMV模式下的矩阵乘法
  </p>

## 约束说明

- 开启GEMV模式时，`asc_mmad`的参数`m`必须等于1，`disable_gemv`取 `false`。
- 开启GEMV模式时，左矩阵A在L1搬运到L0A时不支持转置。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行算子。
- 配置环境变量  
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

- 样例执行。

  在本样例目录下执行如下命令。
  ```bash
  mkdir -p build && cd build      # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DDISABLE_GEMV=0 ..;make -j;    # 编译工程，默认npu模式
  python3 ../scripts/gen_data.py   # 生成测试输入数据
  ./demo                           # 执行编译生成的可执行程序，执行样例
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin   # 验证输出结果是否正确，确认算法逻辑正确
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DDISABLE_GEMV=0 ..;make -j;
  ```

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | Ascend 950PR&950DT系列产品对应的NPU架构 |
  | `DISABLE_GEMV` | `0`（默认）、`1` | `0`为开启GEMV，`1`为关闭GEMV |

- 执行结果

  执行结果如下，说明精度对比成功。

  ```bash
  test pass!
  ```
