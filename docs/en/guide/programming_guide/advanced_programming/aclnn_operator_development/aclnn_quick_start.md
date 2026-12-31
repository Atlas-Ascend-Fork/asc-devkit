# Quick Start for Aclnn Operator Engineering Development

<!-- md-trans-meta sourceCommit=a8ff1d9eac1d83876a5f8433901edfaa930ef351 translatedAt=2026-12-07T04:42:00.119Z pushedAt=2026-12-28T11:32:46.853Z nl=2 -->

This document covers the basics. Using a complete AddCustom operator example, it walks you through the step-by-step process of creating the project directory, writing the operator implementation and CMakeLists.txt, and then compiling, deploying, and verifying the operator through a single-operator API call.

<img src="../../../figures/end_to_end_operator_development_process.png" alt="" width="600px" height="225px">

## Prerequisites

### Compilation Toolchain

Before you begin, ensure that the following tools are installed on your system:

| Tool | Recommended Version | Description |
|------|-------------|------|
| CMake | ≥ 3.19 | Build system generator. |
| GCC / G++ | ≥ 7.5 | C++ compiler. |
| Python | Consistent with the environment requirements of the CANN version in use | Dependency for CANN code generation and operator compilation. |
| Make | — | Build execution tool. |

You can check the tool versions by running the following commands:

```bash
cmake --version
g++ --version
python3 --version
make --version
```

### CANN Environment Variables

Both compilation and running depend on the environment variables provided by CANN. Before starting any step, load the environment variables first:

```bash
source /usr/local/Ascend/cann/set_env.sh
```

> You need to run this command again each time you open a new terminal. This is not repeated in the subsequent steps.

## Quick Start Process

### Step Overview

| Step | Content |
|------|------|
| Step 1 | Analyze the operator. |
| Step 2 | Create a project directory. |
| Step 3 | Write the shared tiling data structure. |
| Step 4 | Write the kernel-side code. |
| Step 5 | Write the host-side prototype, inference function, and tiling implementation. |
| Step 6 | Write the three **CMakeLists.txt** files. |
| Step 7 | Perform build and deployment. |
| Step 8 | Create a call project and verify the operator. |

### Analyzing the Operator

This example implements the AddCustom operator, which performs element-wise addition of two input tensors x and y with the same shape and float16 data type to produce an output tensor z with the same shape and data type, that is, z = x + y.

### Creating a Project Directory<a id="create-project"></a>

The directory structure and CMakeLists.txt of a custom operator project are written directly by the developer. The CANN software package provides the `npu_op_*` series of interfaces in the form of CMake modules, which are used to declare the operator package, generate aclnn single-operator invocation code, and build the Host-side and kernel-side libraries.

