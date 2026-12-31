# aclrtcKernelSpecialization

<!-- md-trans-meta sourceCommit=8371e1ab67d0414df09b72aabaf27c3ba4aee718 translatedAt=2026-12-09T04:09:42.416Z pushedAt=2026-12-28T11:35:01.206Z nl=2 -->

## Applicable Products

<!-- npu="950" id3 -->
- Ascend 950PR&950DT products: Supported
<!-- end id3 -->
<!-- npu="A3" id4 -->
- Atlas A3 products: Supported
<!-- end id4 -->
<!-- npu="910b" id5 -->
- Atlas A2 products: Supported
<!-- end id5 -->
<!-- npu="310b" id6 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas inference products AI Core: Not supported
<!-- end id7 -->
<!-- npu="310p" id8 -->
- Atlas inference products Vector Core: Not supported
<!-- end id8 -->
<!-- npu="910" id9 -->
- Atlas training products: Not supported
<!-- end id9 -->

## Description

Performs constant specialization compilation with the specified constant parameters and saves the generated Kernel ELF file to the specified path.

Constant specialization compilation treats parameter values such as Tiling as compile-time constants, enabling the compiler to perform constant propagation, constant folding, and branch elimination. Such optimizations reduce runtime parameter computation and conditional evaluation, and the performance gain is reflected in reduced Scalar execution time.

## Prototype

```cpp
aclError aclrtcKernelSpecialization(const aclrtcKernelSpecRequest *request, const char *outPath)
```

## Parameters

**Table 1**  API parameters

