# Basic Compilation and Deployment Process

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:26:13.153Z pushedAt=2026-12-29T02:20:27.182Z nl=2 -->

This document covers the basics. It describes how to compile an operator project and generate a custom operator installation package \*.run after the kernel function side and host side implementations are developed. The detailed compilation operations include:

- Compile the Ascend C operator kernel function side implementation files \*.cpp. Two modes are available: source release and binary release.
  - **Source release**<a id="source-release"></a>: The kernel function side implementation is not compiled, and the kernel function source files \*.cpp are retained. This mode supports online compilation of operators and compilation of operators through ATC model conversion.
  - **Binary release**: The kernel function side implementation is compiled to generate a JSON file \*.json that describes operator-related information and an operator binary file \*.o. Use this compilation mode when the operator binary needs to be directly invoked, for example, to invoke a single operator through [single-operator API call](../invocation/single_operator_api_call.md), in single-operator call scenarios in the PyTorch framework, and in scenarios where operators are called in dynamic networks.

- Compile the Ascend C operator host-side implementation files \*.cpp and \*.h.
  - Compile the prototype definition and shape inference implementation into the operator prototype definition dynamic library **libcust\_opsproto\_\*.so**, and generate the operator prototype external API **op\_proto.h**.
  - Compile the tiling implementation into the tiling dynamic library **liboptiling.so** and others.
  - Based on the operator prototype definition, automatically generate the single operator API call code and header file **aclnn\_\*.h**, and compile them into the single-operator API call dynamic library **libcust\_opapi.so**.

The preceding compilation process is illustrated as follows:

<img src="../../../../figures/operator_project_compilation_diagram.png" alt="Operator project compilation diagram" width="600px" height="390px">

## Basic Process

