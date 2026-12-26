# C++ Tensor编程概述（Tensor API）

Tensor API是Ascend C SIMD编程路径中面向高性能算子开发的C++编程接口。它以Tensor和Layout为核心抽象：Tensor将数据地址、存储位置、数据类型、形状与步长组织为同一个对象，Layout用Shape和Stride描述逻辑坐标到内存地址的映射，搬运和计算接口据此自动推导块数、长度、步长与分形参数。开发者仍然自主掌控GM、UB、L1、L0与寄存器之间的数据流、内存规划和流水同步。

Tensor API的接口统一位于`asc::te`命名空间，统一入口头文件为`tensor_api/tensor.h`。该头文件聚合了Tensor、Layout、Pointer等数据结构，`copy`和`mmad`两类调用入口及其Atom构造接口，以及mutex等同步接口。寄存器矢量计算接口位于`asc::te::experimental`命名空间和`tensor_api/experimental/vector_ops.h`头文件，属于试验特性。

> 📌 各接口的产品支持、数据类型和约束以对应API参考页的“产品支持情况”为准，完整接口清单见[Tensor API列表](../../../../../api/SIMD-API/tensor_api/tensor_api_list.md)。

## 核函数（Kernel）

[核函数（Kernel）](../kernel_function.md)的定义与调用规范在前序章节已作介绍。Tensor API不改变核函数（Kernel）的声明方式，Kernel仍通过`__global__`修饰，函数体内在Device侧执行。Kernel内部通过`make_tensor`、`make_copy`、`copy`、`mmad`等接口组织数据流，搬运参数由Tensor的Layout推导。

以下代码展示了一个Tensor API Kernel的基本结构：GM输入输出通过`make_mem_ptr<location::gm>`标记存储位置后与Layout绑定，片上Buffer通过地址空间修饰符声明后同样封装为Tensor，各阶段之间使用`mutex`完成流水交接。

```cpp
#include "tensor_api/tensor.h"

using namespace asc::te;

__global__ __vector__ void add(__gm__ float* src0, __gm__ float* src1, __gm__ float* dst)
{
    constexpr uint32_t total_length = 64;
    constexpr uint8_t buffer_lock_id = 0;
    // Layout用于推导搬运参数，一维向量采用nd_ext布局
    auto layout = make_frame_layout<nd_ext_layout_ptn>(1, total_length);

    // GM侧Tensor：通过location::gm标记存储位置
    auto src0_gm = make_tensor(make_mem_ptr<location::gm>(src0), layout);
    auto src1_gm = make_tensor(make_mem_ptr<location::gm>(src1), layout);
    auto dst_gm = make_tensor(make_mem_ptr<location::gm>(dst), layout);

    // UB侧Tensor：通过location::ub和元素类型标记偏移地址，偏移量单位为字节
    auto src0_ub = make_tensor(make_mem_ptr<location::ub, float>(0), layout);
    auto dst_ub = make_tensor(make_mem_ptr<location::ub, float>(total_length * sizeof(float)), layout);

    // 搬入：make_copy构造Atom，copy执行搬运
    mutex<pipe_t::PIPE_MTE2> copy_in_mutex(buffer_lock_id);
    copy_in_mutex.lock();
    copy(make_copy(copy_gm_to_ub{}), src0_ub, src0_gm);
    copy_in_mutex.unlock();

    // 计算、搬出等后续阶段
    // ...
}
```

上述代码省略了第二个操作数和后续计算、搬出步骤，完整流程参见[Reg矢量计算编程](./reg_vector_computation.md)的编程示例。

## 内存层级

AI Core采用分级存储架构，不同计算单元的编程视角有所差异：

**Cube矩阵计算**：采用「Global Memory → L1/L0系列Buffer」两级层级，其中L1 Buffer、L0A/L0B Buffer、L0C Buffer均服务于矩阵计算。

**Vector矢量计算**：采用「Global Memory → UB → Register」三级层级。Global Memory存放输入输出数据，Unified Buffer（UB）作为矢量计算数据中间缓存，Register位于Vector计算单元最内层，直接与矢量计算执行单元交互。

