# SetCommEngine

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T02:45:09.483Z pushedAt=2026-12-28T11:34:27.073Z nl=2 -->

## Description

Sets the communication engine used for communication tasks.

## Prototype

```cpp
uint32_t SetCommEngine(uint8_t commEngine)
```

## Parameters

**Table 1**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| commEngine | Input | Communication Engine. uint8_t type. For the value range of this parameter, see the description of the hcclOpExpansionMode parameter in [HcclCommConfig](https://gitcode.com/cann/hcomm/blob/9.3.0/docs/en/api_ref/comm_mgr_c/data_type_definition/HcclCommConfig.md#parameters). |

## Return Value

- 0 indicates success.
- A non-zero value indicates failure.

## Constraints

None

## Examples

```cpp
static ge::graphStatus AllToAllVCustomTilingFunc(gert::TilingContext* context)
{
    AllToAllVCustomV3TilingData* tiling = context->GetTilingData<AllToAllVCustomV3TilingData>();
    const std::string groupName = "testGroup";
    const std::string algConfig = "AlltoAll=level0:fullmesh;level1:pairwise";
    AscendC::Mc2CcTilingConfig mc2CcTilingConfig(groupName, HCCL_CMD_ALLTOALLV, algConfig, 0);
    mc2CcTilingConfig.SetCommEngine(1U);
    mc2CcTilingConfig.GetTiling(tiling->mc2InitTiling);
    mc2CcTilingConfig.GetTiling(tiling->mc2CcTiling);
    return ge::GRAPH_SUCCESS;
}
```
