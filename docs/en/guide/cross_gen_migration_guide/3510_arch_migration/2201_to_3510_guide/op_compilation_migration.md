# Operator Compilation Migration Guide<a name="ZH-CN_TOPIC_0000002503428219"></a>

<!-- md-trans-meta sourceCommit=f0cd7d0161844aa7595c9afb4b13ff5f89f7a7e7 translatedAt=2026-12-07T03:33:19.432Z pushedAt=2026-12-28T11:32:46.786Z nl=2 -->

When compiling operators, developers need to be aware of different architectures and different AI processor models.

- In heterogeneous compilation scenarios where developers compile using the command line or a CMake file, they need to manually modify the NPU architecture version number or the AI processor model. Taking modifying the NPU architecture version number as an example, change the **--npu-arch** configuration in the compilation command line or in the **CMakeLists.txt** file of the compilation project. The following is an example:

    ```cmake
    ...
    
    target_compile_options(demo PRIVATE
        // Replace dav-xxxx with the corresponding NPU architecture version.
        $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=dav-xxxx>
    )
    ```

    After the `--npu-arch` configuration is complete, you can configure other built-in compilation macro switches as needed based on the operator implementation, target architecture, and compilation scenario during migration. For the applicable scope, usage constraints, and configuration methods of the related switches, see [Built-in Compilation Macro Switches](../../../programming_guide/compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#section57020345148).

- For a custom operator project, developers configure the `ASCEND_SOC_SERIES` field in **CMakeLists.txt** (or **CMakePresets.json**); the legacy approach of using `ASCEND_COMPUTE_UNIT` in existing projects is also valid, but the two cannot be configured at the same time. When defining the operator prototype, developers need to register the AI processor models supported by the operator and the related configuration information through the [AddConfig](../../../../api/Utils-API/prototype_register_management/OpAICoreDef/AddConfig.md) API.

    The following is an example of registering an AI processor model through this API. `ascendxxx` should be filled with the build target identifier; refer to the `soc_series` in [Product Form Description](https://www.hiascend.com/document/detail/en/AscendFAQ/ProduTech/productform/hardwaredesc_0001.html).

    ```cpp
    ...
    
    namespace ops {
    class AddCustom : public OpDef {
    public:
        AddCustom(const char* name) : OpDef(name)
        {
            ...
            // Replace ascendXXX with the corresponding chip version.
            this->AICore().AddConfig("ascendxxx");
            
        }
    };
    OP_ADD(AddCustom);
    } // namespace ops
    ```
