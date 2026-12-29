# GQM简介

GQM（General Queue Manager，通用队列管理器）是Ascend C提供的核间硬件队列接口，由硬件原子地完成入队和出队操作，支持多核并发访问同一队列。

使用GQM前，需先通过[Gqm构造函数](Gqm_constructor.md)构造GQM队列对象，再调用[Init](GqmInit.md)接口初始化队列，之后可通过[EnQue](GqmEnQue.md)、[DeQue](GqmDeQue.md)接口完成入队、出队，并通过[GetFreeSpace](GqmGetFreeSpace.md)接口查询队列当前的元素个数。

同一核内连续调用GQM接口时，硬件不保证接口间的执行顺序。若依赖先后顺序，需调用[DataSyncBarrier](../../sync_control/intra_core_sync/DataSyncBarrier_ISASI.md)接口进行同步。
