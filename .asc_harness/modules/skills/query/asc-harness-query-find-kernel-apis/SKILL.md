---
name: asc-harness-query-find-kernel-apis
description: 只读查询 Ascend C Kernel API 的精确声明、重载、参数语义与 Schema v1 增强注释。对 SIMD / RegBase / Cube C API 通过按需自动构建与增量刷新的 4 级头文件注释索引直达声明切片；对 SIMT 接口支持 `--scope simt` 只读扫描原生 `include/simt_api/` 头文件检索原型与行号切片（并附导航速查）。适用于接口选型、参数单位与对齐核对、同步与精度边界确认。
---

# Ascend C Kernel API 查询

需要工作区时，使用用户为本次任务指定的绝对路径 `$ASC_WORKSPACE`。路径未明确时先询问用户。

核对优化范例时，按目标版本确认源和目的类型、地址空间、参数单位、VF 内调用位置和同步方向。返回证据路径与未验证项，详细步骤见 [C API 索引查询指南](references/capi-index-guide.md)。

本 Skill 通过内置脚本 `scripts/api_query.py` 查询 C API 注释增强 4 级索引与受白名单约束的 `asc-devkit` 头文件。脚本会自动定位当前所在的 `asc-devkit` 仓库根目录（也可由 `ASC_DEVKIT_ROOT` 或 `--root` 指定），按需在用户缓存目录（`~/.cache/asc_harness/api-index/`）构建或增量刷新 4 级索引，直接解析原生 `include/c_api/` 头文件中的 Schema v1 注释，始终保持上游 SDK 头文件只读洁净。

## 适用分工

| 查询需求 | 使用路径 |
| --- | --- |
| SIMD / RegBase / Cube C API（`include/c_api/`）声明、重载、精度、舍入、对齐、重叠、流水、同步与配套接口 | 本 Skill `scripts/api_query.py`（`rules` / `catalog` / `search` / `lookup --read`） |
| SIMT VF、线程索引、Warp、原子、调测与内置宏 | `scripts/api_query.py` 加 `--scope simt`（`catalog` / `search` / `lookup --read` / `status`）只读扫描原生 `include/simt_api/` 头文件，配合 [SIMT API 导航](references/simt/index.md) 与 `read` |
| 跨接口写法、Host ACL 启动、排障与迁移经验 | 由调用方改查 `asc-harness-query-find-wikis` |
| 完整可构建算子参考实现 | 由调用方改查 `asc-harness-query-find-samples` |

## 推荐查询流程（C API 4 级索引）

先确认目标架构（Ascend 950 / `dav-3510` 为默认）与 SDK 版本，再按由粗到精的顺序检索（在 Skill 目录下运行 `python3 scripts/api_query.py`，在其他目录调用时替换为脚本实际路径 `$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-kernel-apis/scripts/api_query.py`；也可直接调用 `python3 "$ASC_WORKSPACE/.asc_harness/resources/apis/access.py" <子命令>`）：

1. **读常驻不变量与分组契约**：首次接触某类接口时运行 `python3 scripts/api_query.py rules [--section invariants|profiles|schema|index] [--profile <id>] [--max-chars 8000]`，掌握 VF 恒属 `PIPE_V`、`__simd_vf__` 循环 `uint16_t` 归纳变量、仅 `__ubuf__`/`__gm__`/local 指针可解引用、全量 `PAT_*` 与 `MEM_TYPE` 常量、256B 无掩码加载读宽、清零掩码与地址空间强转规则。
2. **浏览目录或组合检索**：
   - 按 3 支柱 × 16 类纯执行域或头文件浏览：`python3 scripts/api_query.py catalog [--profile <id>] [--domain VF|AIV|AIC|Scalar|Core] [--header <片段>] [--format text]`
   - 按关键词与 L2 结构化字段过滤：`python3 scripts/api_query.py search "<关键词>" [--dtype float] [--profile <id>] [--pipeline PIPE_MTE2] [--vf-pipeline VEC_LOAD] [--paired-api <api>] [--num-mode <mode>] [--limit 5]`
3. **两段式查重载与单次批量精读声明切片**：
   - 先查符号族摘要或单次批量查多个符号：`python3 scripts/api_query.py lookup <符号1> [<符号2> ...]`（禁止用 shell `for` 循环逐个调用 `lookup` 拼出超长输出；单次调用可传多个符号名或逗号分隔列表，共享同一个 `--max-chars 8000` 预算；当单符号重载数 >3 且未指定 `--dtype`/`--arity`/`--override-id` 时，即使带 `--read` 也会自动输出共享 L2 契约、可用筛选维度与紧凑重载签名 + `override_id` 表）。
   - 精读精确切片：传 `--dtype <类型>`（支持 `half`/`fp16`/`bf16`/`float`/`fp32`/`int32`/`int8` 等别名；符号存在但无匹配重载时自动提示该符号支持的数据类型）或单次传多个 `--override-id` 批量精读：`python3 scripts/api_query.py lookup --override-id <id1> --override-id <id2> --read`（所有子命令统一支持 `--max-chars` 与 `--format json`，放开字符上限传 `--max-chars 0`）。
