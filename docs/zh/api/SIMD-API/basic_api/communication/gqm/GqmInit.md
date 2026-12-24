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

用于初始化GQM队列，指定队列首地址与队列深度。初始化完成后，可调用[EnQue](GqmEnQue.md)、[DeQue](GqmDeQue.md)、[GetFreeSpace](GqmGetFreeSpace.md)接口进行队列操作。

GQM队列工作在Global Memory上，在Kernel侧通过本接口的`addr`参数指定首地址，队列占用空间（单位：字节）与队列深度`msgCount`的关系为：

```text
msgCount * 8 + 128
```

其中每个队列元素占用`8`字节，队列控制信息占用`128`字节。

## 函数原型

```cpp
__aicore__ inline uint64_t Init(uint64_t addr, int msgCount)
```

## 参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| addr | 输入 | Global Memory上队列首地址，要求64字节对齐。 |
| msgCount | 输入 | 队列深度，取值大于0。具体上限取值受所在页表边界约束，见[约束说明](#约束说明)。 |

## 返回值说明

返回值为错误码，取值为0时表示初始化成功。当参数不满足约束时，返回值如下：

| 返回值 | 描述 |
| :--- | :--- |
| 1 | 地址未64字节对齐。 |
| 3 | 队列空间跨页表边界。 |
| 4 | 队列深度小于等于0。 |

## 约束说明

- 队列首地址需64字节对齐。
- 队列不能跨所在页表边界，页表大小为4KB。队列首地址由`addr`指定，队列尾地址为`addr + msgCount * 8 + 128`，需满足以下条件：

  ```text
  addr % 4096 + msgCount * 8 + 128 <= 4096
  ```

  即`msgCount`的上限需满足：

  ```text
  msgCount <= (4096 - addr % 4096 - 128) / 8
  ```

  以`addr`4KB对齐为例，`msgCount`最大取`(4096 - 128) / 8 = 496`。

## 调用示例

本例的队列深度为496，`gqmGm`指向的Global Memory需按4KB对齐，且可用空间不少于4KB。Kernel侧初始化GQM队列的示例如下：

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