| Parameter | Input/Output | Description |
| :--- | :---: | :--- |
| request | Input | Kernel constant specialization compilation request, which must not be empty. For the configuration requirements of each member, see [Table 2](#table-aclrtc-kernel-spec-request). |
| outPath | Input | Output file path of the specialized Kernel ELF, which must not be a null pointer or an empty string. |

### aclrtcKernelSpecRequest

`aclrtcKernelSpecRequest` is defined in `"acl/acl_rt_compile.h"`.

**Table 2**  Description of aclrtcKernelSpecRequest members<a id="table-aclrtc-kernel-spec-request"></a>

| Parameter | Description |
| :--- | :--- |
| resourceId | Identifier of the constant specialization compilation resource. It takes the `resource_id` from the resource Manifest and must match exactly. It must not be a null pointer or an empty string. The Manifest is the constant specialization compilation resource list generated when the operator package is built. For how to obtain it, see [Generating Kernel Spec Constant Specialization Compilation Resources](../../../guide/programming_guide/advanced_programming/aclnn_operator_development/compilation_and_deployment/basic_process.md#kernel-spec). |
| kernelEntry | Original entry name of the Kernel to be constant-specialized. It takes the `kernel_name` from the resource Manifest and must match exactly. It must not be a null pointer or an empty string. |
| outputKernelEntry | Optional parameter that specifies the Kernel entry name in the compilation output. When `nullptr` or an empty string is passed in, `kernelEntry` is used. The specified name must not contain commas or ASCII control characters, and must not end with `mix_aic` or `mix_aiv`. |
| argsCount | Number of elements in `argsAddr`, including elements occupied by `nullptr`. The subscript of each parameter to be constant-specialized must be less than this value. |
| argsAddr | Data address array, filled in the parameter order of the kernel function (Kernel) specified by `kernelEntry`, with subscripts starting from 0. For the parameters to be constant-specialized specified by the Manifest, fill in the address of their actual data on the Host; other positions can be filled with `nullptr`. |
| argsBytes | Data length array, in bytes, in the same order as `argsAddr`. When the `arg_type` of a parameter to be constant-specialized in the Manifest is `struct` (the default value), fill in the actual data length, which must be greater than 0; when it is `pointer`, the length is specified by the Manifest. If the `arg_type` of all parameters to be constant-specialized is `pointer`, this parameter can be passed as `nullptr`. |
| options | Compilation options appended for this constant specialization compilation. When `optionCount` is 0, `nullptr` can be passed in; when it is greater than 0, an option array must be provided, and each element must point to a non-empty string. |
| optionCount | Number of elements in the `options` array. |
| skOptions | SuperKernel compilation option array, which is not used for linking. Adding `--enable-super-kernel` to the array enables SuperKernel compilation, and the remaining options are used to compile the SuperKernel object. When this option is not set, the other options in the array are ignored. This option can be set only once. When `skOptionCount` is 0, `nullptr` can be passed in. When it is greater than 0, a compilation option array must be provided, and each element must point to a non-empty string. |
| skOptionCount | Number of elements in the `skOptions` array. |
| reserved | Reserved field, which must be set to 0 in the current version. |

## Return Value

aclError is an int variable. For details, see [RTC Error Codes](RTC_error_code.md).

## Constraints

- Currently, constant specialization compilation is supported only for operators called through the aclnn API, and not for Kernels called directly through the `<<<>>>` syntax.
- Currently, constant specialization compilation is not supported for operators that contain optional parameters (Optional).
- Before the call, ensure that the constant specialization compilation resource corresponding to `resourceId` is registered and discoverable by the runtime, that `kernelEntry` exists in the resource, and that the parameter data types and layout are consistent with the constant parameter declaration of the resource.
- `request` and the strings, arrays, and parameter data it references must remain valid and unmodifiable during this synchronous call. After the call returns, the request array and constant parameter buffers can be released. The API does not release this memory on behalf of the caller.
- The readable length of the Host buffer of a parameter to be constant-specialized must not be less than the data length read by the API.
- `resourceId`, `kernelEntry`, `outPath`, and all compilation options must be null-character-terminated strings. When `outputKernelEntry` is specified, this field must also be a null-character-terminated string. The content length of each string must not exceed 1 MiB, and the total content length of all strings must not exceed 4 MiB. The lengths do not include the terminating null character.
- Each compilation option string is passed as a complete parameter and is not split by spaces.
- During the call, the caller must not read or replace the output file specified by outPath.
- The compilation resource must be configured through the [CMake API](../../../guide/programming_guide/advanced_programming/aclnn_operator_development/appendix/cmake_function_reference.md#npu_op_package) before the call and generated when the operator package is built. This API only uses the resource for constant specialization compilation and outputs the generated ELF file.

## Examples

The following snippet shows the constant specialization compilation request configuration of the MatmulCustom sample. MatmulCustom has five Kernel parameters, and only the fifth parameter `tiling` is used as a constant parameter. Before the call, prepare the compilation resource as shown in the sample, obtain `resource_id` and `kernel_name` from its Manifest, and pass them to `resourceId` and `kernelEntry` respectively. Use the Matmul Tiling API to generate Tiling parameters for `M = N = K = 512`, and write them to the `tiling` buffer on the Host through `SaveToBuffer`. In the example, `-g` and `-fno-ident` are passed through `options` to generate debug information and suppress compiler identification information. `outputKernelEntry` names the generated ELF entry `matmul_custom_specialized`. After loading the ELF, obtain the Kernel function by this name through `aclrtBinaryGetFunction`.

```cpp
#include "acl/acl.h"
#include "acl/acl_rt_compile.h"
#include "tiling/tiling_api.h"
#include <array>
#include <cstdio>

aclError SpecializeMatmulCustom(const char* resourceId, const char* kernelEntry, const char* outPath,
    const std::array<uint8_t, sizeof(AscendC::tiling::TCubeTiling)>& tiling)
{
    // Pass in the Host data of only the fifth parameter, and use nullptr as placeholders for the other positions.
    const void* argsAddr[] = {nullptr, nullptr, nullptr, nullptr, tiling.data()};
    const uint64_t argsBytes[] = {0, 0, 0, 0, sizeof(tiling)};

    const char* options[] = {"-g", "-fno-ident"};
    aclrtcKernelSpecRequest request{};
    request.resourceId = resourceId;
    request.kernelEntry = kernelEntry;
    request.outputKernelEntry = "matmul_custom_specialized";
    request.argsCount = 5;
    request.argsAddr = argsAddr;
    request.argsBytes = argsBytes;
    request.options = options;
    request.optionCount = 2;

    aclError ret = aclrtcKernelSpecialization(&request, outPath);
    if (ret != ACL_SUCCESS) {
        std::fprintf(stderr, "aclrtcKernelSpecialization failed: %d\n", ret);
    }
    return ret;
}
```
