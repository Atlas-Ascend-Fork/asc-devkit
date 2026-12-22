# 调测接口 API 参考

`simt_api/asc_simt.h` **不包含**下列调试接口，需单独包含对应头文件；仅用于调试，生产环境应移除。

| 接口 | 适用域 | 原型 | 头文件 | 关键约束 |
| --- | --- | --- | --- | --- |
| `printf` | SIMT VF 内（`__simt_vf__`） | `template <class... Args> void printf(const __gm__ char* fmt, Args&&... args)` | `#include "utils/debug/asc_printf.h"` | 仅支持有限格式化，缓冲区受 `simt_printf_fifo_size` 限制；生产环境移除 |
| `assert` | SIMT VF 内（`__simt_vf__`） | `assert(expr)` | `#include "utils/debug/asc_assert.h"` | 条件为假时输出断言信息并令算子运行失败 |
| `__trap` | SIMT VF 内（`__simt_callee__`） | `__simt_callee__ inline void __trap()` | `#include "utils/debug/asc_assert.h"` | 立即终止当前线程执行 |
| AI CPU `printf` / `assert` | AI CPU 侧 | 标准 C/C++ 形式 | `#include "aicpu_api.h"` | 仅支持通过 `<<<...>>>` 异构编译调用，单核输出缓冲受限于 1 MB dump 区 |

> SIMT VF 外部的核函数侧调试输出按目标 SDK 版本核对 `AscendC::Simt::printf` 或 `PRINTF` 宏。
