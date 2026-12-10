# GetIsLut2Bit4

## 功能说明

获取LUT是否应用于4Bit。

## 函数原型

```
bool GetIsLut2Bit4() const { return isLut2Bit4_; }
```

## 参数说明

无

## 返回值说明

返回LUT是否应用于4Bit。

## 约束说明

本接口所有版本调用都无效。

## 调用示例

```
double bEleSize = 1.0;
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
if (tiling.GetIsLut2Bit4()) {
    bEleSize = 0.5;
}

```
