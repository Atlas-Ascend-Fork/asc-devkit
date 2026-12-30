# MoE Gating样例

## 概述

本样例使用Ascend C C API实现混合专家模型（Mixture of Experts，MoE）的路由计算。每个Token对应一行FP32输入，从384个路由专家中选出6个，输出按排名排列的专家编号及对应权重。

样例从路由投影后的logits开始计算。调用方负责投影、温度处理、共享专家计算及逻辑专家到物理专家的映射。

## 本样例支持的产品及CANN软件版本

| 产品 | 编译架构 | CANN软件版本 |
| --- | --- | --- |
| Ascend 950PR&950DT系列产品 | `dav-3510` | >= CANN 9.3.0 |
| Ascend 960DT_968B7 | `dav-9201` | CANN 9.3.0 |

## 目录结构

```text
moe_gating
├── scripts
│   ├── gen_data.py             # 生成输入和CPU真值
│   └── verify_result.py        # 对比设备输出和真值
├── tests
│   └── routing_test.py         # 串行执行路由回归用例
├── CMakeLists.txt              # 编译工程文件
├── moe_gating.asc              # 矢量计算、Kernel及Host侧实现
├── tiling.h                    # 分核、分批和UB布局参数
├── README.md
└── README_en.md
```

## 样例描述

### 路由分数与权重

设输入行数为T，行号为i，专家编号为j。每行先计算原始分数p，再加上所有行共享的校正偏置，得到排名分数r。

$$
p_{i,j}=\sqrt{\ln(1+\exp(x_{i,j}))},\qquad r_{i,j}=p_{i,j}+b_j
$$

按r从大到小选择6个不同的专家。FP32排名分数相同时，编号较小的专家优先。用J表示按排名排列的专家编号序列，取第k个专家，则对应权重为

$$
w_{i,k}=1.5\frac{p_{i,J_{i,k}}}{\sum_{\ell=0}^{5} p_{i,J_{i,\ell}}+10^{-20}},\qquad 0\le k<6
$$

偏置只参与排名。以脚本的 `bias` 用例为例，所有logits均为0，最后6个专家的偏置依次为1至6。输出编号为 `[383,382,381,380,379,378]`，原始分数相同，因此每个权重均为0.25。

**表1** 输入输出数据规格

文件路径相对于数据目录。各张量按行连续存放，T为正整数，输入及排名分数须为有限值。

| 数据 | 输入/输出 | 数据文件 | 数据类型 | Shape | 说明 |
| --- | --- | --- | --- | --- | --- |
| logits | 输入 | `input/logits.bin` | float32 | `[T,384]` | 每个Token的专家投影值 |
| bias | 输入 | `input/bias.bin` | float32 | `[384]` | 每个专家的校正偏置 |
| weights | 输出 | `output/weights.bin` | float32 | `[T,6]` | 归一化并缩放后的权重 |
| indices | 输出 | `output/indices.bin` | int32 | `[T,6]` | 逻辑专家编号，范围为0至383 |
| golden_weights | 真值 | `output/golden_weights.bin` | float32 | `[T,6]` | CPU参考权重 |
| golden_indices | 真值 | `output/golden_indices.bin` | int32 | `[T,6]` | CPU稳定排序得到的编号 |

### 多核切分与UB布局

Host按每4行一组切分输入，实际启动核数为 `min(ceil(T/4), cores)`。各Vector核按顺序分配连续的行组，余数组优先分给编号较小的核，最后一核只处理有效行。例如，13行指定3核时，各核分别处理8、4、1行。

每核每批最多处理8行。统一缓冲区（UB）中的每个输出张量按32字节行距存放，写回全局内存（GM）时每行只搬运6个元素，共24字节。Kernel静态UB数组为31104字节。

## 性能优化方式

