# asc_relu_pre_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:55:53.673Z pushedAt=2026-12-28T11:33:30.626Z nl=2 -->

`asc_relu_pre_mode` represents the associated ReLU mode when L0C Buffer data is moved out, and serves as the type of the `relu_pre_mode` parameter in the matrix move-out API.

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum class asc_relu_pre_mode : uint8_t {
    NONE = 0,
    NORMAL = 1,
    SCALAR = 2,
    VECTOR = 3,
};
```

## Enum Value Description

**Table 1** Enum value description

| Enum Value | Value | Description |
| --- | --- | --- |
| NONE | 0 | No associated ReLU is performed. |
| NORMAL | 1 | A normal ReLU is performed. |
| SCALAR | 2 | The associated ReLU is performed using the Scalar parameter. |
| VECTOR | 3 | The associated ReLU is performed using the Vector parameter. |
