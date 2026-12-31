# CMake Function Reference

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:25:55.265Z pushedAt=2026-12-29T02:20:27.182Z nl=2 -->

This document is a reference that organizes the CMake function APIs involved in the compilation of operator projects, for advanced developers who need to understand the compilation mechanism in depth.

## Overview

The **CMakeLists.txt** of a custom operator project is written directly by developers. To help developers organize their build scripts, the CANN package bundles the CMake scripts required for compiling operator projects into CMake modules, which developers can find and use via `find_package(ASC REQUIRED)`.

This document describes the eight CMake functions used in the compilation of operator projects, which are classified into three categories by purpose: **Package**, **Library**, and **Other**.

## Function Overview

| Category | Function | Description |
|------|------|------|
| Package | `npu_op_package` | Creates a package. |
| Package | `npu_op_package_add` | Adds targets or files to the package. |
| Library | `npu_op_library` | Creates a host-side library. |
| Library | `npu_op_kernel_library` | Creates a library on the kernel function side. |
| Library | `npu_op_kernel_options` | Adds compilation options for the kernel function target. |
| Library | `npu_op_kernel_sources` | Describes the source information of the kernel function target. |
| Library | `npu_op_device_tiling_library` | Creates a device-side tiling library. |
| Others | `npu_op_code_gen` | Executes the code generation process to generate the aclnn single-operator call code and the prototype definition code required for graph compilation. |

---

## Package Functions

### npu_op_package

Creates a package.

```cmake
npu_op_package(<package_name>
    TYPE <RUN|SHARED|STATIC>
    [CONFIG <key> <value> ...]
)
```

**Parameter description:**

