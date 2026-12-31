# GroupSync生产者消费者样例

## 概述

本样例使用8个Vector核：前5个核是生产者，后3个核是消费者。每个核创建两个`GroupSync`对象，分别用于生产完成和消费完成的同步。

本样例用于验证非对称的到达与等待：生产者只在生产完成组调用`Arrive`，消费者只在该组调用`WaitAndClear`；消费完成组的角色相反。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend XXXXX&960DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── group_sync_producer_consumer
│   ├── scripts
│   │   ├── gen_data.py                 // 输入数据和真值数据生成脚本
│   │   └── verify_result.py            // 输出数据验证脚本
│   ├── CMakeLists.txt                  // 编译工程文件
│   ├── data_utils.h                    // 数据读入写出函数
│   ├── group_sync_producer_consumer.asc // Ascend C样例实现和调用样例
│   ├── README.md                       // 中文样例说明
│   └── README_en.md                    // 英文样例说明
```

## 样例规格

| 类型 | 名称 | Shape | 数据类型 | 格式 |
| --- | --- | --- | --- | --- |
| 输入和工作区 | `workGm` | `[800]` | `int32_t` | ND |
| 输出 | `output.bin` | `[720]` | `int32_t` | ND |
| 核函数名 | `group_sync_producer_consumer` | - | - | - |

输入文件的前40个元素为100～139，剩余元素初始化为0。输出文件包含3个消费者的结果和5个生产者读取的消费结果，按顺序各由若干次100～139组成。

## 样例描述

| 同步组 | `groupID` | 到达方 | 等待方 | IPC短寄存器 |
| --- | --- | --- | --- | --- |
| 生产完成 | 0 | 5个生产者 | 3个消费者 | 13 |
| 消费完成 | 1 | 3个消费者 | 5个生产者 | 14 |

1. 每个生产者通过MTE2将自己的8个`int32_t`输入搬入UB，再通过MTE3搬出到GM生产区。`MTE3_MTE2`事件保证搬出完成后，才在MTE2流水上调用生产完成组的`Arrive`。
2. 每个消费者在MTE2流水上调用生产完成组的`WaitAndClear`和`WaitSpr`，然后将5个生产者的数据搬入UB。`MTE2_MTE3`事件保证搬入完成后，才将数据搬出到该消费者的GM结果区。
3. 每个消费者通过`MTE3_MTE2`事件保证结果搬出完成，再在MTE2流水上调用消费完成组的`Arrive`。
4. 每个生产者在MTE2流水上等待消费完成组，然后将3个消费者的结果搬入UB，再搬出到自己的GM结果区，模拟消费完成后生产者继续访问数据。
5. Host将所有消费者结果和生产者结果写入输出文件，由校验脚本逐元素与真值比较。

## 编译运行

在本样例根目录下执行以下步骤。

1. 根据CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)配置环境变量。

   ```bash
   source ${install_path}/cann/set_env.sh
   ```

2. 编译并运行样例。

   ```bash
   mkdir -p build && cd build
   cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-9201
   make -j
   python3 ../scripts/gen_data.py
   ./demo
   python3 ../scripts/verify_result.py output/output.bin output/golden.bin
   ```

执行结果如下，表示结果校验成功。

```text
test pass!
```

## 编译选项说明

| 选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | NPU运行或NPU仿真；不支持`cpu` |
| `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | 对应Ascend 960DT系列产品 |
