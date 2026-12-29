# Ascend C API 注释规则、常驻分组契约与索引规范（Schema v1）

本文档是 `asc-devkit` C API 注释体系（`dav-3510` / Ascend 950PR&950DT）的**统一规则与常驻基础知识总纲**，定位为：
1. **常驻上下文的基础分组契约（不再注入 `.h` 头文件顶部）**：按 Doxygen `@ingroup` 分类树集中声明每类 API 共享的执行域、VF 恒为 `PIPE_V`、片上 Buffer 容量与同步骨架，让模型第一时间可见且常驻上下文（机读真源 [group_contracts.json](sources/dav-3510/group_contracts.json)）；
2. **单 API 声明级原子字段与 16 类纯执行域 Profile 规范**：界定写入 `.h` 中每个 API 声明旁的精简高危字段（机读真源 [schema.json](schema.json)）；
3. **后续头文件索引（Header Index）的独立真源**：不依赖外部 `knowledge` API 表格，直接由 `.h` 注释 + 本文档驱动构建结构化索引。

---

## 1. 全局不变量（整个 SIMD C API 通用，绝不在单 API 注释中重复）

以下规则适用于 `include/c_api/` 全部公开 SIMD C API，**只在本文档常驻声明一次，严禁在单 API 注释中重复**：

1. **编译选项边界（严禁写入单 API 注释）**
   - **非规格化数/FTZ 编译选项**：整个 SIMD C API 面向固定硬件指令契约，**不依赖也不响应 `--cce-ftz=false` 等编译器选项**来开启原生不支持非规格化数的指令输出；单 API 仅在 `@param [in]` 与 `@return` / `@param [out]` 中直接用自然语言说明硬件对非规格化数输入/输出的处理行为，**严禁在单 API 注释中出现 `--cce-ftz` 等编译选项**。
   - **SIMT 编译模式与 Host 头文件隔离**：SIMD C API 头文件（`c_api/asc_simd.h`）与接口仅限设备侧 SIMD 内核，不适用于纯 SIMT 编译模式（`--enable-simt`），且 Host `.cpp` 文件严禁包含 `c_api/asc_simd.h`。
2. **执行域与 `constexpr` 调用规则（实机 `bisheng --npu-arch=dav-3510` 验证）**
   - **`VF`（`__simd_callee__`）**：`simd_c_api.reg_compute.*` 全部 18 个子组 + `reg_sync.h`（`asc_mem_bar`），**必须**在 `__simd_vf__` 自由函数（不能是类成员函数）内调用，并由核函数通过 `asc_vf_call<vf_fn>(args...)` 启动；整个 `__simd_vf__` 函数外层恒属 **`PIPE_V`**，VL = `asc_get_vf_len()` = 256B（64 FP32 / 128 FP16 / 256 B8）。`reg_compute` 寄存器计算接口无 `repeat` 参数，不受 UB 向量指令 `uint8_t repeat <= 255` 限制；带掩码的 `reg_arith` 计算默认按**清零掩码**语义将无效 lane 置 0（如需保留原值须用 `asc_select` 或 `asc_copy`）。规约后的标量浮点计算（如 `1.0f / sum`）应在 VF 外的主标量流水 `PIPE_S` 中配合 `PIPE_V -> PIPE_S` 与 `PIPE_S -> PIPE_V` 事件同步完成。
   - **VF 循环归纳变量硬约束（`uint16_t` 必选，防 `Induction variable must have a type uint16_t`）**：在 `__simd_vf__` 内的 `for` 循环（含 Hardware Loop 与 `asc_update_addr_reg_*` 迭代）**归纳变量必须声明为 `uint16_t`**，起始值为 `0`、步长为 `1`、循环边界在循环内不可修改、嵌套不超过 4 层且避免运行时 `if/else` 分支；使用 `int`/`int32_t`/`uint32_t`/`size_t` 会触发编译报错 `error: Induction variable must have a type uint16_t`。标准写法：`for (uint16_t i = 0; i < repeat_times; ++i) { ... }`；尾块用 0/1 计数循环 `for (uint16_t i = 0; i < has_tail; ++i) { ... }` 替代运行时 `if`，编译期分支用 `if constexpr`。
   - **`constexpr` 编译期规则**：在 `__simd_vf__` 内，**所有带设备侧限定符的 `constexpr` 函数（`__aicore__ constexpr` 或 `__simd_callee__ constexpr`，例如 `asc_get_vf_len()` 及用户自定义设备侧 `constexpr` 辅助函数）以及 `constexpr` 常量表达式 / `if constexpr` 均可直接调用**（编译期求值，不发射运行时硬件指令）。注意：未加 `__aicore__`/`__simd_callee__` 修饰的普通 `constexpr` 函数默认归属 `__host__`，在 VF 内调用会编译报错；VF 内自定义 `constexpr lambda` 须携带 `__simd_callee__`；非 `constexpr` 的运行时 `__aicore__` 接口仍严禁在 VF 内调用。
   - **`AIV` / `AIC` / `Scalar` / `Core`（`__aicore__`）**：`scalar_compute`、`vector_compute`、`vector_datamove`、`cube_compute`、`cube_datamove`、`atomic`、`cache_ctrl`、`sync`、`spr`、`utils`、`experimental`，运行于核函数作用域（`__simd_vf__` 外）；AIC 与 AIV 各自执行本侧指令（例如 Cube 指令在 AIV 上为空操作）。
