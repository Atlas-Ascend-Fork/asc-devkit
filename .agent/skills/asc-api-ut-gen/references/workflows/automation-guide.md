# 自动化验证流程

## 1. 验证入口

从仓根确认声明、impl 分支、芯片和核类型，检查 [仓内桩开发指南](../foundations/local-stub-guide.md)。按实际依赖配置环境。生成后必须完成构建、执行、失败分析与复测。记录最终结果和未覆盖原因。

## 2. test part 选择策略

遵循[目标注册与精准触发](llt-target-registration-guide.md)，从 CMake 源列表反查所有父目标，读取当前清单和分段脚本。手动验证、覆盖率 CI 和 ARM 分开核对。报告中列出实际检查的 CMake 文件、注册行、命中目标和选择理由。

- 公开头或其依赖变化时，叠加 `tests/test_parts.sh` 中包含 `ascendc_run_all_header_checks` 的分段。跨架构宏、模板签名、assert、日志及 SupportType 变更都要考虑其他使用者。
- 公共头、运行时桩、公共测试支撑、CMake 或调度脚本变更时检查全部受影响分段。分组无法收敛时执行全量。Tensor API 不属于本技能的 UT 生成范围，仍保留流水线选中的全部任务。

## 3. 编译验证详细步骤

### 3.1 编译命令

本地定向验证使用[独立构建](../foundations/local-stub-guide.md)。项目验证按需激活 CANN 环境，在仓根逐一执行解析出的手动分段。下例中 `manual_part` 来自注册清单第三列或分段脚本。

```bash
bash build.sh --"${manual_part}" -j8
# 无法可靠收敛时
bash build.sh -t -j8
```

### 3.2 编译结果检查

```bash
# 成功标志
# Build succeeded

# 失败处理
# 根据错误信息修复 UT 文件
```

### 3.3 编译错误处理

| 错误类型 | 示例 | 修复方法 |
|---------|------|---------|
| 头文件未找到 | `fatal error: kernel_operator.h: No such file` | 检查 include 路径 |
| 类型不支持 | `static_assert failed: SupportType` | 检查数据类型是否在支持列表 |
| 未定义引用 | `undefined reference to vadd` | 检查架构是否正确设置 |
| 模板参数错误 | `template argument deduction failed` | 检查函数调用参数类型 |
| **参数结构初始化失败** | `no matching constructor for initialization of 'FixpipeParamsV220'` | **使用成员赋值替代花括号初始化** |

---

## 4. 测试执行详细步骤

### 4.1 测试执行命令

核对日志中的实际目标、测试名及通过数量。可用构建日志中的可执行文件路径运行 `"$binary" --gtest_filter="*${API_NAME}*"` 定向复现。零用例、缺目标或 CI 跳过均不能登记为用例通过。覆盖率验证还需检查实际产物和报告更新时间。

### 4.2 测试失败处理

| 失败类型 | 可能原因 | 修复方法 |
|---------|---------|---------|
| 断言失败 | 期望值与实际值不匹配 | 检查测试逻辑和数据初始化 |
| 段错误 | 内存访问越界 | 检查数据大小和对齐 |
| 超时 | 死循环或性能问题 | 检查循环条件 |
| 设备错误 | NPU 设备状态异常 | 检查 SetGCoreType 设置 |
| **核心转储（Core Dump）** | **Stub 函数参数数量不匹配** | **使用类封装，参考已有成功测试** |
| **测试配置崩溃** | **QuantMode 与类型组合错误** | **查表确认类型组合正确性** |

---

## 5. 自动修复机制

### 5.1 自动修复流程

```mermaid
flowchart TD
    Fail["编译/测试失败"] --> Analyze["Step 1 错误分析<br/>解析错误信息<br/>定位错误位置<br/>确定错误类型"]
    Analyze --> Fix["Step 2 自动修复<br/>类型错误: 修正数据类型<br/>参数错误: 调整参数配置<br/>头文件缺失: 添加 include<br/>约束违反: 调整测试数据<br/>结构初始化错误: 改用成员赋值"]
    Fix --> Retry["Step 3 重新验证<br/>自动重新编译和测试"]
    Retry --> Pass{"验证通过？"}
    Pass -->|是| Done["继续后续验证流程"]
    Pass -->|否| Limit{"达到最大重试次数？"}
    Limit -->|否| Analyze
    Limit -->|是| ErrorReport["Step 4 输出错误报告<br/>请求用户介入"]
```

