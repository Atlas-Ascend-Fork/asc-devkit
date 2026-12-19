# 基于Tensor API的GELU样例

## 概述

本样例基于Tensor API的寄存器矢量计算接口实现GELU近似计算，输入shape为[256, 32]（8192个`float`），固定使用2个Vector核，每个核处理4096个元素。

计算采用tanh近似展开式：

$$
\mathrm{GELU}(x) \approx \frac{x}{1 + e^{-1.595769x - 0.07135481x^3}}
$$

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── gelu
│   ├── CMakeLists.txt      // 编译工程文件
│   ├── gelu.asc            // Tensor API样例实现与调用
│   ├── data_utils.h        // 数据读入写出函数
│   ├── scripts             // 数据生成与校验脚本
│   │   ├── gen_data.py
│   │   └── verify_result.py
│   └── README.md           // 样例说明文档
```

## 样例实现

1. 使用`make_tensor` + `make_frame_layout`构造GM与UB上的输入/输出Tensor。
2. 使用`copy_gm_to_ub`将当前核负责的输入数据搬入UB。
3. 在`__simd_vf__`函数中循环：
   - `experimental::update_mask<float>`更新有效元素掩码；
   - `experimental::load`从UB搬入寄存器；
   - 使用`operator*`、`operator+`、`operator/`、`experimental::exp`完成GELU近似计算；
   - `experimental::store`将结果写回UB。
4. 使用`copy_ub_to_gm`将结果写回GM。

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

  执行成功时输出文件`output/output.bin`。
