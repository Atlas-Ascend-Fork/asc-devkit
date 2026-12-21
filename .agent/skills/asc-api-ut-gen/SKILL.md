---
name: asc-api-ut-gen
description: AscendC API 单元测试技能。当用户需要为新 API 编写 UT、补充现有 API 测试覆盖、验证 API 分支路径，或根据 build/cov_report 覆盖率报告补齐低覆盖用例时使用。覆盖高阶API、membase基础API、regbase基础API、C API、SIMT API、工具类API 的 UT 生成，包含分支覆盖分析、参数化测试设计和精度验证。
---

# API 单元测试技能

## 1. 概述

本技能帮助开发者编写 AscendC API 的单元测试（UT），涵盖：
- 测试框架使用（Google Test + mockcpp）
- 环境配置与编译执行
- 高阶API / membase基础API / regbase基础API / C API / SIMT API / 工具类API UT 生成
- 参数化测试设计与精度验证
- 基于 `build/cov_report` 覆盖率报告的低覆盖 UT 补齐与回归验证

### 1.1 UT 代码生成方式

**优先使用已验证的 Python 模板。未开放通用模板的接口按同类用例编写专用 UT**，核心脚本位于 `scripts/` 目录：

| 脚本文件 | 功能 |
|---------|------|
| `ut_generator_cli.py` | CLI 入口，提供命令行接口 |
| `ut_generator.py` | UT 代码生成核心逻辑，包含模板系统和生成器 |

脚本运行时必须加载结构化 reference 约束：

| 约束文件 | 用途 |
|---------|------|
| `../asc-npu-arch/references/npu-arch-facts.json` | 芯片调用名、`__NPU_ARCH__`、SocVersion、测试目录前缀、dtype 大小和通用模板可直接初始化规则 |
| `references/foundations/generation-constraints.json` | API 类型、目标命名规则、产品别名与模板能力 |
| 仓根 `tests/llt_chip_tasks.tsv` | 仓内桩父目标、后端和分组。生成器按产品及后端匹配 Basic、Reg、SIMT 和 C API |

### 1.2 API 类别说明

| API 类别 | 目录位置 | 说明 |
|---------|---------|------|
| **高阶API** | `asc-devkit/include/adv_api` | 高级封装 API，提供常用算子的高级接口 |
| **membase基础API** | `asc-devkit/include/basic_api/`<br>（排除 `reg_compute/` 子目录） | 基于 memory 的基础 API，适用于所有架构 |
| **regbase基础API** | `asc-devkit/include/basic_api/reg_compute/` | 基于 register 的基础 API，仅支持特定架构 |
| **C API** | `asc-devkit/include/c_api` | C 风格 API，底层硬件操作接口 |
| **SIMT API** | `asc-devkit/include/simt_api` | SIMT 编程模型 API |

> **架构检查** 先核对目标后端、产品注册和实际 API 实现。Reg、SIMT 的产品范围可用 CLI `--list-supported` 查询。
>
> **统一事实来源**：通用芯片调用名、`__NPU_ARCH__` 映射、基础 dtype 视图、dtype 大小和直接初始化限制统一由 [`../asc-npu-arch/SKILL.md`](../asc-npu-arch/SKILL.md) 和 [`../asc-npu-arch/references/npu-arch-guide.md`](../asc-npu-arch/references/npu-arch-guide.md) 维护；本 skill 只保留 UT 场景特有的限制。

### 1.3 交互模式

| 模式 | 说明 | 使用场景 |
|-----|------|---------|
| **Git 扫描模式** | 扫描代码修改自动生成 UT 任务 | 开发过程中，批量处理 API 变更 |
| **精确交互模式** | 用户指定参数精确生成 UT | 针对特定 API 的 UT 开发 |
| **覆盖率扫描模式** | 扫描接口定义，检测 UT 覆盖情况 | 评估测试完整性，发现缺失 UT |
| **覆盖率报告补齐模式** | 扫描 `build/cov_report` 中的单文件/目录覆盖率，低于阈值时自动补齐 UT 并验证 | 基于现有 UT 做增量补测 |

---

## 2. 环境选择

从当前工作区或技能位置向上定位仓根，记录 `ASC_DEVKIT_PATH`。下文命令均从仓根执行。生成、静态扫描、读取已有覆盖率报告和仓内桩独立构建无需先配置 CANN。

