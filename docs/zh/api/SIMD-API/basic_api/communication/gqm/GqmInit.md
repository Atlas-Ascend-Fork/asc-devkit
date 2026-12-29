# Init

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR/Ascend 950DT：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3 训练系列产品/Atlas A3 推理系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2 训练系列产品/Atlas A2 推理系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2 推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas 推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas 推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas 训练系列产品：不支持
<!-- end id8 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_gqm_intf.h"`。

用于初始化GQM队列，指定Global Memory上的队列首地址与队列深度。初始化完成后，可调用[EnQue](GqmEnQue.md)、[DeQue](GqmDeQue.md)、[GetFreeSpace](GqmGetFreeSpace.md)接口进行队列操作。

## 函数原型

```cpp
__aicore__ inline uint64_t Init(uint64_t addr, int msgCount)
```

## 参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| addr | 输入 | Global Memory上队列首地址，需64字节对齐。 |
| msgCount | 输入 | 队列深度，取值大于0，上限受4KiB地址边界约束，见[约束说明](#约束说明)。 |

## 返回值说明

返回值为错误码，取值为0时表示初始化成功。初始化失败时返回值如下：

| 返回值 | 描述 |
| :--- | :--- |
| 1 | 队列首地址未按64字节对齐。 |
| 3 | 队列空间跨越4KiB地址边界。 |
| 4 | 队列深度小于等于0。 |

## 约束说明

- 队列首地址需64字节对齐，且队列占用的Global Memory空间不能跨越4KiB地址边界。队列边界以`addr`向下128字节对齐后的地址为基准计算，其中队列控制信息占128字节、每个队列元素占8字节，需满足：

  ```text
  (addr - addr % 128) % 4096 + 128 + msgCount * 8 <= 4096
  ```

  当`addr`按4KiB对齐时，`msgCount`最大取496。
- 同一核内连续调用GQM接口时，硬件不保证接口间的执行顺序。若依赖先后顺序，需调用[DataSyncBarrier](../../sync_control/intra_core_sync/DataSyncBarrier_ISASI.md)接口进行同步，模板参数传入`MemDsbT::DDR`。

## 调用示例

本例中队列深度为496，`gqmGm`指向一块按4KiB对齐、大小为4KiB的Global Memory。Kernel侧初始化GQM队列的示例如下：

```cpp
extern "C" __global__ __vector__ void kernel_gqm(GM_ADDR gqmGm)
{
    AscendC::Gqm q;
    uint64_t addr = reinterpret_cast<uint64_t>(gqmGm);
    constexpr int msgCount = 496;
    if (addr % 4096 != 0 || q.Init(addr, msgCount) != 0) {
        return;
    }
}
```