![AI Core存储层次结构](../../../../figures/aicore_mem_2.drawio.svg)

Tensor API不改变上述硬件存储层次，而是用统一的数据结构描述每一层上的数据：Pointer描述数据地址及其所在硬件存储位置，Layout用Shape和Stride描述逻辑坐标到内存地址的映射，两者组合成Tensor后，搬运和计算接口即可据此推导块数、长度、步长与分形参数。

### 外部存储（Global Memory）与Pointer

Global Memory是昇腾NPU的设备内存，位于AI Core外部，容量大、带宽高但访问延迟相对较长，用于存储算子的输入数据、输出结果和中间计算数据。运行在Device侧的核函数（Kernel）可直接访问Global Memory。Global Memory具备数据持久性：通过全局内存分配的空间，其存储的数据会一直保留，直至该内存空间被释放或应用程序终止。用户通过Runtime API完成Device侧全局内存的管理。

Tensor API用[pointer](../../../../../api/SIMD-API/tensor_api/tensor/pointer.md)描述数据地址及其所在硬件存储位置，通过[make_mem_ptr](../../../../../api/SIMD-API/tensor_api/tensor/make_mem_ptr.md)构造。`location`枚举了gm、ub、l1、l0a、l0b、l0c等存储位置，既用于类型表达，也参与搬运通路的匹配。`make_copy`根据源、目的Tensor的存储位置选择对应的Operation。

```cpp
// 从带地址空间限定符的指针推导存储位置
auto gm_ptr = make_mem_ptr<location::gm>(gm_address);
// 显式指定存储位置和元素类型，参数为相对于该存储空间起始地址的偏移，单位为字节
auto ub_ptr = make_mem_ptr<location::ub, float>(ub_offset);
```

显式存储位置的价值在于编译期类型检查，以及让`copy(dst, src)`这种不显式指定通路的调用能够自动选择正确的Operation。地址、容量和对齐仍由开发者保证。

### 内部存储（Local Memory）与Tensor封装

AI Core内部高速存储按服务对象分为两大体系：服务矢量计算的AIV内部存储、服务矩阵计算的AIC内部存储。片上Buffer仍通过地址空间修饰符声明数组，再通过`make_mem_ptr`和`make_tensor`封装为带Layout的Tensor。各存储层级的修饰符与常用Layout如下，各Layout Pattern的Shape和Stride定义见[layout和层次化表述法](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)，语义见[make_frame_layout](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)。