- 非麒麟按[仓内桩开发指南](references/foundations/local-stub-guide.md)选择本地环境。完整 build.sh 流程仍需满足项目依赖。
- 麒麟沿用原有模拟环境。需要 CANN 时先检查用户提供的路径和已激活环境，缺失时再询问。记录未完成的验证项。
- 生成前核对 API 声明和实现。保留已有用例，避免覆盖同名文件。

## 3. 工作流程概览

```mermaid
flowchart TD
    Start["用户输入 /asc-api-ut-gen 参数"] --> Mode{"命令模式"}
    Mode -->|无参数| GitMode["Git 扫描模式<br/>检测代码变更"]
    Mode -->|coverage 参数| CoverageMode["覆盖率扫描模式"]
    Mode -->|cov-report target 参数| CovReportMode["覆盖率报告补齐模式<br/>扫描 build/cov_report"]
    Mode -->|有参数| ExactMode["精确交互模式"]

    GitMode --> Env
    CoverageMode --> Env
    CovReportMode --> Env
    ExactMode --> Env

    Env["Phase 0 定位仓根并检查依赖"] --> Activate
    Activate["Phase 1 按验证入口选择环境"] --> NeedGitScan{"是否为 Git 扫描模式？"}
    NeedGitScan -->|是| GitScan["Phase 2 Git 状态扫描<br/>分析 include/impl/tests 目录修改<br/>生成 UT 任务列表"]
    NeedGitScan -->|否| Analyze
    GitScan --> Analyze

    Analyze["Phase 3 API 分析<br/>定位头文件和 impl 文件<br/>分析分支覆盖"] --> Generate
    Generate["Phase 4 UT 生成<br/>使用已验证模板或编写专用用例<br/>核对源码归属与目标注册"] --> BuildTest
    BuildTest["Phase 5-6 编译验证 + 测试执行"] --> BuildOk{"编译和测试通过？"}
    BuildOk -->|否| FixBuild["分析错误并修复 UT、配置或期望值"]
    FixBuild --> Generate
    BuildOk -->|是| CoverageCheck

    CoverageCheck["Phase 7 覆盖率确认与报告输出<br/>最终报告必须包含 token 消耗、总耗时、当前覆盖率"] --> NeedCoverage{"是否需要覆盖率阈值复查？"}
    NeedCoverage -->|否| FinalReport["输出最终报告"]
    NeedCoverage -->|是| CoverageOk{"覆盖率达到阈值？"}
    CoverageOk -->|是| FinalReport
    CoverageOk -->|否| Backfill["继续补齐低覆盖文件/目录的 UT"]
    Backfill --> Generate
```

失败或覆盖率不足时必须进入图中的回路：编译/测试失败回到修复和生成，覆盖率未达阈值回到补齐和验证；不能在未通过验证或未说明原因时直接输出最终报告。

---

## 4. 核心原则：独立 Session 机制

**每生成一个 API 的 UT，必须使用独立的上下文/session，确保不同 API 的 UT 生成互不干扰。**

### 禁止事项

- ❌ 在处理 API_B 时引用 API_A 的分析结果
- ❌ 假设环境路径与上一个 API 相同
- ❌ 使用上一个 session 的缓存文件内容

---

## 5. 精确交互模式

### 5.1 命令格式

不同 Agent 的触发前缀不同，但后续参数序列保持一致：

```text
<芯片版本> <API类型> <API名称> [核心类型]
```

| Agent | 推荐触发方式 |
|------|--------------|
| Codex | `$asc-api-ut-gen <芯片版本> <API类型> <API名称> [核心类型]`；也可在对话中直接点名 `asc-api-ut-gen` 并给出同样参数 |
| OpenCode | 在请求中直接点名 `asc-api-ut-gen` 并给出同样参数；由客户端按需加载 skill |
| Claude Code | 在请求中直接点名 `asc-api-ut-gen` 并给出同样参数；若团队另外维护 `.claude/commands/` 包装命令，再按该包装命令调用 |

本仓只维护 skill 本身，不把客户端命令包装视为 skill 的事实源。下面示例统一使用 slash 形式展示参数顺序；该写法只表示参数结构，不表示所有 Agent 都原生支持同一前缀：

