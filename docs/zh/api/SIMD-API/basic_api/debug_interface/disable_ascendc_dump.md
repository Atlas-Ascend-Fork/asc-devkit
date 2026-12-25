---
type: API
title: 关闭ASCENDC_DUMP说明
description: 调试接口（如本章的上板打印、异常检测接口）开启后会对算子性能产生一定影响，通常在调测阶段使用，生产环境建议关闭。ASCENDC_DUMP宏定义是控制调试接口打印的开关。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.implementation.debugging
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/debug_interface/disable_ascendc_dump.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms: []
---

# 关闭ASCENDC_DUMP说明

## 特性说明

调试接口（如本章的上板打印、异常检测接口）开启后会对算子性能产生一定影响，通常在调测阶段使用，生产环境建议关闭。ASCENDC_DUMP宏定义是控制调试接口打印的开关。

## 使用示例

- CMake编译选项控制方式
    - 核函数（Kernel）直调工程
        在`CMakeLists.txt`中使用`ascendc_compile_definitions`为指定目标定义`ASCENDC_DUMP=0`，关闭该目标的调试打印。示例中的`kernel_target_name`为保存目标名称的CMake变量。

        ```cmake
        ascendc_compile_definitions(${kernel_target_name} PRIVATE ASCENDC_DUMP=0)
        ```

    - 自定义算子工程
        在算子工程的`op_kernel/CMakeLists.txt`中，使用`npu_op_kernel_options`在`OPTIONS`后添加编译选项`-DASCENDC_DUMP=0`。以下示例关闭`ascendc_kernels`目标下所有算子的调试打印。

        ```cmake
        npu_op_kernel_options(ascendc_kernels ALL OPTIONS -DASCENDC_DUMP=0)
        ```
