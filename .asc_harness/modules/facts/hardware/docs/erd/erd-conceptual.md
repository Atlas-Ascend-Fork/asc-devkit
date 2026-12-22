# 昇腾 NPU 硬件模型 · 概念数据模型

<!-- 本文件由 scripts/render_erd_conceptual.py 根据 schema.sql 自动生成，请勿手工编辑 -->

共 **23** 个核心实体、**38** 条概念关系（其中 8 条由关联表折叠而成）。

> 读图说明：实线（`--`）表示直接主外键关系，虚线（`..`）表示由关联表折叠而成的多对多/映射关系；完整 36 张物理表与字段见 [物理实体关系图](erd-physical.md)。

```mermaid
erDiagram
    npu_arch {
        string entity "NPU 架构（规格）"
        string example "1001、2201、3510"
    }
    product_series {
        string entity "产品系列（规格）"
        string example "atlas-a2、atlas-a3"
    }
    product {
        string entity "芯片型号（规格）"
        string example "Ascend910B1 / Ascend310P1"
    }
    sku {
        string entity "规格型号（规格）"
        string example "Ascend950PR_957b"
    }
    binning {
        string entity "规格分档（规格）"
        string example "950pr-cube28 / 950pr-cube32"
    }
    sku_code_rule {
        string entity "编号规则（规格）"
        string example "950pr-suffix"
    }
    component {
        string entity "组件（组件）"
        string example "AIC、AIV、UB、L0C"
    }
    unit_dimension {
        string entity "量纲（量纲）"
        string example "data_size、time"
    }
    unit {
        string entity "单位（量纲）"
        string example "GB、KB、B/cycle"
    }
    metric {
        string entity "指标（量纲）"
        string example "capacity、alignment"
    }
    condition {
        string entity "条件（特性）"
        string example "per_aic、per_aiv"
    }
    data_type {
        string entity "数据类型（量纲）"
        string example "int8_t、bfloat16_t"
    }
    pipeline {
        string entity "流水线（组件）"
        string example "PIPE_MTE1、MTE3"
    }
    spec_value {
        string entity "规格值（规格）"
        string example "3510-ub-capacity=256KB"
    }
    instruction_queue {
        string entity "指令队列（组件）"
        string example "AIC·MTE1 深度=8"
    }
    dtype_support {
        string entity "类型支持（特性）"
        string example "CUBE 的 fp16 算力"
    }
    data_path {
        string entity "数据通路（组件）"
        string example "3510-L1-TO-UB / 3510-UB-TO-L1"
    }
    hardware_constraint {
        string entity "硬件约束（特性）"
        string example "3510-align-ub"
    }
    constraint_category {
        string entity "约束分类（特性）"
        string example "内存访问、算子使用"
    }
    feature {
        string entity "特性（特性）"
        string example "simt_programming"
    }
    arch_change {
        string entity "架构迁移指引（特性）"
        string example "2201→3510"
    }
    doc_conflict {
        string entity "文档分歧（证据）"
        string example "UB 容量口径分歧"
    }
    source_document {
        string entity "来源文档（证据）"
        string example "devkit-arch-3510"
    }
    npu_arch ||--o{ product_series : "包含系列"
    product_series ||--o{ product : "包含型号"
    product ||--o{ sku : "包含规格型号"
    product_series ||--o{ binning : "派生分档"
    product_series ||--o{ sku_code_rule : "编号规则"
    sku_code_rule ||..o{ binning : "位段对应档位（折叠关联）"
    sku }o..o{ binning : "分档归属（折叠关联）"
    npu_arch ||--o{ component : "包含组件"
    component ||--o{ component : "父子组成"
    component }o..o{ component : "组件间关系（折叠关联）"
    unit_dimension ||--o{ unit : "包含单位"
    unit_dimension ||--o{ metric : "度量量纲"
    unit ||--o{ condition : "区间单位"
    data_type ||--o{ condition : "涉及类型"
    component ||--o{ spec_value : "对象：组件"
    product ||--o{ spec_value : "对象：型号"
    sku ||--o{ spec_value : "对象：SKU"
    binning ||--o{ spec_value : "对象：分档"
    metric ||--o{ spec_value : "度量指标"
    unit ||--o{ spec_value : "数值单位"
    spec_value }o..o{ condition : "生效条件（折叠关联）"
    component ||--o{ instruction_queue : "所在核 / 执行单元"
    pipeline ||--o{ instruction_queue : "发射流水"
    component ||--o{ dtype_support : "支持单元"
    data_type ||--o{ dtype_support : "类型支持"
    component ||--o{ data_path : "源 / 经由 / 目的"
    pipeline ||--o{ data_path : "搬运流水"
    data_path }o..o{ condition : "生效条件（折叠关联）"
    constraint_category ||--o{ hardware_constraint : "约束分类"
    hardware_constraint }o..o{ component : "涉及组件（折叠关联）"
    hardware_constraint }o..o{ condition : "生效条件（折叠关联）"
    feature ||--o{ hardware_constraint : "关联特性"
    data_path ||--o{ hardware_constraint : "关联通路"
    spec_value ||--o{ hardware_constraint : "关联规格"
    npu_arch }o..o{ feature : "特性支持（折叠关联）"
    npu_arch ||--o{ arch_change : "变更前 / 后"
    source_document ||--o{ doc_conflict : "来源甲 / 乙"
    spec_value ||--o{ doc_conflict : "保留取值"
```