```bash
# slash 参数结构示例
/asc-api-ut-gen <芯片版本> <API类型> <API名称> [核心类型]

# 示例
/asc-api-ut-gen ascend910b1 membase Add aiv      # membase基础API AIV 测试
/asc-api-ut-gen ascend910b1 membase Mmad aic     # membase基础API AIC 测试
/asc-api-ut-gen ascend950pr_9599 regbase RegAdd  # regbase基础API 测试
/asc-api-ut-gen ascend910b1 adv Softmax          # 高阶API，需按目标 API 分析并生成专属 UT
/asc-api-ut-gen ascend950pr_9599 c asc_mmul      # C API 测试
/asc-api-ut-gen ascend950pr_9599 simt vector_add # SIMT API 测试
/asc-api-ut-gen ascend910b1 utils check_align    # 工具类API 测试
```

### 5.2 参数说明

| 参数 | 说明 | 可选值 |
|-----|------|-------|
| 芯片版本 | 目标芯片调用名；统一列表与映射见 `asc-npu-arch` skill | 参考 `../asc-npu-arch/SKILL.md` |
| API 类型 | API 分类 | `membase`, `regbase`, `adv`, `c`, `simt`, `utils` |
| API 名称 | 具体 API 名 | API 类名或函数名 |
| 核心类型 | AIC/AIV | `aic`, `aiv`（可选，仅 membase API 适用） |

> **架构检查** 先核对目标后端、产品注册和实际 API 实现。Reg、SIMT 的产品范围可用 CLI `--list-supported` 查询。

### 5.3 芯片架构映射

- `asc-api-ut-gen` 内部的 `chip` 参数、`ChipArch` 枚举、`ARCH_DIR_MAP`、`NPU_ARCH_MAP` 和测试目录推导，必须与 [`../asc-npu-arch/SKILL.md`](../asc-npu-arch/SKILL.md) 中的“统一芯片调用名”保持一致。
- 生成 UT 前，先从 `asc-npu-arch` 确认目标芯片对应的 `__NPU_ARCH__`、`SocVersion` 和类别限制，再映射到具体测试目录。
- 本 skill 不再单独维护完整芯片类型表；仅在 regbase / SIMT 等场景保留类别特有的架构限制说明。

---

## 6. UT 代码生成流程

### 6.1 使用 Python 脚本生成 UT

**生成流程：**

```mermaid
flowchart TD
    Analyze["Step 1 分析 API<br/>读取 API 头文件，确定 API 签名<br/>读取 impl 文件，分析分支覆盖<br/>参考现有测试文件结构"] --> Config
    Config["Step 2 准备配置<br/>api_type: aiv/aic/c_api/adv/simt/reg<br/>api_name: API 名称<br/>chip: 目标芯片<br/>test_cases: 测试用例列表<br/>kernel_params: Kernel 参数，可选"] --> Invoke
    Invoke["Step 3 调用生成脚本<br/>Bash 执行 CLI 或 Python 模块调用"] --> WriteFile
    WriteFile["Step 4 写入文件<br/>将生成的代码写入目标测试文件"]
```

调用方式示例：

```bash
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py \
    --type aiv \
    --api Add \
    --chip ascend910b1 \
    --output tests/api/.../test_operator_add.cpp
```

```python
import sys
sys.path.insert(0, ".agent/skills/asc-api-ut-gen/scripts")
from ut_generator import create_generator, UTConfig, TestCase, ApiType, ChipArch

config = UTConfig(
    api_type=ApiType.AIV,
    api_name="Add",
    chip=ChipArch.ASCEND910B1,
    test_cases=[TestCase(name="Add_half", input_count=2)]
)
generator = create_generator(config)
code = generator.generate()
```

### 6.2 CLI 命令参考

```bash
# 从配置文件生成
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py --config ut_config.json

# 命令行参数生成
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py --type aiv --api Add --chip ascend910b1

# 指定输出路径
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py --type aiv --api Add --chip ascend910b1 --output /path/to/test.cpp

# 输出配置文件模板
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py --template-config

# 列出支持的配置
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py --list-supported

# 仅验证配置
python3 .agent/skills/asc-api-ut-gen/scripts/ut_generator_cli.py --config ut_config.json --validate
```

### 6.3 支持的配置

**API 类型：** `aiv`, `aic`, `c_api`, `adv`, `simt`, `reg`, `utils`

配置验证只检查参数及适用的产品注册。`reg` 和 `simt` 保留通用模板保护，按目标目录的实际用例编写专用测试。AIV 二元模板使用调用计数，Duplicate 在功能桩上检查广播结果。Mmad 核验 mad 指令。按桩能力另行补充精度测试。

**芯片调用名与映射：** 统一使用 `asc-npu-arch` skill 中的“统一芯片调用名”。

