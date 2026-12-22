# 950 规则、证据和修复

官方依据位于 asc-devkit 的 `docs/zh/api/SIMD-API/c_api/sync/`。基准提交 `2fa5bb7bd`。核内约束查 `intra_core_sync/asc_sync_notify.md` 和 `asc_sync_wait.md`，核间按相应的 `inter_core_sync/asc_sync_*` 函数页核验。`overview.md` 示例流水表注明 2201 架构。950 扫描只对已核验的参数域执行确定性判定。

| 规则 | 证据与处置 |
|---|---|
| 001 | 核内显式 ID 范围 0–7，notify/wait 禁用 `PIPE_ALL`。核型已知时，方向表取自 `impl/c_api/reg_base_impl/sync_intf_impl.h` 的 AIC/AIV notify 与 wait 实现。模式 0/1/2 的 flag 范围 0–15，模式 4 的 AIC 使用 0–31，AIV 使用 0–15。先定位实际参数来源 |
| 002 | 同一三元组出现两次 notify，中间未消费。检查第一个 notify 行及其预期消费者 |
| 003 | 当前函数的 wait 找不到先行匹配的 notify。核对循环前导、入口状态和调用上下文。核内同一 ID 可在不同方向独立使用 |
| 004 | 已扫描核间模式只观察到一侧。补充对端代码、launch 角色和路径。模式 4 中 AIV1 的 0 与 AIC 的 16 对应 |
| 005 | 已识别的跨流水读写之间缺少覆盖它们的同步边。先修正保护的方向、区域和时序，再评估增加同步的代价 |
| 006 | 源码循环附近有全流水屏障。用同机对照确认可否收窄 |
| 007 | 函数结束时仍有 notify。检查跨函数消费者和尾排空 |
| 008 | `asc_lock/unlock` 需按流水、mutex ID 及模式严格配对，同 ID 嵌套或未释放需复核。依据 `intra_core_sync/asc_lock.md` 约束说明 |
| 010 | 在函数内声明的无符号循环变量用 `(iteration-1)%N` 选择前一槽时，核对首轮范围、模数和环形缓冲设计 |
| 014 | 同一生产流水最近的索引搬运与 notify 的事件表槽位表达式不同。证据包含生产行、区域、按行赋值追踪的槽值。核验两者是否表示同一批数据，取模及位运算的数学等价由复核确认 |

词法前端保留行号。显式宏、条件、辅助函数、动态 ID 和未知调用保留复核证据；可能的分支、循环和指针别名需要结合实际构建复核。内存分析覆盖已登记的 GM↔UB 对齐搬运、同文件 VF 中可定位的 load/store 基址。核间计数器的动态拓扑、互斥锁、便捷 API、原子操作及复杂模板需要查看目标 SDK 和调用链。核内数据屏障按自己的内存作用域复核。案例库按规则关联真实样例的可复现变异，记录在 `data/cases.json`，类型为 mutation。通过离线标注、回归和版本评审更新。

`005` 也追踪 `asc_atomic_add` 对同一 GM 地址的标量读写，DCache 可见性单列复核，依据 `atomic/scalar_atomic/asc_atomic_add.md`。`asc_sync_mte2/mte3/vec` 的内置事件来自 `impl/c_api/reg_base_impl/sync_intf_impl.h`，无参 vec 的全流水语义来自 `reg_base_impl/npu_arch_3510/sync_intf_impl.h`。阻塞式 lock 与该 mutex 之前的 unlock 在数据流图中建立跨流水顺序。
