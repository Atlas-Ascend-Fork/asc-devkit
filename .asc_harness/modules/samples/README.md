# Independent C API samples

每个子目录都是可独立构建和验证的 Ascend C 样例，参考 `examples/02_simd_c_api` 的方式，通过 `CMakeLists.txt`（`find_package(ASC REQUIRED)` + `add_executable`）将 `kernels/<profile>.asc` 编译为独立可执行程序，并在 `main()` 中通过 `<<<blocks, 0, stream>>>` 直接拉起核函数。样例提供参考实现，适用性必须结合目标 SDK、profile 与任务 spec 核对。

## 构建与验证

进入任一样例目录即可按需编译全部或指定 profile：

```bash
cd .asc_harness/modules/samples/<sample>
cmake -B build -DCMAKE_ASC_ARCHITECTURES=dav-3510
cmake --build build -j
python3 tests/validate.py --build-dir build
```

也可以用 `-DSAMPLE_PROFILES="<profile1>;<profile2>"` 仅编译需要的 profile，或用 `-DCMAKE_ASC_RUN_MODE=sim` 启用仿真模式；含多模式的样例支持 `--mode all`。

## Agent 阅读入口

[RegBase 开源算子参考表](regbase-operators.md) 用于定位外部源码，表中候选需要核对实际计算路径和目标版本。

从 [`index.md`](index.md) 开始，按 `family → patterns/graph → SAMPLE_CARD.md → outline.json → 源码入口` 渐进阅读。`index/` 是生成的阅读面，卡片由维护者维护。

```text
.asc_harness/modules/samples/
├── index.md
├── index/                 # agent.json、family 分片、patterns/apis/graph 等
├── case_io.py             # 共享纯 CPU 文件 I/O 组包与可执行程序调用封装
├── build.py               # 维护者 build/check
├── cli.py                 # 只读 list/show
└── <sample>/
    ├── CMakeLists.txt     # ASC + CXX CMake 构建配置
    ├── sample_runner.h    # 独立 ACL/文件 I/O 运行辅助头文件
    ├── build-spec.json    # profile 到 kernels/<profile>.asc 与可执行目标的映射
    ├── kernels/           # 独立可编译的 <profile>.asc 核函数与 main() 启动代码
    ├── tests/
    │   ├── golden.py      # 纯 CPU 参考真值
    │   ├── validate.py    # 精简纯 CPU Host 编排、可执行程序拉起与精度校验
    │   └── fixtures.json  # （可选）合并后的 AICPU 调度元数据与用例数据
    ├── SAMPLE_CARD.md     # Agent 短卡片
    ├── sample.json        # 身份、事实和 retrieval 元数据
    └── outline.json       # 文件职责和调用入口
```

`capi-sample-outline/2` 用 `files` 和 `kernels` 组织源码地图。路径相对当前样例目录，行号从 1 开始。

- `files` 按路径列出文件职责。`entries` 将关键函数名映射到定义行。查精简 Host 编排与实际调用看 `tests/validate.py`，查真值看 `tests/golden.py`，查文件 I/O 协议看顶层 `case_io.py` 与样例内 `sample_runner.h`。
- `kernels` 按 `build-spec.json` 的 profile 定位 `kernels/<profile>.asc` 文件。`entries` 按源码中启动语句出现的顺序列出函数名 `symbol`、定义行 `line` 和启动行 `launch`。

执行以下命令生成或校验阅读面：

```bash
python3 .asc_harness/modules/samples/build.py build
python3 .asc_harness/modules/samples/build.py check
```

命令行只提供全局列表和卡片读取：

```bash
python3 .asc_harness/modules/samples/cli.py list --family engram_gate
python3 .asc_harness/modules/samples/cli.py list --pattern chunked-recurrence
python3 .asc_harness/modules/samples/cli.py show mega_recurrent_kda
python3 .asc_harness/modules/samples/cli.py show mega_recurrent_kda --section limits
```
