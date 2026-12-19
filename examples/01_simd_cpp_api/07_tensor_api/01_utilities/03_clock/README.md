# 基于Tensor API的执行周期统计样例

## 概述

本样例基于Tensor API实现GM→UB→GM搬运与逐元素加法，并使用Tensor API的`get_system_cycle`接口在计算前后打点，统计单个核执行周期的差值。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构

```text
├── 03_clock
│   ├── CMakeLists.txt              // 编译工程文件
│   ├── clock.asc                   // Tensor API样例实现 & 调用样例
│   └── README.md
```

## 样例描述

- 样例功能：

  ```text
  output[i] = input[i] + 1.0
  ```

  使用`copy_gm_to_ub`将输入搬入UB，在`__simd_vf__`函数中用`experimental::load`/`operator+`/`experimental::store`完成逐元素加法，再通过`copy_ub_to_gm`写回GM。

- 样例规格：

  | 项目 | 说明 |
  |------|------|
  | input | `[8192]`，float，ND |
  | output | `[8192]`，float，ND |
  | 核数 | 8 |
  | 单核长度 | 1024 |

- 周期统计：

  在kernel开始和结束时调用`get_system_cycle()`，由block 0输出周期差值。Host侧直接构造输入与golden并在进程内校验。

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
  ./demo
  ```

  使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU架构：`dav-3510`对应Ascend 950PR&950DT系列产品 |

- 执行结果

  ```text
  tensor_api add execute cycle : 1063
  test pass!
  ```
