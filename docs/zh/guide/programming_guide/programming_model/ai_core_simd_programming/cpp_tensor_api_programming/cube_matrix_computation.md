# Cube矩阵计算编程

本文介绍基于Tensor API，依托L1 Buffer、L0A/L0B/L0C Buffer实现矩阵计算的开发方法。Cube计算单元部署于AIC核，L0A Buffer存放左矩阵，L0B Buffer存放右矩阵，L0C Buffer保存初始累加值与矩阵计算结果。Tensor API用Layout Pattern表达各Buffer的分形格式，用`copy`完成GM、L1、L0之间的数据搬运，用`mmad`完成矩阵乘加，搬运和计算参数由Tensor的Layout推导。

> 📌 各接口的产品支持、数据类型和约束以对应API参考页的“产品支持情况”为准。

## Cube矩阵计算核心步骤

Cube矩阵计算分为数据搬入、数据加载、矩阵计算、数据搬出四个阶段：

1. 通过`copy`把GM中的矩阵搬入L1 Buffer，可随路完成ND到NZ等格式转换。
2. 通过`copy`把L1 Buffer中的数据加载到L0A Buffer和L0B Buffer。
3. 调用`mmad`执行矩阵乘加，结果写入L0C Buffer。
4. 通过`copy`把L0C Buffer中的结果搬出到GM、UB或L1 Buffer，可随路完成格式转换、量化和ReLU。

## 矩阵计算内存管理

### 矩阵计算内存申请

片上Buffer通过地址空间修饰符声明数组，再通过`make_mem_ptr`和`make_tensor`封装为带分形Layout的Tensor。各Buffer的修饰符与支持的Layout Pattern如下，Pattern的Shape和Stride定义见[layout和层次化表述法](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)，各Pattern的语义见[make_frame_layout](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)：