The **CMakeLists.txt** of the operator project is written by the developer. For detailed instructions, see [Project Directory Organization](#build-organization). Taking [AddCustom in Quick Start](../aclnn_quick_start.md) as an example, compiling and deploying the operator project takes only three steps:

1. In **CMakeLists.txt**, set compilation configuration options such as `ASCEND_SOC_SERIES` (the build target) and `vendor_name` (the vendor name);
2. Run the `cmake` and `make` commands to generate the `custom_opp_*.run` installation package;
3. Execute `./custom_opp_*.run` to install it into the runtime environment.

The following sections describe the options and details of each step.

## Compilation Configuration<a id="compile-configuration"></a>

There are two mandatory parameters for compilation configuration options.

| Parameter | Description | Default Value |
|---------|---------|--------|
| ASCEND_SOC_SERIES | Build target (AI processor series). Supports configuration of one or multiple values. The input is case-insensitive. The value must be consistent with `AddConfig` in the Host prototype. | Configure based on the actual AI processor series. |
| vendor_name | Vendor name of the custom operator, used to form the `vendors/<vendor_name>` installation directory to avoid conflicts with operator packages of other vendors. Operator packages with the same `vendor_name` under the same installation path are installed to the same directory, and files with the same name are overwritten. | "customize" |

`ASCEND_SOC_SERIES` cannot be empty; cross-compilation-related variables must be set before `find_package(ASC)`. The device model returned by the device query command is not the same value as the build target identifier of `ASCEND_SOC_SERIES`. You cannot directly fill the query result into `ASCEND_SOC_SERIES` or `AddConfig`. For the values corresponding to each product, see Table 1 in [Product Form Description](https://www.hiascend.com/document/detail/en/AscendFAQ/ProduTech/productform/hardwaredesc_0001.html).

**Notes on existing projects**: `ASCEND_COMPUTE_UNIT` is the configuration entry that preceded `ASCEND_SOC_SERIES`. Its value is the lowercase identifier of the build target, and its behavior remains unchanged; existing projects do not need to migrate. The two cannot be configured at the same time. Unlike `ASCEND_SOC_SERIES`, `ASCEND_COMPUTE_UNIT` is not automatically converted to lowercase. When switching between the two configuration methods, use a new build directory to avoid cached `ASCEND_SOC_SERIES` or `ASCEND_COMPUTE_UNIT` values left in the old `CMakeCache.txt` conflicting with the new configuration and causing errors.

In addition to the mandatory parameters above, other optional compilation configuration options are as follows:

| Type | Option Name | Default Value | Description |
|------|--------|--------|------|
| STRING | CMAKE_BUILD_TYPE | - | The default value is empty, which means neither the `Debug` nor the `Release` configuration is selected, and the corresponding optimization or debugging options are not automatically enabled. To build a release, explicitly set `-DCMAKE_BUILD_TYPE=Release`; to build a debug version, set `-DCMAKE_BUILD_TYPE=Debug`. |
| PATH | ASCEND_AUTOGEN_PATH | <CMAKE_BINARY_DIR>/autogen | The path for storing auto-generated code, which is automatically set by CMake. The current implementation does not support modifying this path directly through the command line or a preset. |
| PATH | ASCEND_CANN_PACKAGE_PATH | - | CANN package path. An example of the default path is **/usr/local/Ascend/cann**. |
| BOOL | ENABLE_SOURCE_PACKAGE | TRUE | Whether to package the kernel function source code into the operator package. If npu_op_package is used to configure source code and binary release related settings, the npu_op_package configuration takes higher priority. |
| BOOL | ENABLE_BINARY_PACKAGE | TRUE | Whether to package the kernel function binary artifacts into the operator package. When the package type is set to SHARED or STATIC, this must be set to TRUE. If npu_op_package is used to configure source code and binary release related settings, the npu_op_package configuration takes higher priority. |
| BOOL | ENABLE_CROSS_COMPILE | FALSE | Whether to enable cross compilation. For details, see [Cross Compilation](./cross_compilation.md). |
| PATH | CMAKE_CROSS_PLATFORM_COMPILER | /your/cross/compiler/path | Cross compilation tool path. |
| BOOL | ASCEND_PACK_SHARED_LIBRARY | FALSE | This variable is not used to switch the artifact type of npu_op_package. To generate a dynamic library, set the `TYPE` of npu_op_package to `SHARED`. |
| BOOL | ASCEND_SKIP_FAILED_COMPUTE_UNIT | FALSE | Controls whether to skip the failure and continue compiling operators of other models when the compilation of operators corresponding to some AI processor models fails. Set to **True** to skip the failure, which does not affect the compilation process of operators corresponding to other AI processor models. If it is set to **False**, a failure affects the compilation process of operators corresponding to other AI processor models. |

There are two methods to modify compilation configuration options:

### Method 1: Configuring It in CMakeLists.txt

Set the variables directly in the top-level **CMakeLists.txt** and configure the build behavior through the `npu_op_*` APIs. This is the recommended default approach and requires no additional `CMakePresets.json` file.

In the examples in this document, `ascendxxx` is a placeholder for the build target. Replace it with the actual AI processor series before use.

```cmake
cmake_minimum_required(VERSION 3.19.0)
project(opp)

# Provide a Default Build Target Before Loading ASC
set(ASCEND_SOC_SERIES "ascendxxx" CACHE STRING "AI processor series")
set(vendor_name "customize" CACHE STRING "Operator package vendor")
find_package(ASC REQUIRED)

# Configure the Compilation Artifact Package
npu_op_package(${vendor_name}
    TYPE RUN
    CONFIG
        INSTALL_PATH ${CMAKE_BINARY_DIR}/
)
```

In the code above, both `vendor_name` and `ASCEND_SOC_SERIES` set their default values via `CACHE`, so that same-named values passed by the command line `-D` or by a preset can take effect and override them. Do not override these values again with a plain `set(...)`. To directly specify a different build target in the file, modify the value in `set(ASCEND_SOC_SERIES ...)`; after making the change, use a new build directory.

> [!NOTE] Note
> If you need to override the build target via the command line `-DASCEND_COMPUTE_UNIT=...`, delete or comment out the line `set(ASCEND_SOC_SERIES ...)` in the file; otherwise, setting both variables at the same time will cause an error during the CMake configuration phase.

The above is the configuration portion of the top-level file. You also need to add the build configuration for source files and various libraries by following [Quick Start](../aclnn_quick_start.md) or [Project Directory Organization](#build-organization).

Other configurations (such as dynamic library compilation and cross compilation) can also be set in CMakeLists.txt through variables or the CONFIG parameters of `npu_op_package`. For the complete parameter description, see [CMake Function Reference](../appendix/cmake_function_reference.md).

#### Generate Kernel Spec Constantized Compilation Resource<a id="kernel-spec"></a>

To generate the constantized compilation resource for custom operators, configure `KERNEL_SPEC_MODE` in the `npu_op_package` call in the top-level `CMakeLists.txt`. Take generating the compilation resource for a normal kernel as an example:

```cmake
npu_op_package(${vendor_name}
    TYPE RUN
    CONFIG
        ENABLE_SOURCE_PACKAGE True
        ENABLE_BINARY_PACKAGE True
        KERNEL_SPEC_MODE Normal
        INSTALL_PATH ${CMAKE_BINARY_DIR}/
)
```

Build the operator package by following the steps in [Performing Compilation](#performing-compilation). The generated resource library `libcust_compile_resource.so` is distributed together with the operator package. After [Installing the Operator Package](#installing-the-operator-package), you can find the resource library under the `vendors/<vendor_name>/op_spec/` directory. When this configuration is enabled, each operator package can add only one `KERNEL`-type target created by `npu_op_kernel_library` through `npu_op_package_add`, and that target can contain the kernel source code of multiple operators.

### Method 2: Using CMakePresets.json<a id="cmake-presets"></a>

If you want to decouple the build configuration from CMakeLists.txt, you can create the following complete `CMakePresets.json` in the project root directory and pass the configuration through `cacheVariables`. CMakeLists.txt still keeps the `CACHE` default values and all build declarations from Method 1, so no separate build script is needed.

> [!NOTE] Note
>
> The examples in this document require CMake >= 3.19. `CMakePresets.json` is an optional configuration entry; when no preset is used, you can directly configure the default values in CMakeLists.txt or pass parameters via `cmake -D`.

**Minimal configuration example**:

```json
{
    "version": 1,
    "cmakeMinimumRequired": {
        "major": 3,
        "minor": 19,
        "patch": 0
    },
    "configurePresets": [
        {
            "name": "default",
            "generator": "Unix Makefiles",
            "binaryDir": "${sourceDir}/build",
            "cacheVariables": {
                "ASCEND_SOC_SERIES": {
                    "type": "STRING",
                    "value": "ascendxxx"
                },
                "vendor_name": {
                    "type": "STRING",
                    "value": "customize"
                }
            }
        }
    ]
}
```

> [!NOTE] Note
> If `ENABLE_SOURCE_PACKAGE` or `ENABLE_BINARY_PACKAGE` is hardcoded in `npu_op_package(... CONFIG ...)` (for example, a custom configuration directly writes True), then the same-named variables passed via the command line or `CMakePresets.json` cannot override them. To allow external variables to take effect, the CONFIG should use variable forms such as `${ENABLE_SOURCE_PACKAGE}` and `${ENABLE_BINARY_PACKAGE}`.

## Performing Compilation

Run the following commands in the project root directory to complete configuration and compilation. The commands do not change the current working directory:

```bash
cmake -S . -B build
cmake --build build --target binary package --parallel 8
```

- `cmake -S . -B build` is the configuration and generation phase: it reads `CMakeLists.txt` from the current project and generates the build files in the `build` directory.
- `cmake --build build --target binary package --parallel 8` performs compilation and packaging using 8 parallel jobs. `binary` is responsible for compiling the operator binary related products, and `package` is responsible for generating the operator installation package. The number of parallel jobs can be adjusted according to machine resources.

If you have already created `CMakePresets.json` as described in [Method 2](#cmake-presets), you can use the following commands in the project root directory instead, with the build directory also being `build`:

```bash
cmake --preset=default
cmake --build build --target binary package --parallel 8
```

`cmake --preset=default` reads the target, vendor name, and build directory from the preset. The subsequent compilation commands are the same as those used without a preset.

After successful compilation, the custom operator installation package `custom_opp_<target os>_<target architecture>.run` is generated in the build output directory. This run package contains the libraries and kernel products declared and added to the package in the project. A single-operator invocation typically includes the Tiling library, the aclnn API library, and the kernel binary; a graph mode scenario additionally needs to include the GRAPH prototype library; a framework adaptation scenario additionally needs to include the corresponding plugin library.

**Compilation log storage** (optional):

If you need to save the compilation process log to disk, you can use the environment variable ASCENDC\_BUILD\_LOG\_DIR to control the storage path. After you set this option, if no error occurs during compilation, the suffix "\_success" is appended to the corresponding log file name; if an error occurs during compilation, the corresponding error message is printed on the screen, the specific path and file name of the log file are indicated, and the suffix "\_error" is appended to the corresponding log file name.

```bash
# To store build logs in /home/build_log/, use the following setting; log storage is disabled by default
export ASCENDC_BUILD_LOG_DIR=/home/build_log/
```

## Operator Package Deployment<a id="operator-package-deployment"></a><a id="operator-package-deployment"></a>

The compiled operator installation package needs to be deployed to the runtime environment.

### Installing the Operator Package

In the directory where the custom operator package is located, run the installation command:

```bash
# Source the CANN package environment variables, taking the default installation path as an example
source /usr/local/Ascend/cann/set_env.sh
# Install the custom operator run package
./custom_opp_<target os>_<target architecture>.run --install-path=<path>
```

`--install-path` is an optional parameter that specifies the installation directory. It supports absolute paths and requires read/write permission on the target path.

#### Default Installation (Without Specifying --install-path)

Install to the `$ASCEND_OPP_PATH/vendors/<vendor_name>` directory (`$ASCEND_OPP_PATH` usually equals `${CANN installation path}/opp`; taking the default installation path as an example: `/usr/local/Ascend/cann/opp`).

> **Path relationship note**: In the default installation scenario, the operator package is deployed to `$ASCEND_OPP_PATH/vendors/<vendor_name>`. The installation script writes the current vendor into the `load_priority` configuration item in `$ASCEND_OPP_PATH/vendors/config.ini`, and the framework loads the operator package in the default path according to that configuration.

**Table 1** Comparison between default installation and installation to a specified directory.

| Installation Method | Installation Command | Installation Path | Does the User Need to Source Environment Variables of the Customer Operator Package After Installing Package | Priority |
|---------|---------|---------|----------------|--------|
| Default installation | `./custom_opp_*.run` | `${ASCEND_OPP_PATH}/vendors/<vendor_name>` | The framework can discover it via the default priority; when the application loads the dynamic library, you still need to ensure that `op_api/lib` is in the dynamic linker search path | Lower |
| Specified directory installation | `./custom_opp_*.run --install-path=<path>` | `<path>/vendors/<vendor_name>` | Yes, the environment variables need to be sourced | Higher |

> [!NOTE] Note
>
> - The permission of the default installation path depends on the CANN package installation user and configuration. If the installation fails due to insufficient permissions, install to a specified directory or contact the CANN installation user to modify the permissions.
> - During default installation, the installation script writes the current vendor into the default operator package priority configuration so that the framework can discover the operator package. If the application loads the aclnn dynamic library through the system dynamic linker, you also need to add `${ASCEND_OPP_PATH}/vendors/<vendor_name>/op_api/lib/` to `LD_LIBRARY_PATH`, or use the application's own dynamic library search path configuration.
> - After installing to a specified directory, execute `source <path>/vendors/<vendor_name>/bin/set_env.bash` before calling operators. This script adds the operator package directory `<path>/vendors/<vendor_name>` to the beginning of the `ASCEND_CUSTOM_OPP_PATH` environment variable so that the framework can find the custom operator package at runtime; it also adds `<path>/vendors/<vendor_name>/op_api/lib/` to the beginning of the `LD_LIBRARY_PATH` environment variable so that the system dynamic linker can find the operator dynamic library.
> - The operator package architecture must be consistent with the system architecture and satisfy the glibc version dependency; otherwise, use `--force` to force the installation.

### Directory Structure After Deployment<a id="directory-structure-after-deployment"></a>

Taking the default installation scenario as an example, the following directory structure contains the products corresponding to the three scenarios of single-operator invocation, graph mode, and framework adaptation respectively. Whether `framework` (framework adaptation scenario) and `op_proto` (graph mode scenario) exist depends on whether the project compiled and packaged the corresponding libraries; see the description of the products of each scenario in "Performing Compilation" above.

```text
├── opp    // Operator library directory
│   ├── vendors     // Directory for custom operators
│       ├── config.ini
│       └── vendor_name1   // Stores custom operators deployed by the corresponding vendor
│           ├── framework     // Custom operator plugin library, generated only in framework adaptation scenarios
│           ├── op_api
│           │   ├── include
│           │   │   └── aclnn_xx.h      // Operator invocation API declaration file
│           │   └── lib
│           │       └── libcust_opapi.so
│           ├── op_impl
│           │   └── ai_core
│           │       └── tbe
│           │           ├── config
│           │           ├── vendor_name1_impl    // Custom operator implementation source files
│           │           │   └── dynamic
│           │           │       ├── xx.cpp
│           │           │       ├── xx.py
│           │           │       └── xx_tiling.h
│           │           ├── kernel     // Custom operator binary files
│           │           │   └── ${soc_version}     // AI processor type
│           │           │   └── config
│           │           └── op_tiling
│           │               ├── lib
│           │               └── liboptiling.so
│           ├── op_proto     // Custom operator prototype library directory, generated only in graph integration scenarios
│                ├── inc
│                │   └── op_proto.h
│                └── lib
│           ├── scripts      // Operator package maintenance scripts, such as the uninstall script
│           └── version.info // Version information
```

### Configuring Custom Operator Priority<a id="configuring-custom-operator-priority"></a>

When multiple operator packages coexist, if they contain operators with the same OpType, the version in the operator package with higher priority takes effect.

#### Default Installation Scenario

When multiple operator packages contain the same OpType, you can adjust the loading priority of each custom operator by configuring the `opp/vendors/config.ini` file; for other scenarios, it is not recommended to manually modify this file. The content of the `opp/vendors/config.ini` file is as follows:

```ini
load_priority=vendor_name1,vendor_name2,vendor_name3
```

A valid `load_priority` configuration needs to meet the following requirements:

- The configuration item name must be `load_priority` and cannot be modified.
- The right side of the equals sign must contain at least one vendor name and cannot be empty. The vendor name should match the directory name of the operator package installed under the `opp/vendors` directory.
- When configuring multiple vendors, separate them with English commas. The priority of vendors is determined from left to right, with the leftmost vendor having the highest priority.

For example, `load_priority=vendor_name1,vendor_name2,vendor_name3` is a valid configuration; `load_priority=`, a missing `load_priority` configuration item, or a modified configuration item name are all invalid configurations.

In the default installation scenario, if `config.ini` does not exist, the installation script creates the file and writes the current vendor into it; if the file already exists, the installation script moves the current vendor to the first position based on the valid `load_priority` configuration. During installation or upgrade, if the configuration is invalid, the file cannot be read or written, or the configuration update result does not meet expectations, the script reports an error and aborts the installation or upgrade. It does not automatically fill in or fix abnormal configurations.

#### Custom Directory Installation Scenario<a id="custom-install-path"></a>

Execute the `set_env.bash` script under the installation path of each operator package separately. The later a script is executed, the higher its priority.

```bash
source <path>/vendors/vendor_name1/bin/set_env.bash  # Execute first, lower priority
source <path>/vendors/vendor_name2/bin/set_env.bash  # Execute later, higher priority
```

Example of `ASCEND_CUSTOM_OPP_PATH` after execution:

```bash
ASCEND_CUSTOM_OPP_PATH=<path>/vendors/vendor_name2:<path>/vendors/vendor_name1:
```

### Uninstalling and Updating Operator Packages

#### Uninstalling an Operator Package

The installation directory of an operator package contains the `uninstall.sh` script. Run this script to complete the uninstallation:

**Default installation scenario**:

```bash
bash "${ASCEND_OPP_PATH}/vendors/<vendor_name>/scripts/uninstall.sh"
```

**Custom directory installation scenario**:

```bash
bash <path>/vendors/<vendor_name>/scripts/uninstall.sh
```

#### Updating an Operator Package

**Default installation scenario**: Re-run the installation command to overwrite the old version.

```bash
# Source the CANN package environment variables, taking the default path as an example
source /usr/local/Ascend/cann/set_env.sh
# Install the custom operator run package
./custom_opp_<target os>_<target architecture>.run
```

**Custom directory installation scenario**: Uninstall the old version first, and then install the new version.

```bash
# 1. Uninstall the old version
bash <path>/vendors/<vendor_name>/scripts/uninstall.sh

# 2. Install the new version
# Source the CANN package environment variables, taking the default path as an example
source /usr/local/Ascend/cann/set_env.sh
# Install the custom operator run package
./custom_opp_<target os>_<target architecture>.run --install-path=<path>
```

> [!NOTE] Note
>
> - After updating an operator package, you need to source the environment variables again (in the custom directory installation scenario).
> - If you need to roll back to an old version, back up the old operator package first.

---

> The above describes the compilation and deployment process for an existing operator project. To write a complete project from scratch, refer to [Quick Start](../aclnn_quick_start.md) first. The following sections introduce the project directory organization and custom compilation options. They are intended for developers who have a large number of operators or need to customize the compilation process.

---

## Advanced Build Organization<a id="advanced-build-organization"></a><a id="build-organization"></a>

Operator projects are organized and built through CMake. If you need to organize the project on your own or customize the build process using the CMake modules provided by CANN, refer to the following content.

The directory organization of an operator project is not fixed. The following only illustrates two common approaches; you can also place the Host, kernel, and Tiling files all flat in the same directory, as long as CMakeLists.txt correctly passes the source files and the `npu_op_*` interface parameters.

| Approach | Characteristics | Applicable Scenarios |
|------|------|----------|
| By Host/kernel | Host and kernel code are in separate directories with three layers of CMakeLists. | A single operator or a small number of operators. The AddCustom sample in [Quick Start](../aclnn_quick_start.md) uses this structure. |
| By operator | Each operator has an independent directory that maintains its own source file list and kernel declarations. | Multi-operator projects where operators are highly independent. |

### Directory Structure Organized by Host/Kernel

The host-side code of all operators is placed in the `op_host/` directory, and the kernel-side code is placed in the `op_kernel/` directory. The project contains three layers of CMakeLists.txt: the top layer defines the operator package and adds subdirectories, `op_host/` compiles the Host-side library, and `op_kernel/` compiles the kernel-side library.

**1. Top-level CMakeLists.txt**

The top-level CMakeLists.txt sets up the build environment, defines the package form, and adds subdirectories:

1. Use **find\_package** to locate the corresponding build libraries.
2. Use **npu\_op\_package** to set the build artifact form of the operator project. RUN, SHARED, and STATIC are supported, corresponding to the operator run package, operator dynamic library, and operator static library respectively. This interface can also configure the contents of the package (that is, the build artifacts) and the installation location of the package.
3. Add the subdirectories that need to be compiled.

```cmake
cmake_minimum_required(VERSION 3.19.0)
project(opp)

# 1. Set default configuration values before loading ASC; these can also be passed via the command line or a preset.
set(ASCEND_SOC_SERIES "ascendxxx" CACHE STRING "AI processor series")
set(vendor_name "customize" CACHE STRING "Operator package vendor")
find_package(ASC REQUIRED)

# 2. Set the build artifact form of the operator project
# vendor_name is used to distinguish operator packages from different vendors
set(package_name ${vendor_name})
npu_op_package(${package_name}
    TYPE RUN                                       # Build artifact form: RUN/STATIC/SHARED
    CONFIG
        INSTALL_PATH ${CMAKE_BINARY_DIR}/
)

# 3. Add the Host and kernel subdirectories for compilation
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/op_host)
    add_subdirectory(op_host)
endif()
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/op_kernel)
    add_subdirectory(op_kernel)
endif()
```

**TYPE parameter description**:

- `RUN`: generates a run package for operator deployment.
- `SHARED`: generates a dynamic library for integration into applications.
- `STATIC`: generates a static library for static linking.

**2. Host-side CMakeLists.txt**<a id="graph-library"></a>

The **CMakeLists.txt** under `op_host/` generates the aclnn invocation code and compiles the various Host-side libraries:

1. Use **npu\_op\_code\_gen** to generate the aclnn single-operator invocation code, the prototype definition code required for graph integration, and so on.
2. For the single-operator invocation scenario, use **npu\_op\_library** to compile the aclnn single-operator invocation library.
3. For the operator graph integration scenario, use **npu\_op\_library** to compile the operator prototype library required for graph integration.
4. Use **npu\_op\_library** to compile the Tiling-related library.
5. Use **npu\_op\_package\_add** to add the Host-side libraries above to the corresponding package.

```cmake
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} ops_srcs)

# 1. Generate the aclnn invocation code and prototype definition code
npu_op_code_gen(
    SRC ${ops_srcs}
    PACKAGE ${package_name}
    OUT_DIR ${ASCEND_AUTOGEN_PATH}
)

# 2. Build the aclnn single-operator invocation library
file(GLOB autogen_aclnn_src ${ASCEND_AUTOGEN_PATH}/aclnn_*.cpp)
set_source_files_properties(${autogen_aclnn_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_opapi ACLNN
    ${autogen_aclnn_src}
)
target_compile_options(cust_opapi PRIVATE -fvisibility=hidden)

# 3. Build the operator prototype library (for graph integration)
file(GLOB proto_src ${ASCEND_AUTOGEN_PATH}/op_proto.cc)
set_source_files_properties(${proto_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_op_proto GRAPH
    ${ops_srcs}
    ${proto_src}
)
target_compile_options(cust_op_proto PRIVATE -fvisibility=hidden)

# 4. Build the Tiling library
file(GLOB fallback_src ${ASCEND_AUTOGEN_PATH}/fallback_*.cpp)
set_source_files_properties(${fallback_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_optiling TILING
    ${ops_srcs}
    ${fallback_src}
)
target_compile_options(cust_optiling PRIVATE -fvisibility=hidden)

# 5. Add the Host-side libraries to the package
npu_op_package_add(${package_name}
    LIBRARY
        cust_optiling
        cust_opapi
        cust_op_proto
)
```

**3. Kernel-side CMakeLists.txt**

The **CMakeLists.txt** under `op_kernel/` configures the kernel compilation options, specifies the source code, and compiles the kernel library:

1. Use **npu\_op\_kernel\_options** to add [operator compilation options](#custom-compilation-options-advanced).
2. Use **npu\_op\_kernel\_sources** to specify the operator-specific directory and the source files to compile.
   - If the operator source files are not placed flat in the `SRC_BASE` directory (set through `npu_op_kernel_library`), you can use `KERNEL_DIR` to specify a particular directory.
   - If the kernel implementation cpp file of the operator needs a custom name, you must specify both `OP_TYPE` (operator type) and `KERNEL_FILE` (kernel implementation cpp file name) to configure the correspondence between them. When not configured, the kernel implementation cpp file name and OpType must follow the [conversion rules](../appendix/naming_conversion_table.md).

3. Use **npu\_op\_kernel\_library** to compile the kernel library.
4. Use **npu\_op\_package\_add** to add the kernel-side library above to the corresponding package.

```cmake
# 1. Set kernel compilation options
npu_op_kernel_options(ascendc_kernels ALL OPTIONS --save-temp-files -g)

# 2. Specify the kernel source code
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom                              # Operator type
    KERNEL_DIR ./                                  # Kernel source directory; all files (including headers) in this directory are packaged into the operator package
    KERNEL_FILE add_custom.cpp                     # Kernel implementation file name
)

# 3. Build the kernel library
npu_op_kernel_library(ascendc_kernels
    SRC_BASE ${CMAKE_SOURCE_DIR}/op_kernel/        # Kernel source root directory
    TILING_LIBRARY cust_optiling                   # Dependent Tiling library
)

# 4. Add the kernel library to the package
npu_op_package_add(${package_name}
    LIBRARY ascendc_kernels
)
```

The source declaration in the example takes effect for all targets configured in the project by default. To restrict the scope, you can add the `SOC_SERIES` parameter as described in [CMake Function Reference](../appendix/cmake_function_reference.md#npu_op_kernel_sources). In the example, the kernel implementation file is named `add_custom.cpp`, so both `OP_TYPE` and `KERNEL_FILE` are specified in `npu_op_kernel_sources`. If you want to scan the kernel source by directory, you can use `KERNEL_DIR ./` instead; in this case `KERNEL_DIR` is relative to the subsequent `SRC_BASE` in `npu_op_kernel_library`.

### Directory Structure Organized by Operator

When the project contains multiple operators and the operators are highly independent, organizing by operator is easier to maintain — each operator's Host, kernel, and Tiling files are placed in the same directory, and adding a new operator only requires adding an independent subdirectory.

In the following example, the Host source files of all operators are listed centrally in the top-level CMakeLists.txt, and the kernel source information of each operator is declared through `npu_op_kernel_sources`. Code generation, compilation, and packaging are still completed by `npu_op_code_gen`, `npu_op_library`, `npu_op_kernel_library`, and `npu_op_package_add`.

**1. Directory structure**

The following takes three operators, AddCustom, AddCustom2, and AddCustom3, as an example:

```text
add_custom/
├── add_custom.cpp           # Host-side prototype definition, shape inference, and Tiling implementation
├── add_custom_kernel.cpp    # Kernel implementation
└── add_custom_tiling.h      # Tiling data structure definition
add_custom2/
├── add_custom2.cpp
├── add_custom2_kernel.cpp
└── add_custom2_tiling.h
add_custom3/
├── add_custom3.cpp
├── add_custom3_kernel.cpp
└── add_custom3_tiling.h
```

**2. Top-level CMakeLists.txt**

The top-level CMakeLists.txt sets up the build environment, defines the package form, declares the Host/kernel files of each operator, and completes packaging of the Host-side libraries, kernel-side libraries, and the operator package.

```cmake
cmake_minimum_required(VERSION 3.19.0)
project(opp)

# Set default configuration before loading ASC; can be overridden via the command line or a preset.
set(ASCEND_SOC_SERIES "ascendxxx" CACHE STRING "AI processor series")
set(vendor_name "customize" CACHE STRING "Operator package vendor")
find_package(ASC REQUIRED)

# vendor_name is used as the vendor identifier of the operator package; npu_op_package defines an operator package target.
set(package_name ${vendor_name})
npu_op_package(${package_name}
    TYPE RUN
    CONFIG
        INSTALL_PATH ${CMAKE_BINARY_DIR}/
)

# 1. Declare the Host source files of all operators.
set(ops_srcs
    ${CMAKE_CURRENT_SOURCE_DIR}/add_custom/add_custom.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/add_custom2/add_custom2.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/add_custom3/add_custom3.cpp
)

# 2. Uniformly generate the aclnn invocation code and prototype definition code.
# npu_op_code_gen must be called before npu_op_kernel_sources,
# because npu_op_kernel_sources depends on the auto-generated file paths set here.
npu_op_code_gen(
    SRC ${ops_srcs}
    PACKAGE ${package_name}
    OUT_DIR ${ASCEND_AUTOGEN_PATH}
)

# 3. Build the aclnn single-operator invocation library.
# After npu_op_code_gen runs, aclnn_*.cpp/aclnn_*.h are generated under ASCEND_AUTOGEN_PATH.
file(GLOB autogen_aclnn_src ${ASCEND_AUTOGEN_PATH}/aclnn_*.cpp)
set_source_files_properties(${autogen_aclnn_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_opapi ACLNN
    ${autogen_aclnn_src}
)
target_compile_options(cust_opapi PRIVATE -fvisibility=hidden)

# 4. Build the operator prototype library (for graph integration).
# The prototype library depends on both the Host source files of each operator and the auto-generated op_proto code.
file(GLOB group_proto_src ${ASCEND_AUTOGEN_PATH}/group_op_proto/*.cc)
file(GLOB proto_src ${ASCEND_AUTOGEN_PATH}/op_proto.cc)
set_source_files_properties(${group_proto_src} PROPERTIES GENERATED TRUE)
set_source_files_properties(${proto_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_op_proto GRAPH
    ${ops_srcs}
    ${group_proto_src}
    ${proto_src}
)
target_compile_options(cust_op_proto PRIVATE -fvisibility=hidden)

# 5. Build the Tiling library.
# The Tiling implementation resides in the Host source files of each operator; fallback_*.cpp is auxiliary code generated by npu_op_code_gen.
file(GLOB fallback_src ${ASCEND_AUTOGEN_PATH}/fallback_*.cpp)
set_source_files_properties(${fallback_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_optiling TILING
    ${ops_srcs}
    ${fallback_src}
)
target_compile_options(cust_optiling PRIVATE -fvisibility=hidden)

# 6. Declare the kernel source information of each operator.
# KERNEL_DIR is relative to SRC_BASE of npu_op_kernel_library below.
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom
    KERNEL_DIR add_custom
    KERNEL_FILE add_custom_kernel.cpp
)
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom2
    KERNEL_DIR add_custom2
    KERNEL_FILE add_custom2_kernel.cpp
)
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom3
    KERNEL_DIR add_custom3
    KERNEL_FILE add_custom3_kernel.cpp
)

# 7. Build the kernel library.
# SRC_BASE is the common source root of all operator directories; TILING_LIBRARY points to the Tiling library built above.
npu_op_kernel_library(ascendc_kernels
    SRC_BASE ${CMAKE_CURRENT_SOURCE_DIR}/
    TILING_LIBRARY cust_optiling
)

# 8. Add the Host-side libraries and kernel library to the operator package to generate the final run package.
npu_op_package_add(${package_name}
    LIBRARY
        cust_optiling
        cust_opapi
        cust_op_proto
        ascendc_kernels
)
```

> [!NOTE] Note
>
> - The example lists the Host source files and kernel function (Kernel) source code information of each operator centrally at the top level to show the call relationships of the `npu_op_*` APIs. If the project has its own directory encapsulation, it is sufficient that the Host source files passed to `npu_op_code_gen`, the `OP_TYPE`/`KERNEL_DIR`/`KERNEL_FILE` passed to `npu_op_kernel_sources`, and the `SRC_BASE` passed to `npu_op_kernel_library` match.
> - `npu_op_kernel_sources` depends on the auto-generated file path set by `npu_op_code_gen`, so it must be called after `npu_op_code_gen`.
> - `OP_TYPE` must be consistent with the OpType in the operator prototype registration. When the kernel function (Kernel) file name is not the file name converted from OpType by default, `KERNEL_FILE` must be explicitly specified.
> - When adding a new operator, you only need to add a new operator subdirectory, append the Host source file in `ops_srcs`, and add a new set of `npu_op_kernel_sources` configuration.

**Key Differences from "Organized by Host/Kernel"**:

- Host source files are listed by operator directory, and `npu_op_code_gen` is called uniformly at the top level.
- Kernel source information is declared by operator directory, and `npu_op_kernel_sources` is called uniformly at the top level after `npu_op_code_gen`.
- `SRC_BASE` points to the common source root of all operator directories, and `KERNEL_DIR` points to the specific operator subdirectory.
- The Host, kernel, and Tiling files of each operator are placed in the same directory.

> For detailed CMake function parameters, see [CMake Function Reference](../appendix/cmake_function_reference.md).

After organizing the build, you can complete operator compilation and deployment by following the three steps in [Basic Process](#basic-process).

## Custom Compilation Options (Advanced)<a id="custom-compile-options"></a><a id="custom-compile-options"></a>

In **CMakeLists.txt**, use `npu_op_kernel_options` to add compilation options for the kernel-side code:

```cmake
npu_op_kernel_options(<target_name> <op_type> [COMPUTE_UNIT <soc_version>... | SOC_SERIES <series>...] OPTIONS ...)
```

**Table 2** Parameter description.

| Parameter Name | Optional/Required | Description |
|---------|----------|---------|
| target_name | Required | Target name of the kernel library (for example, `ascendc_kernels`). |
| op_type | Required | Operator type. Set to `ALL` to apply to all operators. |
| COMPUTE_UNIT | Optional | AI processor model. Applies to all models if not specified. Cannot be used together with `SOC_SERIES`. |
| SOC_SERIES | Optional | AI processor series; input is case-insensitive. Cannot be used together with `COMPUTE_UNIT`. |
| OPTIONS | Required | Custom compilation options, separated by spaces. Supports `--save-temp-files`, `-g`, `-DASCENDC_DEBUG`, and so on. |

**Common examples**:

```cmake
# Keep kernel compilation intermediate artifacts for all operators
npu_op_kernel_options(ascendc_kernels ALL OPTIONS --save-temp-files)

# Enable the AscendC debug macro for a specific operator on a specific model
npu_op_kernel_options(ascendc_kernels AddCustom COMPUTE_UNIT ascendxxxyy OPTIONS -DASCENDC_DEBUG)

# Configure by series using SOC_SERIES, with multiple values separated by spaces
npu_op_kernel_options(ascendc_kernels AddCustom SOC_SERIES Ascendxxx OPTIONS -DASCENDC_DEBUG)
```

> [!NOTE] Note
>
> - Compilation options are configured based on "operator type + AI processor model/series", meaning that different combinations can have different compilation options.
> - If compilation options are configured multiple times for the same operator type + AI processor model/series, the last configuration takes effect.
> - Compilation options applied to ALL and those applied to a single operator take effect simultaneously if there is no conflict; otherwise, the single-operator options take precedence.

The compilation options provided by the Ascend C framework are described below:

- `--tiling_key`: When this option is set, only kernel code related to the specified [TilingKey](../design_and_implementation/multi_branch_strategy.md#compile-selected-tiling-keys) is compiled, to accelerate the build. If no TilingKey is specified, all TilingKeys are compiled by default. When configuring multiple TilingKeys, no spaces are allowed between them. See the example below, where 1 and 2 are TilingKey values.

    ```text
    --tiling_key=1,2
    ```

- For compilation macro switches, see [Built-in Compilation Macro Switches](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md).
- `--op_relocatable_kernel_binary`: When set to true, an additional relinkable binary file is compiled. This option has no effect when not configured or set to false. It is used when a custom operator with Tiling sinking enables SuperKernel; the generated binary allows the operator to directly reuse the binary during SuperKernel compilation, reducing compilation time.
- `--kernel-template-input`: Compiles kernel code related to the specified template parameter combinations, to accelerate the build. For more information, see [Compilation Acceleration — Selective Compilation](./compilation_acceleration.md#selective-compilation).
- `-DFORCE_TILING_CONST_PROPAGATION`: This option enables constant propagation optimization of Tiling data for static-shape scenarios. For complex operators, it can improve static-shape execution performance. It is supported only for custom operator projects and takes effect only when the operator registers the Tiling structure using `BEGIN_TILING_DATA_DEF`; it has no effect when the Tiling structure is defined using standard C++ syntax. See the usage example below:

    ```text
    -DFORCE_TILING_CONST_PROPAGATION
    ```

    This option works as follows: when the operator registers the Tiling structure using `BEGIN_TILING_DATA_DEF`, the custom operator project defines all member variables of that Tiling structure as static constexpr constants, turning the Tiling structure into a static constant class. Because the constants are marked at the front end, the compiler performs more thorough constant folding and optimization based on the Tiling data.
    
    This option imposes constraints on operator coding and is not supported in the following cases:

  1. Operator code must not define non-const objects of the Tiling structure or assign values to members of a Tiling object; otherwise, a compilation error occurs because static constants cannot be reassigned.

  2. Operator code must not perform `reinterpret_cast<OtherType*>(tiling_data)`, otherwise unexpected results occur. This is because all members of the Tiling structure are constants, so an object of this type has no storage and its size is always 1 byte; applying `reinterpret_cast` to `tiling_data` produces undefined behavior.

    The reason this option has no effect when the Tiling structure is defined using standard C++ syntax is that when the operator defines the Tiling structure as static constexpr, the Tiling data is unavailable and the Tiling structure members cannot be initialized at definition time.

- **--save-temp-files**: This option retains temporary files generated during kernel-side compilation. During compilation, different `kernel.o` builds are triggered based on combinations of factors such as chip type and input/output dtype/format. Enabling this option lets you inspect the compilation process of each `kernel.o` to help locate issues.

    After adding this compilation option and building the project, you can inspect intermediate files such as the kernel source code and compilation commands actually used in the `build/op_kernel/<OpType>_<soc>/kernel_*/kernel_meta_*/kernel_meta` directory, where `<OpType>` denotes the operator type and `<soc>` denotes the target chip type for compilation.

## Related Documents

- [Single-Operator API Call](../invocation/single_operator_api_call.md): Call a compiled and deployed operator.
- [Multi-Operator Package Organization](./multi_operator_package.md): Recommendations on whether to split operator packages.
- [Operator Dynamic and Static Library Compilation](./dynamic_static_lib_compilation.md): Dynamic/static library compilation methods.
- [Compilation Debugging](./compilation_debug.md): View actual compilation commands, retain intermediate artifacts, and diagnose common errors.
- [Compilation Acceleration](./compilation_acceleration.md): Build acceleration strategies (selective compilation, caching, incremental compilation, and so on).
- [Simplified Key Binary Configuration JSON](./simplified_key_json_configuration.md): How to configure multiple binaries compiled with custom simplified keys.
- [Cross Compilation](./cross_compilation.md): Cross-platform architecture compilation.
