---
okftype: reference.enum
description: "Remote Sync Write缓冲区集合大小枚举，在开启远程同步写将数据从UB搬运到本机或远程GM时，供asc_remote_copy_ub2gm_align与asc_remote_copy_ub2gm指定单次远程同步写所写入的缓冲区集合大小，取值覆盖16KB至2048KB共八档。"
tag:
  - roles: [data_movement_configuration]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm.md
    kind: related
    condition: "该远程同步写搬运接口以本枚举指定单次写入的缓冲区集合大小"
  - path: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm_align.md
    kind: related
    condition: "该远程同步写搬运接口以本枚举指定单次写入的缓冲区集合大小"
version: ">=9.3.0"
version_changes: []
---
# asc_rsw_buffset_size

asc_rsw_buffset_size用于表示将数据从Unified Buffer（UB）搬运到本机或远程Global Memory（GM）并且开启Remote Sync Write功能时，单次远程同步写操作所写入的缓冲区集合大小。在调用[asc_remote_copy_ub2gm_align](../../vector_datamove/asc_remote_copy_ub2gm_align.md)和[asc_remote_copy_ub2gm](../../vector_datamove/asc_remote_copy_ub2gm.md)时使用。

## 枚举类具体定义

```cpp
enum class asc_rsw_buffset_size : uint8_t {
    SIZE_16K_BYTES,
    SIZE_32K_BYTES,
    SIZE_64K_BYTES,
    SIZE_128K_BYTES,
    SIZE_256K_BYTES,
    SIZE_512K_BYTES,
    SIZE_1024K_BYTES,
    SIZE_2048K_BYTES
};
```

## 枚举值详解

**表1** 远程同步写缓冲区集合大小

|枚举值| 缓冲区集合大小 |
|---|---|
|SIZE_16K_BYTES| 缓冲区集合大小为16KB。 |
|SIZE_32K_BYTES| 缓冲区集合大小为32KB。 |
|SIZE_64K_BYTES| 缓冲区集合大小为64KB。 |
|SIZE_128K_BYTES| 缓冲区集合大小为128KB。 |
|SIZE_256K_BYTES| 缓冲区集合大小为256KB。 |
|SIZE_512K_BYTES| 缓冲区集合大小为512KB。 |
|SIZE_1024K_BYTES| 缓冲区集合大小为1024KB。 |
|SIZE_2048K_BYTES| 缓冲区集合大小为2048KB。 |