>[!NOTE] Note
> In addition to writing CMakeLists.txt manually, you can also use the msOpGen tool to generate a custom operator project skeleton. For details, see [msOpGen Quick Start](https://gitcode.com/Ascend/msopgen/blob/26.3.0/docs/en/quick_start/msopgen_quick_start.md). The following steps in this document all use manually written CMakeLists.txt as an example.

First, create the project directory:

```bash
mkdir -p AddCustom/op_host AddCustom/op_kernel
cd AddCustom
```

At this point, both `op_host` and `op_kernel` are empty directories. The following sections will create and write the files one by one. Once complete, the project structure is as follows:

```text
AddCustom
├── CMakeLists.txt            // [To be created] Project CMakeLists.txt
├── op_host                   // Host-side implementation files
│   ├── add_custom.cpp        // [To be created] Operator prototype registration and Tiling implementation
│   └── CMakeLists.txt        // [To be created]
└── op_kernel                 // Kernel-side implementation files
    ├── add_custom.cpp        // [To be created] Operator code implementation
    ├── add_custom_tiling.h   // [To be created] Tiling data structure definition
    └── CMakeLists.txt        // [To be created]
```

### Writing the Shared Tiling Data Structure<a id="modify-tiling-and-host-side-implementation"></a>

Tiling is responsible for passing scheduling information (such as the total data volume and the number of blocks) from the Host side to the kernel side for execution. The Tiling data structure is defined in `op_kernel/add_custom_tiling.h` and is referenced by both the Host and the kernel.

Create `op_kernel/add_custom_tiling.h` and define the TilingData structure using standard C++ syntax:

```cpp
#ifndef ADD_CUSTOM_TILING_H
#define ADD_CUSTOM_TILING_H
#include <cstdint>

struct AddCustomTilingData {
    uint32_t totalLength;  // Total amount of data to compute
    uint32_t tileNum;      // Total number of data blocks
};
#endif // ADD_CUSTOM_TILING_H
```

### Write the Kernel-Side Code<a id="modify-kernel-side-code"></a>

Create `op_kernel/add_custom.cpp` and write the complete operator computation implementation:

```cpp
#include "kernel_operator.h"
#include "add_custom_tiling.h"

constexpr int32_t BUFFER_NUM = 2;
constexpr uint32_t STATIC_TILE_LENGTH = 128;

template <uint32_t tileLength>
class KernelAdd {
public:
    __aicore__ inline KernelAdd() {}
    __aicore__ inline void Init(
        __gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z, uint32_t totalLength, uint32_t tileNum)
    {
        ascendc_assert(tileNum != 0, "tileNum can not be zero.\n");
        this->blockLength = totalLength / AscendC::GetBlockNum();
        this->tileNum = tileNum;
        uint32_t runtimeTileLength = this->blockLength / tileNum / BUFFER_NUM;
        ascendc_assert(runtimeTileLength == tileLength, "runtime tileLength must match template tileLength.\n");

        xGm.SetGlobalBuffer((__gm__ DTYPE_X*)x + this->blockLength * AscendC::GetBlockIdx(), this->blockLength);
        yGm.SetGlobalBuffer((__gm__ DTYPE_Y*)y + this->blockLength * AscendC::GetBlockIdx(), this->blockLength);
        zGm.SetGlobalBuffer((__gm__ DTYPE_Z*)z + this->blockLength * AscendC::GetBlockIdx(), this->blockLength);
    }
    __aicore__ inline void Process()
    {
        int32_t loopCount = this->tileNum * BUFFER_NUM;

        AscendC::LocalMemAllocator<AscendC::Hardware::UB> ubAllocator;
        AscendC::LocalTensor<DTYPE_X> xLocal = ubAllocator.Alloc<DTYPE_X, tileLength>();
        AscendC::LocalTensor<DTYPE_Y> yLocal = ubAllocator.Alloc<DTYPE_Y, tileLength>();
        AscendC::LocalTensor<DTYPE_Z> zLocal = ubAllocator.Alloc<DTYPE_Z, tileLength>();

        AscendC::SetFlag<AscendC::HardEvent::V_MTE2>(EVENT_ID0);
        AscendC::SetFlag<AscendC::HardEvent::MTE3_V>(EVENT_ID0);

        for (int32_t i = 0; i < loopCount; i++) {
            AscendC::WaitFlag<AscendC::HardEvent::V_MTE2>(EVENT_ID0);

            AscendC::DataCopy(xLocal, xGm[i * tileLength], tileLength);
            AscendC::DataCopy(yLocal, yGm[i * tileLength], tileLength);

            AscendC::SetFlag<AscendC::HardEvent::MTE2_V>(EVENT_ID0);
            AscendC::WaitFlag<AscendC::HardEvent::MTE2_V>(EVENT_ID0);

            AscendC::WaitFlag<AscendC::HardEvent::MTE3_V>(EVENT_ID0);

            AscendC::Add(zLocal, xLocal, yLocal, tileLength);

            AscendC::SetFlag<AscendC::HardEvent::V_MTE2>(EVENT_ID0);
            AscendC::SetFlag<AscendC::HardEvent::V_MTE3>(EVENT_ID0);
            AscendC::WaitFlag<AscendC::HardEvent::V_MTE3>(EVENT_ID0);

            AscendC::DataCopy(zGm[i * tileLength], zLocal, tileLength);

            AscendC::SetFlag<AscendC::HardEvent::MTE3_V>(EVENT_ID0);
        }

        AscendC::WaitFlag<AscendC::HardEvent::V_MTE2>(EVENT_ID0);
        AscendC::WaitFlag<AscendC::HardEvent::MTE3_V>(EVENT_ID0);
    }

private:
    AscendC::GlobalTensor<DTYPE_X> xGm;
    AscendC::GlobalTensor<DTYPE_Y> yGm;
    AscendC::GlobalTensor<DTYPE_Z> zGm;
    uint32_t blockLength;
    uint32_t tileNum;
};

extern "C" __global__ __aicore__ void add_custom(
    __gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z, __gm__ uint8_t* workspace, __gm__ uint8_t* tiling)
{
    AscendC::InitSocState();

    REGISTER_TILING_DEFAULT(AddCustomTilingData);  // Register the TilingData structure type
    GET_TILING_DATA(tilingData, tiling);           // Deserialize the tiling parameter into a structure instance

    KernelAdd<STATIC_TILE_LENGTH> op;
    op.Init(x, y, z, tilingData.totalLength, tilingData.tileNum);
    op.Process();

    AscendC::PipeBarrier<PIPE_ALL>();
}
```

The code above manually manages UB memory and the pipeline synchronization between data movement and computation (`SetFlag`/`WaitFlag`) based on `BUFFER_NUM` (the number of double buffers) and the template parameter `STATIC_TILE_LENGTH` (the compile-time tile length). `DTYPE_X`/`DTYPE_Y`/`DTYPE_Z` are generated at build time based on the input/output data types registered in the Host prototype below. The assertion in `Init` requires `totalLength` to satisfy `totalLength / GetBlockNum() / tileNum / BUFFER_NUM == STATIC_TILE_LENGTH`, that is, the total data volume must be consistent with `NUM_BLOCKS` and `TILE_NUM` in the Host-side Tiling and with `BUFFER_NUM` and `STATIC_TILE_LENGTH` here. When invoking the operator, set the data scale according to this relationship. For details, see [Kernel-Side Operator Implementation](./design_and_implementation/kernel_operator_implementation.md).

### Writing the Host-Side Implementation

This example uses Atlas A2 products as an illustration. Please replace `ascendxxx` in `AddConfig` here and in the CMake configuration with the actual build target as described in [Build Target Configuration](#target-configuration).

Create `op_host/add_custom.cpp`, which contains three parts: the Tiling function in `namespace optiling`, the InferShape/InferDataType implementation in `namespace ge`, and the operator prototype registration in `namespace ops`.

```cpp
#include "../op_kernel/add_custom_tiling.h"
#include "register/op_def_registry.h"

namespace optiling {
const uint32_t NUM_BLOCKS = 8;
const uint32_t TILE_NUM = 8;

static ge::graphStatus TilingFunc(gert::TilingContext *context)
{
    uint32_t totalLength = context->GetInputShape(0)->GetOriginShape().GetShapeSize();
    context->SetSimdNumBlocks(NUM_BLOCKS);

    AddCustomTilingData *tiling = context->GetTilingData<AddCustomTilingData>();
    tiling->totalLength = totalLength;
    tiling->tileNum = TILE_NUM;

    size_t *currentWorkspace = context->GetWorkspaceSizes(1);
    currentWorkspace[0] = 0;

    return ge::GRAPH_SUCCESS;
}
} // namespace optiling

namespace ge {
static graphStatus InferShape(gert::InferShapeContext *context)
{
    const gert::Shape *xShape = context->GetInputShape(0);
    gert::Shape *zShape = context->GetOutputShape(0);
    *zShape = *xShape;
    return GRAPH_SUCCESS;
}

static graphStatus InferDataType(gert::InferDataTypeContext *context)
{
    const auto inputDataType = context->GetInputDataType(0);
    context->SetOutputDataType(0, inputDataType);
    return ge::GRAPH_SUCCESS;
}
} // namespace ge

namespace ops {
class AddCustom : public OpDef {
public:
    explicit AddCustom(const char *name) : OpDef(name)
    {
        this->Input("x").ParamType(REQUIRED).DataType({ge::DT_FLOAT16}).Format({ge::FORMAT_ND});
        this->Input("y").ParamType(REQUIRED).DataType({ge::DT_FLOAT16}).Format({ge::FORMAT_ND});
        this->Output("z").ParamType(REQUIRED).DataType({ge::DT_FLOAT16}).Format({ge::FORMAT_ND});

        this->SetInferShape(ge::InferShape).SetInferDataType(ge::InferDataType);
        this->AICore()
            .SetTiling(optiling::TilingFunc)
            .AddConfig("ascendxxx");  // Replace ascendxxx with the corresponding AI processor series, consistent with ASCEND_SOC_SERIES in CMake
    }
};
OP_ADD(AddCustom);
} // namespace ops
```

> The code above shows the basic way to write the Tiling function in [Host-Side Tiling Implementation](./design_and_implementation/host_tiling_implementation.md) and the registration method of `OpDef` in [Operator Prototype Definition](./design_and_implementation/operator_prototype_definition.md).

### Writing CMakeLists.txt

#### Configuring the Build Target<a id="target-configuration"></a>

Both the CMake and the Host prototype in this example use `ascendxxx` as the build target. Before use, replace both occurrences with the actual build target; when configuring multiple targets, the Host prototype should call `AddConfig` separately for each target. The actual supported range depends on the installed CANN version. For the values corresponding to each product, see Table 1 in [Product Form Description](https://www.hiascend.com/document/detail/en/AscendFAQ/ProduTech/productform/hardwaredesc_0001.html).

`ASCEND_SOC_SERIES` is used to select the build target and supports single or multiple values; input is case-insensitive. For more configuration methods and notes on using `ASCEND_COMPUTE_UNIT` in existing projects, see [Compilation Configuration](./compilation_and_deployment/basic_process.md#compile-configuration).

#### Writing the Top-Level File

Create `CMakeLists.txt` in the project root directory and save the following complete content, which declares the operator package and adds the `op_host` and `op_kernel` subdirectories:

```cmake
cmake_minimum_required(VERSION 3.19.0)
project(AddCustom)

# Configure the build target before loading ASC. The CACHE default values can be overridden with cmake -D or a preset.
if(NOT DEFINED ASCEND_COMPUTE_UNIT)
    set(ASCEND_SOC_SERIES "ascendxxx" CACHE STRING "AI processor series")
endif()
set(vendor_name "customize" CACHE STRING "Operator package vendor")

# Find the ASC CMake modules provided by the CANN software package
find_package(ASC REQUIRED)

npu_op_package(${vendor_name}
    TYPE RUN                           # Build artifact form: RUN/STATIC/SHARED
    CONFIG
        INSTALL_PATH ${CMAKE_BINARY_DIR}/
)

add_subdirectory(op_host)
add_subdirectory(op_kernel)
```

#### Writing the Host-Side Build File

Create `CMakeLists.txt` in the `op_host` directory and save the following complete content, which generates the aclnn invocation code and builds the Host-side libraries:

```cmake
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} ops_srcs)

npu_op_code_gen(
    SRC ${ops_srcs}
    PACKAGE ${vendor_name}
    OUT_DIR ${ASCEND_AUTOGEN_PATH}
)

file(GLOB autogen_aclnn_src ${ASCEND_AUTOGEN_PATH}/aclnn_*.cpp)
set_source_files_properties(${autogen_aclnn_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_opapi ACLNN
    ${autogen_aclnn_src}
)

file(GLOB fallback_src ${ASCEND_AUTOGEN_PATH}/fallback_*.cpp)
set_source_files_properties(${fallback_src} PROPERTIES GENERATED TRUE)
npu_op_library(cust_optiling TILING
    ${ops_srcs}
    ${fallback_src}
)

npu_op_package_add(${vendor_name}
    LIBRARY
        cust_optiling
        cust_opapi
)
```

#### Writing the Kernel-Side Build File

Create `CMakeLists.txt` in the `op_kernel` directory and save the following complete content, which specifies the kernel source code and configures compilation:

```cmake
npu_op_kernel_sources(ascendc_kernels
    OP_TYPE AddCustom
    KERNEL_DIR ./                                  # Kernel source directory; all files (including headers) in this directory are packaged into the operator package
    KERNEL_FILE add_custom.cpp
)

npu_op_kernel_library(ascendc_kernels
    SRC_BASE ${CMAKE_CURRENT_SOURCE_DIR}
    TILING_LIBRARY cust_optiling
)

npu_op_package_add(${vendor_name}
    LIBRARY ascendc_kernels
)
```

> For the complete parameter descriptions of the `npu_op_*` interfaces used in the three CMakeLists.txt files above, see [CMake Function Reference](./appendix/cmake_function_reference.md).

### Build

The current terminal is still in the `AddCustom` project root directory created earlier. After confirming that all files are saved, run the following:

```bash
cmake -S . -B build
cmake --build build --target binary package --parallel 8
```

After a successful build, the build artifacts are output to the `build` directory, which contains the operator installation package in `.run` format.

> For more options such as compilation configuration options and dynamic/static library compilation, see [Operator Project Compilation](./compilation_and_deployment/basic_process.md).

### Deployment

In the operator project root directory, install the build artifacts to the CANN directory:

```bash
./build/custom_opp_*.run
```

After installation, the operator libraries and header files are deployed to `$ASCEND_OPP_PATH/vendors/customize/`:

```text
customize
├── op_api        // Single-operator API header files and dynamic library (aclnn_*.h, libcust_opapi.so)
├── op_impl       // Kernel binary (.o) and Tiling dynamic library
├── scripts       // Operator package maintenance scripts
└── version.info  // Version information
```

Set the path of the single-operator API library deployed by the custom operator package:

```bash
export LD_LIBRARY_PATH=/usr/local/Ascend/cann/opp/vendors/customize/op_api/lib/:${LD_LIBRARY_PATH}
```

> `LD_LIBRARY_PATH` is used to set the list of search paths when loading dynamic libraries. For more options such as operator package deployment paths and multi-version management, see [Operator Package Deployment](./compilation_and_deployment/basic_process.md).

### Calling the Operator

Create a separate verification project in the same directory as the operator project; run the following commands from the `AddCustom` root directory:

```bash
mkdir -p ../AddCustomTest
cd ../AddCustomTest
```

Save the subsequent `main.cpp` and `CMakeLists.txt` in this directory. The directory structure is as follows:

```text
AddCustomTest
├── CMakeLists.txt          // Build configuration
└── main.cpp                // Invocation verification code
```

#### Writing main.cpp

```cpp
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "acl/acl.h"
#include "aclnn/aclnn_base.h"
#include "aclnn_add_custom.h"

#define CHECK_ACL(call) \
    do { \
        aclnnStatus status = (call); \
        if (status != ACL_SUCCESS) { \
            printf("ACL Error: %d at %s:%d\n", status, __FILE__, __LINE__); \
            return -1; \
        } \
    } while (0)

#define CHECK_RTL(call) \
    do { \
        aclError err = (call); \
        if (err != ACL_SUCCESS) { \
            printf("ACL RT Error: %d at %s:%d\n", err, __FILE__, __LINE__); \
            return -1; \
        } \
    } while (0)

int main()
{
    // 1. Initialize ACL
    CHECK_ACL(aclnnInit(nullptr));

    const int32_t deviceId = 0;
    CHECK_RTL(aclrtSetDevice(deviceId));

    aclrtStream stream = nullptr;
    CHECK_RTL(aclrtCreateStream(&stream));

    // 2. Prepare the input data. The shape must be consistent with NUM_BLOCKS, TILE_NUM, BUFFER_NUM,
    //    and STATIC_TILE_LENGTH on the kernel side (8*8*2*128=16384 in this example), and the data
    //    type must match DT_FLOAT16 registered in the operator prototype
    const std::vector<int64_t> shape = {8, 2048};
    const int64_t count = shape[0] * shape[1];
    size_t bufferSize = count * sizeof(aclFloat16);

    std::vector<aclFloat16> input0Host(count);
    std::vector<aclFloat16> input1Host(count);
    std::vector<aclFloat16> outputHost(count, aclFloatToFloat16(0.0f));

    for (int64_t i = 0; i < count; i++) {
        input0Host[i] = aclFloatToFloat16(static_cast<float>(i % 100));
        input1Host[i] = aclFloatToFloat16(static_cast<float>(i % 100));
    }

    // 3. Allocate device memory
    void *input0DeviceMem = nullptr;
    void *input1DeviceMem = nullptr;
    void *outputDeviceMem = nullptr;

    CHECK_RTL(aclrtMalloc(&input0DeviceMem, bufferSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_RTL(aclrtMalloc(&input1DeviceMem, bufferSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_RTL(aclrtMalloc(&outputDeviceMem, bufferSize, ACL_MEM_MALLOC_HUGE_FIRST));

    // 4. Copy the input data from the Host to the Device
    CHECK_RTL(aclrtMemcpy(input0DeviceMem, bufferSize, input0Host.data(),
                          bufferSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_RTL(aclrtMemcpy(input1DeviceMem, bufferSize, input1Host.data(),
                          bufferSize, ACL_MEMCPY_HOST_TO_DEVICE));

    // 5. Create tensor descriptors
    // aclCreateTensor parameters: viewDims, viewDimsNum, dataType, stride (nullptr means default contiguous layout),
    //     offset, format, storageDims, storageDimsNum, tensorData
    aclTensor *input0 = aclCreateTensor(shape.data(), shape.size(), ACL_FLOAT16, nullptr, 0,
                                        ACL_FORMAT_ND, shape.data(), shape.size(), input0DeviceMem);
    aclTensor *input1 = aclCreateTensor(shape.data(), shape.size(), ACL_FLOAT16, nullptr, 0,
                                        ACL_FORMAT_ND, shape.data(), shape.size(), input1DeviceMem);
    aclTensor *output = aclCreateTensor(shape.data(), shape.size(), ACL_FLOAT16, nullptr, 0,
                                        ACL_FORMAT_ND, shape.data(), shape.size(), outputDeviceMem);

    // 6. Compute the workspace size and allocate memory
    uint64_t workspaceSize = 0;
    aclOpExecutor *executor = nullptr;
    CHECK_ACL(aclnnAddCustomGetWorkspaceSize(input0, input1, output,
                                             &workspaceSize, &executor));

    void *workspaceDeviceMem = nullptr;
    if (workspaceSize > 0) {
        CHECK_RTL(aclrtMalloc(&workspaceDeviceMem, workspaceSize,
                              ACL_MEM_MALLOC_HUGE_FIRST));
    }

    // 7. Execute the operator
    CHECK_ACL(aclnnAddCustom(workspaceDeviceMem, workspaceSize, executor, stream));

    // 8. Synchronize and wait for execution to complete
    CHECK_RTL(aclrtSynchronizeStream(stream));

    // 9. Copy the output data from the Device back to the Host
    CHECK_RTL(aclrtMemcpy(outputHost.data(), bufferSize, outputDeviceMem,
                          bufferSize, ACL_MEMCPY_DEVICE_TO_HOST));

    // 10. Verify the results
    bool pass = true;
    for (int64_t i = 0; i < count; i++) {
        float expected = aclFloat16ToFloat(input0Host[i]) + aclFloat16ToFloat(input1Host[i]);
        float actual = aclFloat16ToFloat(outputHost[i]);
        if (actual != expected) {
            printf("Error at index %lld: expected %f, got %f\n",
                   static_cast<long long>(i), expected, actual);
            pass = false;
            break;
        }
    }

    if (pass) {
        printf("test pass\n");
    } else {
        printf("test failed\n");
    }

    // 11. Release resources
    aclDestroyTensor(input0);
    aclDestroyTensor(input1);
    aclDestroyTensor(output);
    aclDestroyAclOpExecutor(executor);

    if (workspaceDeviceMem) {
        aclrtFree(workspaceDeviceMem);
    }
    aclrtFree(input0DeviceMem);
    aclrtFree(input1DeviceMem);
    aclrtFree(outputDeviceMem);

    CHECK_RTL(aclrtDestroyStream(stream));
    CHECK_RTL(aclrtResetDevice(deviceId));
    aclnnFinalize();

    return 0;
}
```

#### Writing CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.19)
project(AddCustomTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Skip RPATH settings to avoid failing to find dynamic libraries at runtime
set(CMAKE_SKIP_RPATH TRUE)

add_executable(execute_add_op main.cpp)

set(CANN_INSTALL_PREFIX "/usr/local/Ascend/cann" CACHE PATH "CANN installation path")

# Header file search paths: include CANN base headers and operator API headers
target_include_directories(execute_add_op PRIVATE
    ${CANN_INSTALL_PREFIX}/include
    $ENV{ASCEND_OPP_PATH}/vendors/customize/op_api/include
)

# Library file search paths
target_link_directories(execute_add_op PRIVATE
    ${CANN_INSTALL_PREFIX}/lib64
    $ENV{ASCEND_OPP_PATH}/vendors/customize/op_api/lib
)

# Link dependent libraries
target_link_libraries(execute_add_op PRIVATE
    cust_opapi
    nnopbase
    acl_rt
)

# Output directory
set_target_properties(execute_add_op PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/output
)
```

#### Build and Execution

```bash
# Create the build directory and compile
mkdir -p build && cd build
cmake ../ -DCMAKE_SKIP_RPATH=TRUE
make

# Execution
cd ..
./output/execute_add_op
```

## Success Indicators and Failure Checks

The program outputs the following message, indicating that the end-to-end flow succeeded:

```text
test pass
```

If `test failed`, an ACL Error, or a dynamic library `not found` error is output, check the following:

1. Whether the CANN environment variables have been loaded (`source /usr/local/Ascend/cann/set_env.sh`).
2. Whether the operator has been deployed correctly following the [Deployment](#deployment) steps.
3. Whether the kernel-side and Host-side code are written correctly following [Kernel Code](#modify-kernel-side-code) and [Host Code](#writing-the-host-side-implementation).

## Next Steps

Congratulations on completing the end-to-end development of your first operator! Next, we recommend continuing to learn along the path in [Overview](./overview.md).
