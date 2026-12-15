# Tensor API贡献指南

## 概述

Tensor API是一套面向Ascend C算子开发的基础编程接口，使用Tensor和Layout统一描述数据的存储位置、数据类型、尺寸大小和排列规则，并基于这些信息完成数据搬运、矩阵计算和矢量计算，减少开发者手工组织硬件指令参数和数据排布的工作量。

Tensor API的主要特点：

- **Tensor与Layout抽象**：Tensor由Pointer和Layout组成，Pointer表征数据的存储位置和访问方式，Layout表征数据的形状和排布规则。
- **分层组合**：Tensor、Arch、Atom和Algorithm分层组织，Operation、Trait和Params组合表达数据搬运或矩阵计算行为，`copy`和`mmad`作为统一调用入口。

本文档介绍如何为Tensor API新增或修改接口，包括接口设计、代码实现、测试验证、资料编写和合入前的检查要求。

## 开发流程

Tensor API的开发流程主要包括以下步骤：

1. **需求分析**：明确接口功能、适用核心、支持架构、数据类型和底层能力来源。
2. **接口设计**：确定接口原型、命名、参数、枚举、模板约束和错误处理方式。
3. **实现开发**：在公开头文件中声明接口，在内部实现头文件中完成实现，并接入统一入口头文件。
4. **测试验证**：补充Header Checker、UT、必要的runtime验证和资料示例验证。
5. **文档编写**：新增接口资料，更新模块索引、接口列表和总目录。
6. **提交检查**：确认代码、测试和资料内容一致，再按仓库贡献流程提交。

---

## 接口分层

Tensor API的代码分层如下：

| 层级 | 作用 | 主要位置 |
| --- | --- | --- |
| 数据结构层 | Tensor由Pointer和Layout组成，Pointer描述数据的存储位置和访问方式，Layout描述数据的形状和排布规则。 | `include/tensor_api/tensor` |
| Arch层 | 提供数据搬运相关的Operation、Trait、Params，以及矩阵计算、同步控制、缓存控制、原子操作和标量计算等架构接口。 | `include/tensor_api/arch` |
| Atom层 | 将Operation、Trait和可选Params组合为原子对象。 | `include/tensor_api/atom` |
| Algorithm层 | 提供`copy`、`make_copy`、`mmad`和`make_mmad`等统一调用入口。 | `include/tensor_api/algorithm` |
| 工具层 | 提供系统变量、类型判断、调试检查和打印等辅助能力。 | `include/tensor_api/utils` |
| 实验能力层 | 提供尚在演进的矢量计算等能力。 | `include/tensor_api/experimental` |

新增接口时先判断所属层级：

- 如果接口操作Tensor或Layout对象，优先放入数据结构层或Algorithm层。
- 如果接口直接表达架构能力或硬件通路，放入Arch层。
- 如果接口只是组合Operation、Trait和Params，应优先复用Atom层，而不是新增重复入口。
- 如果接口属于调试、类型判断或系统变量查询，放入utils层。
- 只有能力仍在演进或接口稳定性不足时，才放入experimental目录。

目录结构、文件命名和include/impl镜像关系的通用要求见[directory-structure.md](./directory-structure.md)。

---

## 目录规划

### 目录结构

```text
asc-devkit/
├── include/
│   └── tensor_api/
│       ├── tensor/                     # Tensor、Pointer和Layout公开接口
│       ├── arch/                       # 数据搬运、矩阵计算及同步控制等架构接口
│       │   ├── atomic/
│       │   ├── cache_control/
│       │   ├── cube/
│       │   ├── scalar_compute/
│       │   ├── sync/
│       │   └── vector/                # 矢量数据搬运相关接口
│       ├── atom/                       # Atom和Trait组合对象
│       ├── algorithm/                  # copy、make_copy、mmad和make_mmad统一入口
│       ├── experimental/               # Reg矢量计算接口
│       ├── utils/                      # 工具接口
│       └── tensor.h                    # Tensor API统一入口，不包含Reg矢量计算接口
│
├── impl/
│   └── tensor_api/
│       ├── tensor/                     # 数据结构实现
│       ├── arch/                       # Arch接口实现
│       ├── atom/                       # Atom实现
│       ├── algorithm/                  # Algorithm实现
│       ├── experimental/               # 实验性接口实现
│       └── utils/                      # 工具接口实现
│
├── tests/
│   └── api/
│       └── tensor_api/
│           ├── ascendc_tensor_api_header_checker/  # 头文件包含与单头文件检查
│           ├── basic_struct/                       # 数据结构UT
│           ├── npu_arch_3510/aic/                  # AIC接口UT
│           ├── npu_arch_3510/aiv/                  # AIV接口UT
│           ├── runtime_validation/                 # 运行时语义验证
│           └── print/                              # 调试打印测试
│
└── docs/
    └── zh/
        └── api/
            └── SIMD-API/
                └── tensor_api/                     # Tensor API资料
```

