# Engram Gate 门控融合 (engram_gate)

归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。

本样例采用与 `examples/02_simd_c_api` 一致的 CMake (`find_package(ASC REQUIRED)` + `LANGUAGES ASC CXX`) 构建方式，每个 profile 对应 `kernels/<profile>.asc` 中的独立可执行程序，直接通过 ACL 运行时与 `<<<>>>` 内核调用符在 NPU 或仿真器上拉起。

## 目录结构

```text
engram_gate/
├── CMakeLists.txt      # Ascend CMake 工程（支持按 SAMPLE_PROFILES 选择构建）
├── sample_runner.h     # 轻量 ACL + 二进制用例文件读写辅助头文件
├── kernels/            # 各 profile 的 Ascend C (.asc) 源码与 <<<>>> 拉起入口
├── tests/              # 纯 CPU 参考真值 (golden.py) 与文件 I/O 校验脚本 (validate*.py)
├── build-spec.json     # profile 与源码 / CMake 目标映射
├── sample.json         # 样例元数据
└── SAMPLE_CARD.md      # Agent 速览卡
```

## 支持的 Profile

包含 4 个 profile：`b56_maskFalse`, `b56_maskTrue`, `b64_maskFalse`, `b64_maskTrue`（完整列表见 `build-spec.json`）。

## 编译与运行

1. 配置 CANN 环境变量：

```bash
source ${install_path}/cann/set_env.sh
```

2. 使用 CMake 编译全部或指定 profile（默认 `dav-3510` / `npu` 模式）：

```bash
mkdir -p build && cd build
cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..
make -j
```

按需只编译单个 profile 或启用仿真模式：

```bash
cmake -S . -B build -DSAMPLE_PROFILES="b56_maskFalse"
cmake --build build --parallel
# 仿真模式：
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim -DSAMPLE_PROFILES="b56_maskFalse"
cmake --build build/sim --parallel
```

3. 运行精度校验（纯 CPU 准备输入与参考真值，通过文件 I/O 调用 `./build/<profile> <case_dir>`）：

```bash
python3 tests/validate.py --build-dir build
# 仅构建了单个 profile 时可指定 --profile（可重复）：
python3 tests/validate.py --build-dir build --profile b56_maskFalse
```

可通过环境变量 `ASC_SAMPLE_DEVICE_ID` 指定设备号（默认 `0`），`ASC_SAMPLE_RESULTS_DIR` 指定校验报告输出目录，`ASC_SAMPLE_CUBE_CORES` / `ASC_SAMPLE_VECTOR_CORES` 覆盖默认核数配置（默认 `32` / `64`）。
