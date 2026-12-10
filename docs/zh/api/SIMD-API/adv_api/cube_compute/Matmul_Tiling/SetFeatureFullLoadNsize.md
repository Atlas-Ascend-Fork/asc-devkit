# SetFeatureFullLoadNsize

## 功能说明

设置全载时N的大小。

## 函数原型

```
void SetFeatureFullLoadNsize(int64_t size) { featureFullLoadNsize_ = size; }
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| size | 输入 | 全载时N的大小。 |

## 返回值说明

无

## 约束说明

本接口的值会影响接口行为，通常不建议直接修改。Kirindev0001、Kirindev0002支持该接口。

## 调用示例
```
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
tiling.SetFeatureFullLoadNsize(4096);

```