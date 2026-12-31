# GetResCubeGroupWorkSpaceSize<a name="ZH-CN_TOPIC_0000002114052985"></a>

<!-- md-trans-meta sourceCommit=a986a96353685a65c2fa527df7d5cf4911ac2afc translatedAt=2026-12-09T04:05:20.886Z pushedAt=2026-12-28T11:35:01.193Z nl=2 -->

## Description<a name="zh-cn_topic_0000001969965338_zh-cn_topic_0000001391767420_section36583473819"></a>

AI Core group computation based on [CreateCubeResGroup](../../../SIMD-API/basic_api/inter_core_communication/CubeResGroupHandle/CreateCubeResGroup.md) requires a workspace for message communication. This API is provided on the Host side to get the workspace space size required by CreateCubeResGroup.

## Prototype<a name="zh-cn_topic_0000001969965338_zh-cn_topic_0000001391767420_section13230182415108"></a>

```cpp
uint32_t GetResCubeGroupWorkSpaceSize(void) const
```

## Parameters<a name="zh-cn_topic_0000001969965338_zh-cn_topic_0000001391767420_section189014013619"></a>

None

## Return Value<a name="zh-cn_topic_0000001969965338_zh-cn_topic_0000001391767420_section25791320141317"></a>

Returns the workspace size required by CreateCubeResGroup. The API returns the workspace size on success. If `std::numeric_limits<uint32_t>::max()` (that is, `UINT32_MAX`) is returned, the API has failed.

## Constraints<a name="zh-cn_topic_0000001969965338_zh-cn_topic_0000001391767420_section19165124931511"></a>

None

## Examples<a name="zh-cn_topic_0000001969965338_zh-cn_topic_0000001391767420_section320753512363"></a>

### Custom Operator Project

```cpp
// User-defined tiling function.
static ge::graphStatus TilingFunc(gert::TilingContext* context)
{
    AddApiTiling tiling;
    ...
    // To use the system workspace, call GetLibApiWorkSpaceSize to obtain the size of the system workspace.
    auto ascendcPlatform = platform_ascendc:: PlatformAscendC(context->GetPlatformInfo());
    uint32_t sysWorkspaceSize = ascendcPlatform.GetLibApiWorkSpaceSize();
    if (sysWorkspaceSize == std::numeric_limits<uint32_t>::max()) {
        return ge::GRAPH_FAILED;
    }
    // Set the sum of the user workspace size and the size required by CreateCubeResGroup as the total size of usrWorkspace.
    uint32_t cubeGroupWorkspaceSize = ascendcPlatform.GetResCubeGroupWorkSpaceSize();
    if (cubeGroupWorkspaceSize == std::numeric_limits<uint32_t>::max()) {
        return ge::GRAPH_FAILED;
    }
    size_t usrSize = 256 + cubeGroupWorkspaceSize;
    size_t *currentWorkspace = context->GetWorkspaceSizes(1); // Obtain the workspace pointer through the framework. The input of GetWorkspaceSizes is the number of workspace blocks required. Currently, only one block is supported.
    currentWorkspace[0] = usrSize + sysWorkspaceSize; // Set the total workspace size. The total workspace space is applied for and managed by the framework.
    ...
}
```

### Kernel Direct Call

```cpp
uint32_t GetCubeGroupWorkspaceSize()
{
    auto* ascendcPlatform = platform_ascendc::PlatformAscendCManager::GetInstance();
    if (ascendcPlatform == nullptr) {
        return std::numeric_limits<uint32_t>::max();
    }
    return ascendcPlatform->GetResCubeGroupWorkSpaceSize();
}
```
