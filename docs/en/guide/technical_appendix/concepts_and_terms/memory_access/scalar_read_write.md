# Scalar Read/Write Data<a name="ZH-CN_TOPIC_0000002375401226"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T13:11:08.702Z pushedAt=2026-12-29T02:20:27.240Z nl=2 -->

In the AI Core, the Scalar computation unit is responsible for scalar data operations of various types and program flow control. According to the [hardware architecture](../../../programming_guide/advanced_programming/hardware_implementation/basic_architecture.md) design, Scalar supports only read/write operations on Global Memory and Unified Buffer (UB), and does not support access to other types of storage such as L1 Buffer, L0A Buffer, L0B Buffer, and L0C Buffer. The following describes how Scalar reads/writes Global Memory and UB, as well as the synchronization mechanism when Scalar reads/writes data.

## Scalar Read/Write of Global Memory<a name="section7480536235"></a>

<img src="../../../figures/aicore_31.png" alt="" width="600px" height="475px">

As shown in the preceding figure, when the Scalar reads/writes GM data, it passes through the DCache. The DCache is mainly used to improve the execution efficiency of scalar memory access instructions. Each AIC/AIV core has an independent DCache. The following uses a specific example to explain the working mechanism of the DCache.

globalTensor1 is a Tensor located in GM:

- After GetValue\(0\) is executed, the first eight elements of globalTensor1 enter the DataCache. Subsequent GetValue\(1\)~GetValue\(7\) calls no longer need to access GM and can directly read data from the Cache Line of the DataCache, improving the efficiency of continuous scalar access.
- After SetValue\(8, val\) is executed, the elements with indexes 8~15 of globalTensor1 enter the DataCache. SetValue only modifies the Cache Line data in the DataCache and sets the Cache Line status to Dirty, indicating that the data in the Cache Line is inconsistent with the data in GM.

```cpp
AscendC::GlobalTensor<int64_t> globalTensor1;
globalTensor1.SetGlobalBuffer((__gm__ int64_t *)input);
// A total of 8 uint64_t values from 0 to 7. The DataCache cache line length is 64 bytes.
// After GetValue(0) is executed, GetValue(1) to GetValue(7) can be read directly from the cache line without accessing GM again.
globalTensor1.GetValue(0);
globalTensor1.GetValue(1);
globalTensor1.GetValue(2);
globalTensor1.GetValue(3);
globalTensor1.GetValue(4);
globalTensor1.GetValue(5);
globalTensor1.GetValue(6);
globalTensor1.GetValue(7);

// After SetValue(8) is executed, the data in GM is not modified. Only the cache line data in DataCache is modified.
// The cache line state is set to dirty, indicating that the cache line data in DataCache is inconsistent with the data in GM.
int64_t val = 32;
globalTensor1.SetValue(8, val);
globalTensor1.GetValue(8);
```

Based on the working mechanism described above (as shown in the following figure), accessing globalTensor1 across multiple cores may cause data inconsistency. If other cores need to obtain the changes to the GM data, the developer must manually call [DataCacheCleanAndInvalid](../../../../api/SIMD-API/basic_api/cache_control/DataCacheCleanAndInvalid.md) to ensure data consistency.

<img src="../../../figures/aicore_32.png" alt="" width="600px" height="269px">

## Scalar Read/Write of UB<a name="section8156161471119"></a>

When Scalar reads/writes the Unified Buffer, you can use the SetValue and GetValue APIs of LocalTensor. The following is an example:

```cpp
for (int32_t i = 0; i < 16; ++i) {
    inputLocal.SetValue(i, i); // Assign i to the i-th position in inputLocal.
}

for (int32_t i = 0; i < srcLen; ++i) {
    auto element = inputLocal.GetValue(i); // Obtain the value at the i-th position in inputLocal.
}
```

## Synchronization When a Scalar Reads/Writes Data<a name="section554364118119"></a>

