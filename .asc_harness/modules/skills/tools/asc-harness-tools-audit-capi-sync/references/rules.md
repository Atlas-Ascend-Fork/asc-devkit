# 950 规则、证据和修复

官方依据位于 asc-devkit 的 `docs/zh/api/SIMD-API/c_api/sync/`。基准提交 `2fa5bb7bd`。核内约束查 `intra_core_sync/asc_sync_notify.md` 和 `asc_sync_wait.md`，核间按相应的 `inter_core_sync/asc_sync_*` 函数页核验。`overview.md` 示例流水表注明 2201 架构。950 扫描只对已核验的参数域执行确定性判定。

规则 ID 由 `scripts/rules.py` 统一注册。当前有效规则为连续的 `001`–`016`。源码检测和 MIX12 trace 校验共用这张注册表。表中的“处置”是静态审计建议，最终结论仍需结合目标 SDK 和上板验证。

| ID | 检查内容 | 处置或证据 |
|---|---|---|
| 001 | 事件参数和流水方向域 | 核内事件 ID 0–7，notify/wait 禁用 `PIPE_ALL`，按 AIC/AIV 方向表检查。核间模式按角色检查 flag 域 |
| 002 | 重复 notify | 同一三元组再次 notify 且尚未消费时，检查第一次 notify 和预期消费者 |
| 003 | 无先行 notify 的 wait | 核对循环前导、入口状态、调用上下文和方向 |
| 004 | 核间对端拓扑 | 补充对端代码、launch 角色、路径和模式 4 的逻辑通道映射 |
| 005 | 跨流水数据依赖 | 列出 producer、consumer、事件和覆盖边，修正方向、区域和时序 |
| 006 | 循环内全流水屏障 | 对照测量确认是否可以收窄屏障范围 |
| 007 | 函数尾未消费 notify | 检查跨函数消费者、尾排空和入口状态 |
| 008 | lock/unlock 配对 | 按流水、mutex ID 和模式严格配对，检查嵌套及未释放 |
| 009 | 无符号前一槽表达式 | 检查 `(iteration-1)%N` 的首轮范围、模数和环形缓冲设计 |
| 010 | 搬运槽与事件槽 | 保留生产行、区域、事件槽及别名追踪证据，核验表达式是否等价 |
| 011 | MIX12 ready 生产者 | `publish_ready` 前必须有 L0C→UB 生产，并检查生产侧角色 |
| 012 | MIX12 协议和槽复用 | 禁止结构化协议内绕过的 raw API，检查提前复用和缺失 drain |
| 013 | MIX12 对端配对 | 检查 AIC/AIV ready、release 数量和 channel 一致性 |
| 014 | UB/L0C 缓冲复用 | 检查 UB 字节范围重叠，以及循环内单缓冲缺少 PIPE_FIX→PIPE_M 同步 |
| 015 | 多 block GM 分片 | 追踪 block id 的派生赋值、SIMT/VF_CALL 和辅助函数，确认值进入 GM 地址 |
| 016 | MIX12 动态参数和屏障 | 标记无法证明的动态 ID、单侧分支和 MIX12 tile loop 中的全流水屏障 |

词法前端保留行号。显式宏、条件、辅助函数、动态 ID 和未知调用保留复核证据；可能的分支、循环和指针别名需要结合实际构建复核。内存分析覆盖已登记的 GM↔UB 对齐搬运、同文件 VF 中可定位的 load/store 基址。核间计数器的动态拓扑、互斥锁、便捷 API、原子操作及复杂模板需要查看目标 SDK 和调用链。核内数据屏障按自己的内存作用域复核。案例库按规则关联真实样例的可复现变异，记录在 `data/cases.json`，类型为 mutation。通过离线标注、回归和版本评审更新。

`005` 也追踪 `asc_atomic_add` 对同一 GM 地址的标量读写，DCache 可见性单列复核，依据 `atomic/scalar_atomic/asc_atomic_add.md`。`asc_sync_mte2/mte3/vec` 的内置事件来自 `impl/c_api/reg_base_impl/sync_intf_impl.h`，无参 vec 的全流水语义来自 `reg_base_impl/npu_arch_3510/sync_intf_impl.h`。阻塞式 lock 与该 mutex 之前的 unlock 在数据流图中建立跨流水顺序。
