# GQM简介

GQM（General Queue Manager，通用队列管理器）是Ascend C提供的核间硬件队列接口。GQM队列由硬件原子地完成入队和出队操作，支持多个核并发访问同一队列，开发者无需自行实现队列的同步控制。

使用GQM前，需先构造GQM队列对象（参见[Gqm构造函数](Gqm_constructor.md)），并调用[Init](GqmInit.md)接口初始化队列，之后可通过[EnQue](GqmEnQue.md)、[DeQue](GqmDeQue.md)接口完成入队、出队，并通过[GetFreeSpace](GqmGetFreeSpace.md)接口查询队列当前的元素个数。