| Buffer | 修饰符 | 支持的Layout Pattern | 说明 |
|---|---|---|---|
| L1 Buffer | `__cbuf__` | [`nd_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)、[`dn_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)、[`nz_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[`zn_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[`zz_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[`nn_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md)、[`nc1hwc0_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) | 矩阵搬入的缓存，具体Pattern由源Tensor格式和搬运通路决定 |
| L0A Buffer | `__ca__` | [`nz_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) | 左矩阵A |
| L0B Buffer | `__cb__` | [`zn_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) | 右矩阵B |
| L0C Buffer | `__cc__` | [`nz_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) | 结果矩阵C |
| BiasTable Buffer | `__biasbuf__` | [`nd_ext_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md)、[`nd_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md) | bias数据，通过`copy_l1_to_biastable`从L1搬入 |
| Fixpipe Buffer | `__fbuf__` | [`nd_ext_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/make_frame_layout.md) | 随路量化参数，通过`copy_l1_to_fixbuf`从L1搬入 |
| L0ScaleA Buffer | 由L0A Buffer地址派生 | [`zz_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) | MX矩阵计算的ScaleA |
| L0ScaleB Buffer | 由L0B Buffer地址派生 | [`nn_layout_ptn`](../../../../../api/SIMD-API/tensor_api/layout/layout_hierarchical_representation.md) | MX矩阵计算的ScaleB |

BiasTable Buffer用于带bias的矩阵计算，bias在L1 Buffer中以`nd_ext_layout_ptn`存放，通过`copy_l1_to_biastable`搬入后作为`mmad`的bias输入，支持batch模式。以下代码摘自[batch_matmul_tensor_api样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/04_matrix_compute/02_batch_matmul/batch_matmul_tensor_api.asc)，为带bias的矩阵计算申请BiasTable Buffer并封装Tensor：

```cpp
using namespace asc::te;

// BiasTable Buffer使用__biasbuf__声明
__cbuf__ T l1_bias_buf[l1_batch_size * n];
__biasbuf__ float l0_bias_buf[l0_batch_size * n];

// bias在L1和BiasTable上均保持nd_ext布局，最外层为Batch维
auto l1_bias_tensor =
    make_tensor(make_mem_ptr(l1_bias_buf), make_frame_layout<nd_ext_layout_ptn, T>(l1_batch_size, 1, n));
auto l0_bias_tensor =
    make_tensor(make_mem_ptr(l0_bias_buf), make_frame_layout<nd_ext_layout_ptn>(l0_batch_size, 1, n));

// L1 -> BiasTable的搬运Atom
auto copy_l12bt_atom = make_copy(copy_l1_to_biastable{}, l1_to_biastable_trait_default{});
```

L0ScaleA Buffer和L0ScaleB Buffer不单独声明数组，其首地址由对应L0A/L0B Buffer的首地址除以换算系数推导得到，换算系数通过`get_scale_divisor<T>()`获取（T为矩阵A/B的数据类型，默认返回16），需通过`make_mem_ptr<location::l0scalea, fp8_e8m0_t>`和`make_mem_ptr<location::l0scaleb, fp8_e8m0_t>`显式指定存储位置，详见[copy_l1_to_l0scalea](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0scalea.md)和[copy_l1_to_l0scaleb](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0scaleb.md)。

以下代码摘自[matmul_tensor_api样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/04_matrix_compute/01_matmul/matmul.asc)，为单核分块申请L1、L0A、L0B、L0C Buffer：

```cpp
using namespace asc::te;

// Layout per level: GM uses nd_ext (linear row-major); L1 A/B, L0A and L0C use the Nz fractal,
// L0B uses the Zn fractal, matching each buffer's data format for the L1->L0 copies.
auto l1_a_layout = make_frame_layout<nz_layout_ptn>(base_m, k);
auto l1_b_layout = make_frame_layout<nz_layout_ptn>(k, base_n);
auto l0_a_layout = make_frame_layout<nz_layout_ptn>(base_m, base_k);
auto l0_b_layout = make_frame_layout<zn_layout_ptn>(base_k, base_n);
auto l0_c_layout = make_frame_layout<nz_layout_ptn>(base_m, base_n);

__cbuf__ half l1_a_buf[base_m * k];
__cbuf__ half l1_b_buf[k * base_n];
__ca__ half l0_a_buf[base_m * base_k];
__cb__ half l0_b_buf[base_k * base_n];
__cc__ float l0_c_buf[base_m * base_n];

auto l1_a_tensor = make_tensor(make_mem_ptr(l1_a_buf), l1_a_layout);
auto l1_b_tensor = make_tensor(make_mem_ptr(l1_b_buf), l1_b_layout);
auto l0_a_tensor = make_tensor(make_mem_ptr(l0_a_buf), l0_a_layout);
auto l0_b_tensor = make_tensor(make_mem_ptr(l0_b_buf), l0_b_layout);
auto l0_c_tensor = make_tensor(make_mem_ptr(l0_c_buf), l0_c_layout);
```

Buffer容量由开发者根据分块大小保证。分形布局要求行列方向满足对齐约束，例如Nz分形的行方向需16对齐、列方向需32字节对齐，`make_frame_layout`会按Pattern生成对应的Shape和Stride，开发者需保证分块参数满足硬件粒度。

### 矩阵计算内存布局

#### Layout的层次化表述

Layout用Shape和Stride表达排布格式。Shape描述各维度逻辑大小，Stride描述相邻元素在物理存储中的间隔，单位为元素。相同的Shape配合不同的Stride可以表达不同的排布，例如行优先和列优先：

- 行优先：Shape `(2, 4)`，Stride `(4, 1)`
- 列优先：Shape `(2, 4)`，Stride `(1, 2)`

![行优先排布](../../../../figures/row_major.drawio.svg)
![列优先排布](../../../../figures/col_major.drawio.svg)

图中每个方格的数字表示该位置元素在内存中的顺序。矩阵坐标 `(1, 0)` 在行优先和列优先下对应不同的内存顺序。

复杂排布无法用单个整数表达时，Shape和Stride的元素可以是元组。元组的第一个元素描述内层矩阵的大小，第二个元素描述外层矩阵的大小。例如Shape `((2, 3), (2, 4))`、Stride `((1, 4), (2, 12))` 表示内外两层矩阵：

![层次化Layout表达](../../../../figures/hier_layout.png)

#### 矩阵计算中的分形表达

Cube单元采用分块计算逻辑，硬件最小计算粒度为分形块，可并行处理多个分形。分形块大小取决于数据类型：对于half类型，分形形状为16×16（32B/sizeof(half)=16）；对于int8类型，分形形状为16×32或32×16（32B/sizeof(int8)=32）。传统行主序、列主序等线性存储模式下，读取分形块时会产生大量非连续内存访问，大幅降低访存效率。

为解决该问题，昇腾引入矩阵分形存储格式。软件层会对数据重新排布，让每个分形块在物理内存中连续存储，硬件单次读取即可加载整块数据，消除零散寻址带来的开销，有效提升数据吞吐能力。分形粒度是Cube单元的基础计算规范，具体分形形状因数据类型而异。

在Tensor API中，分形格式通过Layout Pattern表达。四维Layout的表达形式为：

```text
Layout = ((Shape) : (Stride))
Shape = ((ShapeRow0, ShapeRow1), (ShapeColumn0, ShapeColumn1))
Stride = ((StrideRow0, StrideRow1), (StrideColumn0, StrideColumn1))
```

分形名称用两个字母命名，大写字母表示分形矩阵之间的排列顺序（Z为行主序，N为列主序），小写字母表示分形矩阵内部元素的排列顺序。每种分形格式对应一个Layout Pattern，通过`make_frame_layout<Pattern>`构造：

| 分形格式 | Layout Pattern | 排布方式 | 主要用途 |
|---|---|---|---|
| ND | `nd_layout_ptn`、`nd_ext_layout_ptn` | 行优先连续 | GM上的原始矩阵 |
| DN | `dn_layout_ptn`、`dn_ext_layout_ptn` | 列优先连续 | GM上的列优先矩阵 |
| Nz | `nz_layout_ptn` | 大N（外层列主序）+ 小z（内层行主序） | L1、L0A、L0C Buffer |
| Zn | `zn_layout_ptn` | 大Z（外层行主序）+ 小n（内层列主序） | L0B Buffer，以及GM和L1上离线排布好的右矩阵 |
| Zz | `zz_layout_ptn` | 大Z（外层行主序）+ 小z（内层行主序） | MX场景的ScaleA（L1、L0ScaleA Buffer） |
| Nn | `nn_layout_ptn` | 大N（外层列主序）+ 小n（内层列主序） | MX场景的ScaleB（L1、L0ScaleB Buffer） |

矩阵乘法C = A × B要求左矩阵A使用Nz格式，右矩阵B使用Zn格式，结果矩阵C使用Nz格式：

![矩阵乘法场景涉及的数据格式](../../../../figures/matmul_data_1.png)

**ND格式（N-Dimension）**

ND格式是通用的N维张量格式，数据在内存中连续线性存放，通常存在于GM中。在进行矩阵运算前，通常需要将其转换为Nz格式以适配Cube计算单元。ND格式对应`nd_layout_ptn`，GM侧的连续矩阵通常用`nd_ext_layout_ptn`表达。

**Nz格式**

Nz格式主要用于L1 Buffer和L0C Buffer中存放数据。L0A Buffer也采用Nz分形格式。Nz格式对应`nz_layout_ptn`，采用大N（外部列主序）+ 小z（内部行主序）的方式排布：

![Nz内存排布示意图](../../../../figures/nz_layout.drawio.svg)

Nz是Ascend架构的中间格式，介于线性数据（ND）和计算专用数据（Zz/Zn）之间，便于格式转换。大N排布（列主序Block）的设计通常是为了配合多核并行或后续算子（如Vector向量计算）在处理通道（Channel）维度数据时的便利性。

Nz格式的内层分形中，行方向固定为16行，列方向固定为`32 / sizeof(T)`个元素，内层按Z字形组织、外层按N字形组织。`make_frame_layout<nz_layout_ptn>`根据形状参数自动生成该四维Layout，开发者无需手写层次化的Shape和Stride。

**Zn格式**

Zn格式主要用于L0B Buffer中存放数据，如果离线处理好的右矩阵数据直接为Zn格式，则在GM和L1 Buffer上存储该格式。该格式采用大Z（外部行主序）+ 小n（内部列主序），对应`zn_layout_ptn`：

![Zn格式（以half类型为例）](../../../../figures/zn_half.drawio.svg)

矩阵乘法需读取B矩阵列向量。普通行主序存储导致列数据地址跳跃。Zn格式在分形内部按列存储，使列数据在L0B中紧凑排列，便于Cube单元右侧通道线性读取完整列向量，避免跨步访问。

**Zz格式**

Zz格式采用大Z（外层行主序）+ 小z（内层行主序），外层分形矩阵和内层分形矩阵均按行优先排布，对应`zz_layout_ptn`。

在Tensor API中，Zz格式用于MX场景的ScaleA数据，在L1 Buffer和L0ScaleA Buffer上存放，数据类型为`fp8_e8m0_t`。Zz分形为16 × 2，行方向为16个Scale元素、列方向为2个Scale元素；分形内部与分形之间均按行主序组织，即同一行的分形在内存中连续，行方向跨度由整行分形块数决定。ScaleA的逻辑形状为`(M, ceil_div(K, 32))`，行方向按16对齐、列方向按2对齐，单个Scale元素对应矩阵A中K方向上32个输入元素。

Zz格式按行连续的特点与ScaleA的访问方式一致：MX矩阵计算中，ScaleA沿M方向逐行与矩阵A的K方向数据配合使用，`copy_l1_to_l0scalea`从L1搬运ScaleA到L0ScaleA Buffer时保持该排布。

**Nn格式**

Nn格式采用大N（外层列主序）+ 小n（内层列主序），外层分形矩阵和内层分形矩阵均按列优先排布，对应`nn_layout_ptn`。

在Tensor API中，Nn格式用于MX场景的ScaleB数据，在L1 Buffer和L0ScaleB Buffer上存放，数据类型为`fp8_e8m0_t`。Nn分形为2 × 16，行方向为2个Scale元素、列方向为16个Scale元素；分形内部与分形之间均按列主序组织，即同一列的分形在内存中连续，列方向跨度由整列分形块数决定。ScaleB的逻辑形状为`(ceil_div(K, 32), N)`，行方向按2对齐、列方向按16对齐，单个Scale元素对应矩阵B中K方向上32个输入元素。

Nn格式按列连续的特点与ScaleB的访问方式一致：MX矩阵计算中，ScaleB沿N方向逐列与矩阵B的K方向数据配合使用，`copy_l1_to_l0scaleb`从L1搬运ScaleB到L0ScaleB Buffer时保持该排布。

#### 格式转换

GM中的原始数据为ND通用线性格式，而L1 Buffer要求使用Nz格式，因此数据搬运过程中需要完成ND到Nz的格式转换。在Tensor API中，源、目的Tensor的Layout Pattern决定转换方式，`copy`自动选择对应的通路实现。

![ND2NZ格式转换](../../../../figures/nd2nz_conv.png)

以上图为例，图中展示了一个M=40、K=56的矩阵（数据类型为half）在从GM搬运至L1 Buffer并转换为Nz格式时的内存排布变化：

- **原始数据（ND格式）**：GM中存储的是原始矩阵，shape为40×56，数据呈线性连续排布，遵循行主序规则。
- **对齐与填充（Padding）**：由于Cube单元的分形要求，目标矩阵必须能够被16×16的Block整除。M轴原始为40不能被16整除，需向上补齐至48（16×3）；K轴原始为56不能被16整除，需向上补齐至64（16×4）。图中灰色区域为补齐产生的无效数据，白色区域为原始有效数据。
- **重排布（Nz格式）**：L1 Buffer中，数据被重组为3×4个分形块，每个16×16的小方块内部以及方块之间均按特定的Z字形顺序存储，完成从“线性”到“分形”的物理映射。

以下代码将GM中`nd_ext_layout_ptn`排布的矩阵搬入L1 Buffer的`nz_layout_ptn` Tensor，源、目的Pattern不同，`copy`自动推导ND2NZ格式转换和Padding：

```cpp
// GM侧为nd_ext布局，通过slice取当前核的分块；L1侧为nz布局
auto gm_a = make_tensor(make_mem_ptr(a), make_frame_layout<nd_ext_layout_ptn>(m, k));
auto global_a = gm_a.slice(make_coord(m_iter_idx * single_core_m, 0), make_shape(base_m, k));
auto l1_a_layout = make_frame_layout<nz_layout_ptn>(base_m, k);
__cbuf__ half l1_a_buf[base_m * k];
auto l1_a_tensor = make_tensor(make_mem_ptr(l1_a_buf), l1_a_layout);

// 源、目的Pattern不同，copy自动推导ND2NZ格式转换和Padding
auto copy_gm2l1_atom = make_copy(copy_gm_to_l1{}, gm_to_l1_trait_default{});
copy(copy_gm2l1_atom, l1_a_tensor, global_a);
```

#### Layout的构造

普通Layout通过`make_layout`构造，分形Layout推荐通过`make_frame_layout`按Pattern构造：

```cpp
// 普通三维Layout
auto three_dim_layout = make_layout(make_shape(128, 256, 128));

// Nz分形Layout：外层大小为(128, 256)，数据类型为half
auto nz_layout = make_frame_layout<nz_layout_ptn, half>(128, 256);

// 矩阵乘的各层Layout
auto nd_layout = make_frame_layout<nd_ext_layout_ptn>(m, k);
auto zn_layout = make_frame_layout<zn_layout_ptn>(k, n);
```

分形Layout也可以用`make_layout`直接构造层次化的Shape。以数据类型为`half`、外层大小为(128, 256)的Nz分形为例，其内层分形为16 × 16，对应的四维Shape为((16, 128 / 16), (16, 256 / 16))：

```cpp
auto nz_layout_by_shape = make_layout(make_shape(make_shape(16, 8), make_shape(16, 16)));
```

`make_frame_layout`会根据Pattern自动生成内层分形的Shape和Stride，开发者只需感知对应存储上的分形结构，无需直接书写四维Layout，因此实际开发中优先使用`make_frame_layout`。

`make_frame_layout`的第二个模板参数用于指定内层分形的C0大小（C0维度的元素个数），有三种常用写法：

- 传入数据类型（如`make_frame_layout<nz_layout_ptn, half>`）：按`32 / sizeof(T)`自动推导C0，例如half得到C0=16、float得到C0=8、fp8得到C0=32；fp4x2类型按64字节计算，得到C0=64；
- 传入C0常量（如`make_frame_layout<nz_layout_ptn, 16>`）：直接指定C0=16，适用于C0与数据类型默认推导值不同的场景，例如float类型的L0C分形需要按C0=16组织；
- 省略第二个模板参数：部分Pattern（如`nd_layout_ptn`、`nd_ext_layout_ptn`）不需要指定C0，接口使用内置取值。

### 基于Layout的Tensor表达

Tensor由Pointer和Layout组成，通过`make_tensor`构造。`slice`可获取Tensor的局部子块，例如获取当前核负责的GM分块：

```cpp
using namespace asc::te;

// GM侧Tensor：nd_ext布局
auto gm_a = make_tensor(make_mem_ptr(a), make_frame_layout<nd_ext_layout_ptn>(m, k));
auto gm_b = make_tensor(make_mem_ptr(b), make_frame_layout<nd_ext_layout_ptn>(k, n));
auto gm_c = make_tensor(make_mem_ptr(c), make_frame_layout<nd_ext_layout_ptn>(m, n));

// 通过slice获取当前核负责的输出分块对应的输入视图
auto global_a = gm_a.slice(make_coord(m_iter_idx * single_core_m, 0), make_shape(base_m, k));
auto global_b = gm_b.slice(make_coord(0, n_iter_idx * base_n), make_shape(k, base_n));
auto global_c = gm_c.slice(
    make_coord(m_iter_idx * single_core_m, n_iter_idx * base_n), make_shape(base_m, base_n));
```

`slice`得到的子Tensor与原Tensor共享底层存储，只改变起始位置和视图范围。搬运接口根据子Tensor的Shape推导搬运区域，无需手动计算偏移和长度。

除`slice`外，Tensor还提供`operator[]`和`operator()`用于访问和提取数据：`operator[]`按索引访问元素，`operator()`用于提取子Tensor。这些接口与`slice`一样只改变访问视图，不复制底层数据。

## 矩阵搬运能力说明

矩阵搬运通过[copy](../../../../../api/SIMD-API/tensor_api/data_move/data_move.md)统一调用，`make_copy`构造与通路匹配的Atom。各通路对应的Operation和默认Trait如下：

| 数据通路 | Operation | 默认Trait | 随路处理 |
|---|---|---|---|
| [GM → L1](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_gm_to_l1.md) | `copy_gm_to_l1{}` | `gm_to_l1_trait_default{}` | ND/DN到Nz/Zn格式转换、Batch搬运、Scale数据、卷积特征图 |
| [L1 → L0A](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0a.md) | `copy_l1_to_l0a{}` | `l1_to_l0a_trait_default{}` | Nz→Nz、Zn→Nz转置、Img2Col |
| [L1 → L0B](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0b.md) | `copy_l1_to_l0b{}` | `l1_to_l0b_trait_default{}` | Nz→Zn格式转换、Batch搬运 |
| [L1 → L0ScaleA](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0scalea.md) | `copy_l1_to_l0scalea{}` | `l1_to_l0scalea_trait_default{}` | 无 |
| [L1 → L0ScaleB](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_l0scaleb.md) | `copy_l1_to_l0scaleb{}` | `l1_to_l0scaleb_trait_default{}` | 无 |
| [L1 → BiasTable](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_biastable.md) | `copy_l1_to_biastable{}` | `l1_to_biastable_trait_default{}` | bias数据类型转换 |
| [L1 → Fixpipe Buffer](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/copy_l1_to_fixbuf.md) | `copy_l1_to_fixbuf{}` | `l1_to_fixbuf_trait_default{}` | 无 |
| [L0C → GM](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_store/copy_l0c_to_gm.md) | `copy_l0c_to_gm{}` | `l0c_to_gm_trait_default{}` | Nz到ND/DN/Nz/NC1HWC0/NHWC/NCHW格式转换、随路量化、ReLU |
| [L0C → UB](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_store/copy_l0c_to_ub.md) | `copy_l0c_to_ub{}` | `l0c_to_ub_trait_default{}` | 格式转换、量化、双目标模式 |
| [L0C → L1](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_store/copy_l0c_to_l1.md) | `copy_l0c_to_l1{}` | `l0c_to_l1_trait_default{}` | 非量化搬运、量化、随路ReLU、通道拆分 |

### 矩阵数据搬入

#### GM到L1

GM到L1通路用于将矩阵数据从Global Memory（GM）搬入L1 Buffer。源、目的Tensor的Layout决定格式转换方式，无需手动配置：

```cpp
using namespace asc::te;

// 构造GM到L1的搬运Atom
auto copy_gm2l1_atom = make_copy(copy_gm_to_l1{}, gm_to_l1_trait_default{});

// 源为nd_ext布局，目的为nz布局，copy自动推导ND2NZ格式转换
copy(copy_gm2l1_atom, l1_a_tensor, global_a);
copy(copy_gm2l1_atom, l1_b_tensor, global_b);
```

#### L1到L0A/L0B

L1到L0A/L0B通路以512字节数据分形为基本搬运单位，将左矩阵从L1 Buffer搬入L0A Buffer，或将右矩阵从L1 Buffer搬入L0B Buffer。以`half`类型为例，分形矩阵形态为16 × 16。

L1到L0A通路支持`nz_layout_ptn`到`nz_layout_ptn`的非转置搬运和`zn_layout_ptn`到`nz_layout_ptn`的转置搬运；L1到L0B通路支持`nz_layout_ptn`到`zn_layout_ptn`的格式转换和`zn_layout_ptn`到`zn_layout_ptn`的搬运。源、目的Tensor的Layout Pattern决定搬运模式，无需手动配置。

```cpp
using namespace asc::te;

auto copy_l12l0a_atom = make_copy(copy_l1_to_l0a{}, l1_to_l0a_trait_default{});
auto copy_l12l0b_atom = make_copy(copy_l1_to_l0b{}, l1_to_l0b_trait_default{});

// 源为nz布局，目的为nz布局，执行非转置搬运；按K方向切片取当前迭代所需的分块
copy(
    copy_l12l0a_atom, l0_a_tensor,
    l1_a_tensor.slice(make_coord(0, k_iter * base_k), make_shape(base_m, base_k)));
// 源为nz布局，目的为zn布局，搬运时完成Nz到Zn格式转换；按K方向切片取当前迭代所需的分块
copy(
    copy_l12l0b_atom, l0_b_tensor,
    l1_b_tensor.slice(make_coord(k_iter * base_k, 0), make_shape(base_k, base_n)));
```

各通路的详细格式组合、数据类型和约束见[矩阵计算搬入总体说明](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_load/overall_description.md)。

### 矩阵数据搬出

L0C Buffer中的结果为Nz格式，搬出时根据目的Tensor的Layout自动选择随路格式转换。随路量化、ReLU、通道拆分等特性通过Trait配置，unit_flag等运行时参数通过`with`绑定：

```cpp
using namespace asc::te;

// 构造L0C到GM的搬出Atom，目的为nd_ext布局时自动执行Nz2ND
auto copy_l0c2gm_atom = make_copy(copy_l0c_to_gm{}, l0c_to_gm_trait_default{});
copy(copy_l0c2gm_atom, global_c, l0_c_tensor);
```

随路量化的参数绑定方式、L0C到UB的双目标模式、通道拆分与合并等特性，详见[矩阵搬出关键特性](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_store_key_features/cube_store_key_features.md)和[矩阵计算搬出总体说明](../../../../../api/SIMD-API/tensor_api/matrix_compute/cube_compute_store/overall_description.md)。

## 矩阵计算能力说明

[mmad](../../../../../api/SIMD-API/tensor_api/matrix_compute/mmad_compute/mmad.md)用于完成L0A Buffer上左矩阵A和L0B Buffer上右矩阵B的矩阵乘加，结果写入L0C Buffer。矩阵参数如下：

| 矩阵 | 物理位置 | 维度 | Layout Pattern |
|---|---|---|---|
| 左矩阵A | L0A Buffer | M × K | `nz_layout_ptn` |
| 右矩阵B | L0B Buffer | K × N | `zn_layout_ptn` |
| 结果矩阵C | L0C Buffer | M × N | `nz_layout_ptn` |

计算结果写入L0C Buffer中的结果矩阵C。未传入bias时，`mmad_params::init_with_zero`决定L0C的初始化方式：为`true`时首次计算前将C初始化为0，结果等价于`C = A * B`，通常用于K方向首次累加；为`false`时保留C的已有内容并执行累加，等价于`C = A * B + C`，通常用于后续K分块累加。

传入bias时，bias作为结果矩阵C的初始值参与计算，结果等价于`C = A * B + Bias`。bias需在调用`mmad`前通过`copy_l1_to_biastable`搬入BiasTable Buffer，其数据类型与左矩阵A、右矩阵B的组合有关：`int8_t * int8_t -> int32_t`时bias为`int32_t`，其余组合为`float`。

### Operation、Trait、Params与Atom

一次矩阵计算通过Operation、Trait、Params与Atom四类信息描述：

- **Operation**：选择计算类型，矩阵计算使用`mmad_operation{}`。
- **Trait**：描述编译期确定的静态特性，由`mmad_trait`表达，在构造Atom时传入。例如`mmad_trait_default{}`表示普通矩阵计算；MX场景需要自定义Trait，将`mmad_type`设置为`mmad_type::mx`（写法见下文MX场景）。
- **Params**：描述运行时参数，由`mmad_params`表达，包括实际参与计算的M/N/K、`unit_flag`模式和`init_with_zero`，通过`with`绑定到Atom。例如`mmad_params para{base_m, base_n, base_k, unit_flag_mode::disable, k_iter == 0}`表示本轮分块大小为`base_m × base_k`、`base_k × base_n`，关闭细粒度并行，并在首轮（`k_iter == 0`）将L0C初始化为0。
- **Atom**：保存Operation和Trait的配置，由`make_mmad`构造，可在构造时绑定Trait，并在调用前通过`with`绑定Params。

完整的Matmul按K方向循环执行L1到L0的搬运和mmad，每轮搬运一个`base_k`分块，首轮将L0C初始化为0，后续轮次在L0C上累加。循环的写法见[matmul_tensor_api样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/04_matrix_compute/01_matmul/matmul.asc)。

```cpp
using namespace asc::te;

// 普通矩阵计算：从Operation和默认Trait构造Atom
auto mmad_atom = make_mmad(mmad_operation{}, mmad_trait_default{});

// 绑定运行时参数：本轮分块大小为base_m × base_k、base_k × base_n，
// 关闭细粒度并行，k_iter == 0表示首轮将L0C初始化为0
mmad_params para{base_m, base_n, base_k, unit_flag_mode::disable, k_iter == 0};

// 执行矩阵乘加，结果写入l0_c_tensor
mmad(mmad_atom.with(para), l0_c_tensor, l0_a_tensor, l0_b_tensor);
```

Operation、Trait、Params与Atom的组合关系详见[Algorithm](../../../../../api/SIMD-API/tensor_api/algorithm.md)。

GEMV、HF32、unit_flag等关键特性详见[mmad计算关键特性](../../../../../api/SIMD-API/tensor_api/matrix_compute/mmad_compute_key_features/mmad_compute_key_features.md)。

### MX场景的矩阵计算

MX场景用于MxFP4、MxFP8等带缩放因子的低精度矩阵计算。与普通矩阵计算相比，MX场景有以下差异：

- **计算入口**：没有单独的函数接口，通过Trait切换。自定义一个Trait类型，在其中将`mmad_type`设置为`mmad_type::mx`，再传入`make_mmad`构造Atom，写法见下方示例。
- **Scale数据**：ScaleA和ScaleB不作为`mmad`的函数参数传入，而是由硬件从对应的L0ScaleA Buffer和L0ScaleB Buffer隐式读取。调用`mmad`前，需先通过`copy_l1_to_l0scalea`和`copy_l1_to_l0scaleb`把Scale数据从L1搬入这两个Buffer。
- **Layout**：左矩阵A、右矩阵B、结果矩阵C的Layout Pattern与普通场景相同，仍为Nz、Zn、Nz。ScaleA在L1和L0ScaleA上使用`zz_layout_ptn`（Zz格式），分形为16 × 2；ScaleB在L1和L0ScaleB上使用`nn_layout_ptn`（Nn格式），分形为2 × 16。单个Scale元素对应K方向上32个输入矩阵元素；ScaleA的逻辑形状为`(M, ceil_div(K, 32))`，ScaleB为`(ceil_div(K, 32), N)`，行、列方向按各自分形补齐。
- **K方向约束**：K需为64的倍数。原始K不是64的倍数时，由开发者在搬运前将K向上补齐到64的倍数，并在GM上把矩阵A、B补齐区域对应的元素置0；`mmad_params::k`传入补齐后的K，矩阵A、B的L1/L0存储空间也按补齐后的K分配。补齐元素为0，因此补齐部分不贡献计算结果。

以下代码展示MX场景的Trait配置、Scale数据搬运和mmad调用：

```cpp
using namespace asc::te;

// 自定义Trait：将mmad_type设置为mmad_type::mx，选择MX计算
struct mmad_trait_mx {
    using TraitType = asc::te::mmad_trait;
    static constexpr const TraitType value = asc::te::mmad_trait(0, false, false, true, asc::te::mmad_type::mx);
};

constexpr uint16_t m = 16;
constexpr uint16_t n = 16;
constexpr uint16_t k = 64;

__ca__ fp8_e5m2_t l0a_buf[m * k];
__cb__ fp8_e5m2_t l0b_buf[k * n];
__cc__ float l0c_buf[m * n];

// 左矩阵、右矩阵的C0由数据类型推导（fp8为32）；结果矩阵为float类型，若按数据类型推导会得到C0=8，
// 因此显式传入C0常量16，保证L0C分形为16 × 16
auto l0a = make_tensor(make_mem_ptr(l0a_buf), make_frame_layout<nz_layout_ptn, fp8_e5m2_t>(m, k));
auto l0b = make_tensor(make_mem_ptr(l0b_buf), make_frame_layout<zn_layout_ptn, fp8_e5m2_t>(k, n));
auto l0c = make_tensor(make_mem_ptr(l0c_buf), make_frame_layout<nz_layout_ptn, 16>(m, n));

// ScaleA为Zz格式、分形16 × 2；ScaleB为Nn格式、分形2 × 16。数据类型均为fp8_e8m0_t，单个Scale元素对应K方向上32个输入元素
constexpr uint32_t scale_k = align_up_to(AscendC::Std::ceil_div(k, 32), 2);  // Scale在K方向的大小
__cbuf__ fp8_e8m0_t l1_scalea_buf[m * scale_k];
__cbuf__ fp8_e8m0_t l1_scaleb_buf[scale_k * n];
auto l1_scalea = make_tensor(make_mem_ptr(l1_scalea_buf), make_frame_layout<zz_layout_ptn, _2>(m, scale_k));
auto l1_scaleb = make_tensor(make_mem_ptr(l1_scaleb_buf), make_frame_layout<nn_layout_ptn, _2>(scale_k, n));

// L0ScaleA、L0ScaleB的地址由对应L0A/L0B Buffer的首地址除以换算系数得到，系数通过get_scale_divisor获取
auto l0_scalea_ptr = make_mem_ptr<location::l0scalea, fp8_e8m0_t>(
    reinterpret_cast<uint64_t>(l0a_buf) / get_scale_divisor<fp8_e5m2_t>());
auto l0_scaleb_ptr = make_mem_ptr<location::l0scaleb, fp8_e8m0_t>(
    reinterpret_cast<uint64_t>(l0b_buf) / get_scale_divisor<fp8_e5m2_t>());
auto l0_scalea = make_tensor(l0_scalea_ptr, make_frame_layout<zz_layout_ptn, _2>(m, scale_k));
auto l0_scaleb = make_tensor(l0_scaleb_ptr, make_frame_layout<nn_layout_ptn, _2>(scale_k, n));

// 调用mmad前，先把ScaleA、ScaleB从L1搬入L0ScaleA、L0ScaleB
auto copy_l12l0scalea_atom = make_copy(copy_l1_to_l0scalea{}, l1_to_l0scalea_trait_default{});
auto copy_l12l0scaleb_atom = make_copy(copy_l1_to_l0scaleb{}, l1_to_l0scaleb_trait_default{});
copy(copy_l12l0scalea_atom, l0_scalea, l1_scalea);
copy(copy_l12l0scaleb_atom, l0_scaleb, l1_scaleb);

mmad_params params(m, n, k, unit_flag_mode::disable, true);
// 使用自定义Trait构造Atom，选择MX计算
auto atom = make_mmad(mmad_operation{}, mmad_trait_mx{}).with(params);
mmad(atom, l0c, l0a, l0b);
```

MX场景支持的A、B数据类型组合、Scale数据类型和对齐要求详见[mmad接口说明](../../../../../api/SIMD-API/tensor_api/matrix_compute/mmad_compute/mmad.md)，多级Buffer与Scale搬运的完整实现可参考[matmul_mxfp4_high_performance样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance/README.md)。

## 矩阵计算的同步

GM到L1的搬入、L1到L0A/L0B的搬运、矩阵计算、结果搬出分别运行在MTE2、MTE1、M、FIX流水上。同一Buffer槽位在生产者流水和消费者流水上使用相同的`mutex_id`，生产者`unlock`后消费者`lock`。以下代码摘自[matmul_tensor_api样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/04_matrix_compute/01_matmul/matmul.asc)，展示L1槽位从MTE2到MTE1、L0C槽位从M到FIX的交接：

```cpp
using namespace asc::te;

// L1槽位：MTE2生产，MTE1消费
constexpr uint32_t l1_index = 0;
mutex<PIPE_MTE2> pipe_mte2_l1_index_mutex(l1_index);
mutex<PIPE_MTE1> pipe_mte1_l1_index_mutex(l1_index);

// L0C槽位：M生产，FIX消费
constexpr uint32_t l0c_index = 2;
mutex<PIPE_M> pipe_m_l0c_index_mutex(l0c_index);
mutex<PIPE_FIX> pipe_fix_l0c_index_mutex(l0c_index);

// MTE2阶段：搬入完成后释放
pipe_mte2_l1_index_mutex.lock();
copy(copy_gm2l1_atom, l1_a_tensor, global_a);
copy(copy_gm2l1_atom, l1_b_tensor, global_b);
pipe_mte2_l1_index_mutex.unlock();
pipe_mte1_l1_index_mutex.lock();

// K循环中的MTE1 -> M交接（略）

// M阶段：累加期间持有L0C锁
pipe_m_l0c_index_mutex.lock();
for (uint32_t k_iter = 0; k_iter < k_loop; ++k_iter) {
    // L1 -> L0搬运与mmad
}
pipe_m_l0c_index_mutex.unlock();

// FIX阶段：搬出完成后释放
pipe_fix_l0c_index_mutex.lock();
copy(copy_l0c2gm_atom, global_c, l0_c_tensor);
pipe_fix_l0c_index_mutex.unlock();

// Kernel结束前等待全部流水完成
sync_pipe(PIPE_ALL);
```

多级Buffer槽位的`mutex_id`规划与DoubleBuffer流水组织，可参考[matmul_mxfp4_high_performance样例](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance/README.md)。`mutex`、`lock_guard`与`sync_pipe`的接口说明见[同步控制](../../../../../api/SIMD-API/tensor_api/sync/sync.md)。

## Cube矩阵计算示例

| 样例 | 内容 |
|---|---|
| [matmul_tensor_api](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/04_matrix_compute/01_matmul/README.md) | 静态Shape多核Matmul，完整展示GM→L1→L0→L0C→GM流程 |
| [matmul_mxfp4_high_performance](../../../../../../../examples/01_simd_cpp_api/07_tensor_api/06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance/README.md) | 基于静态Tensor编程的高性能MxFP4 Matmul，含多级DoubleBuffer与细粒度流水同步 |