| 存储层级 | 修饰符 | 常用Layout |
|---|---|---|
| L1 Buffer | `__cbuf__` | [ND](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[DN](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[Nz](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[Zn](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[Zz](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[Nn](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[NC1HWC0](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)，具体Pattern由源Tensor格式和搬运通路决定 |
| L0A Buffer | `__ca__` | [Nz](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) |
| L0B Buffer | `__cb__` | [Zn](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) |
| L0C Buffer | `__cc__` | [Nz](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) |
| BiasTable Buffer | `__biasbuf__` | [NDExt](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)、[ND](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) |
| Fixpipe Buffer | `__fbuf__` | [NDExt](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md) |
| L0ScaleA Buffer | 由L0A Buffer地址派生 | [Zz](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) |
| L0ScaleB Buffer | 由L0B Buffer地址派生 | [Nn](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) |
| UB | `__ubuf__` | [NDExt](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)，也可使用[Nz](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[Zn](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)等分形 |

```cpp
__cbuf__ half l1_a_buf[base_m * k];
auto l1_a_tensor = make_tensor(
    make_mem_ptr(l1_a_buf), make_frame_layout<nz_layout_ptn>(base_m, k));
```

Buffer容量由开发者根据分块大小保证，Tensor API不会在运行时检查越界。

#### AIV内部存储之UB

UB是AI Core中服务于矢量计算单元的核心内部存储单元，部署在每个Vector Core（AIV）内部。相较于外部存储空间，UB容量更小，但具备更高的带宽和更低的访问延迟，可作为内核执行期间由用户自主管理的高速缓存资源。

在Tensor API中，`__ubuf__`是Unified Buffer（UB）的地址空间限定符。它表示对象位于UB中，或指针指向UB中的数据。可用该限定符声明静态或动态申请的UB数组，再通过`make_mem_ptr<location::ub>`和`make_tensor`封装为Tensor。声明规则见[地址空间限定符](../../../language_extension/simd_builtin_keywords.md#section1624210295308)。

```cpp
__global__ __vector__ void add_custom(...)
{
    constexpr uint32_t total_length = 64;
    __ubuf__ float ub_buffer[total_length * 3]; // Compiler automatically aligns to 32 bytes

    auto layout = make_frame_layout<nd_ext_layout_ptn>(1, total_length);
    constexpr uint32_t tensor_bytes = total_length * sizeof(float);
    auto src0_ub = make_tensor(make_mem_ptr<location::ub, float>(0), layout);
    auto src1_ub = make_tensor(make_mem_ptr<location::ub, float>(tensor_bytes), layout);
    auto dst_ub = make_tensor(make_mem_ptr<location::ub, float>(2 * tensor_bytes), layout);
}
```

> 📌 UB的内存地址必须按32字节对齐，目的是匹配硬件总线的数据传输粒度和SIMD计算单元的并行处理能力；若地址非对齐访问，会直接导致程序运行时错误。使用`make_mem_ptr<location::ub>`时传入的偏移单位为字节，需保证其满足对齐要求，且不同Tensor所描述的地址范围互不重叠。

#### AIV内部存储之Register File

Vector计算单元的所有计算均需经「GM → UB → Register」三级数据流转，在寄存器上完成矢量计算。Tensor API的寄存器访存与计算接口位于`asc::te::experimental`命名空间，通过`reg_tensor<T>`封装寄存器数据及其掩码，在寄存器中完成计算后写回UB。可参考[Reg矢量计算编程](./reg_vector_computation.md)中有关寄存器类型等描述。

#### AIC内部存储L1 Buffer & L0 Buffer

Cube计算单元是AI Core中专用于执行矩阵运算的单元，Cube计算单元直接访问的专用缓存为：L0A Buffer用于存储左矩阵，L0B Buffer用于存储右矩阵，L0C Buffer用于存储初始化累加值和矩阵计算结果。

在Tensor API中，用户可通过数组定义方式申请`L1 Buffer`和`L0A Buffer`等，不同Cube专用存储对应专属地址限定符，具体说明如下表：

**存储单元及地址限定符说明**：

| 存储单元 | 作用 | 地址限定符 | 示例 |
|---------|------|-----------|------|
| L1 Buffer | 缓存矩阵计算输入数据 | `__cbuf__` | `__cbuf__ half l1_buffer[512];` |
| L0A Buffer | 存储左矩阵 | `__ca__` | `__ca__ half l0a_buffer[256];` |
| L0B Buffer | 存储右矩阵 | `__cb__` | `__cb__ half l0b_buffer[256];` |
| L0C Buffer | 存储计算结果 | `__cc__` | `__cc__ half l0c_buffer[256];` |
| Fixpipe Buffer | 存储量化参数 | `__fbuf__` | `__fbuf__ half fixpipe_buffer[128];` |
| BiasTable Buffer | 存储Bias数据 | `__biasbuf__` | `__biasbuf__ half bias_buffer[64];` |

结合地址限定符，开发者可以直接通过数组定义的方式申请一块内存块，并通过`make_mem_ptr`和`make_tensor`封装为Tensor：

```cpp
constexpr uint32_t m_size = 256;
constexpr uint32_t n_size = 128;
constexpr uint32_t k_size = 256;

__cbuf__ half l1a_buffer[m_size * k_size]; // L1 Buffer, 32 bytes aligned
__cbuf__ half l1b_buffer[n_size * k_size];
__ca__ half l0a_buffer[m_size * k_size]; // L0A Buffer, 512 bytes aligned
__cb__ half l0b_buffer[n_size * k_size]; // L0B Buffer, 512 bytes aligned
__cc__ half l0c_buffer[m_size * n_size]; // L0C Buffer, 64 bytes aligned

auto l1a_tensor = make_tensor(make_mem_ptr(l1a_buffer), make_frame_layout<nz_layout_ptn>(m_size, k_size));
```

同时为优化矩阵乘法等计算密集型任务、提升Cube计算效率，AI Core的L1、L0 Buffer均采用分形内存排布格式（硬件定制化内存布局，适配矩阵计算访存特征）。在Tensor API中，分形布局通过[make_frame_layout](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)按Pattern生成，例如：

```cpp
// 分形布局：按Pattern生成ND、Nz、Zn等排布
auto nd_layout = make_frame_layout<nd_ext_layout_ptn>(m, n);
auto nz_layout = make_frame_layout<nz_layout_ptn>(m, n);
auto zn_layout = make_frame_layout<zn_layout_ptn>(m, n);
```

### Layout与Tensor

[Layout](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)由Shape和Stride组成。Shape描述各维度的逻辑大小，Stride描述相邻元素在物理存储中的间隔，单位为元素。普通布局通过[make_layout](../../../../../api/SIMD-API/tensor_api/layout/make_layout.md)直接构造，常用的分形布局通过[make_frame_layout](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)按Pattern生成。

```cpp
// 普通二维布局：行优先
auto shape = make_shape(4, 8);
auto stride = make_stride(8, 1);
auto layout = make_layout(shape, stride);
```

Shape和Stride中的值既可以是编译期整数（`_1{}`、`_16{}`等），也可以是运行时整数。编译期值有利于静态检查和生成专用代码，运行时值用于Shape不固定的场景。

[tensor](../../../../../api/SIMD-API/tensor_api/tensor/tensor.md)通过[make_tensor](../../../../../api/SIMD-API/tensor_api/tensor/make_tensor.md)由Pointer和Layout组合构造。一个Tensor同时回答“数据在哪里”和“如何通过逻辑坐标定位数据”。Tensor提供元素访问、Layout查询和[slice](../../../../../api/SIMD-API/tensor_api/tensor/slice.md)切片能力。切片得到的新Tensor与原Tensor共享底层存储，只改变起始位置和视图范围，不复制数据。

```cpp
auto tensor = make_tensor(make_mem_ptr<location::gm>(address), layout);

// 从(row_offset, col_offset)开始，取tile_rows × tile_cols的子视图
auto tile = tensor.slice(
    make_coord(row_offset, col_offset), make_shape(tile_rows, tile_cols));
```

#### Bank冲突

由于AI Core内部存储采用Bank分组架构，不当的内存访问会引发Bank冲突，进而降低算子性能。以UB为例，UB总大小为256KB（256 × 1024字节），包含8个bank group，每个bank group包含2个bank。每个bank大小为16KB，由512行组成，每行长度为32B，采用低位地址交织。

![UB Bank冲突示意图](../../../../figures/ub_conflict.drawio.svg)

该架构地址使用低位编址，每个bank可以独立地进行数据的读写操作，允许多个数据请求同时进行。然而，当多个读写操作试图同时访问同一个bank，由于硬件资源的限制，这些操作必须排队等待，会导致bank冲突，引起性能下降。

![低位交织地址排布](../../../../figures/low_interleave.drawio.svg)

每个bank一拍只能完成一读或者一写，每个bank group最多只允许2读0写或者1读1写。根据内存结构，bank冲突主要可以分为以下三种类型：

- 读写冲突：读操作和写操作同时尝试访问同一个bank，或者两个读操作和一个写操作同时尝试访问同一个bank group。
- 写写冲突：多个写操作同时尝试访问同一个bank group。
- 读读冲突：两个读操作访问同一个bank，或两个以上操作同时尝试访问同一个bank group。

以读写冲突为例，当进行一组`dst = src0 + src1`的矢量加法计算时，如果`src0`的起始地址在0x0000，`dst`的起始地址为0x4000，结合Bank的排布，可以看到当前`src0`和`dst`的地址分别属于同一个bank和同一个bank group，则存在读写冲突。

当遇到Bank冲突的时候，会引起算子性能的下降，通常可以通过优化计算逻辑和优化分配地址方式来避免冲突的产生。详情请参考[避免Bank冲突](../../../../operator_practice/simd_operator_optimization/memory_access/avoid_ub_bank_conflict/avoid_bank_conflict_npu_arch_3510.md)。

## 同步机制

Tensor API不自动管理Kernel流水。搬运、计算、搬出分属MTE2、MTE1、V、M、FIX等异步流水，访问同一片Buffer时必须由开发者建立依赖。Tensor API提供三类同步接口：

| 同步类型 | 接口 | 适用场景 |
|---|---|---|
| 对象式流水锁 | [mutex](../../../../../api/SIMD-API/tensor_api/sync/mutex.md) | 核内异步流水之间的资源交接，同一槽位在生产者和消费者流水上使用相同`mutex_id` |
| 作用域锁 | [lock_guard](../../../../../api/SIMD-API/tensor_api/sync/lock_guard.md) | 析构时自动释放mutex，避免遗漏unlock |
| 流水同步 | [sync_pipe](../../../../../api/SIMD-API/tensor_api/sync/sync_pipe.md) | 等待指定流水或全部流水的前序指令完成，Kernel结束前调用`sync_pipe(PIPE_ALL)` |

`mutex`的模板参数在编译期指定流水，构造参数为运行期锁ID。生产者流水调用`unlock`表示前序指令完成后释放资源，消费者流水调用`lock`表示等待资源就绪。

```cpp
// 同一L1槽位在MTE2（生产者）和MTE1（消费者）两个流水上使用相同的mutex_id
constexpr uint32_t l1_index = 0;
mutex<PIPE_MTE2> mte2_l1_mutex(l1_index);
mutex<PIPE_MTE1> mte1_l1_mutex(l1_index);

// MTE2阶段：搬入完成后释放
mte2_l1_mutex.lock();
copy(make_copy(copy_gm_to_l1{}), l1_a_tensor, gm_a_tensor);
mte2_l1_mutex.unlock();
// MTE1阶段：等待L1数据就绪
mte1_l1_mutex.lock();

// Kernel结束前等待全部流水完成
sync_pipe(PIPE_ALL);
```

多级Buffer槽位的`mutex_id`规划与DoubleBuffer流水组织，可参考[matmul_mxfp4_high_performance样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance/README.md)。

核间同步、数据访问屏障等能力的说明可参考[基于Mutex实现多流水同步](../../../advanced_programming/advanced_kernel_programming/intra_core_sync/mutex_multi_pipeline_sync.md)和[同步控制](../../../../../api/SIMD-API/tensor_api/sync/sync.md)。

## 算子类型

结合前文介绍的AI Core计算单元、多级内存架构与同步机制，基于硬件能力可开发三类算子：矢量算子、矩阵算子和融合算子。前序章节对硬件架构的介绍中已说明：AI Core包含Vector（矢量计算）和Cube（矩阵计算）两类核心计算单元，分别对应矢量计算和矩阵计算场景。Cube计算单元部署于AIC核，Vector计算单元部署于AIV核，每个核均配备独立的Scalar单元，可独立加载各自的代码段。基于AI Core的硬件能力，开发者可通过Tensor API实现Vector矢量算子、Cube矩阵算子及CV融合算子三类算子。

### Vector矢量计算

Vector矢量计算主要包含基础算术、归约计算、数据类型转换等矢量计算。

矢量计算需在`__simd_vf__`函数中把UB数据加载到`reg_tensor<T>`，在寄存器中完成计算后写回UB。Tensor API用[reg_tensor](../../../../../api/SIMD-API/tensor_api/reg_vector_compute/register_tensor/reg_tensor.md)封装寄存器数据及其掩码，用重载运算符和命名函数表达计算，用Tensor和坐标定位UB上的数据。此类在寄存器上完成矢量计算的编程方式称为Reg矢量计算编程，其接口位于`asc::te::experimental`命名空间，属于试验特性。更多内容可参考[Reg矢量计算编程](./reg_vector_computation.md)。

以Add计算为例，开发者可通过Tensor API的`load`、重载运算符和`store`完成计算，数据搬运参数由Tensor的Layout推导，无需手动传入count参数：

```cpp
template <typename Src0TensorType, typename Src1TensorType, typename DstTensorType>
__simd_vf__ inline void compute_add(Src0TensorType src0_tensor, Src1TensorType src1_tensor, DstTensorType dst_tensor)
{
    using namespace asc::te;
    const auto coord = make_coord(0);
    auto mask = experimental::all_mask<float>();

    // Load both operands with all_mask, then add element-wise in registers
    auto src0 = experimental::load(src0_tensor, coord).with_mask(mask);
    auto src1 = experimental::load(src1_tensor, coord).with_mask(mask);
    auto dst = src0 + src1;
    experimental::store(dst_tensor, coord, dst);
}
```

在`__vector__`核函数中，先用`copy`把GM数据搬入UB，再调用上述`__simd_vf__`函数在寄存器中完成计算：

```cpp
__global__ __vector__ void add(__gm__ float* src0, __gm__ float* src1, __gm__ float* dst)
{
    constexpr uint32_t total_length = 64;
    constexpr uint32_t tensor_bytes = total_length * sizeof(float);
    auto copy_layout = make_frame_layout<nd_ext_layout_ptn>(1, total_length);
    auto vector_layout = make_layout(make_shape(total_length));

    auto src0_gm = make_tensor(make_mem_ptr<location::gm>(src0), copy_layout);
    auto src1_gm = make_tensor(make_mem_ptr<location::gm>(src1), copy_layout);
    auto dst_gm = make_tensor(make_mem_ptr<location::gm>(dst), copy_layout);

    auto src0_ub = make_tensor(make_mem_ptr<location::ub, float>(0), vector_layout);
    auto src1_ub = make_tensor(make_mem_ptr<location::ub, float>(tensor_bytes), vector_layout);
    auto dst_ub = make_tensor(make_mem_ptr<location::ub, float>(2 * tensor_bytes), vector_layout);

    compute_add(src0_ub, src1_ub, dst_ub);
}
```

矢量计算需在寄存器中完成，数据流转遵循「GM → UB → Register」三级层级。

### Cube矩阵计算

除矢量计算外，Cube单元专门实现矩阵运算，对应矩阵类算子的开发，Cube矩阵计算主要涵盖矩阵乘计算与卷积计算，其数据主要来源于L1 Buffer与L0A/B Buffer。L1 Buffer用于矩阵计算数据缓存，L0A Buffer用于存储左矩阵，L0B Buffer用于存储右矩阵，L0C Buffer用于存储初始累加值及矩阵计算结果。此类基于Cube计算单元直接操作L1/L0A/L0B/L0C Buffer的编程范式称为Cube矩阵计算编程。

在Tensor API中，用`make_frame_layout`生成分形布局，用`make_copy`构造搬运Atom，用`make_mmad`构造矩阵计算Atom，并通过`with`绑定运行时参数。以Matmul矩阵乘计算为例，开发者可以基于Cube矩阵计算完成如下图所示的`c = a * b + bias`。

- A、B为源操作数，A为左矩阵，形状为[M, K]；B为右矩阵，形状为[K, N]。
- C为目的操作数，存放矩阵乘结果的矩阵，形状为[M, N]。
- bias为矩阵乘偏置，形状为[1, N]。对A*B结果矩阵的每一行都采用该bias进行偏置。

![矩阵乘示意图](../../../../figures/matmul.drawio.svg)

```cpp
// Cube matrix operator, marked with __cube__ to execute on Device Cube core, suitable for operators with only Cube computation
__global__ __cube__ void matmul(__gm__ half* a, __gm__ half* b, __gm__ float* c)
{
    __cbuf__ half a_l1_buf[BASE_M * BASE_K]; // L1 staging area
    __cbuf__ half b_l1_buf[BASE_K * BASE_N]; // L1 staging area
    __ca__ half l0a_buf[BASE_M * BASE_K];    // L0A input
    __cb__ half l0b_buf[BASE_K * BASE_N];    // L0B input
    __cc__ float l0c_buf[BASE_M * BASE_N];   // L0C output

    // GM2L1 and L12L0 data transfer operations
    // ...

    // 构造矩阵计算Atom，通过with绑定运行时参数后执行矩阵乘加
    auto mmad_atom = make_mmad(mmad_operation{}, mmad_trait_default{});
    mmad_params para{BASE_M, BASE_N, BASE_K, unit_flag_mode::disable, true};
    mmad(mmad_atom.with(para), l0c_tensor, l0a_tensor, l0b_tensor);
    // Matrix data transfer out
}
```

更多内容可参考[Cube矩阵计算编程](./cube_matrix_computation.md)。

### CV融合计算

将矢量计算与矩阵计算融合在同一个算子中，即为CV融合算子，可进一步提升整体性能。开发者可根据业务场景，自由融合Vector、Cube算子以优化性能 —— 融合了Cube计算和Vector计算的算子统称为CV融合算子。Tensor API的搬运、矩阵计算与寄存器矢量接口可在同一个Kernel中组合使用，典型实践可参考[flash_attention_tensor_api样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/06_best_practices/03_fusion_compute/01_flash_attention/README.md)和[matmul_bias_fusion样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/06_best_practices/03_fusion_compute/00_matmul_bias_fusion/README.md)。

```cpp
// CV fusion operator, marked with __mix__ to execute on Device, suitable for operators combining Cube and Vector computation
__global__ __mix__ void matmul_bias(__gm__ half* a, __gm__ half* b, __gm__ float* bias, __gm__ float* c)
{
    if ASCEND_IS_AIV {
        // ...
        auto src = experimental::load(bias_ub, coord);
        auto dst = src + bias;
        experimental::store(dst_ub, coord, dst);
        // ...
    }

    if ASCEND_IS_AIC {
        // ...
        auto mmad_atom = make_mmad(mmad_operation{}, mmad_trait_default{});
        mmad_params para{BASE_M, BASE_N, BASE_K, unit_flag_mode::disable, true};
        mmad(mmad_atom.with(para), l0c_tensor, l0a_tensor, l0b_tensor);
        // ...
    }
}
```

融合算子可合并多个独立小算子，减少整体计算量与内存占用、优化数据流传输路径、简化代码实现逻辑，最终实现计算效率、硬件资源利用率与代码可维护性的同步提升。

## 使用约束

- 核函数（Kernel）入口处需调用[init_soc_state](../../../../../api/SIMD-API/tensor_api/utils/init_soc_state.md)初始化全局状态寄存器。全局状态寄存器处于不确定状态，如果不调用该接口，可能导致算子执行过程中出现未定义行为。
- 核函数（Kernel）结束前需调用[sync_pipe](../../../../../api/SIMD-API/tensor_api/sync/sync_pipe.md)（传入`pipe_t::PIPE_ALL`）等待所有流水的前序指令完成。
- 流水间依赖由开发者通过mutex建立。同一组同步依赖需使用相同的`mutex_id`，不同同步依赖建议使用不同的`mutex_id`，否则实际同步行为可能与预期不符。`lock`与`unlock`必须严格成对使用，并使用相同的`Pipe`和`mutex_id`；同一`mutex_id`与`Pipe`的`lock`/`unlock`组合不得嵌套使用。

## 总结

本章介绍了Tensor API的定位、核函数（Kernel）结构、以Tensor和Layout描述存储层次的方法、mutex同步机制以及三类算子的开发入口。后续章节按算子类型展开：[Reg矢量计算编程](./reg_vector_computation.md)介绍寄存器矢量计算及GM与UB之间的搬运，[Cube矩阵计算编程](./cube_matrix_computation.md)介绍矩阵分形、搬运与mmad计算。

