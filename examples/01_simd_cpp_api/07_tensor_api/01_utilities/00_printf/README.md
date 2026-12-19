# 基于Tensor API的print打印样例

## 概述

本样例在Tensor API矩阵乘样例中调用`asc::te::print`打印指针、整数、浮点数和格式字符串，展示Tensor API调试打印接口的使用方法。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构

```text
├── 00_printf
│   ├── CMakeLists.txt      // 编译工程文件
│   ├── printf.asc          // Tensor API样例实现与调用
│   ├── data_utils.h        // 数据读入写出函数
│   ├── scripts             // 数据生成与校验脚本
│   └── README.md
```

## 样例描述

使用Tensor API完成一个矩阵乘计算，并在kernel中插入`asc::te::print`调用：

```cpp
print((__gm__ const char*)"print pointer %p\n", a);
print((__gm__ const char*)"print mIterIdx is %u, block_idx is %u.\n", m_iter_idx, block_idx);
print((__gm__ const char*)"print half %f.\n", static_cast<float>(reinterpret_cast<__gm__ half*>(a)[0]));
```

支持的格式说明包括`%d`、`%lld`、`%f`、`%u`、`%s`、`%p`。使用前需包含：

```cpp
#include "tensor_api/tensor.h"
#include "tensor_api/utils/print.h"
```

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量

  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

- 样例执行

  ```bash
  mkdir -p build && cd build
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | NPU架构：`dav-3510`对应Ascend 950PR&950DT系列产品 |

- 执行结果

  ```text
  print pointer 0x120000017000
  print mIterIdx is 0, block_idx is 0.
  print half 2.000000.
  test pass!
  ```
