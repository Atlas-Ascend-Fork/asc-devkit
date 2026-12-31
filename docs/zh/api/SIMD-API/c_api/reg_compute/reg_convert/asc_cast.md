---
okftype: reference.api
description: "通过源、目的矢量数据寄存器类型及编译期标签选择转换方式，支持舍入、饱和和位置控制，结果写入目的寄存器，仅在AIV生效。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, rounding_mode, saturation_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "矢量数据寄存器与掩码寄存器定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "需遵循Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入与饱和模式说明"
version: ">=9.3.0-beta.1"
version_changes:
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi16_vb_iccastrn"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi16_vb_iccastrna"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi16_vb_iccastrd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi16_vb_iccastru"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi16_vb_iccastrz"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vi4x2_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vi4x2_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vi4x2_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vi4x2_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi4x2_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi4x2_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi4x2_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi4x2_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi4x2_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi4x2_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi4x2_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi4x2_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrn_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrn_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrn_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrn_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrna_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrna_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrna_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrna_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrd_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrd_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrd_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrd_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastru_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastru_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastru_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastru_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrz_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrz_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrz_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e1m2x2_vbf16_vb_iccastrz_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrn_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrn_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrn_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrn_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrna_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrna_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrna_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrna_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrd_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrd_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrd_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrd_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastru_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastru_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastru_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastru_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrz_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrz_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrz_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf4e2m1x2_vbf16_vb_iccastrz_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrn_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrna_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrd_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastru_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi4x2_vf16_vb_iccastrz_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf16_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf16_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e4m3_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e4m3_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e4m3_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e4m3_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e1m2x2_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e1m2x2_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e1m2x2_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e1m2x2_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e2m1x2_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e2m1x2_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e2m1x2_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf4e2m1x2_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vbf16_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vbf16_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e5m2_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e5m2_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e5m2_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vf8e5m2_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vhf8_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vhf8_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vhf8_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vhf8_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi16_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi16_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vhf8_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vhf8_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi8_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vi8_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vu8_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vu8_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi8_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi8_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi16_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi16_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi8_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi8_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi8_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi8_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vi32_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vi32_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vu8_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vu8_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vi16_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vi16_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vu16_vb_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vu16_vb_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vu8_vb_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vu8_vb_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vu8_vb_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu32_vu8_vb_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf32_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf16_vb_iccastrn"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf16_vb_iccastrna"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf16_vb_iccastrd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf16_vb_iccastru"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvbf16_vf16_vb_iccastrz"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi32_vb_iccastrn"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi32_vb_iccastrna"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi32_vb_iccastrd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi32_vb_iccastru"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi32_vb_iccastrz"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrn_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrn_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrna_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrna_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrd_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrd_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastru_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastru_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrz_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf32_vi64_vb_iccastrz_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e4m3_vf32_vb_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf8e5m2_vf32_vb_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrn_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrn_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrna_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrna_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrd_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrd_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastru_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastru_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrz_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vbf16_vb_iccastrz_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastro_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastro_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastro_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvf16_vf32_vb_iccastro_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrna_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf32_vb_iccastrh_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrh_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrh_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrh_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvhf8_vf16_vb_iccastrh_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf32_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrn_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrn_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrna_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrna_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrd_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrd_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastru_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastru_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrz_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vf16_vb_iccastrz_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vbf16_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrn_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrn_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrna_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrna_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrd_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrd_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastru_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastru_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrz_iccastnosat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf32_vb_iccastrz_iccastsat"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrn_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrn_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrna_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrna_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrd_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrd_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastru_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastru_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrz_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vf16_vb_iccastrz_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi64_vf32_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi8_vf16_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrn_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrn_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrn_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrn_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrna_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrna_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrna_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrna_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrd_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrd_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrd_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrd_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastru_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastru_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastru_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastru_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrz_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrz_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrz_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vf16_vb_iccastrz_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi32_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi32_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi32_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vi32_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vu32_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vu32_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vu32_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi16_vu32_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi64_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi64_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi64_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvi32_vi64_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vi32_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vi32_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vi32_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vi32_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vu32_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vu32_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vu32_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu16_vu32_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi16_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi16_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi16_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi16_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vi32_vb_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu16_vb_iccastnosat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu16_vb_iccastnosat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu16_vb_iccastsat_icposeven"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu16_vb_iccastsat_icposodd"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastnosat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastnosat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastnosat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastnosat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastsat_icposqfirst"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastsat_icposqsecond"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastsat_icposqthird"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"
  - since: "9.3.0-beta.1"
    kind: overload_added
    scope: "overload:asc_cast__Rvu8_vu32_vb_iccastsat_icposqfourth"
    scope_basis: resolved
    note: "随asc_cast接口在3510架构首次提供。"

