# Ascend C 样例结构、代码合并与编写规范

本规范定义 `.asc_harness/modules/samples/`（工作区中同样统一挂载为 `.asc_harness/modules/samples/`）下所有独立样例的目录结构、元数据契约、阅读面预算门禁、Tiling 驱动单文件合并模式、反 SSA 清理要求及反汇编/上板准入标准，用于后续批量整理与新增算子样例。

---

## 1. 标准目录结构

```text
.asc_harness/modules/samples/
├── index.md                         # 自动生成：L0 入口与 10 个粗粒度 family 路由（<=60 行）
├── index/                           # 自动生成：agent.json、families/、patterns/apis/graph/glossary/traversal
├── SAMPLE_AUTHORING_RULES.md        # 本规范
├── case_io.py                       # 顶层共享：纯 CPU 文件 I/O 组包与可执行程序调用封装
├── build.py                         # 维护者索引构建与一致性/预算门禁校验
├── cli.py                           # 只读查询工具（list / show）
├── tests/                           # 样例表面与校验脚本的自动化回归测试
└── <sample>/
    ├── CMakeLists.txt               # 必选：ASC + CXX 构建脚本（通常输出单个 <sample> 可执行文件）
    ├── sample_runner.h              # 必选：独立 ACL / case_dir 参数加载与结果回写辅助头文件
    ├── kernels/
    │   └── <sample>.asc             # 必选：统一 Tiling 驱动的核函数与 main() 启动代码
    ├── tests/
    │   ├── golden.py                # 必选：纯 CPU 参考真值
    │   ├── validate.py              # 必选：纯 CPU Host 编排、拉起可执行程序与精度校验（严禁 assert）
    │   └── fixtures.json            # 可选：静态用例或 AICPU 调度元数据
    ├── SAMPLE_CARD.md               # 必选：Agent 短卡片（<=80 行，人工维护）
    ├── sample.json                  # 必选：唯一手工事实源（含 execution 与 build.profiles，人工维护）
    ├── outline.json                 # 自动生成：文件职责与核函数/Tiling/VF 行号地图（禁止手改）
    └── README.md                    # 推荐：构建与验证说明
```

### 禁止保留独立 `build-spec.json`

按 `asc-harness-query-find-samples/SKILL.md` 的五步渐进阅读顺序：
- **L0–L2（Step 1–3）**：读 `index.md` → `index/families/<family>.json`（辅以 `patterns.md` / `apis.md` / `graph.md`）→ `SAMPLE_CARD.md`，筛选候选；
- **L3（Step 4）**：读 `outline.json` 定点跳转 `files` 与 `kernels`（含 `path`、`target`、`variants`、`main_line`、`tiling_entries`、`vf_entries`、`entries`）；
- **L4（Step 5）**：读 `sample.json`、`CMakeLists.txt`、`sample_runner.h`、`tests/validate.py`、`tests/golden.py` 核对 ABI 与构建契约。

原有 `build-spec.json` 中的 `operator`、`architecture` 与 `sample.json` 完全重复，仅剩 `profiles[]` 需在 L4 读取。因此规则明确规定：
1. **不再存在 `build-spec.json`**，`build.py` 与 `test_agentic_surface.py` 主动拒绝遗留 `*/build-spec.json`。
2. **`sample.json` 为唯一手工事实源**：构建列表统一写入 `sample.json["build"]["profiles"]`。
3. **`outline.json` 为 L3 投影视图**：`build.py build` 自动将 `source`、`target`、`variants` 及源码解析得到的 `main_line`、`tiling_entries`、`vf_entries`、核函数 `symbol/template_args/line/launch` 投影写入 `outline.json["kernels"]`，消除重复维护与额外文件读取。

---

## 2. 元数据与阅读面契约

### 2.1 `sample.json`（`schema: "capi-sample/1"`）

每个样例必须提供完整的 `sample.json`，核心字段如下：

