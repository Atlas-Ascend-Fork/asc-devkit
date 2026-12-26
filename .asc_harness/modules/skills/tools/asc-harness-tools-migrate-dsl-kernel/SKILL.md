---
name: asc-harness-tools-migrate-dsl-kernel
description: 导出 CANNBot-DSL、PyPTO Tensor API 或 PyPTO Pro 的设备 kernel 并逐段迁移为 Ascend C SIMD C API，适用于以选定 DSL profile 作为实现参考的任务。
---

# DSL CodeGen 导出与 C API 迁移

选定 DSL 主模板或辅助参考后，先导出匹配 profile 的设备源码，用生成的 kernel 直接编写 C API 初稿。优先保留已展开的数据流、tiling、地址计算、计算顺序和流水依赖。对于目标 SDK 中有等效 C API 的低层操作，逐项映射。一个 TileOp 展开成多条指令时，按实际实现映射成一组 C API 调用。

## 1. 取得设备 kernel

在 Asc Harness 工作区使用 S2 登记的源码根和环境，独立使用时从任务指定的来源和目标环境出发。定位选中参考的实际 DSL 入口、生成器或 wheel。为选定 profile 固定源码 commit、生成器版本、目标架构、Shape、dtype、layout、属性和影响分派的参数。将导出文件写入独立目录。

### CANNBot-DSL 导出 Ascend C

