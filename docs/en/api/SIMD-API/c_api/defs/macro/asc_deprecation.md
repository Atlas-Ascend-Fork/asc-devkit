# ASC_DEPRECATED

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:56:53.498Z pushedAt=2026-12-28T11:33:30.631Z nl=2 -->

## Description

The header file path is `"c_api/defs/macro.h"`.

`ASC_DEPRECATED` is used to add the C++ `[[deprecated]]` attribute to a C API declaration. When you compile code that calls a marked API, the compiler generates a warning. The warning message contains the version in which the API began to be deprecated, the planned removal date, and the recommended replacement API.

This macro only adds the deprecated attribute and warning message. It does not prevent the marked API from being compiled, nor does it automatically remove the API after the planned removal date.

## Macro Definition

```cpp
#define ASC_DEPRECATED(version, removal_date, replacement)                                                  \
    [[deprecated("Deprecated since " #version ", Will be removed after " removal_date ", Use " #replacement \
                 " instead.")]]
```

## Parameters

**Table 1** Parameter description

| Parameter | Description |
| --- | --- |
| version | CANN version in which the API began to be deprecated. The macro converts this parameter to a string. Do not enclose it in double quotes when passing it, for example, `9.2.0`. |
| removal_date | Planned removal date of the API. This parameter must use the string form in the `"YYYY/MM/DD"` format, for example, `"2027/09/07"`. |
| replacement | Recommended replacement API or replacement solution. The macro converts this parameter to a string. Do not enclose it in double quotes when passing it. If multiple replacement APIs exist, you can pass a complete replacement solution description. |

The format of the compile warning message is as follows:

```text
Deprecated since <version>, Will be removed after <removal_date>, Use <replacement> instead.
```

## Constraints

- When using this macro, place it before the declaration to be marked as deprecated.
- `version` and `replacement` are converted to strings through the preprocessor `#` operator, so do not add double quotes to these parameters. `removal_date` is directly concatenated into the warning message and must be enclosed in double quotes.
- `removal_date` is used only to generate the warning message and does not control the actual removal time of the API.

## Examples

The following example applies to CANN 9.3.0 and later.

The following code uses this macro to mark the [asc_muls](../../deprecated_interface/asc_muls_deprecated.md) API declaration and recommends [asc_mul_scalar_float2half_rna](../../reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) as the replacement API.

```cpp
#include "c_api/defs/macro.h"

ASC_DEPRECATED(9.2.0, "2027/09/07", asc_mul_scalar_float2half_rna)
__simd_callee__ inline void asc_muls(vector_half& dst, vector_float src, float value, vector_bool mask);
```

When `asc_muls` is called, the compiler generates the following warning message:

```text
Deprecated since 9.2.0, Will be removed after 2027/09/07, Use asc_mul_scalar_float2half_rna instead.
```