- **稳定计算原始分数。** `log_score` 用 `max(x,0) + log(1 + exp(-abs(x)))` 计算Softplus，并补偿加1时的舍入误差。对于 `x <= -10`，使用 `exp(x/2) × (1 - exp(x)/4)` 近似原始分数，避免小量在加1时丢失。
- **寄存器树形归并。** `register_route` 将384个排名分数保存在6组FP32向量寄存器中，每组64个元素。每轮先按对应位置两两归并，再归约出最大分数和同分专家中的最小编号。屏蔽已选项后继续下一轮。完成6轮后，按编号从UB读取原始分数并归一化。
- **偏置复用和双缓冲。** 每核只搬入一次偏置。Ping和Pong槽交替处理各批数据，计算当前批时预取下一批。通过 `asc_sync_notify` 和 `asc_sync_wait` 协调搬入、计算和写回，确保写回完成后才复用同一槽。

## 编译运行

加载与目标设备匹配的CANN环境，准备CMake 3.16及以上版本和Python 3。以下命令从样例目录执行。选择一种构建方式后，在同一终端继续运行。构建目录和手动测试数据均保存在 `$work` 下。

| 编译选项 | 可选值 | 说明 |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认）、`dav-9201` | 目标架构 |
| `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 真机或独立仿真，均使用Device 0 |

### 编译选项与仿真

**3510独立仿真**

```bash
work=$(mktemp -d /tmp/moe_gating.XXXXXXXX)
cmake -S . -B "$work/build" -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510
cmake --build "$work/build" -j2
demo="$work/build/demo"
```

**9201真机**

```bash
work=$(mktemp -d /tmp/moe_gating.XXXXXXXX)
cmake -S . -B "$work/build" -DCMAKE_ASC_RUN_MODE=npu -DCMAKE_ASC_ARCHITECTURES=dav-9201
cmake --build "$work/build" -j2
demo="$work/build/demo"
```

### 执行结果

运行 `demo [tokens [cores]]`，由Host生成输入并校验设备输出。默认输入33行，省略核数时按可用Vector核数分核。下例指定单核处理17行，覆盖两个完整批次和1行尾块。

```bash
(cd "$work" && "$demo" 17 1)
```

预期输出为 `ACCURACY PASS tokens=17 blocks=1`。

### 文件输入与结果校验

如需保留输入和设备结果，依次执行以下命令。每次新建数据目录，避免混用不同轮次的输出。

```bash
data=$(mktemp -d "$work/case.XXXXXXXX")
python3 scripts/gen_data.py --directory "$data" --tokens 17 --pattern random
(cd "$data" && "$demo" --files 17 "$data" 1)
python3 scripts/verify_result.py "$data" --tokens 17
```

- `gen_data.py` 支持 `random`、`ties` 和 `bias`，默认随机种子为9201。CPU用双精度计算原始分数，按FP32精度保存分数并加偏置，再对每行做稳定排序。
- `demo --files tokens directory [cores]` 读入数据，执行Kernel并保存两份设备输出。`guards=PASS` 仅表示两个输出各自末尾的32字节保护区保持不变。
- `verify_result.py` 检查文件长度、编号范围和行内唯一性，要求编号及顺序与真值完全一致。权重须为有限值，绝对误差不超过 `1e-6 + 1e-5 × abs(reference)`。失败时返回非零退出码。

本例校验成功时输出 `PASS: 17 rows, 102 device IDs and weights`。

### 回归测试

仿真时建议运行快速回归，覆盖单行同分、单行偏置、17行单核双缓冲复用和13行三核不均匀切分。

```bash
python3 tests/routing_test.py "$demo" --quick
```

成功时输出 `PASS: 4 MoE routing cases`。真机完整回归额外覆盖2048、4096和8192行。

```bash
python3 tests/routing_test.py "$demo"
```

成功时输出 `PASS: 7 MoE routing cases`。每个用例在独立的 `/tmp` 临时目录中生成输入、执行程序并校验输出，用例结束后自动清理数据和仿真日志。
