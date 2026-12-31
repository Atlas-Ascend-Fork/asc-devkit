# Conv3D Tiling Constructor

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:35:25.367Z pushedAt=2026-12-28T11:34:26.987Z nl=2 -->

## Description

Used to create a Conv3D single-core Tiling object.

## Prototype

- Parameterized constructor, which requires hardware platform information to be . This type of constructor is recommended for better compatibility.
  - Pass information using the PlatformAscendC class

      ```cpp
      explicit Conv3dTiling(const platform_ascendc::PlatformAscendC& ascendcPlatform)
      ```

  - Pass information using PlatformInfo

      When platform\_ascendc::PlatformAscendC cannot be obtained at Tiling runtime, you need to construct the PlatformInfo struct yourself and pass it to the Conv3dTiling constructor.

      ```cpp
      explicit Conv3dTiling(const PlatformInfo& platform)
      ```

- Base class constructor

    Conv3dTiling inherits from the base class Conv3dTilingBase. Its constructor is as follows:

    ```cpp
    explicit Conv3dTilingBase(const platform_ascendc::PlatformAscendC& ascendcPlatform)
    ```

    ```cpp
    explicit Conv3dTilingBase(const PlatformInfo& platform)
    ```

## Parameters

**Table 1**  API parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| ascendcPlatform | Input | Hardware platform information. For the definition of PlatformAscendC, see [Constructors and Destructors](../../../../Utils-API/platform_info/PlatformAscendC/constructor_and_destructor.md). |
| platform | Input | Passes in the hardware version and the memory size provided by each hardware unit in the AI Core. It is obtained through the [constructor and destructor](../../../../Utils-API/platform_info/PlatformAscendC/constructor_and_destructor.md) when PlatformInfo is constructed.<br><br>The PlatformInfo structure is defined as shown in the following code. socVersion is obtained through [GetSocVersion](../../../../Utils-API/platform_info/PlatformAscendC/GetSocVersion.md) and passed through, and the size of each hardware storage space is obtained through [GetCoreMemSize](../../../../Utils-API/platform_info/PlatformAscendC/GetCoreMemSize.md) and passed through. |

```cpp
struct PlatformInfo {
    platform_ascendc::SocVersion socVersion;
    uint64_t l1Size = 0;
    uint64_t l0CSize = 0;
    uint64_t ubSize = 0;
    uint64_t l0ASize = 0;
    uint64_t l0BSize = 0;
    uint64_t btSize = 0;
    uint64_t fbSize = 0;
};
```

## Constraints

None

## Examples

```cpp
// Instantiate the Conv3d API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetGroups(groups);
conv3dApiTiling.SetOrgWeightShape(cout, kd, kh, kw);
...
conv3dApiTiling.GetTiling(conv3dCustomTilingData.conv3dApiTilingData);
```