3. **两层硬件流水模型（按执行域严格解耦，零冗余）**
   - **核函数（`__aicore__` 9 类）使用 `@pipeline`**：`PIPE_V` / `PIPE_MTE2` / `PIPE_MTE3` / `PIPE_MTE1` / `PIPE_M` / `PIPE_S` / `PIPE_FIX`，跨流水依赖通过 `asc_sync()`、`asc_sync_notify`/`asc_sync_wait` 或 `asc_lock`/`asc_unlock` 同步；核函数卡片**绝不出现 `@vf_pipeline`**。
   - **VF 侧（`__simd_callee__` 7 类）不再写 `@pipeline`**：因整个 `__simd_vf__` 恒为 `PIPE_V`，所有纯 VF 卡片省略 `@pipeline`。参照官方 `asc_mem_bar.md` 表 3，VF 内参与 `asc_mem_bar` 同步的流水只有 **`VEC_LOAD`**（UB→Reg）、**`VEC_STORE`**（Reg→UB）以及普通指针读写 `SCALAR_LOAD`/`SCALAR_STORE`：
     - **纯寄存器计算 5 类**（`arith_basic` / `fused_reduce` / `reg_convert` / `reg_compare` / `reg_move_logic`）不访问 UB、同寄存器硬件保序，**既不写 `@pipeline` 也不写 `@vf_pipeline`**；
     - **仅 Reg 与 UB 搬运（`vf_ub_mem`）与 VF 同步控制（`vf_sync`：`asc_mem_bar`）** 标注 **`@vf_pipeline`**（`VEC_LOAD` / `VEC_STORE`）。
4. **数值语义、饱和模式 API 与内存约束分工**
   - **饱和配置统一指向 C API**：实机（`dav-3510`）验证，`asc_set_saturation_flag(asc_saturation_mode::FLOAT, enable)` 在 Vector 侧仅影响 **`half`** 算术/复合/归约（不影响 `float` FP32），在 Cube 侧影响全部浮点 `asc_mmad*`；`asc_set_saturation_flag(asc_saturation_mode::INT, enable)` 影响 `int16_t`/`int32_t` 加减乘（不影响 `addc`/`subc`）；窄化类型转换由 `asc_set_saturation_strategy` + `asc_set_saturation_flag` 控制。上述改变计算数值结果的全局模式开关统一写入 **`@num_mode`**（使用 C API 名而非裸 CTRL 比特号）。
   - **类型转换无近似 ULP 偏差**：`reg_convert` / `scalar_convert` 按 `@rounding` 硬件精确舍入（`RN`/`RNA` ≤ 0.5 ULP，`RD`/`RU`/`RZ`/`RO`/`RH` < 1 ULP），不设 `@max_ulp`。
   - **边界值 vs 内存约束严格正交**：`@boundary` 严格仅限**数值计算 6 类**（`±Inf`/`NaN`/除零/溢出饱和；`mask=0` 与全 0 掩码行为归 `@param [in] mask` / `@return`，标量位运算的输入 0 返回值与位下标取模分别归 `@return`/`@param`）；**零长度/零步数 NOP**（`size==0`/`repeat==0`/`m/k/n==0`）聚合到对应 `@param`；**地址对齐与合法范围/报错**聚合到 `@alignment`；**源/目的地址重叠约束**独立为 `@overlap`（仅多指针数据搬运/排序 3 类）；**流水同步与配对死锁**归 `@sync`；**调用前/后须成对配套的非同步 API**（预处理/收尾/VA/Bias/辅参/刷 Cache）归 **`@paired_api`**；**适用核类型与限定符范围**归 **`@call_scope`**。