4. **检索 SIMT 原生头文件或按白名单补读**：
   - 查询 SIMT API（不依赖 C API 4 级索引，直接只读扫描原生 `include/simt_api/**/*.h`，自动提取原型、行号切片及随附注释）：
     - `python3 scripts/api_query.py catalog --scope simt [--header <片段>]`
     - `python3 scripts/api_query.py search "<关键词>" --scope simt [--api <模式>] [--dtype <类型>] [--header <片段>] [--limit 5]`
     - `python3 scripts/api_query.py lookup <符号名> --scope simt --read`（跨 C API 与 SIMT 联合查询可传 `--scope all`）
   - 仅当注释未覆盖某细节或需阅读文档/示例时，运行 `python3 scripts/api_query.py discover` 查看白名单，并用 `python3 scripts/api_query.py read <仓内相对路径> --offset N --limit M` 有界读取。

完整命令清单、16 类 Profile 路由与字段说明见 [C API 索引查询指南](references/capi-index-guide.md)。

## 回答与边界

- **统一 JSON 契约**：所有子命令（`rules`/`catalog`/`search`/`lookup`/`read`/`discover`/`status`）在传入 `--format json`（及默认 JSON 的 `read`/`discover`/`status`）时，均保证向 `stdout` 输出严格合法 JSON，顶层统一包含 `ok`（布尔）、`command`、`count`（等于 `len(items)`）与 `items`（数组），并同步保留 `hits`/`overloads`/`hit` 向后兼容别名；异常或非法参数时输出 `{"ok": false, "command": ..., "count": 0, "items": [], "error": {...}}` 并返回非 0 退出码。注意 `--profile` 仅接受 16 类功能 Profile ID（架构请传 `--arch`，如 `--arch dav-3510`）；管道接 `json.load` / `jq` 时务必显式带 `--format json`。
- 回答具名接口问题时必须以实际查得的声明切片、参数顺序、类型、作用域与 L0/L2 字段为准，附带 `override_id`、头文件路径与行号；禁止凭记忆编造接口名、重载或参数单位。
- 头文件注释与常驻规则已明确给出的精度、非规格化数处理、对齐、同步或 `@alt_impl` 契约可直接采用，无需反复翻查私有实现文件。
- 只读入口拒绝 `build` / `index-build` / `prepare` 等显式维护子命令；正常查询命令（`catalog` / `search` / `lookup`）在缓存缺失或过期时会自动按需构建/刷新用户缓存目录中的索引。如需手动全量重建，运行 `python3 "$ASC_WORKSPACE/.asc_harness/resources/apis/comments/scripts/header_index.py" build --force`。

## 交接契约

- 输入字段 目标架构（芯片型号或架构代号如 950/dav-3510）、接口查询目标（具名 API 或 override_id 或功能关键词或结构化过滤条件）、调用场景（可选的执行域与数据类型及 SDK 版本）
- 输出字段 命中接口清单（api_name 与 override_id 及所属 Profile）、声明与注释切片（头文件相对路径与行号范围及 L0/L2 契约）、常驻规则引用（rule_ref）、缺口说明（未命中接口或版本缺失提示）
- 公共契约来源 预构建的 4 级 C API 头文件注释索引、常驻分组契约与受白名单约束的 asc-devkit 头文件
- 契约版本 随来源（目标 asc-devkit 提交号与索引内容指纹）

## 独立验收

- 输入 目标架构（如 `dav-3510`）、具名接口或检索条件，以及本地 `asc-devkit` 检出（默认自动发现当前仓，也可传 `--root` / `ASC_DEVKIT_ROOT` 或复用 `--index-dir`）。只读访问 SDK 源码，不需要 NPU 设备、算子工程或网络。
- 交付 实际执行的 `scripts/api_query.py` 只读命令、命中的 `override_id` 与头文件路径及行号、基于真实声明切片提取的签名与 L0/L2 契约结论，以及对应的 `rule_ref`；SIMT 查询交付目标头文件原型与适用约束。
- 缺项 若无法定位 `asc-devkit` 检出且未提供 `--index-dir`，明确报告缺口并提示传入 `--root <asc-devkit>` 或设置 `ASC_DEVKIT_ROOT`；若目标版本 SDK 不存在该接口，明确报告未命中与已检索条件。
- 边界 4 级注释索引仅覆盖 `include/c_api/`，`--scope simt` 仅只读扫描原生 `include/simt_api/` 头文件而不注入或改写头文件；本 Skill 不用于替代硬件规格库、跨接口经验 wikis 或完整算子样例，不调用其他 Skill，也不得绕过白名单遍历外部目录或修改 SDK 文件。
