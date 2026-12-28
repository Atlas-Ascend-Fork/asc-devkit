# Engram Gate 门控融合 (engram_gate)

归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。

本样例采用与 `examples/02_simd_c_api` 一致的 CMake（`find_package(ASC REQUIRED)` + `LANGUAGES ASC CXX`）构建方式，通过 Host 侧 Tiling 计算与模板特化将原先 4 份代码生成文件合并为单份 `kernels/engram_gate.asc` 与单个独立可执行程序 `engram_gate`，直接通过 ACL 运行时与 `<<<>>>` 内核调用符在 NPU 或仿真器上拉起。

## 目录结构

```text
engram_gate/
├── CMakeLists.txt           # Ascend CMake 工程（单目标 engram_gate）
├── sample_runner.h          # 轻量 ACL + 二进制用例文件读写辅助头文件
├── kernels/
│   └── engram_gate.asc      # 统一 Tiling 驱动的 Ascend C (.asc) 源码与 <<<>>> 拉起入口
├── tests/
│   ├── golden.py            # 纯 CPU FP64 参考真值
│   └── validate.py          # 纯 CPU Host 驱动与精度/不变性校验脚本
├── sample.json              # 样例元数据（已合并构建配置 build.profiles）
├── outline.json             # 自动生成的源码与入口行号地图
└── SAMPLE_CARD.md           # Agent 速览卡
```

## 支持的变体与 Tiling 路由

单一可执行程序 `engram_gate` 通过 Host 侧 `EngramGateTiling` 结构体与编译期模板参数 `<HasMask, WeightResident, Chunked>` 统一覆盖：

- 4 个标准校验变体：`b56_maskFalse`、`b56_maskTrue`、`b64_maskFalse`、`b64_maskTrue`（完整配置见 `sample.json` 的 `build.profiles`）；
- 任意正整数 `[T, HC, D]`（含非 64 对齐尾块 `D % 64 != 0`）、任意核数（`usedBlocks % HC == 0` 权重常驻 UB，否则按行加载）以及大 `D` 分块回退（`chunked`）。

## 编译与运行

1. 配置 CANN 环境变量：

```bash
source ${install_path}/cann/set_env.sh
```

2. 使用 CMake 编译（默认 `dav-3510` / `npu` 模式）：

```bash
cmake -S . -B build -DCMAKE_ASC_ARCHITECTURES=dav-3510
cmake --build build -j
# 仿真模式：
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510
cmake --build build/sim -j
```

3. 运行精度校验（纯 CPU 准备输入与参考真值，通过文件 I/O 调用 `./build/engram_gate <case_dir>`）：

```bash
python3 tests/validate.py --build-dir build
# 仅校验指定变体（可重复）：
python3 tests/validate.py --build-dir build --profile b56_maskFalse
# 附加动态尾块、非权重常驻与大 D 分块扩展校验：
python3 tests/validate.py --build-dir build --extended
```

可通过环境变量 `ASC_SAMPLE_DEVICE_ID` 指定设备号（默认 `0`），`ASC_SAMPLE_RESULTS_DIR` 指定校验报告输出目录，`ASC_SAMPLE_CUBE_CORES` / `ASC_SAMPLE_VECTOR_CORES` 覆盖默认核数配置（默认 `32` / `64`）。
