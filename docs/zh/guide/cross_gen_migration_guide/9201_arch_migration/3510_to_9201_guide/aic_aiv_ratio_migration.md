# mix(1,2)算子兼容模式迁移指导

在9201架构下，AIC:AIV的核配比变更为1:1，无法原生运行mix(1,2)类型的算子。针对3510架构下开发的mix(1,2)算子，本文档说明如何以**兼容模式**在9201架构下进行兼容编译及兼容运行。此兼容模式适用范围如下表所示。

**表1**  兼容模式适用范围

| 适用条件 | 取值 |
|------|------|
| 源架构 | 3510架构 |
| 目标架构 | 9201架构 |
| 适用算子类型 | mix(1,2)类型算子 |

## 兼容模式实现方案概述

在兼容模式下，通过拉起两个1:1的AI Core，让两个Cube核进行同等运算，来完成mix(1,2)类型算子的模拟实现。
其中，相关兼容适配接口如下表所示。设拉起的两个AI Core编号为0、1，用AIC0、AIV0、AIC1、AIV1分别代表两个AI Core内的CUBE核和VEC核。

| 兼容接口 | 适配行为 |
|------|------|
| GetCoreNumAic() | 兼容模式下，返回值为逻辑Cube核数 |
| CrossCoreSetFlag/CrossCoreWaitFlag | 兼容模式下，核间同步接口会通过GM进行软仿实现 |
| DataCopy(UB->L1) | 兼容模式下，在AIV0->AIC0、AIV1->AIC1核内搬运时走硬通路进行搬运；在AIV0->AIC1、AIV1->AIC0跨核搬运时，会通过GM进行中转搬运 |
| LoadData/LoadDataWithTranspose/<br>LoadDataWithSparse/LoadDataWithStride | 兼容模式下，在将数据从L1 Buffer搬入L0 Buffer前，会先从GM中将跨核搬运的UB数据搬入L1 Buffer |
| Fixpipe(L0C->UB) | 兼容模式，在dualDst场景下，AIC0会将前一半数据搬入AIV0，AIC1会将后一半数据搬入AIV1 |
| AtomicAdd | 兼容模式下，在AIC1上不生效 |

在兼容模式下，由于使用了两个1:1的AI Core来实现mix(1,2)类型的算子逻辑，CUBE算力带宽减少为实际CUBE算力带宽的一半；且核间同步、DataCopy(UB->L1)跨核搬运接口使用了GM进行软仿实现，无法达到9201架构下的理论极致性能。若追求算子的极致性能，推荐按照9201原生的1:1核配比进行算子改写。

## 迁移步骤

- 步骤一：确认目标芯片范围

    当前，mix(1,2)算子兼容模式仅在9201架构上支持。在其他架构芯片上无法使用此兼容模式。

- 步骤二：兼容模式编译

    将目标架构切换为9201，并在编译选项中添加兼容模式宏。以融合编译场景的CMakeLists.txt为例：

    ```cmake
    ...
    target_compile_options(demo PRIVATE
        # 目标架构切换为9201
        $<$<COMPILE_LANGUAGE:ASC>:--npu-arch=dav-9201>
        # 开启兼容模式
        $<$<COMPILE_LANGUAGE:ASC>:-DASCEND_OP_COMPATIBILITY_MODE=1>
    )
    ```

    对于自定义算子工程，Host侧与Kernel侧的编译配置均需添加兼容模式宏：

    ```cmake
    ...
    # kernel侧开启兼容编译
    npu_op_kernel_options(ascendc_kernels MatmulCustom
                    OPTIONS -DASCEND_OP_COMPATIBILITY_MODE=1
    )
    # host侧开启兼容编译
    target_compile_options(op_host_object PRIVATE
        -DASCEND_OP_COMPATIBILITY_MODE=1
        )
    ```

    除新增编译选项外，还需通过算子原型注册接口（[AddConfig](../../../../api/Utils-API/prototype_register_management/OpAICoreDef/AddConfig.md)）注册算子支持的AI处理器型号以及相关的配置信息。

- 步骤三：运行时设置环境变量

    ```bash
    export ASCEND_OP_COMPATIBILITY_MODE=1
    ```

    编译选项与环境变量**必须同时开启**。仅开启编译选项时，算子会触发设备侧断言中断；仅设置环境变量时，算子无法正常编译运行。

## 约束与注意事项

- 兼容模式仅支持mix(1,2)类型算子在9201架构下的兼容编译及运行。非9201架构下的兼容编译会出现拦截报错；针对9201架构下的非mix(1,2)类型算子，兼容编译及兼容运行不生效。
- 兼容模式下，mix(1,2)类型算子需要用户显式标记算子类型。在融合编译场景下，可通过`__mix__(1,2)`来进行标记。在自定义算子工程下，可通过`KERNEL_TASK_TYPE_DEFAULT()`或算子模板注册的方式`ASCENDC_TPL_SHARED_KERNEL_TYPE_SEL()`的方式来进行标记。相关使用方式及约束请参考[设置核函数（Kernel）类型](../../../../api/SIMD-API/basic_api/tool_interface/execution_mode/set_Kernel_type.md)及[模板参数定义](../../../../api/Utils-API/Tiling_template_programming/template_params_definition.md)。
- 兼容模式暂不支持NPU Sim仿真及CPU_DEBUG模式。
- 兼容模式下，由于实际使用CUBE核数量比原生mix(1,2)算子多一个，在使用printf、DumpTensor、assert等维测接口时，在两个CUBE上会同等运行，打印同等数据或信息。
- 兼容模式下，通过两个1:1的AI Core来进行mix(1,2)模式的模拟，存在核间依赖，在使用时numBlock数不允许超过实际物理核数的一半。
- 兼容模式下，会出现性能下降现象。若追求极致性能，建议按9201架构原生架构进行迁移适配。

## 常见异常场景

**表2**  常见异常场景

| 场景 | 报错/现象 | 处理方式 |
|------|----------|---------|
| 在非9201芯片上使用兼容模式编译选项 | 编译报错：兼容模式仅支持9201架构 | 确认目标芯片为9201架构后重试 |
| 在9201上编译mix(1,2)算子未开启兼容模式 | 编译报错：mix(1,2)类型算子在当前芯片上必须以兼容模式编译 | 添加`-DASCEND_OP_COMPATIBILITY_MODE=1`编译选项后重试 |
| 编译开启兼容模式但运行时未设置环境变量 | 运行时出现断言报错 | 设置`export ASCEND_OP_COMPATIBILITY_MODE=1`后重试 |
| 非mix(1,2)类型算子开启兼容模式 | 无编译及运行报错，编译选项不生效 | 无需处理 |
