---
okftype: reference.enum
description: "表示half数据类型自然指数计算精度模式的枚举，供Ascend 960DT系列产品的asc_exp精度控制重载选择计算精度，NORMAL和HIGH可分别通过ASC_EXP_PRECISION_NORMAL与ASC_EXP_PRECISION_HIGH常量直接传入。"
tag:
  - roles: [configuration]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_arith/asc_exp.md
    kind: related
    condition: "作为asc_exp精度控制重载的编译期精度标签使用"
version: ">=9.3.0"
version_changes: []
---
# asc_exp_precision

`asc_exp_precision`用于指定half数据类型自然指数计算的精度模式，在调用带精度控制重载的[asc_exp](../../reg_compute/reg_arith/asc_exp.md)接口时作为编译期精度标签使用。常量`ASC_EXP_PRECISION_NORMAL`和`ASC_EXP_PRECISION_HIGH`可直接作为对应接口的precision参数传入。

头文件路径为：`"c_api/defs/enum.h"`。

## 枚举类具体定义

```cpp
enum class asc_exp_precision : uint8_t {
    NORMAL = 0,
    HIGH
};

constexpr std::integral_constant<asc_exp_precision, asc_exp_precision::NORMAL> ASC_EXP_PRECISION_NORMAL;
constexpr std::integral_constant<asc_exp_precision, asc_exp_precision::HIGH> ASC_EXP_PRECISION_HIGH;
```

## 枚举值详解

**表1** 枚举值说明

| 枚举值 | 取值 | 说明 | 对应常量 |
| --- | --- | --- | --- |
| NORMAL | 0 | half数据直接以half精度计算自然指数。 | ASC_EXP_PRECISION_NORMAL |
| HIGH | 1 | 将half源数据提升为float后计算自然指数，再按四舍六入五成双舍入并饱和转回half。 | ASC_EXP_PRECISION_HIGH |
