# SetGroupSize

## 功能说明

设置当Group量化时的group size大小。

## 函数原型

```
int32_t SetGroupSize(int32_t groupSizeB);

```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| groupSizeB | 输入 | group size大小。 |

## 返回值说明

-1表示设置失败；0表示设置成功。

## 约束说明

Kirindev0001、Kirindev0002支持该接口。

## 调用示例

```
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
tiling.SetGroupSize(32);

```