**通用基础数据类型：** 统一使用 `asc-npu-arch` skill 中的“统一数据类型视图”；CLI 只对文档标记为可直接初始化的 dtype 开放通用模板生成。具体 API 的真实支持范围仍以目标 impl 文件、设计文档和 `SupportType` 为准。

---

## 7. 编译与执行

1. 按[目标注册与精准触发](references/workflows/llt-target-registration-guide.md)核对源码归属、编译后端、手动分段和 CI 分段。新增父目标时更新注册清单。
2. 按[自动化验证流程](references/workflows/automation-guide.md)执行受影响分段。确认新用例实际运行，记录缺失依赖或未注册目标。公开头及其依赖同时核验头文件检查。
3. 用完整改动列表验证 CI 初筛和目标筛选。区分跳过、构建通过和用例通过。Tensor API 保持在本技能的生成范围之外。

## 8. 分支覆盖分析

**生成 UT 前必须分析 impl 文件中的所有分支，确保 100% 覆盖。**

| 分支类型 | 识别方法 | 覆盖策略 |
|---------|---------|---------|
| 条件编译分支 | `#if __NPU_ARCH__ == xxx` | 每个架构单独生成测试 |
| 模板特化分支 | `if constexpr` | 每个特化版本独立测试 |
| 运行时分支 | `if/else`, `switch/case` | 每个分支路径独立测试 |
| 参数组合分支 | 枚举值、布尔开关 | 使用参数化测试覆盖组合 |

> 详细分析方法请参考 [分支覆盖分析指南](references/foundations/branch-coverage-guide.md)

---

## 9. UT 检查清单

### 9.1 membase基础API 检查

- [ ] 已从目标架构 impl 文件确认数据类型支持 (SupportType)
- [ ] 已确认 Tensor 最小大小约束和 32 字节对齐
- [ ] AIC/AIV 的 SetGCoreType 正确设置
- [ ] **AIC API: Params 结构体使用成员赋值（非花括号初始化）**

### 9.2 regbase基础API 检查

- [ ] 已确认目标架构支持
- [ ] 已确认数据类型支持
- [ ] 已参考 `tests/api/reg_compute_api/` 下的测试模式

### 9.3 编译验证检查（自动执行）

- [ ] 已确认后端、实际源码归属和父目标注册
- [ ] 非麒麟使用仓内桩，麒麟沿用原环境
- [ ] 已分别检查手动分段与 CI 筛选报告
- [ ] 编译成功，无错误
- [ ] 或已修复编译错误并重新编译通过

### 9.4 测试执行检查（自动执行）

- [ ] 已执行测试命令
- [ ] 测试全部通过
- [ ] 已读取当前覆盖率；如无法读取，已记录原因
- [ ] 已输出最终验证报告，包含 token 消耗、总耗时和当前覆盖率

---

## 10. 覆盖率相关模式

### 10.1 覆盖率扫描模式

覆盖率扫描模式用于扫描 `include/` 目录下所有 API 接口定义，检查是否都有对应的 UT 测试看护，并生成覆盖率报告。

#### 10.1.1 命令格式

```bash
/asc-api-ut-gen coverage [--arch <架构>] [--type <API类型>] [--output <格式>] [--create-tasks]
```

#### 10.1.2 参数说明

| 参数 | 缩写 | 说明 | 默认值 |
|-----|------|------|-------|
| `--arch` | `-a` | 指定芯片架构扫描 | 全部架构 |
| `--type` | `-t` | 指定 API 类型：membase/regbase/adv/c/simt/utils | 全部类型 |
| `--output` | `-o` | 输出格式：markdown/json/summary | markdown |
| `--create-tasks` | | 为缺失的 API 自动创建 UT 任务 | 否 |

> 详细说明请参考 [覆盖率扫描指南](references/workflows/coverage-scan-guide.md)

### 10.2 覆盖率报告补齐模式

覆盖率报告补齐模式用于读取 `asc-devkit/build/cov_report` 下已有的 UT 覆盖率报告，对单个文件或目录进行扫描；当覆盖率低于阈值（默认 `95%`）时，必须自动补齐 UT，并完成编译、运行和再次验证。

#### 10.2.1 命令格式

```bash
/asc-api-ut-gen cov-report <target> [--threshold <percent>] [--report-dir <path>] [--arch <架构>]
```

#### 10.2.2 参数说明

