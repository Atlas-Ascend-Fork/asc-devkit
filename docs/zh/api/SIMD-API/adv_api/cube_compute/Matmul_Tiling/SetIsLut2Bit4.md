# SetIsLut2Bit4

## 功能说明

设置LUT是否应用于4Bit，默认值是false。

## 函数原型

```
void SetIsLut2Bit4(bool flag) { isLut2Bit4_ = flag; }
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| isLut2Bit4_ | 输入 | LUT是否应用于4Bit。 |

## 返回值说明

-1表示设置失败；0表示设置成功。

## 约束说明

本接口所有版本调用都无效。

## 调用示例

```
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MatmulApiTiling tiling(ascendcPlatform);
tiling.SetBiasType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
tiling.SetShape(1024, 1024, 1024);
tiling.SetOrgShape(1024, 1024, 1024);
tiling.SetBias(true);
tiling.SetIsLut2Bit4(true);

```