5. **片上 UB 声明、地址空间强转、常用编译期枚举与标准 AIV 核函数骨架**
   - **UB 数组声明、容量与无掩码加载读宽**：UB 暂存区在核函数作用域内声明为一维固定长度数组（`__ubuf__ T buf[N];`，不支持多维或动态数组），默认 248 KiB 可用 UB 容量（逐接口对齐要求与越界行为见 `@alignment`）。注意：无掩码 `asc_loadalign` 始终按完整 256B 寄存器宽度读取（64 FP32 / 128 FP16），即使尾块计算或写回使用部分掩码，源 UB 缓冲区容量仍须按完整 VL 倍数预留。
   - **动态掩码计数器语义**：`asc_update_mask_b{8,16,32}(remaining)` 会原地递减 `remaining`（按引用修改）；多行/多独立域循环须每行重置副本，切勿用已被修改的变量派生指针偏移或重复手工递减。
   - **地址空间指针解引用硬约束（仅 `__ubuf__`/`__gm__`/local 可解引用，防 `only __ubuf__ and __gm__ and local memory pointer can be dereferenced`）**：设备侧仅允许对 `__ubuf__`、`__gm__` 和局部（private/stack）指针直接标量解引用（`*ptr` 或 `ptr[i]`）；**严禁对 `__cbuf__`（L1）、`__ca__`（L0A）、`__cb__`（L0B）、`__cc__`（L0C）指针做标量解引用或下标取值**（例如写 `a_l1[slot]` 传参会触发编译报错 `error: only __ubuf__ and __gm__ and local memory pointer can be dereferenced`）。L1/L0 缓冲区只允许指针算术偏移后传给 DMA/Cube 接口（标准写法：`__cbuf__ half* slot_ptr = a_l1 + slot * tile_elems; asc_copy_gm2l1_nd2nz(slot_ptr, ...);`）；在 `__simd_vf__` 内仅支持 `__ubuf__` 指针参数（不可直接访问 `__gm__`）。
   - **地址空间指针与同宽寄存器强转（禁止跨空间 `reinterpret_cast`）**：BiSheng 编译器禁止用 C++ `reinterpret_cast` 在不同地址空间（如 `void*`/`uint8_t*` ↔ `__gm__ T*` 或 `__ubuf__`/`__cbuf__`）之间强转，**必须使用 C 风格强转**（如 `(__gm__ float*)raw_ptr`、`(__ubuf__ int32_t*)ub_ptr`）；VF 内同 VL 矢量寄存器按位重解释同样使用 C 风格强转（如 `asc_storealign_pack((__ubuf__ int32_t*)dst_b16, (vector_int32_t)src_b16, mask_b32)`）。
   - **编译期内置枚举速查（定义在编译器内置头，无需上板 grep）**：
     - **`asc_create_mask_b{8,16,32}(pat_mode)` 全部 15 个合法 `PAT_*` 常量**：`PAT_ALL`（全 1）、`PAT_ALLF`（全 0）、`PAT_VL1`/`PAT_VL2`/`PAT_VL3`/`PAT_VL4`/`PAT_VL8`/`PAT_VL16`/`PAT_VL32`/`PAT_VL64`/`PAT_VL128`（低 N 元素有效）、`PAT_H`（低半区）、`PAT_Q`（低 1/4 区）、`PAT_M3`（3 的倍数下标）、`PAT_M4`（4 的倍数下标）。**不存在 `PAT_EVEN`/`PAT_ODD`/`PAT_HALF`**；动态尾块用 `asc_update_mask_b{8,16,32}(remaining)`；`b16` 偶/奇掩码可用 `asc_create_mask_b32(PAT_ALL)` 与 `asc_not(asc_create_mask_b32(PAT_ALL), asc_create_mask_b16(PAT_ALL))`。
     - **`asc_mem_bar(mem_type)` 全部 12 个合法 `MEM_TYPE` 常量**（源→目的流水）：矢量↔矢量 `VV_ALL`/`VST_VLD`/`VLD_VST`/`VST_VST`；矢量→标量 `VS_ALL`/`VST_LD`/`VLD_ST`/`VST_ST`；标量→矢量 `SV_ALL`/`ST_VLD`/`LD_VST`/`ST_VST`。
     - **逻辑运算重载约束**：有效 `asc_or` 仅支持整型矢量（`int8_t`/`uint8_t`/`int16_t`/`uint16_t`/`int32_t`/`uint32_t`）与 `vector_bool`，不支持 `vector_half`/`vector_bfloat16_t`/`vector_float`（浮点合并请用 `asc_select`，或先 C 风格强转为整型寄存器）。
     - **位宽比 1:2 / 2:1 类型转换掩码与搬运铁律**：`reg_convert` 掩码按**源操作数位宽**解释——`asc_half2float`/`asc_bfloat162float`（`b16→b32`）按 `b16` 掩码解析（`ASC_POSITION_EVEN` 检查 `4*i` 位，故 `b16`/`b32` 掩码均可；`ASC_POSITION_ODD` 检查 `4*i+2` 位，**必须传 `b16` 掩码**，误传 `b32` 掩码会全零输出）；`asc_float2half_*`/`asc_float2bfloat16_*`（`b32→b16`）按 `b32` 掩码解析且**始终清零另一奇偶位**；推荐标准流水 `asc_loadalign_unpack` → `ASC_POSITION_EVEN` + `b32` 掩码 → `asc_storealign_pack((__ubuf__ int32_t*)dst, (vector_int32_t)reg, mask_b32)`。
   - **标准 AIV 核函数流水骨架**：`asc_init()` → `asc_copy_gm2ub_align`（`PIPE_MTE2`）→ 跨流水同步（`asc_sync()` 或 `asc_sync_notify/asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_IDx)`）→ `asc_vf_call<vf_fn>(...)`（`PIPE_V`）→ 跨流水同步（`PIPE_V -> PIPE_MTE3`）→ `asc_copy_ub2gm_align`（`PIPE_MTE3`）→ 退出前排空（`asc_sync()` 或细粒度 `asc_sync_notify/wait(PIPE_MTE3, PIPE_S, EVENT_IDx)`；双缓冲复用槽位前须补齐 `PIPE_MTE3 -> PIPE_V` / `PIPE_V -> PIPE_MTE2` 反向同步）。