Reading/writing Global Memory and Unified Buffer by Scalar is a PIPE\_S (Scalar pipeline) operation. When you use the SetValue or GetValue API and automatic synchronization is enabled for the operator project, you do not need to manually insert synchronization events.

If automatic synchronization is disabled for the operator project, you need to determine whether to insert synchronization events based on the dependency object. You need to distinguish between the following two types of dependencies:

- If subsequent instructions use only the scalar value returned by `GetValue` as an input, the subsequent pipeline depends on the scalar value produced by the Scalar pipeline. The Scalar pipeline issues the subsequent instructions after the scalar value is ready, so the subsequent instructions do not need to read the scalar value from UB or GM again; therefore, no additional `S_V` synchronization needs to be inserted.
- If the subsequent pipeline needs to read the UB or GM data written by `SetValue`, it depends on the result of the Scalar write to the storage location. A corresponding synchronization event must be used to ensure that the data has been written before it is read. When other pipelines have actual read/write dependencies on UB or GM, the corresponding synchronization must still be retained.

Common pipeline dependencies and synchronization methods are as follows. In the table, "dependency object" refers to what the subsequent pipeline actually needs to wait for; if subsequent instructions only receive the scalar value produced by the Scalar pipeline and do not need to wait for the Scalar write to the storage address, no additional synchronization is inserted.

| Producer Pipeline | Consumer Pipeline | Scalar Operation | Dependency Object | Synchronization Method | Description |
| --- | --- | --- | --- | --- | --- |
| MTE2 | Scalar | `GetValue`/`SetValue` | UB data | `MTE2_S` | After `DataCopy` moves data from GM to UB, Scalar reads or modifies the UB address. |
| Vector | Scalar | `GetValue`/`SetValue` | UB data | `V_S` | After Vector writes to UB, Scalar reads or modifies the UB address. |
| MTE3 | Scalar | `GetValue`/`SetValue` | GM data | `MTE3_S` | After data is moved out to GM, Scalar reads or modifies the GM address. |
| Scalar | Vector | `SetValue` | UB data | `S_V` | After `SetValue` writes to UB, Vector reads the UB address. |
| Scalar | Vector | `GetValue` | Scalar value. | — | The `GetValue` return value is directly used as a parameter of the subsequent Vector instruction, and no `S_V` needs to be inserted. |
| Scalar | MTE2 | `SetValue` | GM data | `S_MTE2` | After `SetValue` writes to GM, MTE2 reads the GM address as the copy source. |
| Scalar | MTE3 | `SetValue` | UB data | `S_MTE3` | After `SetValue` writes to UB, MTE3 reads the UB address as the copy source. |

Among them, `S_V`, `S_MTE2`, and `S_MTE3` are used to protect the write of Scalar to address data; `MTE2_S`, `V_S`, and `MTE3_S` are used to protect the write of other pipelines to address data. If a Scalar operation only produces a scalar value through `GetValue` for use by a subsequent API, it does not belong to this type of address data dependency. In actual use, the synchronization event also needs to be confirmed according to the address accessed by the API and the read/write direction, and synchronization must not be mechanically inserted or deleted based only on the pipeline type.

```cpp
// After GetValue returns the scalar value, Duplicate directly uses the scalar parameter.
// Duplicate does not need to re-read the data in srcLocal, so there is no need to insert S_V synchronization.
float inputVal = srcLocal.GetValue(0);
AscendC::Duplicate(dstLocal, inputVal, srcDataSize); 

// SetValue modifies the data in UB, and the subsequent DataCopy needs to read the data.
// What is depended on here is the UB storage result rather than the Scalar return value, so S_MTE3 synchronization is needed.
srcLocal.SetValue(0, value);
SetFlag<HardEvent::S_MTE3>(eventID2);
WaitFlag<HardEvent::S_MTE3>(eventID2);
AscendC::DataCopy(dstGlobal, srcLocal, srcDataSize); 
```
