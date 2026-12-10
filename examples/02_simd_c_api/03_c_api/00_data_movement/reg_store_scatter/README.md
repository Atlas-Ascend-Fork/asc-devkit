# reg_store_scatter样例

## 概述

本样例使用`asc_scatter`按索引将矢量寄存器中的元素分散写入UB，再将结果搬回GM，演示单核对128个`half`元素进行倒序搬运的场景。

## 支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构

```text
reg_store_scatter/
├── scripts/
│   ├── gen_data.py                // 生成输入和golden数据
│   └── verify_result.py           // 校验输出数据
├── CMakeLists.txt                 // 编译配置
├── data_utils.h                   // 输入输出文件工具
├── reg_store_scatter.asc          // 样例实现和调用入口
├── README.md                      // 中文说明文档
└── README_en.md                   // 英文说明文档
```

## 场景详细说明

核函数名为`reg_store_scatter`，启动1个核。

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `src` | `[1, 128]` | `half` |
| 输入 | `index` | `[1, 128]` | `uint16_t` |
| 输出 | `dst` | `[1, 128]` | `half` |

索引单位为元素，`index[j] = 127 - j`，分散存储满足`dst[index[j]] = src[j]`，因此输出为输入的倒序。所有有效索引唯一且在`[0, 127]`内。

MTE2先将源数据和索引从GM搬入UB，完成MTE2到Vector同步后，入口函数通过`asc_vf_call`调用SIMD VF。`asc_loadalign`分别加载一个源寄存器和一个索引寄存器，`asc_scatter(dst, src, index, mask)`使用全有效B16掩码将数据分散写入目的UB缓冲区，目的起始地址满足32B对齐。

完成Vector到MTE3同步后，MTE3将结果搬回GM，内核末尾调用`asc_sync_pipe(PIPE_ALL)`完成流水收尾。

## 编译与运行

### 配置环境变量

请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

### 运行样例

在样例根目录执行以下命令。

```bash
mkdir -p build && cd build  # 创建并进入build目录
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=npu  # 配置NPU运行模式
make -j  # 编译工程
python3 ../scripts/gen_data.py  # 生成测试输入数据和golden数据
./demo  # 执行样例
python3 ../scripts/verify_result.py output/output.bin output/golden.bin  # 验证输出结果是否正确
```

使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数，示例如下：

> **注意：** 切换编译模式前需清理CMake缓存，可在build目录下执行`rm CMakeCache.txt`后重新运行CMake。

```bash
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=sim  # 配置NPU仿真模式
make -j  # 编译工程
```

### 编译选项

| 选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | 指定NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 选择NPU运行或NPU仿真模式。 |

## 运行结果

输出结果与golden数据一致时，校验脚本输出如下信息：

```bash
test pass!
```