6. **已验证注释信任与防逃逸指引**
   - 凡已在头文件声明旁标注 Schema v1 原子字段（`@max_ulp`、`@rounding`、`@boundary`、`@alt_impl`、`@vf_pipeline`、`@alignment`、`@num_mode`、`@paired_api`）及 `@param`/`@return` 非规格化数/掩码语义的接口，均已对照 `dav-3510` 官方资料与 Ascend 950PR 实机核验。
   - 当头文件注释与本文档已明确给出精度、非规格化数保留/清零、掩码位宽、奇偶位映射、对齐要求或 `@alt_impl` 补偿公式时，**应直接采用并编写算子实现，无需额外翻阅私有实现头文件、反汇编或编写防御性板端硬件微探针重复验证**；仅在头文件未注释或遇到未记录的编译/实测异常时再下钻排障。
7. **解耦、纯净与单重载自描述红线**
   - **每个重载只写自己（严禁跨重载/兄弟接口串台）**：贴在某条函数声明上的注释**只描述该重载自身**，严禁在括号里补充其他 dtype 重载、其他参数形态重载（如在普通指针重载里提 `addr_reg`、在 `float` 重载里提 `half`、在 3 参连续搬运里提 10 参常量填充或 `ub2ub`）或其他兄弟接口的依赖与约束；当前重载无依赖或无重叠约束时直接写 `None`（必要时仅说明本重载自身原因），跨重载差异由各自声明对应的精确锚点分别承载。
   - 注释正文采用纯标准 Doxygen 语法，严禁 `[asc-harness:...]` 等工具耦合标记、严禁 `N/A`/`unverified` 占位行、严禁泄露非对外内部符号（`vexp`、`vln`、`vdiv`、`vsqrt`、`pset_b32/b16/b8`、`mem_bar`、`__builtin_*`、`ExpImpl`、`*_intf_impl.h`）。
   - **头文件顶部零侵入**：组契约统一沉淀在本文档（`rule.md`）常驻上下文，**不再向 `.h` 头文件顶部注入 `@defgroup` 或 `@file+@ingroup` 注释块**。

---

## 2. 功能域 3 支柱 × 16 类纯执行域 Profile 与常驻分组契约（覆盖 `dav-3510` 全部 46 个有效分组 + `reg_sync.h`）