```json
{
  "schema": "capi-sample/1",
  "id": "<sample_id>",
  "title": "<中文标题>",
  "description": "<一句话语义描述>",
  "family": "<受控粗粒度算子族>",
  "aliases": ["<别名1>", "<别名2>"],
  "tags": ["<kebab-case-标签>"],
  "dtypes": ["bfloat16", "float32"],
  "target": {
    "products": ["Ascend950"],
    "architecture": "dav-3510",
    "cann_version": ">=9.3.0"
  },
  "execution": {
    "core_type": "aiv",
    "programming_models": ["simd_c_api"]
  },
  "build": {
    "profiles": [
      {
        "profile": "<profile_name>",
        "source": "kernels/<sample_id>.asc",
        "target": "<cmake_target>",
        "variants": ["<原静态变体1>", "<原静态变体2>"]
      }
    ]
  },
  "limitations": ["<适用范围与非目标边界>"],
  "retrieval": {
    "golden_entry": "golden",
    "best_for": "<区分于 description 的最适合参考场景（<=120 字）>",
    "patterns": ["<受控计算模式>"],
    "similar_to": [],
    "contrast_with": [],
    "read_order": [
      "SAMPLE_CARD.md",
      "outline.json",
      "sample.json",
      "CMakeLists.txt",
      "tests/validate.py",
      "tests/golden.py"
    ]
  }
}
```

- `family`：必须归入 `build.py` 定义的 10 个受控粗粒度算子族之一（`matmul`、`quant_matmul`、`flash_attention`、`mla_sparse_attention`、`indexer`、`prologue_epilogue`、`kda`、`metadata_scheduling`、`vector_indexing`、`collective_comm`），严禁将 `id` 直接当作单样例 `family`。
- `dtypes`：必须使用 `build.py` 受控逻辑张量类型词表（如 `float8_e4m3fn`、`float4_e2m1fn`、`float8_e8m0fnu`、`hifloat8`、`bfloat16`、`float16`、`float32`、`int32` 等），不得混入非标准别名或仅列底层 `uint8` 打包载体而遗漏逻辑量化类型。
- `tags`：必须统一为去重 `kebab-case`（`^[a-z0-9]+(?:-[a-z0-9]+)*$`）。
- `execution`：声明执行核类型 `core_type`（`aic`/`aiv`/`mix-aic-aiv`/`aiv-simd-simt`/`simt`）与编程模型 `programming_models`（`simd_c_api`/`cube_c_api`/`simt_api`/`aiv_comm`），须与 `.asc` 真实核函数特征一致。
- `build.profiles[]`：登记唯一 `profile`、`kernels/*.asc` 相对路径 `source`、CMake 目标名 `target` 与可选运行期覆盖变体 `variants`。
- `retrieval.patterns`：必须非空且全部取自 `build.py` 受控词表；不得给纯整数调度元数据样例标注 `quantization`。
- `retrieval.similar_to` / `contrast_with`：`similar_to` 必须**双向对称**（`A -> B` 当且仅当 `B -> A`），且与 `contrast_with` 严格不相交；纯整数调度元数据样例与对应计算样例应记录为 `contrast_with` 而非 `similar_to`。
- `retrieval.read_order`：首位必须为 `SAMPLE_CARD.md`，紧接 `outline.json`，长度 3–6，全部为当前样例内存在的相对路径（与卡片第 7 节保持一致）。

### 2.2 `SAMPLE_CARD.md` 与阅读面预算

- 单卡 `SAMPLE_CARD.md` 总行数严格 `<= 80` 行，包含且仅按序组织以下 7 个二级标题：
  1. `## 何时使用 / 何时不要使用`
  2. `## 数据流与并行`
  3. `## ABI 与 profile`
  4. `## 关键 API 与阅读入口`
  5. `## 正确性、构建与验证`
  6. `## 限制与相似对比`
  7. `## 建议阅读顺序`
- 禁止引用已废弃的 `csrc/`、`capi_sample/`、`build-spec.json` 等路径，卡片内反引号引用的本地文件路径必须真实存在。
- `build.py build` 与 `build.py check` 强制门禁阅读面体积预算（超限直接报 `budget_exceeded`）：
  - `index.md <= 60` 行；
  - `index/agent.json <= 16 KiB`；
  - 每个 `index/families/<family>.json <= 32 KiB`；
  - `index/apis.md <= 200` 行且 `<= 40 KiB`（全库出现 `> 25` 个样例的通用基础 API 折叠至头部摘要，具区分度 API 按能力域分组并补录非 `asc_*` 特性）；
  - 每张 `SAMPLE_CARD.md <= 80` 行。

