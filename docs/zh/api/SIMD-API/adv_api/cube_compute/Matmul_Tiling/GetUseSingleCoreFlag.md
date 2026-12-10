# GetUseSingleCoreFlag

## 功能说明

获取是否使用单核。

## 函数原型

```
bool GetUseSingleCoreFlag() const { return isUseSingleCore_; }
```

## 参数说明

无

## 返回值说明

返回是否使用单核。

## 约束说明

Kirindev0001、Kirindev0002支持该接口。

## 调用示例

```
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MultiCoreMatmulTiling tiling(ascendcPlatform);
bool isUserSingleCore = tiling.GetUseSingleCoreFlag();

```
