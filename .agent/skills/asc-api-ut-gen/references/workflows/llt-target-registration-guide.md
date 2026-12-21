# LLT 目标注册与精准触发

## 从源码定位目标

1. 从仓根检查对应模块 CMake 和 `tests/stub/CMakeLists.txt`。检查产品列表、文件通配、显式源列表及排除项。Basic 同时检查 `tests/api/basic_api/stub_cases.cmake`。仅写入测试目录无法保证文件进入编译。
2. 复用已有目标时核对源列表。新增非麒麟父目标时调用对应的 CMake 注册函数，并在 `tests/llt_chip_tasks.tsv` 新增一行。五列用制表符分隔，依次为真实后端、完整父目标名、手动分段、覆盖率 CI 分段、ARM 标记（`arm_test` 或 `-`）。每个父目标唯一，C API 的 `__part_*` 子目标继承父目标。新目标参考全量编译、执行及采集耗时选 CI 分段。
3. 麒麟、工具和独立检查目标从 `tests/test_parts.sh` 的数组核对。ARM 保持独立看护。缺少对应分段时明确报告，不假定已被覆盖。
4. 新产品按 `asc-npu-arch` 的事实文件核对后端、SocVersion 和目录前缀。模块产品别名维护在 `generation-constraints.json`。例如 `ascend960dt_968b7` 使用 9201，C API 和 SIMT 注册产品为 `ascend960dt`。仅有某架构通用测试时，不能推导该产品支持全部 API。

从仓根查询目标的当前分段。示例使用 960 AIV Basic，任务调整后仍以查询结果为准。

```bash
target=ascendc_ut_basic_api_ascend960dt_968b7_AIV_BASIC
awk -v t="$target" '$2 == t {print $1, $2, $3, $4, $5}' tests/llt_chip_tasks.tsv
```

## 复现线上选择

- 手动执行使用第三列，`bash build.sh -t` 运行全量。七路 x64 的 `--cov -f` 默认按第四列取候选。统一设置 `LLT_CI_LAYOUT=legacy` 可复现旧分组。
- `-f` 接收本次修改的全部仓根相对路径，每行一条，包含新增、删除及重命名前后路径。先走 `set_ci_mode` 和 `scripts/util/parse_changed_files.py` 的原初筛。进入 COMPILE 后，符合条件的分段再由 `scripts/util/select_llt_targets.py` 根据候选、源码和依赖筛选。保留原 SKIP 和 PKG 行为。
- 在每个待验证分段执行下例。复现整条 x64 流水线时，分别传入当前工作流的七个分段。局部验证也需检查预期未命中的分段。

```bash
ci_part=$(awk -v t="$target" '$2 == t {print $4}' tests/llt_chip_tasks.tsv)
test -n "$ci_part" && bash build.sh --"$ci_part" --cov -f "$PWD/pr_filelist.txt" -j8
```

检查本次生成的 `build/llt_sources.tsv` 和 `build/llt/<分段>_report.json`。比较 `paths`、`candidates`、`selected`、`execution`、`fallback` 与实际构建日志。初筛跳过时可能没有新报告。覆盖率分段无命中返回 200 表示跳过。设置 `LLT_SHADOW=1` 时仍执行全部候选。

## 回归检查

- 分别使用单文件、产品目录、公共头或桩、全量入口改动复现。检查 include 和 impl 的直接与传递使用者，公共文件必须覆盖全部受影响任务。无法确定依赖时检查保守回退。
- 核对 C API 父子目标、麒麟原分段和 ARM 看护。检查手动分段与七路 CI 的全量目标集合相同且 x64 无重复。
- 调度或生成器变化后运行 `python3 -B -m unittest discover -s tests/python -p 'test_*llt*.py'`。实际编译执行按[自动化验证流程](automation-guide.md)完成。