### 文件命名规范

| 文件类型 | 命名规范 | 示例 |
| --- | --- | --- |
| 公开接口头文件 | 小写字母+下划线，按模块命名。 | `cache_control.h` |
| 内部实现头文件 | 与公开头文件对应，以`_impl.h`结尾。 | `cache_control_impl.h` |
| 测试文件 | 以`test_tensor_api_`开头，以`.cpp`结尾。 | `test_tensor_api_new_interfaces.cpp` |
| 接口资料 | 与公开接口同名，使用小写字母+下划线。 | `set_scalar_cache_mode.md` |
| 模块索引 | 与模块目录同名。 | `cache_control.md` |

公开接口统一放在`include/tensor_api`下，内部实现统一放在`impl/tensor_api`下。用户只应包含公开头文件或`tensor_api/tensor.h`，不应直接包含`impl/tensor_api`下的内部头文件。

---

## 接口设计

### 命名规范

```cpp
// 函数名：小写字母+下划线
__aicore__ inline int64_t popc(uint64_t value);

// 类型名：小写字母+下划线，与Tensor API现有类型风格保持一致
enum class load_l2_cache_mode : uint8_t {
    normal_first_victim,
    normal_last_victim
};

// 参数名：小写字母+下划线
__aicore__ inline void set_scalar_cache_mode(load_l2_cache_mode mode);
```

新增接口名称应表达Tensor API语义，不应继承底层实现的`asc_`前缀，对外提供的接口应面向用户语义，不包含底层寄存器比特位、指令字段或内部实现函数。

### 原型设计

设计接口原型时需要确认：

- 接口运行在AIC、AIV还是两类核心均可使用。
- 输入和输出是Tensor、寄存器对象、指针还是标量。
- 参数是否可归纳为编译期模板参数。
- 是否存在数据类型、地址空间、Layout或形状约束。
- 是否需要保存和恢复全局状态。
- 是否与其他Tensor API存在搭配使用顺序。

接口应优先表达业务语义，而不是呈现底层实现细节。例如用户接口应命名为`set_saturation_strategy`，而不是以CTRL寄存器比特位作为接口内容。

### 底层枚举映射

如果接口封装底层能力，且Tensor API枚举与底层枚举语义一致：

- 明确枚举值的对应关系。
- UT覆盖每个枚举值的转发行为。
- 资料中不呈现底层枚举名。

如果两层枚举数值不一致，必须按语义显式映射，不能依赖数值巧合直接转换。此时UT应覆盖所有枚举分支，防止后续重构时静默交换语义。

---

## 实现开发

### 公开接口声明

以数据搬运随路原子累加接口为例，公开头文件`include/tensor_api/arch/atomic/dma_atomic.h`中只声明用户可见接口：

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

公开头文件需要满足以下要求：

- 使用`#ifndef/#define/#endif`头文件保护。
- 在`asc::te`命名空间内声明接口。
- 为接口和参数提供清晰注释。
- 使用`__aicore__ inline`声明核侧内联函数。
- 按架构宏声明接口能力。
- 在文件末尾包含对应的`impl/tensor_api`实现头文件。

### 架构隔离

接口支持范围必须显式声明，例如：

```cpp
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
// 仅3510架构支持的接口
#endif
```

如果同一接口支持多个架构，应使用组合条件：

```cpp
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201)
// 3510和9201共同支持的接口
#endif
```

架构差异应尽量收敛到实现层。公开接口的原型、参数名和语义在不同架构间应保持一致。

### 内部实现

