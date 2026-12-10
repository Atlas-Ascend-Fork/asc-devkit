# SetIsBconst

## 功能说明

设置B矩阵是否是const输入，默认值是false。

## 函数原型

```
int32_t SetIsBconst(bool isBConstIn = false)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| isBConstIn | 输入 | B矩阵是否是const输入。 |

## 返回值说明

-1表示设置失败；0表示设置成功。

## 约束说明

Kirindev0001、Kirindev0002支持该接口。

## 调用示例

```
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
matmul_tiling::MultiCoreMatmulTiling tiling(ascendcPlatform);
tiling.SetBiasType(matmul_tiling::TPosition::GM, matmul_tiling::CubeFormat::ND, matmul_tiling::DataType::DT_FLOAT);
tiling.SetShape(1024, 1024, 1024);
tiling.SetOrgShape(1024, 1024, 1024);
tiling.SetBias(true);
tiling.SetIsBconst(true);

```
