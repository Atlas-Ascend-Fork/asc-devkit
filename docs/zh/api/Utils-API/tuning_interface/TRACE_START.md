# TRACE\_START

## 产品支持情况

<!-- npu="960" id18 -->
- Ascend 960DT系列产品：支持
<!-- end id18 -->
<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：支持
- Atlas推理系列产品Vector Core：不支持
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas训练系列产品：支持
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/Utils-API/tuning_interface/TRACE_START_res.md#id1 -->

## 功能说明

SIMD场景下，在核函数（Kernel）中标记指定代码段的起始位置，需与[TRACE\_STOP](TRACE_STOP.md)配套使用，便于分析该代码段的运行流水并定位性能瓶颈。

- 仿真场景：通过仿真器查看指定代码段的指令流水图。
<!-- npu="960,950" id28 -->
- 上板场景：针对以下产品，可使用msOpProf采集Pipe流水图。打点区间按流水类型显示在不同轨道上，不同的apid对应不同的颜色。
    <!-- npu="960" id19 -->
    Ascend 960DT系列产品
    <!-- end id19 -->

    <!-- npu="950" id8 -->
    Ascend 950PR&950DT系列产品
    <!-- end id8 -->
<!-- end id28 -->


> [!CAUTION]注意
>该功能主要用于**调试和性能分析**，开启后会对算子性能产生一定影响，通常在调测阶段使用，**生产环境建议关闭**。
>默认情况下，该功能关闭，开发者可以按需通过如下方式开启打点功能。
>修改核函数（Kernel）直调工程cmake目录下的npu\_lib.cmake文件，在ascendc\_compile\_definitions命令中增加-DASCENDC\_TRACE\_ON编译选项，来开启打点功能。示例如下：
>
>```cmake
># 打开算子的打点功能
>ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
>    -DASCENDC_TRACE_ON
>)
>```

## 函数原型

```cpp
#define TRACE_START(TraceId apid)
#define TRACE_START(pipe_t pipe, TraceId apid)
```

## 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| apid | 输入 | 用户自定义的打点ID。<br>仿真场景：当前预留了十个用户自定义的类型：<br>0x0：USER_DEFINE_0<br>0x1：USER_DEFINE_1<br>0x2：USER_DEFINE_2<br>0x3：USER_DEFINE_3<br>0x4：USER_DEFINE_4<br>0x5：USER_DEFINE_5<br>0x6：USER_DEFINE_6<br>0x7：USER_DEFINE_7<br>0x8：USER_DEFINE_8<br>0x9：USER_DEFINE_9<!-- npu="960" id20 --><br>上板场景：针对Ascend 960DT系列产品，apid的取值范围为[0, 1023]。<!-- end id20 --><!-- npu="950" id9 --><br>上板场景：针对Ascend 950PR&950DT系列产品，apid的取值范围为[0, 1023]。<!-- end id9 --> |
| pipe | 输入 | 指定打点所在的流水类型，取值请参考[硬件流水类型](../../SIMD-API/basic_api/sync_control/intra_core_sync/intra_core_sync_overview.md#zh-cn_topic_0000002542725361_section1272612276459)。<!-- npu="960" id21 --><br>在Ascend 960DT系列产品上，pipe参数生效。未指定时，默认在PIPE_S流水上打点。<!-- end id21 --><!-- npu="950" id7 --><br>在Ascend 950PR&950DT系列产品上，pipe参数生效。未指定时，默认在PIPE_S流水上打点。<!-- end id7 --><!-- npu="A3,910b,310b,310p,910" id12 --><br>在Atlas A3系列产品、Atlas A2系列产品、Atlas 200I/500 A2推理产品、Atlas推理系列产品AI Core和Atlas训练系列产品上，pipe参数不生效。<!-- end id12 --> |

## 返回值说明

无

## 约束说明

<!-- npu="960,950" id30 -->
- TRACE\_START和TRACE\_STOP需配套使用，且apid需保持一致。针对以下产品，指定流水类型时，两者的pipe也需保持一致：
    <!-- npu="960" id22 -->
    Ascend 960DT系列产品
    <!-- end id22 -->

    <!-- npu="950" id17 -->
    Ascend 950PR&950DT系列产品
    <!-- end id17 -->
<!-- end id30 -->
- 不支持跨核打点。例如，在AI Cube上调用TRACE\_START时，需在同一个AI Cube上调用TRACE\_STOP。
- 实际使用时，需确认调测工具支持当前产品型号。
- 仅支持核函数（Kernel）直调工程，不支持自定义算子工程下开启打点功能。
<!-- npu="960,950" id29 -->
- 以下产品支持上板自定义打点。上板时，不建议与[asc\_mark\_stamp](asc_mark_stamp.md)一起使用。
    <!-- npu="960" id23 -->
    Ascend 960DT系列产品
    <!-- end id23 -->

    <!-- npu="950" id10 -->
    Ascend 950PR&950DT系列产品
    <!-- end id10 -->
<!-- end id29 -->


## 调用示例

未指定流水类型时，在待分析的代码段前后使用相同的打点ID：

```cpp
TRACE_START(0x2);
Add(zLocal, xLocal, yLocal, dataSize);
TRACE_STOP(0x2);
```

<!-- npu="960,950" id11 -->
以下示例在矢量计算流水（PIPE_V）上进行上板打点，适用于以下产品：

<!-- npu="960" id24 -->
- Ascend 960DT系列产品
<!-- end id24 -->
<!-- npu="950" id25 -->
- Ascend 950PR&950DT系列产品
<!-- end id25 -->

```cpp
// 在矢量计算流水上标记Add操作的起始和结束位置
TRACE_START(PIPE_V, 13);
Add(zLocal, xLocal, yLocal, dataSize);
TRACE_STOP(PIPE_V, 13);
```

针对以下产品，可在运行msOpProf时设置`--aic-metrics=PipeTimeline`采集Pipe流水图，在VECTOR轨道上查看打点ID为13的区间。

<!-- npu="960" id26 -->
- Ascend 960DT系列产品
<!-- end id26 -->

<!-- npu="950" id27 -->
- Ascend 950PR&950DT系列产品
<!-- end id27 -->

具体操作请参见[《msOpProf用户指南》中的“Pipe流水图”章节](https://gitcode.com/Ascend/msopprof/blob/master/docs/zh/user_guide/msopprof_user_guide.md#pipe流水图)。
<!-- end id11 -->
