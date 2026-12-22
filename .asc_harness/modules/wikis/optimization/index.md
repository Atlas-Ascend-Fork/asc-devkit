# 按算子族查询优化范式

本专题位于 `.asc_harness/modules/wikis/optimization/`。先核对目标和算子语义，按[算子分类体系](#算子分类体系)进入对应分册，再查跨族机制和适用边界。返回候选策略、条件、出处和未验证项，不承诺实测收益。

文中的 `references/` 相对本专题根目录。完整样例查 samples，接口声明查 apis，硬件数值查 facts。当前目录仅保留专题入口框架、编写规范（[authoring.md](authoring.md)）与 `references/` 空目录占位，具体算子族分册、范例及验证测试脚本后续按需新增。具体工程到 samples 核对，源码摘录不代表已经构建。

## P0：CANN SDK 安装目录只读

Agent 不得修改 `$ASCEND_HOME_PATH`、`$ASCEND_OPP_PATH` 及任意 `Ascend/cann-*` SDK 安装目录，包括编辑、覆盖、删除、移动、重命名、修改权限或创建文件。

设备侧计算、搬运和同步使用目标 SDK 支持的 C API，片上存储以地址、槽位和事件管理；不使用高阶整算子接口。接口声明与执行限制按 [asc-harness-query-find-kernel-apis](../../skills/query/asc-harness-query-find-kernel-apis/SKILL.md) 核对。

## RegBase 实现选型

在 DAV_3510 编写或改造 Reg VF 时，结合后续补充的 `references/` 范例与[真实算子索引](../../samples/regbase-operators.md)查找相似实现。区分可构建模板、带注释摘录与真实工程，并打开实际代码。新 RegBase 算子须通过真实算子索引阅读至少一个经确认包含 RegBase 证据的真实工程。改造现有 Reg VF 时，任一来源的匹配样本均可作为参考。未找到适用资源时，记录查询结果和证据缺口，给出目标工程的验证方案。

需要确认 RegBase API 时，使用调用方提供的接口声明和适用范围核对候选实现。证据不足时仍可返回候选范式和适用条件，将涉及的芯片、版本、接口名及待验证项交回调用方。

## 先按目标代际筛选

按下表定位算子族和目标架构：`arch35` = A5（DAV_3510）。纯通用知识不分目录。族级 guide 以策略路由和适用范围概览为主，主题分册说明实现依据。适用范围不等于实测范围，跨代迁移须重新核对精确 SoC、UB/L1 容量、对齐与目标 SDK 能力。

**RegBase / Reg / MicroAPI / VF 知识及范例是 arch35 独占**。其他路线也须核对精确 SoC 与目标 SDK 能力，不能凭算法名称推断兼容。

## 算子分类体系

按 **算子族（operator family）** 组织优化知识，同一族内所有变体共享同一份文档（如 `matmul`、`matmul_mxfp4`、`batch_matmul`、`matmul_a16w16` 等均归入 `matmul` 族；`matmul_all_reduce`、`allgather_matmul`、`matmul_reducescatter`、`alltoall_matmul` 等均归入 `mc2` 族）。如果该算子存在多个代际，则代际目录在算子族目录之下；同一代际下的独立专题方法链（如双核延迟线建模）放在代际目录之内并由族级 `guide.md` 索引。

| 类别 | 典型算子 | 适用架构 | 状态 |
|------|---------|---------|------------|
| MatMul 矩阵乘类 | MatMul, BatchMatMul, GroupMatMul, GroupedMatmul, MatMul_MXFP4, MatMul_A16W16 | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| MC² 通算融合类 | matmul_all_reduce, allgather_matmul, matmul_reducescatter, alltoall_matmul | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| FlashAttention 注意力类 | FusedInferAttentionScore, FlashAttention, FlashMlaWithKvcache, KvQuantSparseFlashAttention, SparseFlashAttention, SCFA | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| RadixSort 基数排序类 | TopK, KthValue, Sort, ArgSort, ArgMax/Min | arch35：TopK | 📋 待按需补充 |
| Scalar 编码与诊断 | 任意 ScalarBound 算子 | 通用；硬件参数按目标核验 | 📋 待按需补充 |
| Reduction 归约类 | ReduceSum, Softmax, LayerNorm, RMSNorm, ArgMax | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| Scan / Cum 前缀扫描类 | Cumsum, Cummin, Cummax, Cumprod, LogCumsumExp | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| Gather 索引类 | GatherV2, Gather, torch.gather, Embedding | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| Elementwise 逐元素类 | Sin, Cos, Abs, Exp | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| Broadcast 广播类 | Add, Mul, Sub 等含广播轴算子；**Cdist/距离归约类在 reduce 维=1 时退化为广播** | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| Scatter 按轴散射类 | Scatter, ScatterAdd, ScatterReduce（对应 CANN ScatterElementsV2 / ONNX ScatterElements；**不含** ScatterNd/ScatterUpdate/ScatterList） | arch35（DAV_3510 / A5）的 SIMT 实现 | 📋 待按需补充 |
| Conversion 数据转换类 | Transpose, Concat, Split | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| Convolution 卷积类 | Conv2D, DepthwiseConv, Conv3DDX（反卷积输入梯度 stride≥2）, Conv3DDW（权重梯度） | arch35（DAV_3510 / A5） | 📋 待按需补充 |
| NN 神经网络类 | GroupNorm | — | 📋 规划中 |
| Random 随机类 | RandomUniform, Dropout | — | 📋 规划中 |
| SIMT 进阶优化 | 条件分支、离散索引等不规则操作（**编程模型层优化**；仅在算子族选定实现仍使用 SIMT 后叠加） | arch35（DAV_3510 / A5） | 📋 待按需补充 |

“典型算子”只用于映射算子族，不代表每个变体都有同等实现证据。具体变体必须先证明共享 ABI、模板和 feature 路径，否则记录 `architecture_reference_gap`。

> 未收录的算子族返回「该算子族优化知识暂未收录」。各族详细的优化类型、叠加关系、选型决策在补充后存放于 `references/<family>/` 目录。
>
> **"数据依赖寻址"是一整类，先分读侧还是写侧**：访存地址由运行期数据（indices / offsets 张量）决定的算子，读侧（聚集）归入 Gather 族，写侧（散射）归入通用写入归约与 Scatter 族。这类算子外形逐元素，极易误判进 Elementwise 族，但两者优化范式相反：判据是**地址是否数据依赖**，而不是计算外形像不像 elementwise。
>
> **先完成主算子族及数据依赖写入选路，再决定是否进入 SIMT 进阶优化**：融合算子保留主族；只要存在多个源写同一目标，就叠加评估数据依赖写入归约策略。只有选定实现仍包含 SIMT 时，才继续使用 SIMT 进阶优化指南优化线程数、寄存器压力、VF 内分支和访存。
>
> **融合算子的优化**：融合算子必须按内部计算单元拆解，而不是按外层算子名称排除基础族。例如 AddRelu 可拆解为 Broadcast（Add）+ Elementwise（Relu）。如果融合计算流程包含矩阵乘单元，则每个矩阵乘单元都必须独立命中 MatMul 族，再把结果与外层 Vector/Reduction/通信路径合并分析；外层名称不能把它判为“非 MatMul”。
>
> **内嵌 MM 的计算引擎边界**：保留 Cube MMAD、改用低阶接口重建 `L1 → L0 → Mmad → Fixpipe` 流水，与把 MM 计算替换为 AIV 向量指令是两条不同路线。向量寄存器驻留链只适用于已经确认是向量计算链的 AIV 路径，不能作为 MM 替换或内嵌 MM 的默认依据。

## 公共优化能力（跨算子族）

| 优化类型 | 适用架构与场景 | 状态 |
|---------|---------|------|
| **数据依赖写与重复目标归约** | 通用算法选路；具体 API 和收益按目标核验 | 📋 待按需补充 |
| **尾块处理（Tail Block）** | arch35；数据量不能被 tile 大小整除 | 📋 待按需补充 |
| **小 shape / 时延主导（latency-bound）优化** | arch35；固定开销主导场景的 floor/roofline 与单变量 A/B | 📋 待按需补充 |
| **UB 常驻复用与 Bank 冲突** | 容量与 padding 按目标取证 | 📋 待按需补充 |
| **CV 融合（Cube-Vector 协同）** | arch35；Cube（MMAD）与 Vector 协同的融合算子 | 📋 待按需补充 |
| **Reg VF 范例与 RegBase 范式** | arch35 独占；按计算模式、前置条件与陷阱索引组织 | 📋 待按需补充 |

## 查询方式

需要查看上游算子实现或编程示例时，查阅调用方提供的或本地检出的 `ops-nn`、`ops-transformer`、`ops-math`、`ops-cv` 或 `asc-devkit`（本仓）仓库，并在引用中保留对应 commit。

| 输入 | 必需 | 说明 |
|------|------|------|
| 精确 SoC / 架构 | 是 | 从请求和目标工程取证；多个目标分别查询 |
| 算子名 | 是 | 如 `matmul` / `matmul_mxfp4` / `batch_matmul` |
| 优化类型 | 否 | 如 `pingpong` / `swat` / `streamk` / `fullload` / `scale_coalescing` / `mte2_preload`；不提供则加载目标代际适用部分 |

查询流程：**算子名 → 拆解内部计算单元 → 映射到算子范式 → 按目标代际读取 `references/<family>/` 中对应的 `guide.md` 与公共优化经验 → 完成族级选路、模板和 Tiling 方案 → 判断选定实现是否使用 SIMT → 必要时进入 SIMT 进阶优化**。算子族映射规则：精确匹配族名直接命中；以族名为前缀或核心词（如 `matmul_mxfp4`、`batch_matmul`）归入该族；其他形态由调用方按功能显式指定。融合算子要为每个内嵌计算单元记录独立的族、数据流和实现路线。

### SIMT 进阶优化门控（算子族优先）

SIMT 是编程模型层的进阶优化，不能替代算子族选型。按以下顺序执行：

1. 初次读取源码时只记录 `simt_candidate`：出现 `__simt_vf__` 或 `Simt::VF_CALL` 可直接记录；出现 `asc_vf_call` 时检查目标函数是否由 `__simt_vf__` 修饰，或是否使用 `threadIdx` / `blockIdx` / `blockDim` / `gridDim` 等 SIMT 内置变量。`asc_vf_call` 也可调用 SIMD VF，不能仅凭调用名判定；`__launch_bounds__` / `LAUNCH_BOUND` 等弱特征只作为辅助证据。
2. 无论是否记录 `simt_candidate`，先按精确目标筛选算子族，读取 `references/<family>/` 中目标适用的指南与模板，完成实现路径、模板、数据流和 Tiling 选型。禁止先按 SIMT 指南打磨现有实现。
3. 族级选定实现不使用 SIMT 时，清除 `simt_candidate`，不加载 SIMT 指南。即使原始 kernel 使用 SIMT，也应按族级结果改走选定路径。
4. 族级选定实现使用 SIMT 时，再加载 SIMT 性能优化指南，把适用 Rule 作为族级方案之后的进阶优化项；族级指南始终具有更高优先级。
5. 报告先记录算子族、选定路径、模板和 Tiling，再单列可选的 SIMT 进阶项及证据（文件、函数或调用点、profiling 瓶颈、参考 Rule）。实施阶段保持同一顺序，不能只凭源码命中标记提前进入 SIMT 优化。

## 内容形态

知识以 Markdown 为入口；实现指导型算子族（如 `broadcast`）提供 Markdown 代码片段，并在族级指南中给出链接和适用范围。

按 [asc-harness-query-find-kernel-apis](../../skills/query/asc-harness-query-find-kernel-apis/SKILL.md) 查阅目标版本的接口声明、支持类型和执行限制。

[维护与扩展算子族](authoring.md)
