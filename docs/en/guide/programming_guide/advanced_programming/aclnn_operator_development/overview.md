# Overview

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:25:02.391Z pushedAt=2026-12-29T02:20:27.183Z nl=2 -->

This document provides basic information about the scope, reading order, and prerequisites of the Aclnn operator project development documentation set. It is recommended that you first ensure that the environment meets the requirements, then run through the AddCustom sample by following [Quick Start](./aclnn_quick_start.md), and return to the corresponding sections to fill in the details step by step.

## What Is Project Operator Development

### Key Terms

The following core concepts are introduced first:

| Concept | Meaning |
|------|------|
| Custom operator project | A project skeleton directly written by developers, including the prototype definition, Tiling implementation, kernel function implementation, and CMake compilation configuration. |
| Operator prototype | Describes the operator's input, output, attributes, data types, formats, shape inference, and other information. |
| Host side | The preparation logic running on the CPU side, such as shape inference, tiling computation, and workspace size configuration. |
| Kernel function side | The computation logic running on the AI Core, which is the part where the operator actually performs computation. |
| Tiling | Splits computation tasks based on the input shape, data type, and other information, and passes the parameters required by the kernel function to the kernel function side. |
| aclnn single-operator API | A C language API automatically generated based on the operator prototype after the operator project is compiled. Applications can directly call the custom operator through this API. |

### What Is Project-Based Operator Development

Project-based operator development refers to a development method that completes operator implementation, compilation and deployment, and call verification based on a **custom operator project**. It mainly targets CANN-related scenario integration: the single operator call scenario is integrated through the aclnn API, and the scenario of integrating operators into a graph is integrated through the GE graph execution chain. Through project-based development, the operator prototype, Host-side Tiling, kernel function implementation, and compilation and deployment configuration can maximize the reuse of the same deliverable in the two scenarios. Compared with integrating call chains separately, the compilation process of project-based development is managed uniformly by CMake. During deployment, only the .run package needs to be installed or static/dynamic libraries need to be linked. The default compilation output includes the aclnn API. For the scenario of integrating operators into a graph, the GRAPH prototype library configuration must also be supplemented according to the [basic process of compilation and deployment](./compilation_and_deployment/basic_process.md#graph-library).

### Integration Method

For the same operator project, the common integration methods are as follows:

| Integration Method | Description | Applicable Scenario |
|---------|------|---------|
| [Single-Operator API Call](./invocation/single_operator_api_call.md) | Directly call the operator through the generated aclnn API, and execute the operator based on the C language API. | Operator functionality verification, single operator call. |
| [Operator Graph Integration](../operator_graph_development/overview.md) | After supplementing graph integration adaptation code such as Shape derivation, execute the custom operator based on the GE graph execution chain. | Graph mode, IR graph construction, multiple operator combination. |
| [AI Framework Call](../ai_framework_adaptation/overview.md) | After adding framework plugin adaptation on the basis of the project-based operator, call the custom operator through frameworks such as PyTorch/TensorFlow. | Integrate into AI training or inference processes. |

## Recommended Reading Path

For first-time contact, it is recommended to start with [quick start](./aclnn_quick_start.md) and first run through the end-to-end process of the AddCustom operator. After running successfully, then supplement the details step by step according to the following path.

This guide is organized by development process into design and implementation, compilation and deployment, call verification, and reference Documents. For first-time reading, focus only on the `[Basic]` documents, and refer to the `[Extended]` documents when you encounter specific issues.

### Design and Implementation

`[Basic]` (read in order):

- [Operator Function Design](./design_and_implementation/operator_function_design.md): Supported scope, scenario division, and kernel function organization.
- [Operator Prototype Definition](./design_and_implementation/operator_prototype_definition.md): Input/Output attribute definition and shape inference.
- [Host-Side Tiling Implementation](./design_and_implementation/host_tiling_implementation.md): Tiling functions and data structures, and usage constraints.
- [Kernel-Side Operator Implementation](./design_and_implementation/kernel_operator_implementation.md): Kernel function programming and API usage.

`[Advanced]` (refer to when encountering specific issues):

- [Passing Attribute Information Through TilingData](./design_and_implementation/tiling_data_attributes.md): Applicable to scenarios where operator attributes need to be passed to the kernel function side.
- [Multi-Branch Strategy](./design_and_implementation/multi_branch_strategy.md): Applicable to scenarios where the operator needs to split kernel function entries by scenario.
- [GenSimplifiedKey Callback Implementation](./design_and_implementation/gen_simplified_key.md): Applicable to scenarios where a precompiled binary needs to be selected by a custom key.
- [Tiling Implementation for Advanced APIs](./design_and_implementation/tiling_with_advanced_api.md): Applicable to scenarios where complex operators such as Matmul/Conv are developed.
- [Enabling Tiling Sinking](../operator_graph_development/enable_tiling_sink.md): Applicable to scenarios where tiling sink needs to be enabled in the operator graph mode.

### Compilation and Deployment

`[Basic]`:

- [Basic Compilation and Deployment Process](./compilation_and_deployment/basic_process.md): Compilation configuration, operator package packaging, and deployment.

`[Extended]`:

- [Multi-Operator Package Organization](./compilation_and_deployment/multi_operator_package.md): Strategies for splitting multiple operator packages.
- [Operator Dynamic and Static Library Compilation](./compilation_and_deployment/dynamic_static_lib_compilation.md): Applicable to scenarios where operators need to be integrated into applications in library form.
- [Cross Compilation](./compilation_and_deployment/cross_compilation.md): Applicable to scenarios where the development environment and runtime environment have different architectures.
- [Compilation Process Debugging](./compilation_and_deployment/compilation_debug.md): Applicable to scenarios where compilation issues are encountered.
- [Compilation Acceleration](./compilation_and_deployment/compilation_acceleration.md): Applicable to scenarios where build acceleration is required.
- [Simplified Key Binary Configuration JSON](./compilation_and_deployment/simplified_key_json_configuration.md): Applicable to scenarios where multiple binaries are compiled by custom keys.

### Call Verification

`[Basic]`:

- [Single-Operator API Call](./invocation/single_operator_api_call.md): Verify operator functions by calling aclnn APIs.

`[Extended]`:

- [Runtime Loading Mechanism](./invocation/runtime_loading_mechanism.md): Applicable to scenarios where you need to understand the two-phase call model and how code writing affects runtime performance.
- [Runtime Selection Process Based on Simplified Key](./invocation/simplified_key_runtime_flow.md): Applicable to scenarios where you need to understand how the runtime selects a precompiled binary.

### Reference Documents

The following content is for reference and can be retrieved as needed during development:

- [Naming Conversion Rule Reference Table](./appendix/naming_conversion_table.md): Conversion rules for operator type names, file names, and kernel function names.
- [CMake Function Reference](./appendix/cmake_function_reference.md): Detailed description of the parameters and usage of CMake functions.
- [External Sample Links](./appendix/external_sample_links.md): Summary of external samples and API links referenced in the documentation.
