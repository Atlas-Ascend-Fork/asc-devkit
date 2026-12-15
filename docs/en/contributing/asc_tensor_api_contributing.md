# Tensor API Contribution Guide

## Overview

Tensor API is a set of foundational programming interfaces for Ascend C operator development. It uses Tensor and Layout to uniformly describe the storage location, data type, size, and arrangement of data, and performs data transfer, matrix computation, and vector computation based on this information, reducing the effort required to manually organize hardware instruction parameters and data arrangement.

**Core Features of Tensor API:**

- **Tensor and Layout abstraction**: A Tensor consists of a Pointer and a Layout. The Pointer describes the storage location and access method of data, and the Layout describes the shape and arrangement of data.
- **Layered composition**: Tensor, Arch, Atom, and Algorithm are organized in layers. Operation, Trait, and Params are combined to express data transfer or matrix computation, with `copy` and `mmad` as unified call entries.

This document describes how to add or modify Tensor API interfaces, including interface design, code implementation, test verification, documentation, and checks before merging.

## Development Process

The Tensor API development process includes the following steps:

1. **Requirement analysis**: Define the interface functionality, applicable cores, supported architectures, data types, and source of the underlying capability.
2. **Interface design**: Define the interface prototype, naming, parameters, enumerations, template constraints, and error handling.
3. **Implementation development**: Declare the interface in a public header file, implement it in an internal implementation header file, and connect it to the unified entry header file.
4. **Test and verification**: Add Header Checker, UT, necessary runtime verification, and documentation example verification.
5. **Documentation**: Add interface documentation and update module indexes, interface lists, and the master directory.
6. **Pre-submission check**: Ensure that code, tests, and documentation are consistent, then submit according to the repository contribution process.

---

## Interface Layering

The Tensor API code is layered as follows:

| Layer | Purpose | Main location |
| --- | --- | --- |
| Data structure layer | A Tensor consists of a Pointer and a Layout. The Pointer describes the storage location and access method of data, and the Layout describes the shape and arrangement of data. | `include/tensor_api/tensor` |
| Arch layer | Provides Operation, Trait, and Params related to data transfer, as well as architecture interfaces such as matrix computation, synchronization control, cache control, atomic operations, and scalar computation. | `include/tensor_api/arch` |
| Atom layer | Combines Operation, Trait, and optional Params into an atomic object. | `include/tensor_api/atom` |
| Algorithm layer | Provides unified call entries such as `copy`, `make_copy`, `mmad`, and `make_mmad`. | `include/tensor_api/algorithm` |
| Utility layer | Provides auxiliary capabilities such as system variables, type determination, debug checks, and printing. | `include/tensor_api/utils` |
| Experimental capability layer | Provides capabilities still under evolution, such as vector computation. | `include/tensor_api/experimental` |

When adding an interface, first determine its layer:

- If the interface operates on Tensor or Layout objects, place it in the data structure layer or the Algorithm layer.
- If the interface directly expresses an architecture capability or hardware path, place it in the Arch layer.
- If the interface only combines Operation, Trait, and Params, reuse the Atom layer instead of adding a duplicate entry.
- If the interface is for debugging, type determination, or system variable query, place it in the utils layer.
- Only place an interface in the experimental directory when the capability is still evolving or the interface is not yet stable.

For general requirements on directory structure, file naming, and the include/impl mirror relationship, see [directory-structure.md](./directory-structure.md).

---

## Directory Planning

### Directory Structure

```text
asc-devkit/
├── include/
│   └── tensor_api/
│       ├── tensor/                     # Public interfaces of Tensor, Pointer, and Layout
│       ├── arch/                       # Architecture interfaces such as data transfer, matrix computation, and synchronization control
│       │   ├── atomic/
│       │   ├── cache_control/
│       │   ├── cube/
│       │   ├── scalar_compute/
│       │   ├── sync/
│       │   └── vector/                # Interfaces related to vector data transfer
│       ├── atom/                       # Atom and Trait composition objects
│       ├── algorithm/                  # Unified entries of copy, make_copy, mmad, and make_mmad
│       ├── experimental/               # Reg vector computation interfaces
│       ├── utils/                      # Utility interfaces
│       └── tensor.h                    # Tensor API unified entry, excluding Reg vector computation interfaces
│
├── impl/
│   └── tensor_api/
│       ├── tensor/                     # Data structure implementation
│       ├── arch/                       # Arch interface implementation
│       ├── atom/                       # Atom implementation
│       ├── algorithm/                  # Algorithm implementation
│       ├── experimental/               # Experimental interface implementation
│       └── utils/                      # Utility interface implementation
│
├── tests/
│   └── api/
│       └── tensor_api/
│           ├── ascendc_tensor_api_header_checker/  # Header inclusion and single-header checks
│           ├── basic_struct/                       # Data structure UT
│           ├── npu_arch_3510/aic/                  # AIC interface UT
│           ├── npu_arch_3510/aiv/                  # AIV interface UT
│           ├── runtime_validation/                 # Runtime semantics verification
│           └── print/                              # Debug print test
│
└── docs/
    └── en/
        └── api/
            └── SIMD-API/
                └── tensor_api/                     # Tensor API documentation
```