每张卡片仅属单一执行域（**零 `VF + Scalar/Core` 混合卡**），清晰拆分为两层：
- **单 API 声明级字段（写入 `.h`）**：只放该重载特有、不写易错的原子字段（卡片中列出的均为该类必填）；
- **常驻组契约（归 `rule.md`）**：该类所有 API 共享的执行域、VF 外层 `PIPE_V`、片上 Buffer 容量与通用同步基线。

### 支柱 1：计算与变换（9 类 = 5 纯 VF + 4 纯 `__aicore__`）

| # | Profile ID | 业务分类 | 执行域 | 覆盖 `@ingroup` | 单 API 注释字段（`.h`） | 常驻组契约（`rule.md`） |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `arith_basic` | 基础算术 | `VF` | `reg_arith` | `@max_ulp`、`@boundary`、`@num_mode`、**`@alt_impl`** | `VF __simd_callee__`（外层恒 `PIPE_V`，VL=256B），无 UB 流水 |
| 2 | `fused_reduce` | 复合与归约 | `VF` | `reg_fused` · `reg_reduce` | `@max_ulp`、`@math_model`、`@boundary`、`@num_mode` | `VF __simd_callee__`（外层恒 `PIPE_V`，VL=256B），无 UB 流水 |
| 3 | `reg_convert` | 寄存器转换 | `VF` | `reg_convert` | **`@rounding`**、`@boundary`、`@num_mode` | `VF __simd_callee__`（外层恒 `PIPE_V`，VL=256B），精确舍入无 ULP 误差 |
| 4 | `reg_compare` | 寄存器比较 | `VF` | `reg_compare` | `@boundary` | `VF __simd_callee__`（外层恒 `PIPE_V`），`NaN`/`±0.0`/`±Inf` 比较规则，不受饱和开关影响 |
| 5 | `reg_move_logic` | 搬运、逻辑与掩码 | `VF` | `reg_mask` · `reg_logic` · `reg_copy` · `reg_broadcast` · `reg_permute_sel` · `reg_gather` · `reg_index` · `reg_histogram` | *(仅用 L0，无额外 L2 字段)* | `VF __simd_callee__`（外层恒 `PIPE_V`）；`mask=0`/全 0 掩码与移位边界统一见 `@param`/`@return` |
| 6 | `scalar_convert` | 标量转换 | `Scalar` | `scalar_convert` | `@pipeline`、**`@rounding`**、`@boundary`、`@num_mode` | `Scalar __aicore__`（`__simd_vf__` 外），精确舍入无 ULP 误差 |
| 7 | `scalar_bit` | 标量位运算 | `Scalar` | `scalar_bit` | `@pipeline` | `Scalar __aicore__`（`__simd_vf__` 外），64 位位运算（位 0 返回值归 `@return`，`idx` 取模归 `@param`） |
| 8 | `ub_sort_transpose` | UB 排序与转置 | `AIV` | `vector_compute.vector_sort` · `vector_permute_sel` | `@pipeline`、`@alignment`、`@overlap`、`@paired_api` | `AIV __aicore__`；可用 UB 248 KiB；异步 `PIPE_V` 前后同步；`repeat==0` NOP 见 `@param` |
| 9 | `cube_compute` | 矩阵乘加 | `AIC` | `cube_compute.mmad_compute` | `@pipeline`、`@math_model`、**`@layout`**、`@boundary`、`@num_mode`、`@paired_api` | `AIC __aicore__`（AIV 空操作）；L0A/B 512B(64K)、L0C 1024B(256K)；同步 `MTE1→M→FIX`；`m/k/n==0` NOP 见 `@param` |

### 支柱 2：数据搬运与缓存（4 类 = 1 VF + 3 `__aicore__`，全无 `@boundary`）

| # | Profile ID | 业务分类 | 执行域 | 覆盖 `@ingroup` | 单 API 注释字段（`.h`） | 常驻组契约（`rule.md`） |
| --- | --- | --- | --- | --- | --- | --- |
| 10 | `vf_ub_mem` | Reg 与 UB 搬运 | `VF` | `reg_compute.{load, store, ub_gather, scatter, reg_addr_reg}` | **`@vf_pipeline`**、`@alignment`、`@paired_api` | `VF __simd_callee__`（外层恒 `PIPE_V`），按位无损；可用 UB 248 KiB；重叠 UB 按 `@vf_pipeline` 插 `asc_mem_bar` 同步 |
| 11 | `vector_dma` | 矢量数据搬运 | `AIV` | `vector_datamove.*` | `@pipeline`、`@alignment`、`@overlap`、`@paired_api` | `AIV __aicore__`；可用 UB 248 KiB / `size` 按字节（`size==0` NOP 见 `@param`）；异步与 `PIPE_V` 同步 |
| 12 | `scalar_mem_atomic` | 标量搬运与原子 | `Scalar` | `scalar_load` · `scalar_store` · `atomic.scalar_atomic` · `cache_ctrl` | `@pipeline`、`@alignment`、`@paired_api` | `Scalar __aicore__`；DCache 64B / ICache 2 KiB；绕过 Cache 须维护一致性；原子整型回绕见 `@return` |
| 13 | `cube_dma` | 矩阵搬运 | `AIC` | `cube_datamove.{cube_compute_load, cube_compute_store}` | `@pipeline`、`@alignment`、**`@layout`**、`@sync`、`@overlap`、`@paired_api` | `AIC __aicore__`；L0A/B 64K / L0C 256K；无 L1→GM 直通路径；零步数 NOP 见 `@param` |

