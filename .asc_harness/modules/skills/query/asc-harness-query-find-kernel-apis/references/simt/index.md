# SIMT API 导航

4 级头文件注释索引只覆盖 `include/c_api/`（SIMD / RegBase / Cube C API）。SIMT 接口不修改原生头文件，但已内置轻量只读扫描检索——可直接通过 `scripts/api_query.py --scope simt` 扫描目标 SDK 的原生 `include/simt_api/**/*.h`（自动提取原型、命名空间、行号切片及后续补充的 Doxygen 注释）：

```sh
# 浏览原生 SIMT 头文件目录与符号统计
python3 scripts/api_query.py catalog --scope simt

# 按关键词 / 数据类型 / 头文件名检索 SIMT 原型与行号切片
python3 scripts/api_query.py search "warp shfl xor" --scope simt --limit 5
python3 scripts/api_query.py search "atomic add" --scope simt --dtype float --limit 5

# 精确查符号并直出原生头文件切片（含随附注释，不依赖 C API 索引）
python3 scripts/api_query.py lookup asc_shfl_xor --scope simt --read
python3 scripts/api_query.py lookup WarpReduceAddSync --scope simt --read
python3 scripts/api_query.py lookup asc_vf_call --scope simt --read
```

如需按分类整段阅读或查文档/示例，也可按下方映射通过 `python3 scripts/api_query.py discover` / `read <仓内相对路径>`（或 `.asc_harness/modules/apis/access.py read`）在白名单范围内查阅：

| 类别 | `asc-devkit` 头文件 | 说明 |
| --- | --- | --- |
| 核函数启动 | `include/simt_api/common_functions.h` | `asc_vf_call` 启动 SIMT VF 子任务 |
| 同步与内存栅栏 | `include/simt_api/device_sync_functions.h` | `asc_syncthreads` / `asc_threadfence` / `asc_threadfence_block` |
| 数学与比较函数 | `include/simt_api/math_functions.h` | 三角/指数/对数/取整/有限值与 NaN/Inf 判断 |
| 原子操作 | `include/simt_api/device_atomic_functions.h` | UB/GM 原子加减、比较交换、位操作 |
| Warp 函数 | `include/simt_api/device_warp_functions.h` | `all`/`any`/`ballot`/`activemask`/`shfl`/`reduce` |
| 访存与类型转换 | `include/simt_api/device_functions.h` | `asc_ldcg`/`asc_ldca`/`asc_stcg`/`asc_stwt` 与标量转换 |
| 向量构造 | `include/simt_api/vector_functions.h` | `make_int2`/`make_float2` 等向量构造函数 |
| 入口与地址空间谓词 | `include/simt_api/asc_simt.h` | `__isGlobal`/`__isShared`/`__isConstant`/`__isLocal` 与地址空间转换 |
| 半精度 / FP8 入口 | `include/simt_api/asc_fp16.h`、`asc_bf16.h`、`asc_fp8.h` | `half`/`bfloat16`/`fp8` 类型 SIMT 接口 |

官方文档与示例白名单路径：`docs/zh/api/SIMT-API/overview.md`、`docs/zh/api/SIMT-API/SIMD_SIMT_hybrid_programming_intro/`、`examples/03_simt_api/`、`examples/05_simd_simt_hybrid/`。

本目录速查：[VF 启动](overview.md) · [线程与核索引](thread-index-api.md) · [调测接口](debug-api.md) · [内置宏](macro-api.md)。