- `<package_name>` (required): name of the package.
- `TYPE <type>` (required): type of the package. The value is `RUN`, `SHARED`, or `STATIC`, corresponding to the operator run package form, operator dynamic library form, and operator static library form, respectively.
- `CONFIG <key> <value> ...` (optional): configures the package content and output location. Each configuration option is written after `CONFIG` in the form "Parameter name Parameter value". The following options are supported:
  - `ENABLE_SOURCE_PACKAGE <value>`: specifies whether to package the source code into the package. It defaults to the value of `ENABLE_SOURCE_PACKAGE` in the project (`True` if not set).
  - `ENABLE_BINARY_PACKAGE <value>`: specifies whether to package the binary files into the package. It defaults to the value of `ENABLE_BINARY_PACKAGE` in the project (`True` if not set). In `SHARED` and `STATIC` modes, this option must be enabled.
  - `INSTALL_PATH <path>`: specifies the output path of the build artifacts, such as the location where the generated run package is stored. It defaults to `ASCENDC_INSTALL_PREFIX`: usually the build directory; if `CMAKE_INSTALL_PREFIX` is set, that path is used instead.
  - `ENABLE_CPACK <value>`: specifies whether to generate the run package. It is only used in `RUN` mode and defaults to `True`. When set to `False`, executing the `install` target installs the directories and files to `INSTALL_PATH` without generating a run package.
  - `ENABLE_DEFAULT_PACKAGE_NAME_RULE <value>`: Defaults to `True`. In `RUN` mode, the package is named `custom_opp_<os>_<arch>.run` by default; when set to `False`, it is named `<package_name>.run`.
  - `VENDOR_NAME <name>`: The vendor name of the operator package, which defaults to `<package_name>` and determines the `vendors/<name>` directory name inside the package.
  - `KERNEL_SPEC_MODE <mode>`: Configures the generation mode of Kernel constantization compilation resources. The value is case-sensitive. `None` (default) generates no resources; `Normal` generates compilation resources for ordinary Kernels; `SK` additionally records the information required for SuperKernel constantization compilation for eligible Kernels. When set to `Normal` or `SK`, the package type must be `RUN`, and both source code and binary packaging must be enabled. For configuration examples and product paths, see [Generating Kernel Spec constantization compilation resources](../compilation_and_deployment/basic_process.md#kernel-spec).

**Example:**

```cmake
set(package_name ${vendor_name})
npu_op_package(${package_name}                     # package name
    TYPE RUN                                       #Specify the build artifact type. [RUN|STATIC|SHARED]
    CONFIG
        ENABLE_SOURCE_PACKAGE True                 #Whether to package the source code into the package
        ENABLE_BINARY_PACKAGE True                 #Whether to build the kernel function binary
        INSTALL_PATH ${CMAKE_BINARY_DIR}/          #Installation directory of the package
)
```

### npu_op_package_add

Adds targets or files to the package.

```cmake
# Add the target
npu_op_package_add(<package_name> LIBRARY <target_name1> [<target_name2>...]
    [PACKAGE_PATH <pkg_path>])
# Add files, used only in run package mode
npu_op_package_add(<package_name> FILES <file_name1> [<file_name2>...] TYPE <ACLNN|GRAPH>)
npu_op_package_add(<package_name> FILES <file_name1> [<file_name2>...] PACKAGE_PATH <pkg_path>)
```

**Parameter description:**

- `<package_name>` (required): name of the package.

You must choose exactly one of `LIBRARY` and `FILES`; they cannot be used together.

- `LIBRARY <target_name1> [<target_name2>...]`: Specifies the library targets to add to the package. Before adding them, you must first define each target through the corresponding `npu_op_*_library` function.
- `FILES <file_name1> [<file_name2>...]`: Specifies the files to add to the package, supported only in `RUN` mode. When adding files, you must also specify their location within the package via `TYPE` or `PACKAGE_PATH`; otherwise the files will not be installed.
- `[TYPE <target_type>]` (optional): specifies the file type and installs the file to the corresponding directory. The value is `ACLNN` or `GRAPH`. When configured as `ACLNN`, the file is packaged to the directory where the aclnn single-operator call header files are located under the run package directory. When configured as `GRAPH`, the file is packaged to the directory where the operator prototype definition header files required for graph compilation are located under the run package directory.
- `[PACKAGE_PATH <pkg_path>]` (optional): Specifies the location of the file or Host-side library in the run package. Unlike the `INSTALL_PATH` parameter of `npu_op_package`, this parameter sets the directory within the package.
  - When adding files (`FILES`): fill in the path relative to `packages/vendors/<vendor_name>/`, for example `include`. Only one of `PACKAGE_PATH` and `TYPE` can be selected.
  - When adding a Host-side library (`LIBRARY`): fill in the path relative to the package root directory, for example `packages/vendors/customize/op_api`, to replace the default directory for that type of library.

In a single call, only the last target of each library type is processed. For example, when two `TILING` targets are passed at the same time, only the latter is processed. Therefore, multiple libraries of the same type should be added in separate calls; passing multiple kernel function libraries at the same time also produces a warning.

**Example:**

```cmake
# Add related libraries on the host side
npu_op_package_add(${package_name}
    LIBRARY
        cust_optiling
        cust_opapi
        cust_op_proto
)

# Add related libraries on the kernel function side
npu_op_package_add(${package_name}
    LIBRARY ascendc_kernels
)
```

---

## Library Functions

> [!NOTE] Note
> The `SOC_SERIES`/`COMPUTE_UNIT` parameters of `npu_op_kernel_options`/`npu_op_kernel_sources` in this section and the project-level `ASCEND_SOC_SERIES`/`ASCEND_COMPUTE_UNIT` variables in [Compilation Configuration](../compilation_and_deployment/basic_process.md#compile-configuration) are concepts at two different levels. They share the same parameter names but have different meanings and are easily confused:

| Level | Configuration Item | Description |
|---|---|---|
| Global | `ASCEND_SOC_SERIES` (or `ASCEND_COMPUTE_UNIT`), a project-level CMake variable | Determines for which AI processor series the entire project builds artifacts |
| Fine-grained | The `SOC_SERIES`/`COMPUTE_UNIT` parameters of the functions in this section | Within the globally configured range, specifies on which models this compilation option or kernel function source code is used |

### npu_op_library

Creates a host-side library.

```cmake
npu_op_library(<library_name> <library_type> <files>...
    [CONFIG <key> <value> ...])
```

**Parameter description:**

- `<library_name>` (required): The name of the Host-side library.
- `<library_type>` (required): The type of the Host library. Available values are `TILING`, `ACLNN`, `GRAPH`, `TF_PLUGIN`, and `ONNX_PLUGIN`.
  - `TILING`: Tiling-related library.
  - `ACLNN`: aclnn single-operator invocation library.
  - `GRAPH`: Operator prototype library required for bringing operators into graphs.
  - `TF_PLUGIN`: TensorFlow framework adaptation library.
  - `ONNX_PLUGIN`: ONNX framework adaptation library.
- `<files>...` (required): Specifies the source files to be compiled. Relative paths are based on the current source directory.
- `CONFIG <key> <value> ...` (optional): Used to configure the name of the Host-side dynamic library in the run package. The following switches are supported, and their values can be `True` or `False`. When enabled, the dynamic library uses `<library_name>` as its library name.
  - `SET_OPAPI_NAME`: For `ACLNN` libraries, the default library name is `cust_opapi`.
  - `SET_TILING_NAME`: For `TILING` libraries, the default library name is `cust_opmaster_rt2.0`.
  - `SET_OP_PROTO_NAME`: For `GRAPH` libraries, the default library name is `cust_opsproto_rt2.0`.

When modifying the names of Tiling libraries or prototype libraries, CMake prompts a compatibility warning. Generally, it is recommended to keep the default names.

`<library_type>` must use the uppercase forms shown above. `ACLNN`, `TILING`, and `GRAPH` first configure the compilation of the object files, and then `npu_op_package_add` configures the linking of the final library; `TF_PLUGIN` and `ONNX_PLUGIN` directly configure the compilation and linking of the dynamic library, with default library names `cust_tf_parsers` and `cust_onnx_parsers` respectively. The functions above only configure build tasks; the actual compilation and linking are completed when the build command is executed.

**Example:**

The following code is placed in the Host-side CMakeLists.txt. Before calling, the `${package_name}` operator package must have been created via `npu_op_package` (`TYPE RUN`), and code must have been generated in `${ASCEND_AUTOGEN_PATH}` via `npu_op_code_gen`; `${ops_srcs}` is the list of Host-side source files participating in code generation.

```cmake
# Configure the aclnn single-operator invocation library, using the default library name cust_opapi
file(GLOB autogen_aclnn_src ${ASCEND_AUTOGEN_PATH}/aclnn_*.cpp)
set_source_files_properties(${autogen_aclnn_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_opapi ACLNN
    ${autogen_aclnn_src}
)

# Configure the operator prototype library, required for graph computation scenarios, using the default library name cust_opsproto_rt2.0
file(GLOB proto_src ${ASCEND_AUTOGEN_PATH}/op_proto.cc)
set_source_files_properties(${proto_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_op_proto GRAPH
    ${ops_srcs}
    ${proto_src}
)

# Configure the Tiling library, using the default library name cust_opmaster_rt2.0
file(GLOB fallback_src ${ASCEND_AUTOGEN_PATH}/fallback_*.cpp)
set_source_files_properties(${fallback_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_optiling TILING
    ${ops_srcs}
    ${fallback_src}
)

# Add the above targets to the operator package, and configure the linking and installation of the final dynamic library
npu_op_package_add(${package_name}
    LIBRARY cust_opapi cust_op_proto cust_optiling
)
```

If you need to name the aclnn dynamic library `libmy_opapi.so`, replace `npu_op_library(cust_opapi ACLNN ...)` in the example above with:

```cmake
npu_op_library(my_opapi ACLNN
    ${autogen_aclnn_src}
    CONFIG SET_OPAPI_NAME True
)
```

At the same time, change `cust_opapi` in `npu_op_package_add` to `my_opapi`. The value in `CONFIG` is used to control whether the custom library name is enabled; the actual library name is determined by the first parameter `my_opapi`.

### npu_op_kernel_library

Configures the kernel (Kernel) side library, specifying the source directory and the dependent Tiling library. After calling, it must also be added to the package via `npu_op_package_add` to generate the corresponding compilation and packaging tasks.

```cmake
npu_op_kernel_library(<target_name> SRC_BASE <path> TILING_LIBRARY <tiling_target>)
```

**Parameter description:**

- `<target_name>` (required): The name of the target.
- `SRC_BASE <path>` (required): Specifies the base directory of the kernel (Kernel) source code; an absolute path is required. For example, the absolute path of the `op_kernel` directory in the example.
- `TILING_LIBRARY <tiling_target>` (required): Specifies the Tiling target declared via `npu_op_library(... TILING ...)`.

**Example:**

```cmake
npu_op_kernel_library(ascendc_kernels
    SRC_BASE ${CMAKE_SOURCE_DIR}/op_kernel/
    TILING_LIBRARY cust_optiling
)
```

### npu_op_kernel_options

Adds compilation options for the kernel function target.

```cmake
npu_op_kernel_options(<target_name> <op_type> [COMPUTE_UNIT <soc_version>... | SOC_SERIES <series>...] OPTIONS …)
```

**Parameter description:**

- `<target_name>` (required): The name of the target.
- `<op_type>` (required): Specifies the effective scope of the compilation option. Fill in `ALL` to apply to all operators; fill in a specific operator type (such as `AddCustom`) to apply only to that operator.
- `[COMPUTE_UNIT <soc_version>...]` (optional): Used to set compilation options for the operator on specific AI processor models. If this option is omitted, it applies to all models by default. It cannot be used together with `SOC_SERIES`.
- `[SOC_SERIES <series>...]` (optional): Used to set compilation options by AI processor series. Input is case-insensitive; it cannot be used together with `COMPUTE_UNIT`. The `SOC_SERIES` keyword must be followed by at least one value; providing both `SOC_SERIES` and `COMPUTE_UNIT` in the same call, or providing only the `SOC_SERIES` keyword without a value, will cause an error during the CMake configuration phase.

> [!NOTE] Note 
> The AI processor model `soc_version` can be obtained as follows:
><!-- npu="910b,910,310p,310b" id1 -->
>- For the following products, run the `npu-smi info` command on the server where the AI processor is installed to query and obtain the **Name** information. The actual configuration value is **AscendName**. For example, if the value of **Name** is **xxxyy**, the actual configuration value is **Ascendxxxyy**.<br><br>
>    <!-- npu="910b" id2 -->
>    Atlas A2 products  
>    <!-- end id2 -->
>
>    <!-- npu="310b" id3 -->
>    Atlas 200I/500 A2 inference products  
>    <!-- end id3 -->
>
>    <!-- npu="310p" id4 -->
>    Atlas inference products  
>    <!-- end id4 -->
>
>    <!-- npu="910" id5 -->
>    Atlas training products<br><br> 
>    <!-- end id5 -->
><!-- end id1 -->
><!-- npu="A3" id6 -->
>- For Atlas A3 products, run the `npu-smi info -t board -i <id> -c <chip_id>` command on the server where the AI processor is installed to query and obtain the **Chip Name** and **NPU Name** information. The actual configuration value is `Chip Name_NPU Name`. For example, if the value of **Chip Name** is **Ascendxxx** and the value of **NPU Name** is **1234**, the actual configuration value is **Ascendxxx_1234**. Where:<br>`id`: device ID. The NPU ID obtained by running the `npu-smi info -l` command is the device ID, represented as `<id>` in the command.<br>`chip_id`: chip ID. The Chip ID obtained by running the `npu-smi info -m` command is the chip ID, represented as `<chip_id>` in the command.<br><br>
><!-- end id6 -->
><!-- npu="950" id7 -->
>- For Ascend 950PR&950DT products, run the `npu-smi info -t board -i <id>` command on the server where the AI processor is installed to query and obtain the **Chip Name** and **NPU Name** information. The actual configuration value is `Chip Name_NPU Name`. For example, if the value of **Chip Name** is **Ascendxxx** and the value of **NPU Name** is **1234**, the actual configuration value is **Ascendxxx_1234**.<br>Where: `id` is the device ID. The NPU ID obtained by running the `npu-smi info -l` command is the device ID, represented as `<id>` in the command.
><!-- end id7 -->
- `OPTIONS …` (required): Kernel compilation options; at least one value must be provided. Ordinary options are passed to the compiler; options such as `--save-temp-files`, `--tiling_key`, and `--kernel-template-input` are converted by the build script into the corresponding compilation configuration.
  - `--cce-auto-sync`: Enables automatic synchronization in the Bisheng compiler, which automatically inserts some synchronization instructions. Custom operator development projects enable auto-sync by default (`--cce-auto-sync=on`), so there is no need to set it again; it can be disabled via `--cce-auto-sync=off`.
  - `--cce-auto-sync-log=<file>`: Outputs the information about the synchronization instructions automatically inserted by the compiler to the specified file. `-g` must also be set to obtain the corresponding source line numbers.

**Repeated calls:**

This function can be called multiple times. The effective scope of options is jointly determined by `<op_type>` and `COMPUTE_UNIT`/`SOC_SERIES`.

- For multiple calls with the same effective scope, options accumulate in call order and do not overwrite each other. For mutually exclusive options such as `-O2` and `-O0`, the compiler applies the latter one.
- Multiple calls with different effective scopes do not affect each other. Options for `ALL` and for a specific operator type take effect simultaneously, with the `ALL` options placed first.
- Assigning different values to the same macro in multiple calls (for example, `-DTILE=8` and `-DTILE=16`) triggers a macro redefinition warning from the compiler. Merge them into a single call and take the value as needed.
- `--impl-mode` is saved separately by operator type and target SoC. When the same effective scope is set repeatedly, the last setting takes effect, and subsequent calls that do not include this option will not clear the already set mode. The mode of a specific operator takes precedence over `ALL`; within the same operator scope, the dedicated mode of the current SoC takes precedence over the general mode without a specified target. When no matching configuration exists, an empty mode is used, and settings of other SoCs are not inherited.

**Example:**

```cmake
npu_op_kernel_options(ascendc_kernels ALL OPTIONS --save-temp-files -g)   #Add compilation options for the operator

npu_op_kernel_options(ascendc_kernels AddCustom SOC_SERIES Ascendxxx Ascendyyy OPTIONS -DASCENDC_DEBUG)
```

The following uses AddCustom as an example to output the auto-sync log to `add_custom_auto_sync.log` in the build directory. The project already enables auto-sync by default, so only the log option and `-g` need to be added:

```cmake
npu_op_kernel_options(ascendc_kernels AddCustom
    OPTIONS -g "--cce-auto-sync-log=${CMAKE_CURRENT_BINARY_DIR}/add_custom_auto_sync.log"
)
```

### npu_op_kernel_sources

Describes the source information of the kernel function target, including setting the kernel function implementation file and source path of the operator.

```cmake
npu_op_kernel_sources(<target_name> [OP_TYPE <op_type>] [KERNEL_DIR <path>] [COMPUTE_UNIT <soc_version>... | SOC_SERIES <series>...] [KERNEL_FILE <file>])
```

**Parameter description:**

- `<target_name>` (required): target name.
- `[OP_TYPE <op_type>]` (optional): Operator type; it must coexist with `KERNEL_FILE`. When not specified, the configuration applies to all operators.
- `[KERNEL_DIR <path>]` (optional): specifies the relative path of the kernel function source code to `SRC_BASE`. If the source files of the operator are not placed flat in the `SRC_BASE` directory (set through `npu_op_kernel_library`), you can specify a specific directory through `KERNEL_DIR`.
- `[COMPUTE_UNIT <soc_version>...]` (optional): sets `KERNEL_FILE` to take effect on the specified models. By default, `KERNEL_FILE` takes effect on all models. It cannot be used together with `SOC_SERIES`.
- `[SOC_SERIES <series>...]` (optional): sets `KERNEL_FILE` to take effect on the specified series. The input is case-insensitive. It cannot be used together with `COMPUTE_UNIT`. At least one value must be provided after the `SOC_SERIES` keyword. If both `SOC_SERIES` and `COMPUTE_UNIT` are provided in the same call, or if only the `SOC_SERIES` keyword is provided without a value, an error is reported during the CMake configuration phase.
- `[KERNEL_FILE <file>]` (optional): specifies the kernel function implementation file name of the operator entry. If the kernel function implementation CPP file of the operator needs a custom name, you must specify both `OP_TYPE` (operator type) and `KERNEL_FILE` (kernel function implementation CPP file name) to configure the correspondence between them. If not configured, the kernel function implementation CPP file name and OpType must satisfy the conversion rule. For details, see [Naming Conversion Rule Reference Table](./naming_conversion_table.md).

**Example:**

```cmake
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom
    KERNEL_DIR ./Add
    COMPUTE_UNIT Ascendxxxyy
    KERNEL_FILE add_custom.cpp
)
```

You can also use `SOC_SERIES` to specify by series:

```cmake
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom
    KERNEL_DIR ./Add
    SOC_SERIES Ascendxxx
    KERNEL_FILE add_custom.cpp
)
```

If the same operator needs different kernel (Kernel) implementations on different AI processor series, call `npu_op_kernel_sources` multiple times, specifying the effective scope of each with `SOC_SERIES`:

The following `ascendxxx1`, `ascendxxx2`, and `ascendxxx3` are placeholders for build targets of different AI processor series; replace them with actual values.

```cmake
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom
    SOC_SERIES ascendxxx1 ascendxxx2
    KERNEL_FILE add_custom_v220.cpp
)
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom
    SOC_SERIES ascendxxx3
    KERNEL_FILE add_custom_v310.cpp
)
```

Effective priority of multiple calls: the dedicated implementation of the current build target takes precedence, and the implementation without a specified `SOC_SERIES`/`COMPUTE_UNIT` serves as the fallback for all targets. Therefore, one call can be used first to configure the fallback implementation, and then dedicated implementations can be appended for individual targets. The order of the two does not affect the result. When the same operator is configured repeatedly on the same target, the last setting takes effect.

### npu_op_device_tiling_library

Creates a Device-side Tiling library used for Tiling offloading. After creation, it must be added to the package via `npu_op_package_add`; the package type only supports `RUN` (run package mode).

```cmake
npu_op_device_tiling_library(<target_name> <type> <files>)
```

**Parameter description:**

- `<target_name>` (required): target name.
- `<type>` (required): specifies the type of the tiling output. The supported values are `SHARED` and `STATIC`.
- `<files>` (required): specifies the tiling source files.

**Example:**

```cmake
npu_op_device_tiling_library(device_tiling SHARED
    device_tiling_impl.cpp
)
npu_op_package_add(${package_name} LIBRARY device_tiling)
```

---

## Others

### npu_op_code_gen

Executes the code generation process to generate the aclnn single-operator call code and the prototype definition code required for graph compilation.

```cmake
npu_op_code_gen(SRC <src_files>...
    OUT_DIR <output_dir>
    PACKAGE <pkg_name>
    [COMPILE_OPTIONS <options>...]
    [LINK_OPTIONS <options>...]
    [JOBS <count>]
    [JOIN_OP_DEF <True|False>]
    [OPTIONS <key> <value> ...]
)
```

**Parameter description:**

- `SRC <src_files>` (required): scope of source files involved in code generation.
- `OUT_DIR <output_dir>` (required): output path of the generated code.
- `PACKAGE <pkg_name>` (required): specifies the package name of the generated code.
- `COMPILE_OPTIONS <options>...` (optional): sets the compilation options of the host-side prototype code, used for generating `libascend_all_ops.so`. Set kernel function compilation options through `npu_op_kernel_options`.
- `LINK_OPTIONS <options>...` (optional): Set the link options used when generating `libascend_all_ops.so`.
- `JOBS <count>` (optional): Set the compilation parallelism of the Host-side prototype code. The value must be a positive integer.
- `JOIN_OP_DEF <True|False>` (optional): Set the method of generating model configuration. The default is `False`. The parameter value is case-sensitive and only `True` and `False` are supported; other values will generate a warning and are processed as `False`.
  - `False`: Generate model configuration based on the build target specified by `ASCEND_SOC_SERIES` or `ASCEND_COMPUTE_UNIT` in the project.
  - `True`: Generate configuration based on the models registered by `AddConfig` in the operator prototype. Subsequently, kernel functions are still compiled according to the target specified by the project, so `AddConfig` must cover these targets.

  This parameter is independent of whether `CMakePresets.json` is used, and will not change the build target of the project.
- `OPTIONS <key> <value> ...` (optional): Set the code generation options of opbuild. Each option is provided in the form of "parameter name parameter value":
  - `OPS_PROJECT_NAME`: Set the project name of the generated code.
  - `OPS_DIRECT_ACCESS_PREFIX`: Set the name prefix of the direct call API.
  - `OPS_ACLNN_GEN`: Control whether to generate aclnn code.
  - `OPS_ENABLE_SOURCE_PACKAGE`: Sets the source code release configuration.
  - `OPS_VENDOR_NAME`: Sets the vendor name used for code generation.
  - `OPS_PROTO_SEPARATE`: Controls whether prototype files are generated separately by operator.

This function generates code when `cmake` configures the project, including aclnn call code, prototype definitions, Tiling helper code, and model configuration. Create a package before calling this function. The generated files, as well as `npu_op_kernel_options`, `npu_op_kernel_sources`, and `npu_op_kernel_library`, can be used only after code generation is complete.

**Example:**

```cmake
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} ops_srcs)
npu_op_code_gen(
    SRC ${ops_srcs}
    PACKAGE ${package_name}
    COMPILE_OPTIONS -g
    OUT_DIR ${ASCEND_AUTOGEN_PATH}
    JOIN_OP_DEF False
)
```

---

## Related Documents

- [Operator Project Build Extension](../compilation_and_deployment/basic_process.md#advanced-build-organization): Complete **CMakeLists.txt** authoring method and build command description.
- [Operator Prototype Definition](../design_and_implementation/operator_prototype_definition.md): Conversion rules between the kernel function implementation file name and OpType.
- [How to Use Workspace](../../../appendix/common_operations/how_to_use_workspace.md): Method for setting the workspace in the tiling function.