### 支柱 3：同步与配置（3 类 = 2 Core + 1 VF，零混合卡）

| # | Profile ID | 业务分类 | 执行域 | 覆盖 `@ingroup` | 单 API 注释字段（`.h`） | 常驻组契约（`rule.md`） |
| --- | --- | --- | --- | --- | --- | --- |
| 14 | `core_sync` | 核内/核间同步 | `Core` | `sync.{intra_core_sync, inter_core_sync}` | `@pipeline`、`@sync`、`@call_scope` | `Core __aicore__`（`__simd_vf__` 外）；核间同步必用 `__mix__` |
| 15 | `sys_config` | 系统与模式配置 | `Core` | `utils.{sys_init, sys_var, sys_misc}` · `spr` · `experimental` · `*_aux_config` · `atomic.datamove_atomic` · `vector_mask_config` | `@pipeline`、`@call_scope`、`@paired_api` | `Core __aicore__`（特例：设备侧 `constexpr` 如 `asc_get_vf_len` 可在 VF 内调用）；状态配置须配对关闭 |
| 16 | `vf_sync` | VF 同步控制 | `VF` | `reg_sync.h`（`asc_mem_bar`） | **`@vf_pipeline`**、`@sync` | `VF __simd_callee__`（限 `__simd_vf__` 内，外层恒 `PIPE_V`），同步 VF 内 UB 流水 |

> **上游同 `@ingroup` 混杂特例**：`reg_permute_sel` 内写 UB 的 `asc_squeeze_and_storeunalign*` 另许 `@vf_pipeline`/`@alignment`/`@overlap`/`@sync`/`@paired_api`，`reg_index` 中 `asc_arange(half)` 另许 `@num_mode`/`@boundary`；`cube_load_aux_config` 内填 L1 的 `asc_fill_l1` 另许 `@alignment`/`@overlap`/`@sync`。

---

## 3. Schema v1 字段规范与校验红线

### 3.1 Doxygen 默认字段（L0，6 个基础字段）

| 字段 | 职责 | 说明 |
| --- | --- | --- |
| `@ingroup` | 归属分组键 | 分类锚点：路由到 3 支柱 × 16 类纯执行域 Profile 与 `rule.md` 分组契约。 |
| `@brief` | 重载一句话摘要 | 原样保留；无注释宏由本地 `macro_header` 补齐。 |
| `@override_id` | 重载规范化唯一 ID | 本地注释跨版本主锚点与未来索引主键。 |
| `@archs` | 支持架构列表（如 `3510`、`2201 3510`） | 唯一架构标识与跨代隔离闸门。 |
| `@param [in\|out\|in,out]` | 参数方向、类型语义、mask 清零/保留、取值范围、**`size==0`/`repeat==0`/`m==0` 零长度 NOP**、非规格化入参/`void` 出参 | 通过 `param_additions` 原位幂等拼接到上游 `@param`，审计器校验 `missing_param_targets`。 |
| `@return` | 返回值语义（非 `void` 必填） | 返回类型、有效/无效 lane 填充值（如 `mask=0` 填 `+0.0f`）、非规格化输出、原子回绕与副作用。 |

### 3.2 分类扩展原子字段（L2，14 个全局单一语义原子字段）