内部实现文件`impl/tensor_api/arch/atomic/dma_atomic_impl.h`中按数据类型分发到底层接口：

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

实现要求：

- 内部实现头文件必须携带内部头文件警告，防止用户直接包含。
- 调用底层接口时保持调用关系清晰，不做无意义的包装。
- 对无效的类型、地址空间和参数组合使用编译期约束。
- 公开接口中不包含底层实现类型、寄存器值或内部辅助函数。
- 全局状态修改类接口必须在资料和实现中说明影响范围和恢复要求。
- 需要跨流水同步时，应使用Tensor API同步接口并在资料中给出完整调用顺序。

### 接入统一入口

新增模块或新增公开头文件后，需要检查是否应接入以下入口：

- [tensor.h](../../../include/tensor_api/tensor.h)：Tensor API统一入口。
- [vector_ops.h](../../../include/tensor_api/experimental/vector_ops.h)：Reg矢量计算接口入口。
- 模块自身已有的分类头文件。

如果新增独立模块，应同时创建模块头文件，并在上层入口中包含，保证用户可以通过对应入口使用接口。Reg矢量计算接口通过`vector_ops.h`使用，不接入`tensor.h`。

---

## 开发示例：封装set_atomic_add接口

本节以`set_atomic_add`接口为例说明完整开发过程。

### 需求分析

- 功能：开启DMA随路原子累加，使后续受支持的数据搬运在写入Global Memory时与已有数据求和。
- 流水类型：不涉及特定计算流水，作用于后续搬运指令。
- 架构：NPU ARCH 3510。
- 底层能力：`asc_set_atomic_add_float`等按数据类型区分的接口。

### 接口设计

接口无运行期参数，通过模板参数指定参与原子操作的数据类型：

```cpp
template <typename T>
__aicore__ inline void set_atomic_add()
```

### 实现开发

在`include/tensor_api/arch/atomic/dma_atomic.h`中声明接口，在`impl/tensor_api/arch/atomic/dma_atomic_impl.h`中按模板参数分发到底层接口。

### 测试开发

在`npu_arch_3510/aiv`的现有UT中mock底层函数，验证每种数据类型都转发到对应的底层接口：

```cpp
MOCKER_CPP(asc_set_atomic_add_float, void()).times(1);
asc::te::set_atomic_add<float>();
GlobalMockObject::verify();
```

### 文档开发

在`docs/zh/api/SIMD-API/tensor_api/atomic/set_atomic_add.md`中说明功能、原型、参数、返回值、流水类型、约束和完整可执行示例。

---

## 测试验证要求

### 测试范围

Tensor API测试包括以下几类：

- **Header Checker**：检查公开头文件包含路径和单头文件编译。
- **UT**：使用gTest和MockCPP验证接口编译、参数转发和类型约束。
- **Runtime验证**：验证数据结构、搬运和计算接口的运行时语义。
- **资料示例验证**：验证资料中的示例代码可以编译和执行，并检查语义结果。

测试框架、测试层次和通用测试命名要求见[testing.md](./testing.md)。

### Header Checker

新增或修改公开头文件后，需要在`tests/api/tensor_api/ascendc_tensor_api_header_checker`下确认覆盖：

- 通过`tensor_api/tensor.h`统一入口包含。
- 在`VERIFY_SINGLE_HEADER`模式下直接包含对应模块头文件。
- 覆盖AIC和AIV相关架构。
- 覆盖新增的类型、枚举和函数声明。

该目录下的测试文件通过CMake递归收集，新增测试文件通常无需修改CMake。

### UT

UT位于`tests/api/tensor_api`：

- 数据结构测试放在`basic_struct`。
- AIC接口测试放在`npu_arch_3510/aic`。
- AIV接口测试放在`npu_arch_3510/aiv`。
- 运行时语义验证放在`runtime_validation`。

编写UT时需要满足：

- 使用gTest组织用例，使用MockCPP mock底层函数。
- AIC或AIV专用接口需要在`SetUp`中设置核心类型。
- 封装底层能力的接口必须验证调用次数、参数、枚举映射和返回值。
- 模板接口必须覆盖所有公开支持的数据类型。
- 枚举接口必须覆盖所有枚举分支，不能只覆盖默认分支。
- 重载接口必须覆盖所有重载。
- 编译期错误场景应使用专门的诊断测试，不用运行时断言替代。

