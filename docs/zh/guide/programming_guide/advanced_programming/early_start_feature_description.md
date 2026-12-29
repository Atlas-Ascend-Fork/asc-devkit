# EarlyStart特性说明

## 概述

一般场景下，同一Stream上多个算子执行是串行过程，EarlyStart技术是压低算子头开销而引入的流水重叠调度能力，让下一个Task的头开销与上一个Task尾部时间重叠，减少算子执行整体耗时。

## 原理介绍

### 传统调度流程

调度器对同一条流的算子严格按串行保序调度，只有在当前算子执行完成后，调度器才会开始调度后续算子。然而算子头开销部分在逻辑上不依赖前续算子，这部分处理可以和前续算子并发执行。EarlyStart调度机制利用这一特点提前调度后续算子，使相邻两个算子部分并发执行，从而优化端到端时延。其中算子头开销主要包括以下三部分：

- STARS 调度开销。
- AI Core 硬件启动头开销。
- AI Core 软件启动头开销。

如下图所示，调度器必须在收到算子0完成响应后，才能开始调度算子1。

**图1** 传统调度流程

![](../../figures/traditional_scheduling.png)

### EarlyStart特性介绍

在算子的收尾过程中，使用FakeDown和TrueDown标记两个关键的时间节点：

- FakeDown：标识指令发射完成，并不表示执行动作完成。
- TrueDown：指令执行完成，流水排空。

如下图所示，与传统调度相比，EarlyStart提前调度算子1，使算子1的启动阶段与算子0的部分执行过程重叠，从而降低端到端时延。

**图2** EarlyStart调度流程

![](../../figures/early_start_scheduling.png)
在开启EarlyStart特性时，上一个算子通过`get_next_task()`标记自己的指令发射完毕，下一个算子可以启动，下一个算子通过`wait_prev_task()`标记当前算子到此位置时必须等待上一个算子执行完成。其中`wait_prev_task()`语义分不同的流水，不同流水可分别控制。

Ascend 960DT系列产品**默认开启EarlyStart特性**。可通过编译选项`early-start-enable`控制该特性的开关，详见[常用的编译选项](../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#常用的编译选项)。开启后，编译器会在END指令前插入`get_next_task()`，并在Kernel函数入口插入`wait_prev_task()`来控制调度。对于PIPE_S流水，由于编译器不能保证在最优位置插入`wait_prev_task()`，可通过Ascend C接口[WaitPreTaskEnd](../../../api/SIMD-API/basic_api/sync_control/inter_task_sync/WaitPreTaskEnd.md)手动设置同步位置。手动设置后，编译器将不再为PIPE_S流水自动插入该指令，其他流水仍由编译器自动设置。

## 使用约束

- 对消限制：即GetBufID/RelBufID、Event、BMU的alloc-free，同步等事件必须对消。

- 生产者与消费者匹配：在Mix算子中，无论数据从Cube核搬运到Vector核，还是从Vector核搬运到Cube核，接收方都必须使用该数据，不能搬运后不使用。

- 手动调用WaitPreTaskEnd时，需要确保核间同步接口在WaitPreTaskEnd之后调用。

- 手动调用WaitPreTaskEnd时，需要确保对UB的读写在WaitPreTaskEnd之后调用。

- 不支持一条流上相邻两个算子，第一个算子动态修改第二个算子的tiling data。

- 算子开启debug模式或重执行时不支持提前调度，包括异常dump、主动dump、单步调试模式。

- 当前仅支持Ascend 960DT系列产品。

## 注意事项

- EarlyStart的开关配置请参考[常用的编译选项](../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#常用的编译选项)，手动同步的用法请参考[WaitPreTaskEnd接口说明](../../../api/SIMD-API/basic_api/sync_control/inter_task_sync/WaitPreTaskEnd.md)。

- 在Ascend 960DT系列产品上开启EarlyStart特性时，违反对消限制会导致多个算子执行时出现未定义行为。

- 可以使用msobjdump工具通过如下指令，查看是否开启EarlyStart特性，其中`custom_demo`为用例编译后的可执行文件，输出结果为1说明特性开启。

  ``` shell
  msobjdump --dump-elf custom_demo | grep ENABLE_EARLY_START
  ```