| 字段名 | 归属分类（16 类） | 单一职责与规范格式 |
| --- | --- | --- |
| `@pipeline` | **仅 `__aicore__` 核函数 9 类**（严禁出现在纯 VF 7 类与组契约） | **流水类型**：核函数固定硬件流水类型（`PIPE_V`/`PIPE_S`/`PIPE_M`/`PIPE_MTE1/2/3`/`PIPE_FIX`）。 |
| `@vf_pipeline` | **仅 `vf_ub_mem` · `vf_sync`**（2 类） | **VF 流水**：VF 内参与 `asc_mem_bar` 同步的 UB 流水（按 `asc_mem_bar.md` 表 3：`VEC_LOAD` / `VEC_STORE` / `SCALAR_LOAD` / `SCALAR_STORE`）；纯 VF 计算无 UB 流水，不填写。 |
| `@max_ulp` | `arith_basic` · `fused_reduce` | **精度标准**：规格化数输入→规格化数输出区间的最大 ULP 误差（如 `0 ULP`、`<= 1 ULP`）。 |
| `@alt_impl` | **仅 `arith_basic`** | **替代方案**：原生算术能力受限时用 C API 组合的替代计算思路（如 FP32 `asc_exp` 非规格化补偿、`asc_ln` 换底）。 |
| `@math_model` | `fused_reduce` · `cube_compute` | **数学公式**：复合/归约数学等价式（`Fma`/`Exp(Sub)`/二叉树成对累加）或 Cube HF32/MX 累加公式。 |
| `@rounding` | `reg_convert` · `scalar_convert` | **舍入模式**：数值类型转换硬件精确舍入模式（`IEEE 754 RN` / `RNA` / `RZ` / `RD` / `RU` / `RO` / `RH`）。 |
| `@num_mode` | **数值模式受控计算 5 类**（`#1`–`#3`、`#6`、`#9`） | **数值模式**：改变本计算数值结果的全局模式开关 API（`asc_set_saturation_flag(FLOAT/INT/CAST)`、`asc_set_saturation_strategy`、`asc_enable_hf32`、`asc_set_mmad_direction_m/n`）；不受影响写 `None`。 |
| `@boundary` | **严格仅限数值计算 6 类**（`#1`–`#4`、`#6`、`#9`） | **边界值**：仅限于 `±Inf`/`NaN`、除零与溢出/饱和（**全 0 掩码归 `@param [in] mask`/`@return`，绝不混入内存越界、地址重叠、零长度 NOP 或标量位运算返回值**）。 |
| `@alignment` | 数据搬运/排序 5 类（`#8`、`#10`–`#13`）及 `rule.md` 容量基线 | **对齐范围**：逐接口地址空间、起始字节对齐（`32B`/`16B`/`8B`/`4B`/`1B`/`dtype`/`64B`/`128B`）及合法地址范围/未对齐报错或截断行为。 |
| `@overlap` | **仅多指针数据搬运/排序 3 类**（`#8 ub_sort_transpose` · `#11 vector_dma` · `#13 cube_dma`） | **地址重叠**：源/目的操作数地址重叠规则（禁止重叠、前向安全或跨存储体天然隔离）。 |
| `@layout` | **仅 `cube_compute` · `cube_dma`** | **矩阵布局**：Cube 分形格式（`Zz`/`Nn`/`Nz`/`Zn`）、转置支持、维度 padding（M/N 16、K `k0`）与 stride 单位。 |
| `@sync` | `cube_dma` · `core_sync` · `vf_sync`（声明级）及 `rule.md` 组契约 | **流水与同步**：跨流水同步配对、配对缺失死锁约束、VF 重叠 UB 同步（`VST_VST`）及核间合法 `pipe` 集合。 |
| `@paired_api` | 有成对配套非同步 API 的 7 类（`#8`–`#13`、`#15`） | **配套 API**：调用本接口前/后须成对调用的非同步 API（如 `asc_loadunalign_pre`、`asc_storeunalign_post`、`asc_set_va_reg`、`asc_copy_l12bt`、`asc_set_copy_pad_val`、`asc_set_gm2l1_nz_para`、`asc_dcci_*`）；独立可调写 `None`。 |
| `@call_scope` | `core_sync` · `sys_config`（声明级）及 `rule.md` 全组契约 | **调用范围**：适用核类型（`AIC`/`AIV`）、必备限定符（`__simd_callee__`/`__simd_vf__`/`__aicore__`/`__mix__`/`__global__`）与设备侧 `constexpr` VF 可调用规则。 |

### 3.3 校验器硬性禁止项

