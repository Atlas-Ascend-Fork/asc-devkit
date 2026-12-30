# 算子编译迁移指导

进行算子编译时，开发者需要感知不同架构、不同的AI处理器型号。

- 异构编译场景，开发者使用命令行或者编写CMake文件进行编译的情况，需要手动修改NPU架构版本号或者AI处理器型号。以修改NPU架构版本号为例，更改编译命令行或编译工程CMakeLists.txt文件中的--npu-arch配置，示例如下：

    ```cmake
    target_compile_options(demo PRIVATE
        # Ascend 960DT使用dav-9201
        $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=dav-9201>
    )
    ```

    完成`--npu-arch`配置后，迁移过程中还可根据算子实现、目标架构和编译场景按需配置其他内置编译宏开关。相关开关的适用范围、使用约束和配置方式请参考[内置编译宏开关](../../../programming_guide/language_extension/simd_builtin_keywords.md)。

- 对于使用msOpGen工具生成的标准自定义算子工程，会在算子工程目录下自动生成编译配置项文件CMakePresets.json，并自动填充ASCEND\_COMPUTE\_UNIT字段。开发者需要在算子原型定义时，通过AddConfig接口注册算子支持的AI处理器型号以及相关的配置信息。AddConfig接口原型如下：soc参数表示AI处理器型号，aicore\_config表示其他配置信息。

    ```cpp
    void AddConfig(const char *soc);
    void AddConfig(const char *soc, OpAICoreConfig &aicore_config);
    ```

    通过该接口注册AI处理器型号的样例如下，ascendxxx填写规则请参考算子工程目录下编译配置项文件CMakePresets.json中的ASCEND\_COMPUTE\_UNIT字段，该字段取值会在使用msOpGen创建工程时自动填充。

    ```cpp
    namespace ops {
    class AddCustom : public OpDef {
    public:
        AddCustom(const char* name) : OpDef(name)
        {
            // 将ascendxxx更换为对应芯片版本
            this->AICore().AddConfig("ascendxxx");
        }
    };
    OP_ADD(AddCustom);
    } // namespace ops
    ```

- Device侧代码通过`__NPU_ARCH__`编译宏进行架构隔离：Ascend 960DT系列产品（9201）与Ascend 950PR&950DT系列产品（3510）隔离的示例：

    ```cpp
    #if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
        // Ascend 950PR&950DT系列产品专属逻辑
    #elif defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)
        // Ascend 960DT系列产品逻辑
    #endif
    ```

- 新增编译参数：

    | 编译参数 | 取值 | 说明 |
    |----------|------|------|
    | ASCEND_OP_COMPATIBILITY_MODE | 1/0 | MIX核配比1:2兼容模式，0表示关闭；1表示开启。运行时还需设置同名环境变量，详见[mix(1,2)算子兼容模式迁移指导](./aic_aiv_ratio_migration.md)。 |
    | early-start-enable | true/false | EarlyStart能力：开启后由编译器自动处理。 |
    | cce-aicore-scalar-init-stack-enable | true/false | Kernel入口初始化堆栈代码（对所有Cache写0）：设置为true（默认）触发，设置为false时不触发。 |

- Host侧通过`SocVersion`进行型号隔离，配合Tiling模板编程`<<<>>>`直调实现一套代码多平台运行，具体参考[多分支策略](../../../programming_guide/advanced_programming/aclnn_operator_development/design_and_implementation/multi_branch_strategy.md)。
