# reg_load_store_unalign样例

## 概述

本样例使用Ascend C C API演示UB与矢量寄存器之间的非对齐数据搬运，包含单核搬运和多核归约两个场景。

## 支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构

```text
reg_load_store_unalign/
├── scripts/
│   └── gen_data.py                // 生成输入和golden数据
├── CMakeLists.txt                 // 编译配置
├── data_utils.h                   // 输入输出文件工具
├── reg_load_store_unalign.asc     // 样例实现和调用入口
├── README.md                      // 中文说明文档
└── README_en.md                   // 英文说明文档
```

## 场景详细说明

核函数名为`reg_load_store_unalign`。输入数据先从GM搬入UB，入口函数通过`asc_vf_call`调用SIMD VF完成加载、处理和存储，再将结果从UB搬回GM。通过MTE2到Vector、Vector到MTE3同步保证搬运与计算顺序，内核末尾调用`asc_sync_pipe(PIPE_ALL)`完成流水收尾。

### 场景1：单核非对齐搬运

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `src` | `[1, 1024]` | `float` |
| 输出 | `dst` | `[1, 1024]` | `float` |

单核处理，目的UB缓冲区先清零，再将源、目的UB指针各偏移一个`float`元素（4B），使起始地址非32B对齐。`asc_loadunalign_pre`初始化加载状态，两轮`asc_loadunalign_postupdate`和`asc_storeunalign_postupdate`每轮搬运64个元素，最后调用`asc_storeunalign_post_postupdate`完成非对齐存储收尾。

仅将`src[1:129]`复制到`dst[1:129]`，`dst[0]`和`dst[129:]`保持为零。

### 场景2：多核非对齐加载与归约

| 项目 | 名称 | Shape | 数据类型 |
| --- | --- | --- | --- |
| 输入 | `src` | `[14, 255]` | `uint16_t` |
| 输出 | `dst` | `[14, 16]` | `uint16_t` |

4个核依次处理4、4、4、2行，通过`block_idx`计算GM偏移。各行在UB中紧密排列，行距为510B，因此同一核内后续行的起始地址非32B对齐。

每行分两轮处理128、127个有效元素，通过`asc_update_mask_b16`屏蔽尾轮无效元素。`asc_reduce_max_datablock`每轮生成8个连续最大值，非对齐存储接口每轮写入8个结果。每行结束后调用`asc_storeunalign_post_postupdate`完成非对齐存储收尾，将暂存的剩余数据写回UB。每行共16个结果（32B），分别对应每16个输入元素的最大值，最后一组只有15个有效元素。

各核输入UB容量为1152个`uint16_t`，先清零并完成Vector到MTE2同步，再搬入本核的有效行。完整矢量加载始终落在已初始化的分配范围内，超出每行有效长度的元素由掩码排除。各核仅写回自己的输出行。

## 编译与运行

### 配置环境变量

请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

```bash
source ${install_path}/cann/set_env.sh
```

> **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

### 运行样例

数据生成脚本需要NumPy。

在样例根目录执行以下命令。

```bash
SCENARIO_NUM=1  # 设置场景编号
mkdir -p build && cd build  # 创建并进入build目录
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=npu -DSCENARIO_NUM=${SCENARIO_NUM}  # 配置NPU运行模式
make -j  # 编译工程
python3 ../scripts/gen_data.py -scenarioNum=${SCENARIO_NUM}  # 生成测试输入数据和golden数据
./demo  # 执行样例并校验输出结果
```

使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数，示例如下：

> **注意：** 切换编译模式前需清理CMake缓存，可在build目录下执行`rm CMakeCache.txt`后重新运行CMake。

```bash
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=sim -DSCENARIO_NUM=${SCENARIO_NUM}  # 配置NPU仿真模式
make -j  # 编译工程
```

### 编译选项

| 选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | 指定NPU架构。 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 选择NPU运行或NPU仿真模式。 |
| `SCENARIO_NUM` | `1`、`2` | 选择编译场景，默认为`1`。 |

## 运行结果

程序在Host侧校验输出结果，与golden数据一致时输出如下信息：

```bash
test pass!
```
