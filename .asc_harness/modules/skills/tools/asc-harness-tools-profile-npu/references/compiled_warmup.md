# 工程内 compiled warmup

## 定位与使用条件

该 warmup 完全由 `asc-harness-tools-profile-npu` 自带，不依赖外部评测框架。默认先使用现成的 Max/ArgMax 预热；只有 ops probe 证明目标环境无法运行所选算子时，才构建并使用本包。

它不是目标算子的功能预热，而是在每个 target 前对固定256 MiB FP16 tensor 做一次全量 `x += 1`，形成确定性的 GM 读、Vector Add、GM 写流量。

kernel 固定名为 `OpsProfilingWarmup`，实现身份固定为 `ops_profiling_warmup_v1`。它用于 cache/frequency conditioning，不宣称执行硬件级 L2 invalidate。

内核实现见 [compiled_warmup_kernel.cpp](../assets/compiled_warmup/csrc/op_kernel/compiled_warmup_kernel.cpp)。`supported_dtypes`：`half`（Python/torch 侧为 `float16`），输入固定为连续的 `[128, 1024, 1024]` tensor；不支持 bfloat16、float32 或 complex 输入。

| 设备/架构 | 计算与写零 | 搬运与同步 |
|---|---|---|
| `ascend950`，3510 | `asc_vf_call` 调用 VF，内部使用 `asc_loadalign`、Reg `asc_add_scalar`、`asc_duplicate_scalar`、`asc_storealign`，尾块用 `asc_update_mask_b16` | `asc_copy_gm2ub_align` / `asc_copy_ub2gm_align`；`asc_sync_notify` / `asc_sync_wait` |

每核使用两块独立、32B 对齐的 32 KiB UB 数组，另外预留 8 KiB，Host 平台查询要求可用 UB 至少 72 KiB 且 AIV 核数有效；不满足时拒绝启动。核切分按 128 个 half（256B）对齐，最后一核只处理有效元素。搬运长度使用字节数，计算长度使用元素数；3510 的完整寄存器 load 不受尾掩码限制，因此 UB 容量按完整 256B 预留。每个 tile 按 MTE2→V→MTE3 事件依赖执行，并在搬出后调用 `asc_sync()` 防止下一 tile 提前复用 UB；这是串行 tile 预热，不作为双缓冲重叠示例。最后仅 block 0 写出一个 half 零值。入口使用 `asc_init()`，纯 Vector 内核使用内置变量 `block_idx`。

接口文档：
- 3510：`asc-devkit: docs/zh/api/SIMD-API/c_api/reg_compute/vf_call/asc_vf_call.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/reg_compute/reg_arith/asc_add_scalar.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/reg_compute/reg_broadcast/asc_duplicate_scalar.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/reg_compute/load/asc_loadalign.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/reg_compute/store/asc_storealign.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/reg_compute/reg_mask/asc_update_mask.md`。
- 搬运：`asc-devkit: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md`。
- 初始化与同步：`asc-devkit: docs/zh/api/SIMD-API/c_api/utils/sys_init/asc_init.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_wait.md`、`asc-devkit: docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync.md`。
- 内核执行空间与内置变量：`asc-devkit: docs/zh/guide/programming_guide/language_extension/simd_builtin_keywords.md`。Host 的物理 UB 容量与 AIV 核数查询见 `asc-devkit: include/utils/tiling/platform/platform_ascendc.h`。
- 源码声明：`asc-devkit: include/c_api/vector_datamove/vector_datamove.h`、`asc-devkit: include/c_api/reg_compute/compute/reg_arith.h`、`asc-devkit: include/c_api/reg_compute/compute/reg_broadcast.h`、`asc-devkit: include/c_api/sync/sync.h`。

## 落地到目标工程

从 skill 根目录执行：

```bash
python3 scripts/install_compiled_warmup.py \
  --project-dir /path/to/operator-project
```

在 Asc Harness 工作区使用根目录作为 `--project-dir`。示例默认生成 `/path/to/operator-project/ops_profiling_warmup_ext/`。目标已存在且内容相同时脚本幂等成功；存在本地修改时拒绝覆盖。

只有 ops probe 失败后才在目标环境中构建：

```bash
cd /path/to/operator-project
bash ops_profiling_warmup_ext/build.sh --soc=ascend950
```

该预热扩展仅支持 `ascend950`（3510），构建前确认实际设备匹配。构建成功产物为：

```text
ops_profiling_warmup_ext/ops_profiling_warmup/_C.so
```

构建需要所选 CANN SDK 提供 `c_api/asc_simd.h`，CMake 在该 SDK 的 `<架构>-linux/asc/include`、`asc/include`、`include`、`compiler/ascendc/include` 中查找，缺失时直接报错；同时加入匹配的实现根目录与 Host tiling 头文件目录。SDK 布局依据 `asc-devkit: cmake/asc/legacy_modules/bisheng_intf.cmake`。构建脚本同时校验扩展不残留 AscendC runtime 未解析符号，并校验 profiler 可见的 kernel 名保持为 `OpsProfilingWarmup`；任一条件不满足时构建失败，不把缺陷推迟到采集阶段。

## Runner 接入

runner 启动后只 import 一次，并只分配一次 tensor：

```python
import sys
from pathlib import Path

extension_root = Path(__file__).resolve().parent / "ops_profiling_warmup_ext"
sys.path.insert(0, str(extension_root))
from ops_profiling_warmup import compiled_warmup, make_warmup_tensor

warmup_tensor = make_warmup_tensor(device)
```

每个 target 前调用：

```python
compiled_warmup(warmup_tensor)
torch.npu.synchronize(device)
target_op(*target_args)
torch.npu.synchronize(device)
```

execution manifest 的 `warmup` 必须逐项记录：

```json
{
  "mode": "compiled",
  "logical_op": "OpsProfilingWarmup",
  "implementation": "ops_profiling_warmup_v1",
  "tensor_bytes": 268435456,
  "tensor_allocation": {
    "shape": [128, 1024, 1024],
    "dtype": "float16",
    "elements": 134217728
  }
}
```

每个 case 的 `warmup_kernel_sequence` 必须为 `["OpsProfilingWarmup"]`；若目标环境的 profiler 没有记录该精确名称，采集必须失败并先修正本地扩展，不能放宽映射或改填猜测名称。

## 失败边界

ops probe 失败后，build 命令非零、超时或无法启动会让本次采集失败。构建成功后的 import、tensor 校验或 kernel 运行错误同样失败，禁止静默切回 Max/ArgMax。