---

## 3. 代码合并与 Tiling 复用规范（参考 CANN `ops-*` 与 `examples/02_simd_c_api`）

### 3.1 单文件合并 vs 多 profile 拆分准则

对由 `cannbot-dsl` 或同类工具按静态参数组合（如核数 `b56/b64`、可选输入开关 `maskFalse/maskTrue`、不同静态 shape、分核/分块策略）展开生成的多份 `.asc` 文件：

- **必须合并为单个 `kernels/<sample>.asc` 与单个 CMake 目标的场景**：
  - 差异仅在于核心数（`usedBlocks`）、张量 shape（`T/HC/D` 等）、尾块处理（`tail == 0` vs `tail > 0`）、可选输入/开关（如 `hasMask`、残差/bias/激活开关）、或 UB 驻留 vs 分块回退策略。
- **允许拆分为多个 `build.profiles[]` 的例外场景**：
  - 架构指令集不兼容（需不同 `CMAKE_ASC_ARCHITECTURES`）；
  - 数据类型组合导致独立算子契约且无法共享同一 Host runner 协议；
  - 本质互不相干的多阶段独立核函数（例如独立 workspace 预处理核与主融合核，且分别作为独立参考样例暴露）。

### 3.2 五段式单文件代码骨架

参考 CANN `ops-transformer`（POD `TilingData` + 模板核 + `__simd_callee__`）、`ops-nn`（`TILING_KEY` + `if constexpr` 零开销派发）与 `examples/02_simd_c_api`（`__ubuf__ uint8_t ubArena[]` + `asc_init()` + `asc_sync_notify/wait`），每个合并后的 `kernels/<sample>.asc` 统一采用以下五段式结构：

1. **常量与 POD Tiling 结构体（匿名 namespace 内）**
   - 定义硬件常量（如 `kVectorLanes = 64`、`kUbCapacityBytes = 248 * 1024`、流水槽数）。
   - 定义轻量化通用 `template <typename T, int Rank> struct TensorView`（取代 codegen 的十余个 `KernelArgTensor_*_Device_*` 结构体）。
   - 定义平铺 POD 结构体 `struct <Op>Tiling`，统一承载 shape、切分步长、尾块、驻留/分块标志及 Host 预计算标量（如 `invDim`、`invSqrtDim`、`eps`、`clampValue`）。
2. **`__simd_callee__` 原子微辅助函数**
   - 将跨 VF 复用的微逻辑下沉为 `inline` 的 `__simd_callee__`（如 `LoadBf16AsFp32`、`StoreFp32AsBf16`、`AccumulateFullSegments<CacheX>`、`AccumulateTailSegment<CacheX>`、`ComputeGateBroadcast`、`EmitSegment<UseCachedX>`），杜绝在多条路径中复制粘贴向量指令段。
3. **`__simd_vf__` 向量计算内核**
   - 每个计算语义只保留一份 `__simd_vf__`（支持布尔模板参数如 `<bool HasTail>` 实现零开销特化），严禁为同一循环的不同展开步克隆多个 `vf0/vf2/vf4/...`。
