# SIMT VF 线程与核索引接口

以下内建变量与辅助接口均在 `__simt_vf__` / `__simt_callee__` 线程层作用域内使用（头文件 `simt_api/asc_simt.h`）：

| 接口 / 内建变量 | 返回类型 | 说明 |
| --- | --- | --- |
| `threadIdx.{x,y,z}` | `uint32_t` | 当前线程在线程块内的 3D 索引 |
| `blockDim.{x,y,z}` | `uint32_t` | 线程块在各维度的线程数（`dimx * dimy * dimz <= 2048`） |
| `blockIdx.{x,y,z}` | `uint32_t` | 当前核（Block）在网格中的索引 |
| `gridDim.{x,y,z}` | `uint32_t` | 启动网格在各维度的核数 |
| `AscendC::Simt::GetThreadIdx()` | `uint32_t` | 当前线程在核内的线性索引（`0..threadNum - 1`） |
| `AscendC::Simt::GetThreadNum()` | `uint32_t` | 当前核的线程总数 |
| `AscendC::Simt::GetBlockIdx()` | `uint32_t` | 当前核的全局线性索引（`0..blockNum - 1`） |
| `AscendC::Simt::GetBlockNum()` | `uint32_t` | 启动总核数 |
| `AscendC::Simt::UintDiv(idx, m0, shift0)` | 同 `idx` 类型 | 基于预计算魔数 `m0` 与移位 `shift0` 的快速无符号整数除法（以目标 SDK 头文件声明为准） |

核对具体版本原型请运行 `python3 scripts/api_query.py read include/simt_api/asc_simt.h`。