### File Naming Conventions

| File type | Naming convention | Example |
| --- | --- | --- |
| Public interface header file | Lowercase letters and underscores, named after the module. | `cache_control.h` |
| Internal implementation header file | Corresponds to the public header file and ends with `_impl.h`. | `cache_control_impl.h` |
| Test file | Starts with `test_tensor_api_` and ends with `.cpp`. | `test_tensor_api_new_interfaces.cpp` |
| Interface documentation | Same name as the public interface, using lowercase letters and underscores. | `set_scalar_cache_mode.md` |
| Module index | Same name as the module directory. | `cache_control.md` |

Public interfaces are uniformly placed under `include/tensor_api`, and internal implementations are uniformly placed under `impl/tensor_api`. Users should only include public header files or `tensor_api/tensor.h` and should not directly include internal header files under `impl/tensor_api`.

---

## Interface Design

### Naming Conventions

```cpp
// Function name: lowercase letters and underscores
__aicore__ inline int64_t popc(uint64_t value);

// Type name: lowercase letters and underscores, consistent with the existing Tensor API type style
enum class load_l2_cache_mode : uint8_t {
    normal_first_victim,
    normal_last_victim
};

// Parameter name: lowercase letters and underscores
__aicore__ inline void set_scalar_cache_mode(load_l2_cache_mode mode);
```

A new interface name should express Tensor API semantics and should not inherit the `asc_` prefix of the underlying implementation. Interfaces provided externally should be user-semantic and should not contain underlying register bit fields, instruction fields, or internal implementation functions.

### Prototype Design

When designing an interface prototype, confirm the following:

- Whether the interface runs on AIC, AIV, or both.
- Whether inputs and outputs are Tensors, register objects, pointers, or scalars.
- Whether parameters can be summarized as compile-time template parameters.
- Whether there are data type, address space, Layout, or shape constraints.
- Whether global state needs to be saved and restored.
- Whether there is a usage order with other Tensor APIs.

An interface should prioritize expressing business semantics rather than presenting underlying implementation details. For example, a user interface should be named `set_saturation_strategy` instead of using CTRL register bit fields as the interface content.

### Underlying Enumeration Mapping

If an interface encapsulates an underlying capability and the Tensor API enumeration has the same semantics as the underlying enumeration:

- Clarify the correspondence between enumeration values.
- Cover the forwarding behavior of each enumeration value in UT.
- Do not present underlying enumeration names in the documentation.

If the enumeration values of the two layers are inconsistent, map them explicitly by semantics instead of relying on numerical coincidences. In this case, UT should cover all enumeration branches to prevent silent semantic swapping during subsequent refactoring.

---

## Implementation Development

### Public Interface Declaration

Taking the DMA atomic addition interface as an example, the public header file `include/tensor_api/arch/atomic/dma_atomic.h` declares only user-visible interfaces:

```cpp
namespace asc {
namespace te {

/**
 * @brief Enables atomic addition for subsequent supported DMA transfers to GM.
 *
 * @tparam T Data type used by the subsequent atomic transfer.
 */
template <typename T>
__aicore__ inline void set_atomic_add();

} // namespace te
} // namespace asc
```

A public header file must meet the following requirements:

- Use `#ifndef/#define/#endif` header guards.
- Declare interfaces within the `asc::te` namespace.
- Provide clear comments for interfaces and parameters.
- Use `__aicore__ inline` to declare kernel-side inline functions.
- Declare interface capabilities by architecture macro.
- Include the corresponding `impl/tensor_api` implementation header file at the end of the file.

### Architecture Isolation

The interface support range must be explicitly declared, for example:

```cpp
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
// Interfaces supported only by architecture 3510
#endif
```

If the same interface supports multiple architectures, use a combined condition:

```cpp
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201)
// Interfaces supported by both 3510 and 9201
#endif
```

Architecture differences should be narrowed down to the implementation layer as much as possible. The prototype, parameter names, and semantics of a public interface should remain consistent across architectures.

### Internal Implementation

The internal implementation file `impl/tensor_api/arch/atomic/dma_atomic_impl.h` dispatches to the underlying interface by data type:

```cpp
#include "c_api/asc_simd.h"

namespace asc {
namespace te {

template <typename T>
struct dma_atomic_dispatch;

template <>
struct dma_atomic_dispatch<float> {
    static __aicore__ inline void add() { asc_set_atomic_add_float(); }
};

template <typename T>
__aicore__ inline void set_atomic_add()
{
    dma_atomic_dispatch<T>::add();
}

} // namespace te
} // namespace asc
```

Implementation requirements:

- Internal implementation header files must carry an internal header warning to prevent users from including them directly.
- Keep the call relationship clear when calling underlying interfaces, and avoid meaningless wrapping.
- Use compile-time constraints for invalid types, address spaces, and parameter combinations.
- Public interfaces must not contain underlying implementation types, register values, or internal auxiliary functions.
- Interfaces that modify global state must describe the scope of impact and restoration requirements in the documentation and implementation.
- When cross-pipeline synchronization is required, use Tensor API synchronization interfaces and provide a complete call sequence in the documentation.

### Connecting to the Unified Entry

After adding a module or a public header file, check whether it should be connected to the following entries:

- [tensor.h](../../../include/tensor_api/tensor.h): Tensor API unified entry.
- [vector_ops.h](../../../include/tensor_api/experimental/vector_ops.h): Entry for Reg vector computation interfaces.
- The classification header file of the module itself.

If a new independent module is added, create the module header file and include it in the upper-level entry so that users can use the interface through the corresponding entry. Reg vector computation interfaces are used through `vector_ops.h` and are not connected to `tensor.h`.

---

## Development Example: Implementing the set_atomic_add Interface

This section uses the `set_atomic_add` interface as an example to describe the complete development process.

### Requirement Analysis

- Function: Enable DMA atomic addition so that subsequent supported data transfers are summed with existing data when writing to Global Memory.
- Pipeline type: Not related to a specific computation pipeline; it applies to subsequent transfer instructions.
- Architecture: NPU ARCH 3510.
- Underlying capability: Data-type-specific interfaces such as `asc_set_atomic_add_float`.

### Interface Design

The interface has no runtime parameters and uses a template parameter to specify the data type participating in the atomic operation:

```cpp
template <typename T>
__aicore__ inline void set_atomic_add()
```

### Implementation Development

Declare the interface in `include/tensor_api/arch/atomic/dma_atomic.h`, and dispatch to the underlying interface by template parameter in `impl/tensor_api/arch/atomic/dma_atomic_impl.h`.

### Test Development

In the existing UT of `npu_arch_3510/aiv`, mock the underlying function and verify that each data type is forwarded to the corresponding underlying interface:

```cpp
MOCKER_CPP(asc_set_atomic_add_float, void()).times(1);
asc::te::set_atomic_add<float>();
GlobalMockObject::verify();
```

### Documentation Development

In `docs/en/api/SIMD-API/tensor_api/atomic/set_atomic_add.md`, describe the function, prototype, parameters, return value, pipeline type, constraints, and a complete executable example.

---

## Test and Verification Requirements

### Test Types

Tensor API testing includes the following types:

- **Header Checker**: Checks public header file inclusion paths and single-header compilation.
- **UT (unit test)**: Uses gTest and MockCPP to verify interface compilation, parameter forwarding, and type constraints.
- **Runtime verification**: Verifies the runtime semantics of data structures, data transfer, and computation interfaces.
- **Documentation example verification**: Verifies that example code in the documentation can be compiled and executed, and checks semantic results.

For the test framework, test levels, and general test naming requirements, see [testing.md](./testing.md).

### Header Checker

After adding or modifying a public header file, confirm coverage under `tests/api/tensor_api/ascendc_tensor_api_header_checker`:

- Inclusion through the `tensor_api/tensor.h` unified entry.
- Direct inclusion of the corresponding module header file in `VERIFY_SINGLE_HEADER` mode.
- Coverage of AIC and AIV related architectures.
- Coverage of newly added types, enumerations, and function declarations.

Test files in this directory are collected recursively by CMake. New test files usually do not require CMake changes.

### UT

UTs are located in `tests/api/tensor_api`:

- Data structure tests are placed in `basic_struct`.
- AIC interface tests are placed in `npu_arch_3510/aic`.
- AIV interface tests are placed in `npu_arch_3510/aiv`.
- Runtime semantics verification is placed in `runtime_validation`.

When writing UTs, meet the following requirements:

- Use gTest to organize test cases and MockCPP to mock underlying functions.
- AIC- or AIV-specific interfaces require setting the core type in `SetUp`.
- Interfaces that encapsulate underlying capabilities must verify the call count, parameters, enumeration mapping, and return value.
- Template interfaces must cover all publicly supported data types.
- Enumeration interfaces must cover all enumeration branches instead of only the default branch.
- Overloaded interfaces must cover all overloads.
- Compilation error scenarios should use dedicated diagnostic tests instead of runtime assertions.

An example test structure is as follows:

```cpp
class tensor_api_new_interfaces_aiv : public testing::Test {
protected:
    void SetUp() override { AscendC::SetGCoreType(2); }
    void TearDown() override { AscendC::SetGCoreType(0); }
};

TEST_F(tensor_api_new_interfaces_aiv, set_atomic_add_forwards_to_c_api)
{
    MOCKER_CPP(asc_set_atomic_add_float, void()).times(1);
    asc::te::set_atomic_add<float>();
    GlobalMockObject::verify();
}
```

### Documentation Example Verification

After modifying a call example in the documentation, complete local compilation and execution verification:

- The example should come from the complete code block in the documentation, without temporarily rewriting the core logic.
- Host entries, memory allocation, and result checks that need to be added can only be placed in a temporary verification project.
- Verification projects, build outputs, and logs must be placed outside the code repository and must not be uploaded to the repository.
- If compilation or execution fails, first determine whether it is a documentation example problem, an implementation problem, or a verification project problem.
- After fixing a documentation example, re-run the verification and retain the failure cause and final passing evidence in the archive.
- Examples that depend on other interfaces must show the complete call flow and must not simplify necessary data transfer, initialization, or synchronization steps.

---

## Documentation Requirements

### Documentation Location

Interface documentation is located in `docs/en/api/SIMD-API/tensor_api` and is stored in directories by module:

- Basic data structures: `tensor/`, `layout/`
- Data transfer: `data_move/`, `reg_vector_compute/vector_compute_load/`
- Matrix computation: `matrix_compute/`
- Vector computation: `reg_vector_compute/`
- Scalar computation: `scalar_compute/`
- Synchronization control: `sync/`
- Cache control: `cache_control/`
- Atomic operations: `atomic/`
- Utility interfaces: `utils/`
- Special registers: `special_register/`

### Documentation Structure

A single interface document should contain:

1. Product support
2. Function description
3. Function prototype
4. Parameter description
5. Return value description
6. Constraint description
7. Call example

When writing, follow these rules:

- The function description should be oriented to Tensor API semantics and should not involve underlying registers or internal implementation.
- The parameter table must clearly indicate input/output direction, type, and value constraints.
- Enumeration parameters must list all enumeration values and their semantics.
- The constraint description must cover data types, alignment, architecture, pipeline synchronization, and performance constraints.
- Example code must be complete and compilable, and necessary data preparation and result write-back must not be omitted.
- When used with other interfaces, the example must show the complete call sequence.

### Index Update

After adding interface documentation, check the following files:

- [tensor_api.md](../api/SIMD-API/tensor_api/tensor_api.md): Capability scope and module entries.
- [tensor_api_list.md](../api/SIMD-API/tensor_api/tensor_api_list.md): Interface list and table numbering.
- Module index, for example, [cache_control.md](../api/SIMD-API/tensor_api/cache_control/cache_control.md).
- [README.md](../api/README.md): English API master directory.

---

## Code Standards

### Type and Parameter Constraints

```cpp
template <typename T>
__aicore__ inline void example(T value)
{
    static_assert(Std::is_same_v<T, int32_t> || Std::is_same_v<T, uint32_t>,
        "Unsupported data type. Only int32_t and uint32_t are supported.");
}
```

Constraint requirements:

- Type restrictions should preferably report errors at compile time.
- Error messages must clearly list the supported types.
- Do not use runtime branches to replace type combinations that should be rejected at compile time.
- Do not perform unsafe type reinterpretation to bypass constraints.

### Relationship with Underlying Interfaces

A Tensor API implementation can call underlying interfaces, but user interfaces must maintain Tensor API semantics:

- Public header files must not contain underlying implementation types or functions.
- Do not describe underlying implementation function names in the documentation.
- Do not use register bit fields as user parameters.
- When underlying enumeration values are inconsistent with Tensor API enumeration values, map them explicitly by semantics.
- Implementation changes should not change the semantics and constraints of public interfaces.

---

## Pre-submission Checklist

Before submitting, confirm the following items:

- [ ] Public interfaces are declared only in `include/tensor_api`, and internal implementations are completed only in `impl/tensor_api`.
- [ ] Users can use the interface through `tensor_api/tensor.h` or the module public header file.
- [ ] The architecture macro is consistent with the actual interface support range.
- [ ] UT covers all overloads, data types, and enumeration branches.
- [ ] Header Checker covers the unified entry and single-header mode.
- [ ] Documentation examples have been compiled and executed for verification.
- [ ] Documentation indexes, interface lists, and the master directory have been updated.
- [ ] Verification outputs are not placed in the code repository.
- [ ] `git diff --check` passes.
- [ ] Files unrelated to this interface are not modified.

After completing development and verification, submit the code according to the [contribution guide](../../../CONTRIBUTING_en.md).
