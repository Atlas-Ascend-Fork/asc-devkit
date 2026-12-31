# Mc2GetSupportAlgList

<!-- md-trans-meta sourceCommit=0abbc200556d7aa85d42997cf26b67ac564e2194 translatedAt=2026-12-09T02:41:59.922Z pushedAt=2026-12-28T11:34:27.069Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
- Atlas inference products Vector Core: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_MC2/Mc2GetSupportAlgList_res.md#id1 -->

## Description

Queries the list of available algorithms for a specified communication task type and communication engine on the current communicator. The query result is written to the buffer provided by the caller as a JSON string.

Before using this API, call [Mc2GetCcArgs](Mc2GetCcArgs.md) to create a communication parameter object, and call [Mc2SetCcCommEngine](Mc2SetCcCommEngine.md) to set the communication engine. To filter the list by data length, call [Mc2SetCcDataLenRange](Mc2SetCcDataLenRange.md) first to set the data length range.

The names in the query result can be directly used as the algorithm name parameter of [Mc2SetCcAlgConfig](Mc2SetCcAlgConfig.md). After setting, apply for communication resources and execute communication following the normal process. If the data length range has been set through [Mc2SetCcDataLenRange](Mc2SetCcDataLenRange.md), the list is filtered by that range: an algorithm is included if its length condition overlaps with the range.

This API only performs a query. It does not apply for communication resources or start the communication server.

The query result is always a three-field JSON. Success and failure are distinguished by whether the error_msg field is empty:

- Query succeeds: `{"count":N,"alg_list":["algorithm name",...],"error_msg":[]}`, where N is the number of algorithms. Example:

    ```text
    {"count":2,"alg_list":["sole[mesh]","sole[nhr]"],"error_msg":[]}
    ```

- Query fails: `{"count":0,"alg_list":[],"error_msg":["failure reason"]}`. Example:

    ```text
    {"count":0,"alg_list":[],"error_msg":["alg list buffer insufficient: need[2110] len[2048], recommended 16K"]}
    ```

When the parameters are valid but no algorithm is available under the current topology, the query succeeds and alg_list is an empty array: `{"count":0,"alg_list":[],"error_msg":[]}`.

## Prototype

```cpp
extern Mc2Result __attribute__((visibility("default"))) Mc2GetSupportAlgList(
    HcclComm comm, uint8_t ccType, void* ccArgs, char* algs, uint32_t len)
```

This API is a C-linkage API (declared inside an `extern "C"` block, with no C++ name mangling) and can be called directly from both C and C++ host programs.

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| comm | Input | Initialized communicator handle. |
| ccType | Input | Communication task type, taking a value of the HcclCMDType enumeration. Currently supports AllGather, AllReduce, ReduceScatter, AlltoAll, and AlltoAllV. |
| ccArgs | Input | MC2 communication parameter object created by [Mc2GetCcArgs](Mc2GetCcArgs.md) and filled through the Mc2SetCc* APIs. |
| algs | Output | Query result buffer, allocated by the caller. The API writes the complete JSON and ends it with '\\0'. Recommended to be no less than 16KB. |
| len | Input | Size of the algs buffer. |

## Return Value

Returns a value of the HcclResult type. See the following table for specific values.

**Table 2**  Return values

| Return Value | Description |
| --- | --- |
| HCCL_SUCCESS | Query succeeds. |
| HCCL_E_PTR | comm or ccArgs is a null pointer, or algs is a null pointer and len is greater than 0. |
| HCCL_E_NOT_SUPPORT | The communication task type is not supported, the communication engine is not supported, or the result JSON exceeds the buffer size. |

## Constraints

- On a successful query, the complete result JSON is written. When the result exceeds the buffer capacity, the complete failure JSON (including the required buffer size) is written, and no truncated JSON is written.
- When the buffer is insufficient to hold the failure JSON, only a terminator '\0' is written. When len is 0, nothing is written.
- The communication engine supports only `CCU_SCHED` (corresponding to the CCU path) and `AICPU_TS` (corresponding to the AI CPU path). Other values (including `CCU_MS`) are not supported for querying by this API.

## Examples

```cpp
constexpr uint8_t kCcuSchedEngine = 6U; // CCU_SCHED
const uint8_t ccType = static_cast<uint8_t>(AscendC::HcclCMDType::HCCL_CMD_ALLGATHER);
char algs[16384]; // Recommended to be no less than 16KB.
// ccArgs has been created by Mc2GetCcArgs, and set through Mc2SetCcCommEngine(ccArgs, kCcuSchedEngine),
// Mc2SetCcSrcDataType. Optionally set the data length range through Mc2SetCcDataLenRange.

Mc2Result ret = Mc2GetSupportAlgList(comm, ccType, ccArgs, algs, sizeof(algs));
if (ret == HCCL_SUCCESS && strstr(algs, "\"error_msg\":[]") != nullptr) {
    // Parse alg_list, take an algorithm name, set it through Mc2SetCcAlgConfig, and then execute.
    ret = Mc2SetCcAlgConfig(ccArgs, "sole[mesh]");
    if (ret != HCCL_SUCCESS) {
        // Error handling.
    }
}
```