4. **`__aicore__` 设备侧流水调度**
   - 区分**常驻高性能流水路径**（如 3-slot 输入 2-ahead 深度预取旋转流水 + 2-slot 输出双缓冲 + 权重核内常驻）与**通用大 shape 分块回退路径**（UB 预算溢出时自动生效），各自封装为独立模板辅助函数。
   - **关键性能守则（`dav-3510` 实测红线）**：
     - **64 字节核函数参数单缓存行快路径（最关键）**：Ascend 950（`dav-3510`）核函数形参总字节数 `<= 64B` 时仅触发 1 条 `DC_PRELOADI [X0], #0` 走单缓存行快路径；一旦超过 64B（哪怕仅 68B），即触发多行参数预取与 SQE 溢出，带来约 **+0.93 µs** 的固定启动惩罚。**对高频快路径核函数（尤其是微秒级小 shape 算子），应将整型 Tiling 字段位打包进 1 个 `uint64_t`（例如 `baseLocalRows[16] | extraRowBlocks[12] | dim[14] | hcMult[10] | usedBlocks[12]`），确保主核函数形参总长 `<= 64B`**；仅在超大 shape/分块回退核（如 `*_chunked_kernel`）中传递完整 POD `Tiling` 结构体。
     - 把互不共存的大路径标志（如 `HasMask`、`WeightResident`）提升为核函数模板参数并配合 `if constexpr`，避免单份核函数编入无关路径；
     - 对仅影响单个 VF 变体的细粒度标志（如 `tail == 0` vs `tail > 0`），**只在 VF 调用点分支调用特化 VF**（如 `if (tail == 0) RowVf<false>(...); else RowVf<true>(...);`），切忌把整段外层流水线复制展开两份导致指令数与标量栈溢出翻倍；
     - **避免在设备热循环内执行运行时 `DIV.s64` / 取模**：将 `baseLocalRows / extraRowBlocks` 在 Host 侧预计算，并对 2 的幂次除数在设备侧走位运算快路径（`__builtin_ctz`），循环体内采用增量推进；
     - 多槽位输入环（如 3-slot）须在 prologue 预填满预取深度（如预取 step 0 与 step 1），保持 `MTE2 / PIPE_V / MTE3` 全程满载重叠，且不必在快路径核函数末尾附加冗余 `asc_sync_pipe(PIPE_ALL)`。
5. **Host Tiling、唯一核函数入口与 `main()`**
   - Host 侧 `Compute<Op>Tiling(...)` 执行全部合法性校验（维数、对齐、shape 一致性、UB 预算判定），失败时打印明确错误并返回 `false`。
   - 定义单个模板全局核函数 `template <...> __vector__ __global__ __aicore__ void <sample>_kernel(...)`（首行调用 `asc_init()` 并分配统一 `__ubuf__ uint8_t ubArena[kUbCapacityBytes]`），由单个 `Launch<Op><...>(...)` 完成 `<<<tiling.usedBlocks, 0, stream>>>` 启动，确保 `outline.json` 中核函数定义行与启动行清晰唯一。
   - `main()` 仅通过 `asc_sample::SampleRunner` 读取 `case_dir` 参数、计算 Tiling、按布尔组合分派模板核并回写输出。

---

## 4. 反 SSA 化与 `cannbot-dsl` Codegen 清理规范

由 `cannbot-dsl` 等 MLIR/SSA 编译器导出的 `.asc` 代码在进入样例库前，**必须**完成以下清理：

| 类别 | 禁止残留的 Codegen 产物 | 规范写法 |
|---|---|---|
| **命名与变量** | `v12`、`t445`、`buf426`、`iter28`、`c533`、`view_root479` 等 SSA 编号名 | 具语义的领域命名（`xSqAcc`、`gateVec`、`curOut`、`inSlot`、`rowOffset`） |
| **VF 组织** | 同一算子被循环展开克隆出 6–19 个 `vf0..vf18`；或 1 行空壳 VF | 合并为 1 个参数化 `__simd_vf__` + 运行时/编译期循环；彻底删除空壳 VF |
| **参数包装** | 大量 `KernelArgTensor_*_Device_sss_sss`、`sample_pack_*` 样板 | 统一使用 `TensorView<T, Rank>` + POD `Tiling`，核函数直接接收 `__gm__ T*` 指针 |
| **初始化样板** | 冗余 `InitSocState`、L0C/L1/Cube `asc_set_*` 调用（会污染 `index/apis.md`） | 仅在核函数入口调用 `asc_init()`；纯 AIV 算子严禁夹带 Cube/L0C API |
| **数据搬运 API** | 10 参低层搬运调用（带大段默认 0 占位符） | `dav-3510` 统一使用标准 3 参 `asc_copy_gm2ub_align(dst, src, bytes)` / `asc_copy_ub2gm_align` |
| **流水同步** | 展开后的硬编码 `asc_lock/asc_unlock` 与固定事件编号副本 | 使用 `asc_sync_notify` / `asc_sync_wait` 与旋转槽位 `static_cast<event_t>(slot)`（`dav-3510` 原生支持寄存器事件索引） |
| **片上读写屏障** | 仅在 VF 末尾放置 `vmem_bar`，遗漏 VF 内部 UB 写后读屏障 | 同一 VF 内若后段 `asc_loadalign` 读取前段 `asc_storealign` 写入的 UB 缓存，中间**必须**插入 `asc_mem_bar(VST_VLD)` |
| **BF16 打包写回** | 直接对 `bfloat16_t*` 调用 `asc_storealign_pack`（会按 b16→b8 截断） | 封装 `StoreFp32AsBf16`，显式强转为 `(__ubuf__ uint32_t*)` 与 `(vector_uint32_t)` 完成偶位打包 |
| **UB 地址对齐** | 依赖隐式偏移导致非 32B 对齐 | `ubArena` 切片步长按 `kVectorLanes`（64 元素 = BF16 128B / FP32 256B）对齐，确保满足 `asc_loadalign`/`asc_storealign`/`asc_copy_ub2ub` 32B 对齐要求 |

