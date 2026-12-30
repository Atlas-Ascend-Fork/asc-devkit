# GroupSync分组同步样例

## 概述

本样例演示`GroupSync`分组同步接口的使用方法。样例启动8个AIV核，将核0～3划分为同步组0、核4～7划分为同步组1。每个核先通过Vector流水处理一个数据块，再通过MTE3流水将结果写入Global Memory工作区；完成本组同步后，Scalar流水读取并累加本组数据，两个同步组互不等待。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
| --- | --- |
| Ascend 960DT系列产品 | >= CANN 9.3.0 |

本样例不支持CPU调试模式。

## 目录结构介绍

```text
├── group_sync
│   ├── scripts
│   │   ├── gen_data.py         // 输入数据和真值数据生成脚本
│   │   └── verify_result.py    // 输出数据验证脚本
│   ├── CMakeLists.txt          // 编译工程文件
│   ├── data_utils.h            // 数据读入写出函数
│   ├── group_sync.asc          // Ascend C样例实现和调用样例
│   ├── README.md               // 中文样例说明
│   └── README_en.md            // 英文样例说明
```

## 样例规格

| 类型 | 名称 | Shape | 数据类型 | 格式 |
| --- | --- | --- | --- | --- |
| 输入 | `srcGm` | `[8, 1024]` | `int32_t` | ND |
| 工作区 | `workGm` | `[8, 1024]` | `int32_t` | ND |
| 输出 | `dstGm` | `[8]` | `int32_t` | ND |
| 核函数名 | `group_sync_custom` | - | - | - |

## 样例描述

每个核处理一个包含1024个`int32_t`元素的数据块。核0～7对应数据块的初始值依次为0～7，同一数据块内的元素取值相同。为放大核间到达时间差，每组最后一个核重复执行1024次相同的Vector计算，其他核只执行一次；重复计算始终读取原始数据，因此不改变最终结果。

1. 每个核通过MTE2流水将自己的数据块搬入UB，Vector流水对数据块中的每个元素加1。
2. 每个核通过MTE3流水将Vector计算结果搬出到`workGm`，并通过`SetFlag`和`WaitFlag`建立MTE3到MTE2流水的依赖，使MTE2上的组同步等待搬出完成。
3. 每个核根据`blockIdx / 4`计算`groupID`，以`memNum=4`创建`GroupSync`对象。
4. 每个核调用`Sync<PIPE_MTE2>()`。核0～3只等待同步组0，核4～7只等待同步组1；等待期间，后续MTE2流水被阻塞。
5. 本组同步完成后，每个核通过MTE2流水将本组4个数据块搬入UB，通过MTE2到Scalar的同步事件等待搬入完成，再通过Scalar流水累加并写入输出。

Vector计算后，同步组0的4个数据块分别由1、2、3、4组成，组内4096个元素之和为10240；同步组1的组内元素之和为26624。因此期望输出为：

```text
[10240, 10240, 10240, 10240, 26624, 26624, 26624, 26624]
```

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
