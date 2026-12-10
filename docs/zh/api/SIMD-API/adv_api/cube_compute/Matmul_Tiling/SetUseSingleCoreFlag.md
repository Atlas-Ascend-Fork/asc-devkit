# SetUseSingleCoreFlag

## 功能说明

设置是否使用单核。

## 函数原型

```
void SetUseSingleCoreFlag(bool isUseSingleCoreIn) { isUseSingleCore_ = isUseSingleCoreIn; }

```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| isUseSingleCoreIn | 输入 | 是否使用单核。 |

## 返回值说明

-1表示设置失败；0表示设置成功。

## 约束说明

Kirindev0001、Kirindev0002支持该接口。

## 调用示例

```
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MultiCoreMatmulTiling tiling(ascendcPlatform);
tiling.SetUseSingleCoreFlag(true);

```
