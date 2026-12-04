# ASC_IS_AIC/ASC_IS_AIV

<!-- md-trans-meta sourceCommit=54f1d966cfcc22290ddc2c6312bbe4c6ac2a9232 translatedAt=2026-11-16T12:15:20.961Z pushedAt=2026-11-18T08:15:34.406Z nl=2 -->

## Description

The header file path is: `"c_api/defs/macro.h"`.

`ASC_IS_AIC` and `ASC_IS_AIV` are used for conditional compilation and execution of the code paths of Cube Core (AIC) and Vector Core (AIV) in [separation mode](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/basic_architecture.md), and can be used as the condition of an `if` statement. When compiling or running the AIC code path, the `ASC_IS_AIC` condition holds; when compiling or running the AIV code path, the `ASC_IS_AIV` condition holds.

These two macros are the C API aliases of `ASCEND_IS_AIC` and `ASCEND_IS_AIV`, respectively, and the corresponding macros have the same functionality. When developing a `__mix__` fusion operator based on the AIC and AIV separation mode, you can use these two macros to isolate code such as cube computation and cube data movement that is executed only by AIC, as well as code such as vector computation and vector data movement that is executed only by AIV.

## Macro Definition

```cpp
#define ASC_IS_AIC ASCEND_IS_AIC
#define ASC_IS_AIV ASCEND_IS_AIV
```

## Value Description

| Current Code Path | `ASC_IS_AIC` Condition Result | `ASC_IS_AIV` Condition Result |
| --- | --- | --- |
| AIC | `true` | `false` |
| AIV | `false` | `true` |

## Constraints

- These two macros apply only to [separation mode](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/basic_architecture.md).
- In a fusion operator in AIC and AIV separation mode, AIC and AIV execute different types of instructions. Code that can be executed only on AIC must be placed within the `ASC_IS_AIC` conditional branch; code that can be executed only on AIV must be placed within the `ASC_IS_AIV` conditional branch.
