# ASC_IS_AIC/ASC_IS_AIV

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:56:58.505Z pushedAt=2026-12-28T11:33:30.630Z nl=2 -->

## Description

The header file path is `"c_api/defs/macro.h"`.

`ASC_IS_AIC` and `ASC_IS_AIV` are used for conditional compilation and execution of the code paths of the Cube Core (AIC) and Vector Core (AIV) in [separation mode](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/basic_architecture.md), and can be used as the condition of an `if` statement. When the AIC code path is compiled or executed, the `ASC_IS_AIC` condition holds; when the AIV code path is compiled or executed, the `ASC_IS_AIV` condition holds.

These two macros are the C API aliases of `ASCEND_IS_AIC` and `ASCEND_IS_AIV`, respectively, and the corresponding macros have the same function. When developing a `__mix__` fused operator based on the AIC and AIV separation mode, you can use these two macros to isolate the code executed only by the AIC, such as matrix computation and matrix data movement, from the code executed only by the AIV, such as vector computation and vector data movement.

## Macro Definition

```cpp
#define ASC_IS_AIC ASCEND_IS_AIC
#define ASC_IS_AIV ASCEND_IS_AIV
```

## Values and Description

| Current Code Path | `ASC_IS_AIC` Condition Result | `ASC_IS_AIV` Condition Result |
| --- | --- | --- |
| AIC | `true` | `false` |
| AIV | `false` | `true` |

## Constraints

- These two macros apply only to [separation mode](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/basic_architecture.md).
- In a fused operator in AIC and AIV separation mode, the AIC and AIV execute different types of instructions. Code that can be executed only on the AIC must be placed in the `ASC_IS_AIC` conditional branch; code that can be executed only on the AIV must be placed in the `ASC_IS_AIV` conditional branch.