---

## 5. 反汇编一致性与上板验证准入清单

每个合并或新增的样例合入前，必须依次通过以下三类验证并保留实测证据：

### 5.1 反汇编一致性审计（对比原 Codegen 基线）

使用 `npu-objdump --sass build/<target>`（配合 `asc-harness-tools-disassemble-device-code` 的 `inspect_unroll.py`）核对：
1. **核心向量计算循环一致**：主 VF 的硬件循环体（如 `VLOOPV2_V310`）、核心向量算术/访存/规约指令序列与原 codegen 基线一致（仅允许修复已知缺陷如补齐 `SMEM_BAR.VST_VLD` 或消除无效死指令）。
2. **代码体积与符号收敛**：消除重复 VF 克隆与无效空壳 VF，无意外标量寄存器溢出（无新增大段栈帧 spill/fill）。
3. **API 索引洁净**：`index/apis.md` 仅出现该算子真实执行的有效 SIMD C API，不夹带无关初始化接口。

### 5.2 NPU 上板精度与性能验证

1. **精度脚本约束（`tests/validate.py`）**：
   - **严禁使用 `assert` 语句**（在 `python -O` 下会被剔除），所有失败判定必须显式 `raise RuntimeError(...)`；
   - 必须覆盖：数值精度（相对/绝对误差与容差门限）、mask/边界透传 bit-exact 校验、输入张量只读不变性校验；
   - 推荐提供 `--profile`（兼容原静态变体名过滤）与 `--extended`（覆盖非对齐尾块、非驻留权重、超大 shape 分块回退等动态边界用例）。
2. **性能无回退核对**：
   - 在目标 NPU 上以**同设备、同输入、纯设备核函数耗时口径**（ACL Event `aclrtRecordEvent` / `aclrtEventElapsedTime`，含预热与多次重复取中位数/均值）配对对比原 codegen 基线与合并后单文件核函数，确认合并与反 SSA 清理未引入性能回退。

### 5.3 本地阅读面与门禁检查

修改完成后，必须在仓库根目录依次执行并通过全部命令：

```bash
# 1. 重建样例阅读面与 outline.json / index/*
python3 .asc_harness/modules/samples/build.py build

# 2. 校验阅读面新鲜度、schema、预算、图对称性与禁止 build-spec.json 等约束
python3 .asc_harness/modules/samples/build.py check

# 3. 校验全局只读查询 CLI
python3 .asc_harness/modules/samples/cli.py list --family vector_indexing
python3 .asc_harness/modules/samples/cli.py show <sample>

# 4. 运行自动化回归测试
pytest .asc_harness/modules/samples/tests/
python3 .asc_harness/tests/test_harness_gates.py
python3 .asc_harness/scripts/check_layering.py
```

> 提示：后续新增样例时，请在 `sample.json` 中选择受控的 `family`、`patterns`、`dtypes` 与 `execution`，补齐双向对称的 `similar_to`，并同步更新 `.asc_harness/modules/samples/tests/test_agentic_surface.py` 中的样例计数断言（或按目录动态校验）。
