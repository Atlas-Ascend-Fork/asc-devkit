# Engram Gate 门控融合 (engram_gate)

> 一句话：归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。
> 适合：AIV 上 L2 归一化点积门控与 3-slot 预取旋转流水（含大 D 分块回退与 mask 透传）参考实现。
> 样例是参考实现，适用性必须回到 Host 校验、tiling、参数布局与任务 spec。

## 何时使用 / 何时不要使用
- 适合：归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。
- 不适合：目标 ABI、layout、dtype 或 tiling 守卫未核对时直接移植。

## 数据流与并行
- 计算模式：gating, masking, elementwise。
- 常驻路径采用 3-slot 输入旋转流水（`x/key/value`）+ 2-slot 输出双缓冲 + `x_fp32` 复用；当 `usedBlocks % hcMult == 0` 时权重行按核常驻 UB。
- 当行宽超出 UB 预算时自动回退至分块（chunked）核函数 `engram_gate_chunked_kernel`；常驻主核 `engram_gate_kernel<HasMask, WeightResident>` 将 Tiling 位打包进 64B 参数包（单缓存行快路径），零开销特化各分支。

## ABI 与 profile
- 入口：`tests/validate.py`（纯 CPU Host 编排与精度校验，调用单个 CMake 可执行程序 `engram_gate`，`<<<>>>` 启动模板核函数）。
- 构建配置：已合并至 `sample.json` 的 `build.profiles`（单源码 `kernels/engram_gate.asc` 覆盖 `b56/b64 × maskFalse/maskTrue` 及通用动态 shape）。
- 参数协议见 `sample_runner.h` 与顶层共享 `case_io.py`：`x, key, value, weight, out, max_blocks, eps, clamp_value, has_mask[, image_mask]`。

## 关键 API 与阅读入口
- 从 `sample.json`、`CMakeLists.txt` 与 `tests/validate.py` 开始，结合 `sample_runner.h` 核对参数槽位顺序。
- 使用 `outline.json` 定点跳转 `kernels/engram_gate.asc` 的核函数定义与 `<<<>>>` 启动行。

## 正确性、构建与验证
- 构建：`CMakeLists.txt`（`cmake -B build && cmake --build build`，输出独立可执行程序 `build/engram_gate`）。
- 验证：`tests/validate.py`（`python3 tests/validate.py --build-dir build`，支持 `--extended` 校验动态尾块与分块路径）。
- 参考输出：`tests/golden.py`。

## 限制与相似对比
- 限制：默认校验 T=72、HC=4、D=5120（核数 56/64，eps/clamp=1e-6）；常驻与分块路径由 Host Tiling 自动切换。
- 限制：包含指数调用，但不是独立 Exp、SwiGLU 或完整 EngramGateFusion。
- 对比：作为单文件 Tiling 驱动 CMake + `<<<>>>` 标准参考样例，后续样例按同一结构批量迁移。

## 建议阅读顺序
1. `SAMPLE_CARD.md`
2. `outline.json`
3. `sample.json`
4. `CMakeLists.txt`
5. `tests/validate.py`
6. `tests/golden.py`