## 实体分类一览

| 分类 | 编码 | 实体（表名与数据示例） |
| --- | --- | --- |
| 规格 | `spec` | `npu_arch` NPU 架构（1001、2201、3510）；`product_series` 产品系列（atlas-a2、atlas-a3）；`product` 芯片型号（Ascend910B1 / Ascend310P1）；`sku` 规格型号（Ascend950PR_957b）；`binning` 规格分档（950pr-cube28 / 950pr-cube32）；`sku_code_rule` 编号规则（950pr-suffix）；`spec_value` 规格值（3510-ub-capacity=256KB） |
| 组件 | `comp` | `component` 组件（AIC、AIV、UB、L0C）；`pipeline` 流水线（PIPE_MTE1、MTE3）；`instruction_queue` 指令队列（AIC·MTE1 深度=8）；`data_path` 数据通路（3510-L1-TO-UB / 3510-UB-TO-L1） |
| 特性 | `feat` | `condition` 条件（per_aic、per_aiv）；`dtype_support` 类型支持（CUBE 的 fp16 算力）；`hardware_constraint` 硬件约束（3510-align-ub）；`constraint_category` 约束分类（内存访问、算子使用）；`feature` 特性（simt_programming）；`arch_change` 架构迁移指引（2201→3510） |
| 量纲 | `unit` | `unit_dimension` 量纲（data_size、time）；`unit` 单位（GB、KB、B/cycle）；`metric` 指标（capacity、alignment）；`data_type` 数据类型（int8_t、bfloat16_t） |
| 证据 | `evid` | `doc_conflict` 文档分歧（UB 容量口径分歧）；`source_document` 来源文档（devkit-arch-3510） |

## 折叠与省略说明

- **已折叠的关联表（10 张）**：`sku_binning`（`sku` ↔ `binning`）、`sku_code_rule_segment`（`sku_code_rule` ↔ `binning`）、`spec_condition`（`spec_value` ↔ `condition`）、`data_path_condition`（`data_path` ↔ `condition`）、`constraint_component`（`hardware_constraint` ↔ `component`）、`constraint_condition`（`hardware_constraint` ↔ `condition`）、`arch_feature`（`npu_arch` ↔ `feature`）、`component_relation`（`component` ↔ `component`）、`constraint_api`（接口列表，未画连线）、`arch_change_api`（接口列表，未画连线）。
- **并入实体属性的表**：`component_type`。
- **构建期元数据表**：`schema_meta`、`data_dictionary`。