优先使用所选检出已有的算子级导出脚本。下面是已有记录的 CANNBot-DSL 0.8.0、`dav-3510` 源码生成配置。`export_script` 指向当前算子的导出脚本，脚本用真实入口和参数执行 `cbd.compile(run, *specs).close()`。切换版本时先核对该版本支持的选项。[CANNBot-DSL 编译配置](https://cannbot-dsl.gitcode.com/zh/guide/compiler-options.html) · [Ascend C 源码归档](https://cannbot-dsl.gitcode.com/zh/guide/ascendc-dump.html)

```bash
export_dir=$(mktemp -d "${TMPDIR:-/tmp}/cannbot-asc.XXXXXX")
env CANNBOTDSL_NPU_ARCH=dav-3510 \
  CANNBOTDSL_PIPE_STAGE=translate \
  CANNBOTDSL_DUMP_ASCENDC=1 \
  CANNBOTDSL_REUSE_ASCENDC=0 \
  CANNBOTDSL_NATIVE_BINARY_MODE=off \
  CANNBOTDSL_DUMP_DIR="$export_dir" \
  python3 "$export_script"
rg --files "$export_dir" -g '*.asc' -g '*.cpp' -g '*.h' -g '*.json'
```

先看完整的 `<入口名>.asc`，找到设备 kernel、向量函数和 launch。若该版本输出 `asc/<算子>/<变体>/kernel.asc` 与元数据，按 profile 读取匹配目录。分离导出时同时保留 Device ASC、Host CPP 和入口签名。逐段核对现有 C API 调用，语义、版本和依赖吻合的片段可保留，其余操作沿调用链定位到低层实现后映射。

### PyPTO Tensor API 导出 CCE kernel

对 `@pypto.frontend.jit` 路线，在首次触发编译前设置 `pypto.set_host_options(compile_stage=pypto.CompStage.CODEGEN_INSTRUCTION)`。若装饰器已有 `compile_stage`，在用于导出的脚本中调整其 `host_options`。令 `case_py` 指向触发所选 profile 的用例，并从 `kernel_aicore/` 取出目标 `TENSOR*.cpp`。如果启用了固定输出路径，以实际配置为准。保留分片、头文件及生成的编译信息，便于追踪 TileOp 的具体实现。[PyPTO CodeGen 文档](https://pypto.gitcode.com/guide/appendix/trouble_shooting/codegen.html)

```bash
export_dir=$(mktemp -d "${TMPDIR:-/tmp}/pypto-cce.XXXXXX")
TILE_FWK_OUTPUT_DIR="$export_dir" python3 "$case_py"
rg --files "$export_dir" -g 'TENSOR*.cpp' | rg '/kernel_aicore/'
```

### PyPTO Pro 导出 CCE/PTO-ISA kernel

对 `pypto_pro` 路线，使用匹配版本的 JIT 产物目录定位 `kernel.cpp`、tiling 头文件和 `call_kernel.cpp`。如需纯源码导出，参考 PyPTO 提交 `c38be0a2427eb5634fbe078f0a278bd8cf28edd9` 的做法。在导出脚本中调用 `pypto_pro.runtime.jit._codegen(kernel.to_kernel_def(), target_arch, clean_up=False, out_dir=export_dir)`，其中 `kernel` 为选中的 `@pl.jit` 函数，`target_arch` 取目标架构在 `NpuArch` 中的枚举值。这个内部入口随版本变化，调用前核对该检出的签名。纯源码产物以实际生成的 `kernel.cpp` 和 tiling 头文件为准。可从 `TLOAD`、`TADD`、`TSTORE` 等符号追踪搬运和计算。[PyPTO Pro JIT 源码](https://raw.gitcode.com/cann/pypto/raw/c38be0a2427eb5634fbe078f0a278bd8cf28edd9/python/pypto_pro/runtime/jit.py)

## 2. 从 kernel 逐段生成 C API

先在目标 `asc-devkit` 里读取 SIMD C API 的声明、实现和示例。对每段拟迁移的代码记录源文件及行号、低层操作、对应 C API、参数单位、成立条件和验证用例。核对目标平台和 SDK 后再使用下列映射思路。

| 生成 kernel 的片段 | 编写 C API 时保留和核对的内容 |
| --- | --- |
| 连续 tile 的 `TLOAD` 或同类 GM→UB 操作 | 保留块偏移、字节数、地址对齐和尾块策略。连续对齐搬运可查 `asc_copy_gm2ub_align`。带 stride、padding 或重排时按实际语义选择相应搬运路径。 |
| FP32 UB tile 的 `TADD` 或 `TAdd` | 追到底层向量加法，保留有效 lane 和原数据类型。RegBase 路径可用 `asc_loadalign`、`asc_add` 和 `asc_storealign` 组成寄存器计算段，按有效元素生成 mask。 |
| 连续 tile 的 `TSTORE` 或同类 UB→GM 操作 | 保留有效输出范围和 stride。连续对齐写回可查 `asc_copy_ub2gm_align`。按实际生产和消费关系保留 `PIPE_MTE2 → PIPE_V → PIPE_MTE3` 所需的事件等待与通知。 |
| 归约、cast、量化或其他复合 TileOp | 展开实际指令后依次映射，保留累加 dtype、舍入顺序、掩码、饱和、打包和中间布局。跨核与 Cube/Vector 路径同时核对通信和同步契约。 |

FP32 向量加法的重点是逐段保留 `GM → UB → 寄存器加法 → UB → GM`，而 `TLOAD/TADD/TSTORE` 三个符号仅用来找到实现位置。C API 调用和同步写法可从目标 `asc-devkit` 源码仓阅读 `examples/02_simd_c_api/03_c_api/02_reg_vector_compute/reduce/reduce.asc`，其中包含对应的加载、`asc_add`、存储和搬运同步调用。

先以导出 profile 验证局部 C API kernel，再补齐目标算子的 Host ABI、全部输出、分派、动态 Shape 和尾块。用目标场景及正式 Golden/checker 验证语义，记录导出、编译、上板、精度和可比性能的实际状态。仅覆盖公共子图时，用该子图的映射加快生成，其余计算按目标契约实现。验证阶段按目标契约逐一完成工程构建、功能与精度回归，再依据实测表现按需展开其余 profile。

## 交接契约

- 输入字段 源算子（DSL 实现）、目标约束（芯片与类型）
- 输出字段 迁移实现（Ascend C 代码）、待验证差异（语义清单）
- 公共契约来源 源 DSL 与目标 SDK 的接口语义规范
- 契约版本 随来源（源 DSL 版本和目标 SDK 版本）

## 独立验收

- 输入 原始算子与目标约束。
- 交付 迁移结果及待验证差异。
- 缺项 缺少语义依据时列出未迁移部分。
- 边界 未测试的结果不能标为已验证。
