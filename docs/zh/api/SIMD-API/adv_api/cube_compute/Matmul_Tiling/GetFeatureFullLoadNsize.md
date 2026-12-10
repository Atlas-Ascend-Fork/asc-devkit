# GetFeatureFullLoadNsize

## 功能说明

获取全载时N的大小。

## 函数原型

```
int64_t GetFeatureFullLoadNsize() const { return featureFullLoadNsize_; }
```

## 参数说明

无

## 返回值说明

返回全载时N的大小。

## 约束说明

Kirindev0001、Kirindev0002支持该接口。

## 调用示例

```
int64_t nSize = 0;
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
nSize = tiling.GetFeatureFullLoadNsize();

```
