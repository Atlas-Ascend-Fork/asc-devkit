# Adaptation Plugin Development<a name="ZH-CN_TOPIC_0000001741610328"></a>

<!-- npu="950,A3" id1 -->
<!-- md-trans-meta sourceCommit=f0cd7d0161844aa7595c9afb4b13ff5f89f7a7e7 translatedAt=2026-12-07T05:04:20.919Z pushedAt=2026-12-28T11:32:46.867Z nl=2 -->

>[!NOTE] Note 
><!-- npu="A3" id2 -->
>For Atlas A3 products, ONNX framework operator call is not supported.
><!-- end id2 -->
>
><!-- npu="950" id3 -->
>For Ascend 950PR&950DT products, ONNX framework operator call is not supported.
><!-- end id3 -->
<!-- end id1 -->

You can refer to this section to develop the operator adaptation plugin, mapping ONNX framework operators to operators adapted to AI processors (hereinafter referred to as CANN operators), thereby completing the process of invoking Ascend C custom operators from the ONNX framework. If only plugin development is involved, you can also work without relying on a custom operator project. Refer to the custom_op_in_graph sample in [here](https://gitcode.com/cann/cann-samples/tree/master/Samples/0_Introduction) to generate the operator **plugin .so** file, and then specify the path of the .so file through **ASCEND_CUSTOM_OPP_PATH** for use.

After manually creating an operator project following the [Quick Start](../../aclnn_operator_development/aclnn_quick_start.md#create-project), run the following command in the project root directory to create the ONNX framework plugin directory:

```bash
mkdir -p framework/onnx_plugin
```

In this directory, create `leaky_relu_custom_plugin.cc`, write the plugin source code as described below, and create the `CMakeLists.txt` file for each layer. The project structure after completion is as follows:

```text
LeakyReluCustom
├── CMakeLists.txt
├── framework
│   ├── CMakeLists.txt
│   └── onnx_plugin
│       ├── CMakeLists.txt
│       └── leaky_relu_custom_plugin.cc
├── op_host
│   ├── CMakeLists.txt
│   └── ...
└── op_kernel
    ├── CMakeLists.txt
    └── ...
```

**1. Integrate into the top-level build**: Keep the existing package declaration and Host/Kernel subdirectories, and add the following to the CMakeLists.txt in the project root directory, after `npu_op_package`:

```cmake
add_subdirectory(framework)
```

**2. Create `framework/CMakeLists.txt`** and save the following content:

```cmake
add_subdirectory(onnx_plugin)
```

**3. Create `framework/onnx_plugin/CMakeLists.txt`** and save the following content to compile the plugin and add it to the same package as the operator. The `vendor_name` variable is reused from the top-level file in the Quick Start:

```cmake
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} plugin_srcs)
# If the plugin source code uses nlohmann/json (see the header file description below), configure its download and inclusion as well.
# Refer to the NLOHMANN_JSON configuration in the example framework/onnx_plugin/CMakeLists.txt.
npu_op_library(cust_onnx_parsers ONNX_PLUGIN
    ${plugin_srcs}
)
npu_op_package_add(${vendor_name}
    LIBRARY cust_onnx_parsers
)
```

For API parameters, see the [CMake Function Reference](../../aclnn_operator_development/appendix/cmake_function_reference.md#npu_op_library). Framework call also requires the graph prototype library. Follow [Basic Compilation and Deployment Process](../../aclnn_operator_development/compilation_and_deployment/basic_process.md#graph-library) to add the GRAPH library configuration to `op_host/CMakeLists.txt`, then rebuild and install the operator package.

The following describes the development process of the ONNX framework plugin implementation file (**leaky_relu_custom_plugin.cc**).

```cpp
#include "register/register.h"
#include "graph/operator.h"
#include <nlohmann/json.hpp>
namespace domi {
    Status ParseParamByOpFunc(const ge::Operator& op_src, ge::Operator& op_dest) {
        //...
    }
    REGISTER_CUSTOM_OP("OpType")
        .FrameworkType(ONNX) 
        .OriginOpType("OriginOpType")
        .ParseParamsByOperatorFn(ParseParamByOpFunc)   // Register the function for parsing operator attributes
        .ImplyType(ImplyType::TVM);  // Set the Ascend C operator implementation type to TVM
}
```

1. Include the required header files.
   - **register.h**, stored in the **include/register/** directory under the CANN software installation path. Including this header file allows you to use operator registration-related classes and call operator registration-related APIs.
   - **operator.h** (optional), stored in the **include/graph/** directory under the CANN software installation path. Including this header file allows you to use Operator class-related APIs to obtain operator information such as inputs, outputs, and attributes.
   - `json.hpp`, which is used to parse ONNX data definitions and convert the operator parameter definitions from String type to JSON format. For parsing JSON, refer to [the sample's framework/onnx_plugin/CMakeLists.txt](../../../../../../../examples/01_simd_cpp_api/02_features/99_acl_based/00_acl_compilation/custom_op/framework/onnx_plugin/CMakeLists.txt) for downloading and including nlohmann/json.

2. Use the **REGISTER\_CUSTOM\_OP** macro to register the mapping between the CANN operator and the ONNX framework operator. The usage is as follows:
   - REGISTER\_CUSTOM\_OP: Registers a custom operator. OpType is the operator type name and must be consistent with the OpType in [operator prototype registration](../../aclnn_operator_development/design_and_implementation/operator_prototype_definition.md).
   - **FrameworkType**: ONNX indicates that the original framework is ONNX.
   - **OriginOpType**: type of the operator in the original framework. For example, for the custom operator _OpTypeA_ corresponding to ONNX operator library version opset\_version=11, pass "ai.onnx::11::_OpTypeA_". The currently supported ONNX version range is 9\~15.
   - **ParseParamsByOperatorFn\(_ParseParamByOpFunc_\)**: registers the callback function that parses operator parameters and implements the mapping. You need to implement the callback function ParseParamByOpFunc. For details about the implementation, see [3](#li213610403113).
   - **ImplyType**: specifies the implementation mode of the operator. For Ascend C operator implementation, set this parameter to TVM.

3. <a name="li213610403113"></a>Implement the callback function ParseParamByOpFunc. Its function declaration is as follows:

    ```cpp
    Status ParseParamByOpFunc(const ge::Operator& op_src, ge::Operator& op_dest)
    ```

   - **_ParseParamByOpFunc_**: function name, user-defined.
   - **op\_src**: Operator class object defined by the ONNX framework, which contains the custom operator attribute information in the ONNX model. It is derived from the original model file of the ONNX framework.
   - **op\_dest**: CANN operator data structure, which stores operator information.

    Developers need to implement attribute parsing and mapping in the callback function. The specific implementation is as follows:

    In the original ONNX model, attributes are of the repeated message type. For parameters of the repeated message type, you can use the **GetAttr\(const char \*name, ge::AscendString &attr\_value\)** API to obtain the attribute value, then convert the AscendString-type attribute value to the string type, and then convert it to the JSON format for parsing the attribute fields.

    The implementation is as follows:

    ```cpp
    Status ParseOnnxParamsLeakyReluCustom(const ge::Operator& op_src, ge::Operator& op_dest) {
      // trans op_src to op_dest
      // if op_src get required attr failed, need to return Failed
      // if op_src get optional attr failed, need to return Failed or set a default value
      float negative_slope = 0.01f;
      string negative_slope_str;
      AscendString attrs_string;
      // Use the fixed attribute name "attribute" to obtain the attribute in the ONNX operator and assign it to an AscendString object
      if (ge::GRAPH_SUCCESS == op_src.GetAttr("attribute", attrs_string)) {
        // Convert to JSON format
        json attrs = json::parse(attrs_string.GetString());
        for (json attr : attrs["attribute"]) {
          if (attr["name"] == "alpha" && attr["type"] == kTypeFloat) {
            negative_slope_str = attr["f"];  // float type in json has accuracy loss, so we use string type to store it
            negative_slope = atof(negative_slope_str.c_str());
          }
        }
      }
      op_dest.SetAttr("negative_slope", negative_slope);
      return SUCCESS;
    }
    ```

    >[!NOTE] Note 
    >- In the current version, the **GetAttr** and **SetAttr** APIs do not support parsing fields whose data types are double and uint64 in the original file.
    >- When the ATC tool is used to perform model conversion, the acquisition of attributes is not strictly verified. Therefore, when implementing the operator adaptation plugin, if the user fails to call **GetAttr**, it is recommended to add corresponding processing logic based on the actual situation of the operator. For example, for a mandatory attribute, a failure can be returned; for an optional attribute, a default value can be set.