示例测试结构如下：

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

### 资料示例验证

资料中的调用示例修改后必须完成本地编译和执行验证：

- 示例应来自文档中的完整代码块，不临时改写核心逻辑。
- 需要补齐的宿主入口、内存分配和结果校验只能放在临时验证工程中。
- 验证工程、构建产物和日志必须放在代码仓外，不得上传到仓库。
- 编译或运行失败时，先区分是资料示例问题、实现问题还是验证工程问题。
- 修复资料示例后必须重新执行验证，并在归档中保留失败原因和最终通过证据。
- 与其他接口存在依赖的示例必须展示完整调用流程，不能简化掉必要的数据搬运、初始化或同步步骤。

---

## 文档编写要求

### 文档位置

接口资料位于`docs/zh/api/SIMD-API/tensor_api`，按模块分目录存放：

- 基础数据结构：`tensor/`、`layout/`
- 数据搬运：`data_move/`、`reg_vector_compute/vector_compute_load/`
- 矩阵计算：`matrix_compute/`
- 矢量计算：`reg_vector_compute/`
- 标量计算：`scalar_compute/`
- 同步控制：`sync/`
- 缓存控制：`cache_control/`
- 原子操作：`atomic/`
- 工具接口：`utils/`
- 特殊寄存器：`special_register/`

### 文档结构

单个接口资料应包含：

1. 产品支持情况
2. 功能说明
3. 函数原型
4. 参数说明
5. 返回值说明
6. 约束说明
7. 调用示例

编写时应遵循：

- 功能说明面向Tensor API语义，不涉及底层寄存器和内部实现。
- 参数表明确输入/输出方向、类型和取值约束。
- 枚举参数需要列出所有枚举值和语义。
- 约束说明必须覆盖数据类型、对齐、架构、流水同步和性能约束。
- 示例代码必须完整可编译，必要的数据准备和结果写回不能省略。
- 与其他接口搭配使用时，示例必须展示完整调用顺序。

### 索引更新

新增接口资料后，需要同步检查以下文件：

- [tensor_api.md](../api/SIMD-API/tensor_api/tensor_api.md)：能力范围和模块入口。
- [tensor_api_list.md](../api/SIMD-API/tensor_api/tensor_api_list.md)：接口列表和表格编号。
- 模块索引，例如[cache_control.md](../api/SIMD-API/tensor_api/cache_control/cache_control.md)。
- [README.md](../api/README.md)：中文API总目录。

---

## 代码规范

### 类型与参数约束

```cpp
template <typename T>
__aicore__ inline void example(T value)
{
    static_assert(Std::is_same_v<T, int32_t> || Std::is_same_v<T, uint32_t>,
        "Unsupported data type. Only int32_t and uint32_t are supported.");
}
```

约束要求：

- 类型限制优先在编译期报错。
- 错误信息中明确列出支持类型。
- 不使用运行时分支替代本应编译期拒绝的类型组合。
- 不为绕过约束进行不安全的类型重解释。

### 与底层接口的关系

Tensor API实现可以调用底层接口，但用户接口必须保持Tensor API语义：

- 公开头文件中不包含底层实现类型或函数。
- 不在资料中描述底层实现函数名。
- 不将寄存器比特位作为用户参数。
- 底层枚举值与Tensor API枚举值不一致时，必须显式按语义映射。
- 实现变更不应改变公开接口的语义和约束。

---

## 提交前检查清单

提交前请逐项确认：

- [ ] 公开接口只在`include/tensor_api`中声明，内部实现只在`impl/tensor_api`中完成。
- [ ] 用户可以通过`tensor_api/tensor.h`或模块公开头文件使用接口。
- [ ] 架构宏与接口实际支持范围一致。
- [ ] UT覆盖所有重载、数据类型和枚举分支。
- [ ] Header Checker覆盖统一入口和单头文件模式。
- [ ] 资料示例经过编译和执行验证。
- [ ] 资料索引、接口列表和总目录已同步更新。
- [ ] 验证产物没有放入代码仓。
- [ ] `git diff --check`通过。
- [ ] 未修改与本次接口无关的文件。

完成开发和验证后，请参考[贡献指南](../../../CONTRIBUTING.md)提交代码。