- **已废弃耦合/宽泛/冗长/晦涩字段**：`precision`、`subnormal`、`subnormal_in`、`subnormal_out`、`boundary_values`、`memory_alignment`、`param_constraints`、`software_workaround`、`exec_context`、`exec_pipeline`、`ulp_error`、`rounding_mode`、`precision_mode`、`addr_alignment`、`data_layout`、`sync_requirement`、`special_values`、`ftz_control`、`arch_scope`、`mask_behavior`、`common_pitfalls`、`related_apis`、`oob_overlap`、`depend`、`context`、`prereq`、`mode_cfg`、`note`/`warning`/`pre`/`post`/`remark`/`detail`/`misc` 等。
- **组契约约束**：`group_contracts.json` 仅允许 `call_scope`、`alignment`、`sync`（禁止 `pipeline`/`vf_pipeline`/`num_mode`/`paired_api`/`overlap`），且仅通过 `rule.md` 呈现、**绝不注入 `.h` 头文件顶部**。
- **禁止编译选项、跨架构泄露与非对外符号**：严禁 `--cce-ftz`/`--enable-simt`、严禁非 `3510` 架构专有符号混入 `dav-3510` 注释、严禁 `vexp`/`vln`/`vdiv`/`vsqrt`/`pset_b32/b16/b8`/`mem_bar`/`__builtin_*`/`ExpImpl`、`[asc-harness:...]` 及 `N/A`/`unverified` 占位行。

---

## 4. 四级头文件注释索引（Header Index）契约

本注释体系 + `rule.md` 直接作为构建 C API 头文件索引的独立真源（架构分片于 `index/<arch>/`，纯自动派生，取代手工维护的外部 API 表格）：

1. **四级结构化主键（`dav-3510` 实测规模：16 类 / 47 组 · 42/78 有效头文件 · 536 符号 · 4,267 函数重载 + 4 宏 = 4,271 条，其中 782 条已注入本地注释）**
   - **L1 分类/组节点（`profile` / `ingroup`）**：取自 `group_contracts.json` / `rule.md`，携带 `pillar`、单一 `domain`（VF/AIV/AIC/Scalar/Core）、必填字段白名单与常驻组契约锚点；
   - **L2 头文件节点（`header_relpath`）**：关联文件内 `3510` 声明的 `profiles[]`、`ingroups[]` 与文件级 `sha256`（增量重建粒度）；
   - **L3 符号族节点（`(api_name, profile_id)`）**：按执行域隔离同名符号（如 `reg_convert` 与 `scalar_convert` 的 `asc_float2half_ro`、`reg_gather` 与 `ub_gather` 的 `asc_gather`），聚合 `header`、`archs`、`(src_dtype, dst_dtype)` 矩阵、`arities[]`、`@pipeline`/`@vf_pipeline` 与 `@paired_api`/`@num_mode`；
   - **L4 单重载节点（`override_id`）**：精确索引规范化签名、`start_line..end_line`、`read_offset`/`read_limit` 行号切片、聚合后的 `@param` / `@return` 与全部 14 个 L2 原子字段（无上游 `@override_id` 的宏与少数重载自动生成确定性主键）。
2. **两层产物与三段式检索闭环（已落地 [header_index.py](scripts/header_index.py)、`interfaces` 与 `asc-harness sdk-index`）**
   - **轻量目录层（`catalog.json` / `catalog.md`，~19 KB）**：L1→L3 树状总览，供首跳快速路由；
   - **全量重载层（`overloads.sqlite` 含 FTS5 v4 子词索引）**：支持按 `domain`/`dtype`/`pipeline`/`vf_pipeline`/`num_mode`/`paired_api`/`call_scope` 结构化过滤，并对符号子词（下划线/驼峰/`X2Y` 拆分与数据类型同义词）、`@brief`/`@param`/`@boundary`/`@alt_impl` 建 FTS5 倒排索引与精确符号加权排序，返回精确行号区间与 `rule.md` 锚点，供 `interfaces read --offset --limit` 或 `lookup --read` 切片直读。
3. **机读消费真源与增量刷新**
   - 规则与 16 类纯执行域 Profile 白名单：`modules/apis/comments/schema.json`
   - 常驻组契约真源：`modules/apis/comments/rule.md` · `modules/apis/comments/sources/<arch>/group_contracts.json`
   - 已校验的注释注入包：`modules/apis/comments/generated/<arch>/annotations.json`
   - 头文件解析与合入原语：`modules/apis/comments/scripts/comment_schema.py::parse_header_declarations()` / `inject_header_annotations()`（按 `sdk_git_rev` + 单文件 `sha256` + `bundle_sha256` 增量重建，自动过滤 `@archs` 与 `deprecated_interface`）。
