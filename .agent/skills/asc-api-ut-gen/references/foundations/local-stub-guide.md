# 仓内桩开发指南

## 确认运行环境

从仓根读取 `tests/stub/CMakeLists.txt` 的目标、源文件、编译宏和链接项。非麒麟用例复用仓内桩，禁止新增对 cpudebug、tikicpulib 的头文件、库或环境依赖。部分目标仍定义 `ASCENDC_CPU_DEBUG`，需根据实际头文件和链接库判断依赖。麒麟沿用原 CANN 模拟环境、产品列表和分段，不将麒麟目标迁入仓内桩。

## 选择与扩展桩

| 场景 | 优先核对 |
| --- | --- |
| Basic、Adv、Reg | `tests/stub/reg/reg_runtime.h`、`reg_runtime.cpp`、`configure_kernel_runtime` 及目标专用宏 |
| C API | `tests/stub/intrinsics/`、`tests/api/c_api/stub/`、实际 AIC/AIV 签名与 MockCPP 依赖 |
| SIMT | `tests/stub/simt/`、`tests/api/simt_api/common_simt/` 及目标的线程、同步与数学实现 |
| 公共类型与头文件 | `tests/stub/host_types.h`、`tests/stub/headers/` 和目标包含顺序 |

1. 用目标后端定位 impl 分支和已有同类用例，核对函数签名、地址空间、核类型、对齐及状态生命周期。先确认是否已有可复用实现。
2. 指令调用测试可在目标调用前后比较 `llt::instructionCount`，排除队列、初始化和拷贝产生的计数。若要验证具体指令，使用专用计数或 mock 期望。多指令路径的 `lastInstruction` 可能只是末尾的存储指令。
3. 功能测试检查输出内容、步长、掩码和边界。精度测试使用独立期望值，低精度转换按格式检查舍入、饱和、零、极值和适用的特殊值。只记录调用的桩无法证明数值正确，报告需注明验证范围。
4. 缺失实现时按真实行为补桩，限制生效范围并补正反例。不要用空函数、恒真断言或修改预期掩盖失败。公共桩变化后复测全部相关产品，确认用例间状态隔离。

## 独立构建

需要 CMake 3.16 及以上、C++17 编译器和 GTest。独立入口优先选择 `GTest::gtest`，旧版 FindGTest 可使用 `GTest::GTest`。部分目标依赖 MockCPP，必要时配置 `MOCKCPP_INCLUDE_DIR` 和 `MOCKCPP_LIBRARY`。缺依赖时目标可能未生成，先检查 CTest 列表。

```bash
target=ascendc_ut_ceil_div_9201
out=build/llt-local
cmake -S tests/stub -B "$out" &&
cmake --build "$out" --target "$target" -j8 &&
(cd "$out" && ctest -R "^$target$" --output-on-failure)
```

替换为实际目标，确认 CTest 执行数量大于零。C API 分片需检查实际子目标。独立构建只验证所选仓内桩目标，项目分段与精准触发见[目标注册指南](../workflows/llt-target-registration-guide.md)。