| 参数 | 说明 | 默认值 |
|-----|------|-------|
| `<target>` | asc-devkit 源码文件路径、源码目录路径，或 `cov_report` 下的 html 报告路径 | 必填 |
| `--threshold` | 触发自动补齐的覆盖率阈值 | `95` |
| `--report-dir` | 覆盖率报告目录 | `{ASC_DEVKIT_PATH}/build/cov_report` |
| `--arch` | 限制扫描架构，如 `ascend910b1`、`ascend950pr_9599` | 自动推断 |

**强制规则：**
- 对单文件扫描时，只要 `Lines` 或 `Functions` 任一项低于 `95%`，就必须补齐 UT。
- 对目录扫描时，不能只看目录汇总百分比；必须继续下钻到子文件，逐个补齐所有低于 `95%` 的文件。
- 补齐完成后，必须重新编译、执行对应 UT，并重新检查 `cov_report`，直到目标达到阈值或明确记录阻塞原因。

> 详细说明请参考 [覆盖率报告补齐指南](references/workflows/coverage-report-backfill-guide.md)

---

## 11. 参考资源

### 11.1 本地参考资料

#### 11.1.1 Reference 目录导航

| 文档 | 说明 |
|------|------|
| [Reference 导航](references/README.md) | `api-guides/`、`workflows/`、`foundations/`、`troubleshooting/` 的职责划分 |

#### 11.1.2 API 类别 UT 指南

| 文档 | 说明 |
|------|------|
| [高阶 API UT 指南](references/api-guides/adv-api-ut-guide.md) | 高阶 API (Advanced API) UT 生成指南 |
| [membase AIV API UT 指南](references/api-guides/membase-api-aiv-ut-guide.md) | membase 基础 API - AIV (Vector 核心) UT 生成指南 |
| [membase AIC API UT 指南](references/api-guides/membase-api-aic-ut-guide.md) | membase 基础 API - AIC (Cube 核心) UT 生成指南 |
| [regbase 基础 API UT 指南](references/api-guides/regbase-api-ut-guide.md) | regbase 基础 API UT 生成指南 |
| [C API UT 指南](references/api-guides/c-api-ut-guide.md) | C API UT 生成指南 |
| [SIMT API UT 指南](references/api-guides/simt-api-ut-guide.md) | SIMT API UT 生成指南 |
| [工具类 API UT 指南](references/api-guides/utils-api-ut-guide.md) | 工具类 API UT 生成指南 |

#### 11.1.3 通用基础资料

| 文档 | 说明 |
|------|------|
| [API 目录映射表](references/foundations/api-directory-map.md) | API 类别、声明目录、实现目录和 UT 目录的仓内实际映射 |
| [分支覆盖分析指南](references/foundations/branch-coverage-guide.md) | 详细说明如何分析 impl 文件中的所有分支 |
| [测试模板参考](references/foundations/test-templates.md) | 通用测试骨架与模板选择索引（供参考，实际生成使用 Python 脚本） |
| [LocalTensor 内存申请指南](references/foundations/local-tensor-memory.md) | LocalTensor 内存申请的关键要点与约束 |
| [生成器结构化约束](references/foundations/generation-constraints.json) | CLI/生成器运行时读取的 API 类型和架构限制 |

#### 11.1.4 工作流与排障

| 文档 | 说明 |
|------|------|
| [自动化验证流程](references/workflows/automation-guide.md) | 编译验证、测试执行、错误处理的详细流程 |
| [覆盖率扫描指南](references/workflows/coverage-scan-guide.md) | 覆盖率扫描模式的详细使用说明 |
| [覆盖率报告补齐指南](references/workflows/coverage-report-backfill-guide.md) | 基于 `build/cov_report` 的单文件/目录扫描、UT 补齐与回归验证流程 |
| [常见问题汇总](references/troubleshooting/faq.md) | 常见问题与解决方案汇总 |

### 11.2 UT 生成脚本

| 脚本 | 说明 |
|------|------|
| `scripts/ut_generator_cli.py` | CLI 入口脚本 |
| `scripts/ut_generator.py` | UT 代码生成核心逻辑，包含模板系统 |

### 11.3 项目资源

- asc-devkit 仓库: `{ASC_DEVKIT_PATH}`
- CANN 包路径（按需）: `{CANN_PATH}`
- 环境设置脚本（按需）: `{CANN_PATH}/set_env.sh`
- 基础 API 贡献指南: `{ASC_DEVKIT_PATH}/docs/zh/contributing/asc_basic_api_contributing.md`