---
# asc_cast

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_cast_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

将源矢量数据寄存器`src`中的元素转换为目的矢量数据寄存器`dst`对应的数据类型，并将转换结果写入`dst`。根据转换类型，使用编译期标签指定舍入模式、饱和模式和源数据读取位置或结果写入位置。各转换类型需要传入的标签及其取值参见[数据类型](#数据类型)。
<!-- npu="960" id9 -->
Ascend 960DT系列产品支持合并模式（MODE_MERGING），该模式下对于不写入的位置保留`dst`的原值。
<!-- end id9 -->

本接口为Reg矢量计算接口，仅在矢量计算核（AIV）上生效。矢量数据寄存器和掩码寄存器的说明参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 函数原型

<!-- npu="960" id10 -->
**Ascend 960DT系列产品**

```c
// 仅指定舍入模式。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode)

// 指定舍入模式和饱和模式。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode)

// 仅指定源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<<position_type>, <position_value>> position)

// 指定舍入模式和源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast<merge_mode>(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)

// 指定舍入模式、饱和模式和源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast<merge_mode>(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)

// 仅指定饱和模式和源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast<merge_mode>(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)
```

<!-- end id10 -->

<!-- npu="950" id11 -->
**Ascend 950PR&950DT系列产品**

```c
// 仅指定舍入模式。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode)

// 指定舍入模式和饱和模式。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode)

// 仅指定源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<<position_type>, <position_value>> position)

// 指定舍入模式和源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)

// 指定舍入模式、饱和模式和源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)

// 仅指定饱和模式和源数据读取位置或目的数据写入位置。
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)
```
<!-- end id11 -->

**占位符说明如下：**

- `<src_type>`和`<dst_type>`表示头文件中已声明的源、目的矢量数据寄存器类型组合，完整组合参见[数据类型](#数据类型)。
- `<round_value>`表示`asc_cast_round_mode`的枚举值，例如`asc_cast_round_mode::RN`。各类型组合支持的枚举成员参见[数据类型](#数据类型)。
- `<saturation_value>`表示`asc_cast_saturation_mode`的枚举值，例如`asc_cast_saturation_mode::SAT`。各类型组合支持的枚举成员参见[数据类型](#数据类型)。
- `<position_type>`为`asc_position_mode`或`asc_position_quarter_mode`，`<position_value>`为对应枚举类型的枚举值，例如`asc_position_mode::EVEN`或`asc_position_quarter_mode::DISPERSE_FIRST_QUARTER`。
- `position`的位置形参名称由源、目的元素位宽决定（位宽相同的重载无位置形参）：
    - 源位宽小于目的位宽：使用`src_pos`选择源数据读取位置，例如`half`转`float`（16位转32位）。
    - 源位宽大于目的位宽：使用`dst_pos`选择结果写入位置，例如`float`转`half`（32位转16位）。
    - 具体类型组合和位置类型参见[数据类型](#数据类型)。

- 原型中的占位符表示一组重载。例如，将`<round_value>`替换为`asc_cast_round_mode::RN`后，该形参的类型为`std::integral_constant<asc_cast_round_mode, asc_cast_round_mode::RN>`，调用时传入对应标签常量`ASC_CAST_RN`：`asc_cast(dst, src, mask, ASC_CAST_RN)`。其他模式的标签常量参见[参数说明](#参数说明)。
<!-- npu="960" id12 -->
- `<merge_mode>`为空表示非合并模式，取值为`_merge`表示合并模式（MODE_MERGING）。
<!-- end id12 -->

### 函数原型典型示例

```c
// int16_t转换为half，指定舍入模式。
__simd_callee__ inline void asc_cast(vector_half& dst,
                                     vector_int16_t src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, asc_cast_round_mode::RN> round_mode)

// float转换为half，指定舍入、饱和和目的数据位置。
__simd_callee__ inline void asc_cast(vector_half& dst,
                                     vector_float src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, asc_cast_round_mode::RN> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, asc_cast_saturation_mode::SAT> saturation_mode,
                                     std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)
```

## 参数说明

<!-- npu="960" id13 -->
**表** 参数说明（Ascend 960DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输入/输出 | 目的操作数，矢量数据寄存器，用于保存转换结果。非合并模式下为输出；合并模式（MODE_MERGING）下为输入和输出，调用前须初始化。 |
| src | 输入 | 源操作数，矢量数据寄存器。支持的类型组合参见[数据类型](#数据类型)。 |
| mask | 输入 | 掩码寄存器，对应位为1时参与转换，为0时不参与转换。掩码应与所选转换的数据布局匹配。 |
| round_mode | 输入 | 舍入模式编译期标签，可用常量见[舍入模式常量](#舍入模式)。仅在对应重载声明该参数时传入。 |
| saturation_mode | 输入 | 饱和模式编译期标签，可用常量见[饱和模式常量](#饱和模式)。仅在对应重载声明该参数时传入。 |
| src_pos | 输入 | 源数据读取位置编译期标签，位宽增大时选择读取的源元素位置，位置说明见[位置模式常量](#位置模式)。 |
| dst_pos | 输入 | 结果写入位置编译期标签，选择转换结果在目的寄存器中的写入位置，位置说明见[位置模式常量](#位置模式)。 |
<!-- end id13 -->

<!-- npu="950" id14 -->
**表** 参数说明（Ascend 950PR&950DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数，矢量数据寄存器，用于保存转换结果。 |
| src | 输入 | 源操作数，矢量数据寄存器。支持的类型组合参见[数据类型](#数据类型)。 |
| mask | 输入 | 掩码寄存器，对应位为1时参与转换，为0时不参与转换，对应输出元素置0。掩码应与所选转换的数据布局匹配。 |
| round_mode | 输入 | 舍入模式编译期标签，可用常量见[舍入模式常量](#舍入模式)。仅在对应重载声明该参数时传入。 |
| saturation_mode | 输入 | 饱和模式编译期标签，可用常量见[饱和模式常量](#饱和模式)。仅在对应重载声明该参数时传入。 |
| src_pos | 输入 | 源数据读取位置编译期标签，位宽增大时选择读取的源元素位置，位置说明见[位置模式常量](#位置模式)。 |
| dst_pos | 输入 | 结果写入位置编译期标签，选择转换结果在目的寄存器中的写入位置，位置说明见[位置模式常量](#位置模式)。 |
<!-- end id14 -->

### 舍入模式

舍入模式由`asc_cast_round_mode`定义，调用时传入对应的`ASC_CAST_`常量。常量是`std::integral_constant`类型的编译期标签，不能直接使用枚举值或运行时变量替代。类型定义位于`"c_api/defs/enum.h"`。

**表** 舍入模式常量

| 编译期常量 | 枚举值 | 说明 |
| --- | --- | --- |
| `ASC_CAST_RN` | `asc_cast_round_mode::RN` | 舍入到最近的可表示值，中间值取偶数，对应RINT。 |
| `ASC_CAST_RNA` | `asc_cast_round_mode::RNA` | 舍入到最近的可表示值，中间值向远离零的方向舍入，对应ROUND。 |
| `ASC_CAST_RD` | `asc_cast_round_mode::RD` | 向负无穷方向舍入，对应FLOOR。 |
| `ASC_CAST_RU` | `asc_cast_round_mode::RU` | 向正无穷方向舍入，对应CEIL。 |
| `ASC_CAST_RZ` | `asc_cast_round_mode::RZ` | 向零方向舍入，对应TRUNC。 |
| `ASC_CAST_RO` | `asc_cast_round_mode::RO` | 最近邻奇数舍入，对应ODD。 |
| `ASC_CAST_RH` | `asc_cast_round_mode::RH` | 混合舍入，对应HYBRID，用于输出为`hifloat8_t`的转换。 |

### 饱和模式

**表** 饱和模式常量

| 编译期常量 | 枚举值 | 说明 |
| --- | --- | --- |
| `ASC_CAST_NO_SAT` | `asc_cast_saturation_mode::NO_SAT` | 非饱和模式。 |
| `ASC_CAST_SAT` | `asc_cast_saturation_mode::SAT` | 饱和模式。 |

饱和模式由`asc_cast_saturation_mode`定义，常量是`std::integral_constant`类型的编译期标签。带`saturation_mode`参数的重载通过标签选择单指令的饱和模式。溢出、无穷和非数值的处理说明参见[舍入模式与饱和模式](rounding_mode.md)。

### 位置模式

**表** 位置模式常量

| 位置类型 | 编译期常量 | 说明 |
| --- | --- | --- |
| `asc_position_mode` | `ASC_POSITION_EVEN`、`ASC_POSITION_ODD` | 二选一，分别选择偶数索引或奇数索引位置。 |
| `asc_position_quarter_mode` | `ASC_DISPERSE_FIRST_QUARTER`、`ASC_DISPERSE_SECOND_QUARTER`、`ASC_DISPERSE_THIRD_QUARTER`、`ASC_DISPERSE_FOURTH_QUARTER` | 四选一，分别选择索引模4余0、1、2、3的位置。 |

对`src_pos`，从指定位置读取元素并转换；对`dst_pos`，将结果写入指定位置。
<!-- npu="960" id15 -->
针对Ascend 960DT系列产品，合并模式下其余位置保留原值，非合并模式下其余位置清零。
<!-- end id15 -->

<!-- npu="950" id16 -->
针对Ascend 950PR&950DT系列产品，其余位置清零。
<!-- end id16 -->
对于打包类型，位置模式按打包存储单元的索引选择位置。`int4x2_t`源数据中同一存储单元内的两个4位整数共同对应一个掩码位；转换为`int4x2_t`时，每个源元素对应一个掩码位，相邻的两个转换结果打包到同一存储单元。具体布局参见[asc_int4x22half](asc_int4x22half.md)、[asc_half2int4x2](asc_half2int4x2.md)、[asc_bfloat162e2m1x2](asc_bfloat162e2m1x2.md)和[asc_e2m1x22bfloat16](asc_e2m1x22bfloat16.md)。

## 数据类型

以下列出本接口支持的类型组合及控制参数。源、目的类型均为矢量数据寄存器类型。表中舍入模式和饱和模式列使用枚举成员简称，调用时须使用上表中对应的编译期常量。

每行按`dst`、`src`、`mask`、`round_mode`、`saturation_mode`、位置标签的顺序传入参数；标为“不传入”的参数必须省略。每行内列出的标签取值可以组合，不支持跨行组合。未提供舍入或饱和标签的转换使用对应指令的固定行为。

<!-- npu="960" id17 -->
**表** 类型与标签组合（Ascend 960DT系列产品）

| src类型 | dst类型 | round_mode | saturation_mode | 位置标签 | merge_mode |
| --- | --- | --- | --- | --- | --- |
| `vector_int4x2_t` | `vector_int16_t` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_int4x2_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_int4x2_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_int8_t` | `vector_int16_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_int8_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_int8_t` | `vector_int32_t` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_uint8_t` | `vector_uint16_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_uint8_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_uint8_t` | `vector_uint32_t` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_fp4x2_e2m1_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_fp4x2_e1m2_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_hifloat8_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_hifloat8_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_fp8_e5m2_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_fp8_e4m3fn_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：四选一 | 不支持 |
| `vector_fp8_e6m2_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_fp8_e8m0_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_int16_t` | `vector_int4x2_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 支持 |
| `vector_int16_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_int16_t` | `vector_half` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | 不传入 | 不支持 |
| `vector_int16_t` | `vector_int32_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_int16_t` | `vector_uint32_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_int16_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_uint16_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_uint16_t` | `vector_uint32_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_half` | `vector_int4x2_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 支持 |
| `vector_half` | `vector_int8_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_half` | `vector_uint8_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_half` | `vector_hifloat8_t` | `RNA`、`RH` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_half` | `vector_fp8_e5m2_t` | `RN` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_half` | `vector_fp8_e4m3fn_t` | `RN` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_half` | `vector_int16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | 不传入 | 不支持 |
| `vector_half` | `vector_bfloat16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | 不传入 | 不支持 |
| `vector_half` | `vector_int32_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_half` | `vector_float` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_bfloat16_t` | `vector_fp4x2_e2m1_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `dst_pos`：四选一 | 支持 |
| `vector_bfloat16_t` | `vector_fp4x2_e1m2_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `dst_pos`：四选一 | 支持 |
| `vector_bfloat16_t` | `vector_fp8_e5m2_t` | `RN` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_bfloat16_t` | `vector_fp8_e4m3fn_t` | `RN` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_bfloat16_t` | `vector_fp8_e6m2_t` | `RN` | 不传入 | `dst_pos`：二选一 | 不支持 |
| `vector_bfloat16_t` | `vector_fp8_e8m0_t` | `RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_bfloat16_t` | `vector_half` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | 不传入 | 不支持 |
| `vector_bfloat16_t` | `vector_int32_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `src_pos`：二选一 | 不支持 |
| `vector_bfloat16_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_int32_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 不支持 |
| `vector_int32_t` | `vector_int16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_int32_t` | `vector_uint16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_int32_t` | `vector_float` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | 不传入 | 不支持 |
| `vector_int32_t` | `vector_int64_t` | 不传入 | 不传入 | `src_pos`：二选一 | 不支持 |
| `vector_uint32_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 不支持 |
| `vector_uint32_t` | `vector_int16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_uint32_t` | `vector_uint16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_float` | `vector_hifloat8_t` | `RNA`、`RH` | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 支持 |
| `vector_float` | `vector_fp8_e5m2_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 支持 |
| `vector_float` | `vector_fp8_e4m3fn_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 | 支持 |
| `vector_float` | `vector_int16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_float` | `vector_half` | `RN`、`RNA`、`RD`、`RU`、`RZ`、`RO` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_float` | `vector_bfloat16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 支持 |
| `vector_float` | `vector_int32_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | 不传入 | 不支持 |
| `vector_float` | `vector_int64_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `src_pos`：二选一 | 不支持 |
| `vector_int64_t` | `vector_int32_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 | 不支持 |
| `vector_int64_t` | `vector_float` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `dst_pos`：二选一 | 不支持 |
<!-- end id17 -->

<!-- npu="950" id18 -->
**表** 类型与标签组合（Ascend 950PR&950DT系列产品）

| src类型 | dst类型 | round_mode | saturation_mode | 位置标签 |
| --- | --- | --- | --- | --- |
| `vector_int4x2_t` | `vector_int16_t` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_int4x2_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_int4x2_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_int8_t` | `vector_int16_t` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_int8_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_int8_t` | `vector_int32_t` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_uint8_t` | `vector_uint16_t` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_uint8_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_uint8_t` | `vector_uint32_t` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_fp4x2_e2m1_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_fp4x2_e1m2_t` | `vector_bfloat16_t` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_hifloat8_t` | `vector_half` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_hifloat8_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_fp8_e5m2_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_fp8_e4m3fn_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：四选一 |
| `vector_int16_t` | `vector_int4x2_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_int16_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_int16_t` | `vector_half` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | 不传入 |
| `vector_int16_t` | `vector_int32_t` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_int16_t` | `vector_uint32_t` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_int16_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_uint16_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_uint16_t` | `vector_uint32_t` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_half` | `vector_int4x2_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_half` | `vector_int8_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_half` | `vector_uint8_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_half` | `vector_hifloat8_t` | `RNA`、`RH` | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_half` | `vector_int16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | 不传入 |
| `vector_half` | `vector_bfloat16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | 不传入 |
| `vector_half` | `vector_int32_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `src_pos`：二选一 |
| `vector_half` | `vector_float` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_bfloat16_t` | `vector_fp4x2_e2m1_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `dst_pos`：四选一 |
| `vector_bfloat16_t` | `vector_fp4x2_e1m2_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `dst_pos`：四选一 |
| `vector_bfloat16_t` | `vector_half` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | 不传入 |
| `vector_bfloat16_t` | `vector_int32_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `src_pos`：二选一 |
| `vector_bfloat16_t` | `vector_float` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_int32_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_int32_t` | `vector_int16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_int32_t` | `vector_uint16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_int32_t` | `vector_float` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | 不传入 |
| `vector_int32_t` | `vector_int64_t` | 不传入 | 不传入 | `src_pos`：二选一 |
| `vector_uint32_t` | `vector_uint8_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_uint32_t` | `vector_int16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_uint32_t` | `vector_uint16_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_float` | `vector_hifloat8_t` | `RNA`、`RH` | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_float` | `vector_fp8_e5m2_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_float` | `vector_fp8_e4m3fn_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：四选一 |
| `vector_float` | `vector_int16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_float` | `vector_half` | `RN`、`RNA`、`RD`、`RU`、`RZ`、`RO` | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_float` | `vector_bfloat16_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_float` | `vector_int32_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | 不传入 |
| `vector_float` | `vector_int64_t` | `RN`、`RNA`、`RD`、`RU`、`RZ` | `NO_SAT`、`SAT` | `src_pos`：二选一 |
| `vector_int64_t` | `vector_int32_t` | 不传入 | `NO_SAT`、`SAT` | `dst_pos`：二选一 |
| `vector_int64_t` | `vector_float` | `RN`、`RNA`、`RD`、`RU`、`RZ` | 不传入 | `dst_pos`：二选一 |
<!-- end id18 -->

## 返回值说明

无

## 约束说明

- Reg矢量计算C API通用约束参见[通用约束](../overview.md#通用约束)。
- `src`与`dst`的数据类型、标签参数数量、参数顺序和取值必须与相应重载匹配，不提供默认标签参数。
- `round_mode`、`saturation_mode`、`src_pos`和`dst_pos`均为编译期标签，不能使用运行时变量替代。
<!-- npu="960" id19 -->
- 针对Ascend 960DT系列产品，`mask`对应位为0时，非合并模式下，转换对应的输出元素置0；合并模式（MODE_MERGING）下，转换对应的输出元素保留`dst`原值。
- 针对Ascend 960DT系列产品，选择目的写入位置时，非合并模式下，未选中的位置置0；合并模式（MODE_MERGING）下，未选中位置保留`dst`原值。不能用多次调用累加保留不同位置的结果。
- 针对Ascend 960DT系列产品，合并模式（MODE_MERGING）时，未写入的位置保留`dst`原值，调用前须初始化`dst`。
<!-- end id19 -->

<!-- npu="950" id20 -->
- Ascend 950PR&950DT系列产品，`mask`对应位为0时，转换对应的输出元素置0；选择目的写入位置时，未选中的位置也置0，不能用多次调用累加保留不同位置的结果。
<!-- end id20 -->

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id21 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id21 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"
namespace {
constexpr uint8_t MUTEX_ID = 0;

template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i)
        std::cout << ' ' << +values[i];
    if (values.size() > count)
        std::cout << " ...";
    std::cout << std::endl;
}

template <typename T>
bool compare_data(const std::vector<T>& actual, const std::vector<T>& expected, double tolerance = 0.0)
{
    if (actual.size() != expected.size())
        return false;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] == expected[i])
            continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance))
            return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 133 * sizeof(uint8_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(uint16_t);
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(uint16_t);
__simd_vf__ inline void convert(
    __ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint16_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    const auto full_mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b16(one_repeat_size);
        vector_half dst;
        vector_int16_t src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ half*>(output), address);
        asc_loadalign(src, reinterpret_cast<__ubuf__ int16_t*>(input), address);
        asc_cast(dst, src, full_mask, ASC_CAST_RN);
        asc_storealign(reinterpret_cast<__ubuf__ half*>(output), dst, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        vector_half dst;
        vector_int16_t src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ half*>(output + offset * sizeof(uint16_t)));
        asc_loadalign(src, reinterpret_cast<__ubuf__ int16_t*>(input + offset * sizeof(uint16_t)));
        asc_cast(dst, src, mask, ASC_CAST_RN);
        asc_storealign(reinterpret_cast<__ubuf__ half*>(output + offset * sizeof(uint16_t)), dst, mask);
    }
}
__global__ __vector__ void asc_cast_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(uint16_t));
    const uint32_t mask_lanes_b16 = asc_get_vf_len() / sizeof(uint16_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b16;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(
        output_local, input_local, one_repeat_size, full_repeats, has_tail, tail_mask_count, tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    constexpr uint8_t input_pattern[] = {0x01, 0x00};
    constexpr uint8_t golden_pattern[] = {0x00, 0x3c};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0xff);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    constexpr size_t ZERO_INPUT_BYTES = 256;
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = i < ZERO_INPUT_BYTES ? 0 : input_pattern[i % sizeof(input_pattern)];
        golden[i] = i < ZERO_INPUT_BYTES ? 0 : ((i < BUFFER_BYTES) ? golden_pattern[i % sizeof(golden_pattern)] : input[i]);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        input_device, input.size() * sizeof(uint8_t), input.data(), input.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_cast_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    std::cout << "Conversion: vector_int16_t -> vector_half" << std::endl;
    print_data("Input 1.0 (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden 1.0 (raw bytes)", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_cast passed." : "[Failed] asc_cast failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