### 5.2 自动修复示例

```
[错误] 编译失败: no matching constructor for initialization of 'FixpipeParamsV220'
[分析] 检测到参数结构体不支持花括号初始化
[修复] 自动改用成员赋值方式
[重试] 重新编译...
[结果] ✓ 编译成功
```

---

## 6. 验证报告模板

生成 UT 后的最终报告必须包含运行指标：

- **Token 消耗**：如果调用环境能提供 LLM usage，记录 prompt / completion / total；如果是本地脚本生成或客户端未暴露 usage，写明 `未提供` 或 `不适用`，不能填 0 冒充真实消耗。
- **耗时**：记录从开始分析/生成到最终报告输出的总耗时；如可拆分，额外记录生成、编译、测试和覆盖率复查耗时。
- **当前覆盖率**：优先记录 `build/cov_report` 中当前 Lines / Functions；若未生成、未刷新或未传入报告路径，必须写明原因，不得声称覆盖率已达标。

```
╔══════════════════════════════════════════════════════════════╗
║              API UT 验证报告                                  ║
╠══════════════════════════════════════════════════════════════╣
║ API 名称:       {API_NAME}                                    ║
║ 架构:           {ARCH} (NPU_ARCH={ARCH_CODE})                 ║
║ 测试文件:       {TEST_FILE_PATH}                              ║
║ 支持数据类型:   {DATA_TYPES}                                  ║
║ Token 消耗:     prompt={PROMPT_TOKENS}, completion={COMPLETION_TOKENS}, total={TOTAL_TOKENS} ║
║ 总耗时:         {TOTAL_ELAPSED}s                               ║
║ 当前覆盖率:     Lines={COVERAGE_LINES}, Functions={COVERAGE_FUNCTIONS} ║
║ 覆盖率来源:     {COVERAGE_SOURCE_OR_UNAVAILABLE_REASON}        ║
╠══════════════════════════════════════════════════════════════╣
║ 编译状态:       [成功/失败]                                    ║
║ 选择依据:       build.sh + tests/test_parts.sh + tests/llt_chip_tasks.tsv, parts={PARTS} ║
║ 编译命令:       {BUILD_COMMANDS}                              ║
║ 编译耗时:       {COMPILE_TIME}s                               ║
╠══════════════════════════════════════════════════════════════╣
║ 测试状态:       [PASSED/FAILED]                               ║
║ 测试命令:       ./可执行文件 --gtest_filter="*{API}*"         ║
║ 测试用例数:     {TEST_COUNT}                                  ║
║ 通过用例数:     {PASSED_COUNT}                                ║
║ 失败用例数:     {FAILED_COUNT}                                ║
║ 测试耗时:       {TEST_TIME}s                                  ║
╠══════════════════════════════════════════════════════════════╣
║ 问题记录:                                                     ║
║ {ISSUES}                                                      ║
╚══════════════════════════════════════════════════════════════╝
```

---

## 7. 自动化执行检查清单

生成 UT 后，**必须按顺序执行**：

### 7.1 part 选择阶段

- [ ] **Step 4.1**: 读取当前 `build.sh` 支持的 test part 参数
- [ ] **Step 4.2**: 读取注册清单和分段脚本，区分手动与 CI 分组
- [ ] **Step 4.3**: 根据 API 类型、目标芯片、核心类型和修改文件列出所有受影响 target
- [ ] **Step 4.4**: 将 target 反查到 build.sh part；无法收敛时选择 `bash build.sh -t -j8`
- [ ] **Step 4.5**: 对未纳入任何分段的目标记录未覆盖原因

### 7.2 编译阶段

- [ ] **Step 5.1**: 按验证入口准备依赖
- [ ] **Step 5.2**: 执行所有选定 build.sh part，例如 `bash build.sh --basic_test_five -j8`
- [ ] **Step 5.3**: 检查编译结果
  - 成功 → 继续 Step 6
  - 失败 → 分析错误 → 修复 UT → 重新编译

### 7.3 测试阶段

- [ ] **Step 6.1**: 执行测试 `./可执行文件 --gtest_filter="*{API}*"`
- [ ] **Step 6.2**: 检查测试结果
  - 通过 → 输出成功报告
  - 失败 → 分析原因 → 修复 UT → 重新编译和测试
- [ ] **Step 6.3**: 重新读取当前覆盖率；若无法读取，记录原因
- [ ] **Step 6.4**: 输出最终验证报告，包含 token 消耗、总耗时和当前覆盖率
