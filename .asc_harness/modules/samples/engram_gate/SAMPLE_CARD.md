# Engram Gate 门控融合 (engram_gate)

> 一句话：归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。
> 适合：归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。
> 样例是参考实现，适用性必须回到 Host 校验、profile、参数布局与任务 spec。

## 何时使用 / 何时不要使用
- 适合：归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。
- 不适合：目标 ABI、layout、dtype 或 profile 守卫未核对时直接移植。

## 数据流与并行
- 计算模式：gating, masking。
- 数据流和并行边界以选定 profile 的 `kernels/` 设备源码与 `main()` 参数加载为准。
- 调度、同步、workspace 和 layout 需要结合 Host 校验确认。

## ABI 与 profile
- 入口：`tests/validate.py`（含精简纯 CPU Host 编排与精度校验，直接调用 CMake 构建的独立可执行程序，`<<<>>>` 启动核函数）。
- profile：见 `build-spec.json`。
- 运行时参数序列化协议见 `sample_runner.h` 与顶层共享 `case_io.py`。

## 关键 API 与阅读入口
- 从 `tests/validate.py` 与 `CMakeLists.txt` 开始，结合 `sample_runner.h` 核对参数顺序。
- 使用 `outline.json` 定位 Host、真值和各 profile 的 kernel 入口。

## 正确性、构建与验证
- 构建：`CMakeLists.txt`（`cmake -B build && cmake --build build`，输出独立可执行程序）。
- 验证：`tests/validate.py`（`python3 tests/validate.py --build-dir build`）。
- 参考输出：`tests/golden.py`。

## 限制与相似对比
- 限制：T=72、HC=4、D=5120；核数56/64；eps/clamp=1e-6。
- 限制：包含指数调用，但不是独立 Exp、SwiGLU 或完整 EngramGateFusion。
- 对比：当前作为独立 CMake + `<<<>>>` 精简参考样例保留，后续按需扩展同族或异族样例。

## 建议阅读顺序
1. `SAMPLE_CARD.md`
2. `CMakeLists.txt`
3. `build-spec.json`
4. `tests/validate.py`
5. `tests/golden.py`
