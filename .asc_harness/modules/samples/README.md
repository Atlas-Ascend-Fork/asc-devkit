# Independent C API samples

每个子目录都是可独立构建和验证的 Ascend C 样例，参考 `examples/02_simd_c_api` 与 CANN `ops-*` 仓的 Tiling / 模板复用方式：通过 `CMakeLists.txt`（`find_package(ASC REQUIRED)` + `add_executable`）将统一 Tiling 驱动的 `kernels/<sample>.asc` 编译为独立可执行程序，并在 `main()` 中通过 `<<<blocks, 0, stream>>>` 直接拉起核函数。样例提供参考实现，适用性必须结合目标 SDK、tiling 约束与任务 spec 核对。

批量迁移与新增样例请先阅读 [样例结构与编写规范](SAMPLE_AUTHORING_RULES.md)。

## 构建与验证

进入任一样例目录即可编译并运行精度校验（工作区与 `asc-devkit` 源码仓路径均为 `.asc_harness/modules/samples/<sample>`；`tests/validate.py` / `tests/golden.py` 需所在 Python 环境已安装 `torch`）：

```bash
cd .asc_harness/modules/samples/<sample>
cmake -B build -DCMAKE_ASC_ARCHITECTURES=dav-3510
cmake --build build -j
python3 tests/validate.py --build-dir build
```

若样例包含多个构建 profile，可用 `-DSAMPLE_PROFILES="<profile1>;<profile2>"` 按需筛选，或用 `-DCMAKE_ASC_RUN_MODE=sim` 启用仿真模式；部分样例支持 `--profile` 或 `--extended` 扩展校验。

## Agent 阅读入口

[RegBase 开源算子参考表](regbase-operators.md) 用于定位外部源码，表中候选需要核对实际计算路径和目标版本。

从 [`index.md`](index.md) 开始，按 `index.md（L0）→ index/families/<family>.json（辅以 patterns/apis/graph，L1）→ SAMPLE_CARD.md（L2）→ outline.json（L3）→ sample.json/CMake/validate/golden（L4）` 渐进阅读。`index/` 与各样例 `outline.json` 是自动生成的阅读面，`SAMPLE_CARD.md` 与 `sample.json` 由维护者维护。

```text
.asc_harness/modules/samples/
├── index.md                     # L0 入口与算子族路由索引（<=60 行）
├── index/                       # agent.json、family 分片、patterns/apis/graph/glossary/traversal
├── SAMPLE_AUTHORING_RULES.md    # 样例目录结构、元数据契约、预算门禁与编码/校验规则
├── case_io.py                   # 共享纯 CPU 文件 I/O 组包与可执行程序调用封装
├── build.py                     # 维护者 build/check（含预算、对称性与新鲜度门禁）
├── cli.py                       # 只读 list/show（支持 family/pattern/core-type/model 过滤）
└── <sample>/
    ├── CMakeLists.txt           # ASC + CXX CMake 构建配置
    ├── sample_runner.h          # 独立 ACL/文件 I/O 运行辅助头文件
    ├── kernels/                 # 统一 Tiling 驱动的 .asc 核函数与 main() 启动代码
    ├── tests/
    │   ├── golden.py            # 纯 CPU 参考真值
    │   ├── validate.py          # 精简纯 CPU Host 编排、可执行程序拉起与精度校验
    │   └── fixtures.json        # （可选）合并后的静态用例与调度元数据
    ├── SAMPLE_CARD.md           # Agent 短卡片（<=80 行）
    ├── sample.json              # 唯一手工事实源（身份、target、execution、build.profiles、retrieval）
    └── outline.json             # 自动生成的文件职责与核函数/Tiling/VF 行号地图
```

`capi-sample-outline/2` 用 `files` 和 `kernels` 组织源码地图。路径相对当前样例目录，行号从 1 开始。

- `files` 按路径列出文件职责（含 `README.md`、`CMakeLists.txt`、`sample_runner.h`、`tests/*.py`、`tests/fixtures.json`）。`entries` 将关键函数名映射到定义行。查精简 Host 编排与实际调用看 `tests/validate.py`，查真值看 `tests/golden.py`，查文件 I/O 协议看顶层 `case_io.py` 与样例内 `sample_runner.h`。
- `kernels` 按 `sample.json` 的 `build.profiles` 定位 `kernels/*.asc` 文件及对应 CMake 目标 `target`（及可选运行时覆盖变体 `variants`），并提供 `main_line`、`tiling_entries`、`vf_entries` 供 L3 定点跳转。`entries` 按源码中启动语句出现的顺序列出函数名 `symbol`、可选模板实参 `template_args`、定义行 `line` 和启动行 `launch`。

执行以下命令生成或校验阅读面（工作区与源码仓均统一使用 `.asc_harness/modules/samples/`）：

```bash
python3 .asc_harness/modules/samples/build.py build
python3 .asc_harness/modules/samples/build.py check
```

命令行只提供全局列表和卡片读取：

```bash
python3 .asc_harness/modules/samples/cli.py list --family vector_indexing
python3 .asc_harness/modules/samples/cli.py list --pattern gating
python3 .asc_harness/modules/samples/cli.py list --core-type aiv
python3 .asc_harness/modules/samples/cli.py list --model simd_c_api
python3 .asc_harness/modules/samples/cli.py show engram_gate
python3 .asc_harness/modules/samples/cli.py show engram_gate --section profiles
python3 .asc_harness/modules/samples/cli.py show engram_gate --section limits
```
