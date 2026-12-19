# Dump接口功能说明

## 概述

本样例介绍Tensor API `print` 和 `print_tensor` 接口的使用方法，通过该接口实现核函数中GM、L1和L0C位置张量数据的可视化打印。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── 02_dump
│   ├── scripts
│   │   ├── gen_data.py         // 输入数据和真值数据生成脚本
│   │   └── verify_result.py    // 验证输出数据和真值数据是否一致的验证脚本
│   ├── CMakeLists.txt          // 编译工程文件
│   ├── data_utils.h            // 数据读入写出函数
│   ├── dump.asc                // Ascend C样例实现 & 调用样例
│   └── README.md               // 样例说明文档
```

## 样例描述

- 样例功能：

  使用静态Tensor编程模式实现矩阵乘法，展示Tensor API `print` 打印标题、`print_tensor` 按逻辑坐标打印GM/L1/L0C张量元素的基本使用方法。
  在Ascend 950PR&950DT（`dav-3510`）上，`print_tensor`支持GM、UB、L1、L0C和BiasTable存储位置，其中L1/L0C数据通过内部debug bus读取。

  矩阵乘法的计算公式为：

  ```text
  C = A * B
  ```

- 样例规格：

  样例参数为：M = 256, N = 256, K = 64，shape信息如下表所示：
  <table>
  <tr><td rowspan="1" align="center">样例类型(OpType)</td><td colspan="4" align="center">Matmul</td></tr>
  <tr><td rowspan="3" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
  <tr><td align="center">a</td><td align="center">[M, K]</td><td align="center">half</td><td align="center">ND</td></tr>
  <tr><td align="center">b</td><td align="center">[K, N]</td><td align="center">half</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">样例输出</td><td align="center">c</td><td align="center">[M, N]</td><td align="center">half</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">核函数名</td><td colspan="4" align="center">mmad_custom</td></tr>
  </table>

- Tensor API接口用法：

  | 接口 | 功能 | 示例 |
  |------|------|------|
  | `print` | 打印格式化标题或调试信息 | `print((__gm__ const char*)"========== Matrix A in GM ==========\n");` |
  | `print_tensor` | 按Tensor逻辑坐标顺序打印元素数据，可选择是否打印Tensor描述信息 | `print_tensor(gm_a_view, false);` |

  参数说明：
  - `tensor`：通过`make_tensor`创建的Tensor对象，样例中通过`make_mem_ptr`和`make_layout(make_shape(32))`构造GM、L1、L0C视图
  - `print_type`：是否打印Tensor的指针位宽、地址和Layout描述，设置为`false`时只打印元素数据

- 调用实现

  使用内核调用符<<<>>>调用核函数。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

- 样例执行

  在本样例目录下执行如下命令。

  ```bash
  mkdir -p build && cd build;                                               # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;                      # 编译工程
  python3 ../scripts/gen_data.py                                            # 生成测试输入数据
  ./demo                                                                    # 执行编译生成的可执行程序，执行样例
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin   # 验证输出结果是否正确，确认算法逻辑正确
  ```

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | NPU 架构：dav-3510 对应 Ascend 950PR&950DT系列产品 |

- 执行结果
  最终执行结果如下，说明精度对比成功。

  ```bash
  test pass!
  ```
