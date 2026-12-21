# 半元素Layout

半元素Layout是`hif4_scale`类型Scale数据构造`Zz`/`Nn`分形Layout时的半元素粒度语法糖。`hif4_scale`为4字节类型，每个元素封装一个64元素组的量化系数；硬件内部按`fp8_e8m0_t`（1字节）配合C0=2处理，1个`hif4_scale`对应2个半元素。通过`make_frame_layout`的trait参数传入`c0_element_half`后，行/列构造参数直接以`hif4_scale`为单位，无需手动乘以4换算为e8m0个数，ScaleK也无需按2对齐。

## 功能说明

- `c0_element_half`为新增的layout trait，表示分形内C0维按半元素粒度处理，数值上等价于1（1个半元素为2字节，即半个`hif4_scale`）。
- ScaleA的`Zz`分形Layout通过`make_frame_layout<zz_layout_ptn, c0_element_half>(m, scale_k)`构造，ScaleB的`Nn`分形Layout通过`make_frame_layout<nn_layout_ptn, c0_element_half>(scale_k, n)`构造，其中`scale_k = ceil_div(k, 64)`。Layout分形内维度以半元素为单位，分形外维度以`hif4_scale`为单位。
- 支持Batch维度：`make_frame_layout<zz_layout_ptn, c0_element_half>(batch, m, scale_k)`。
- [crd2idx](../../layout/crd2idx.md)坐标计算和[slice](../../tensor/slice.md)切片的逻辑坐标、形状同样以`hif4_scale`为单位，接口内部自动完成半元素换算。
- Global Memory到L1 Buffer的Scale搬运（`ScaleAND2ZZ`、`ScaleADN2ZZ`、`ZZ2ZZ`、`ScaleBND2NN`、`ScaleBDN2NN`、`NN2NN`）以及L1 Buffer到L0ScaleA/L0ScaleB搬运自动适配半元素粒度Layout，`copy`调用形式保持不变。

## hif4_scale与半元素

`hif4_scale`是MX矩阵乘法中ScaleA/ScaleB的数据类型，为4字节类型，每个元素封装一个64元素组的量化系数（图中以`E6M2+E1_8+E1_16`表示）。下图为MX矩阵乘法中Data Matrix A/B、Scale Matrix A/B与Matrix C的Layout排布示意，其中Scale Matrix A/B的每个4字节`hif4_scale`在物理存储上可拆分为两个2字节部分。

**图1**  MX矩阵乘法Scale Layout示意图

![MX矩阵乘法Scale Layout示意图](../../../../figures/hif4_scale_mmad_scale_layout.png)

半元素Layout将1个`hif4_scale`（4 Byte）拆分为2个半元素（2 Byte），分形内C0维按半元素粒度计数。下图以ScaleK为5为例，说明半元素的拆分方式、旧/新Layout构造方式的差异，以及`Zz`/`Nn`分形的半元素形状：`Zz`分形的C0维位于列方向（ScaleK × 2个半元素列），`Nn`分形的C0维位于行方向（ScaleK × 2个半元素行）。

**图2**  hif4_scale半元素Layout示意图

![hif4_scale半元素Layout示意图](../../../../figures/hif4_scale_half_element.png)

图中红色箭头表示半元素在内存中的存储顺序：`Zz`分形沿M方向（16行）连续存储后转向下一个半元素列（Z形箭头），`Nn`分形沿N方向（16列）连续存储后转向下一个半元素行（Z的转置N形箭头）；灰色虚线为`hif4_scale`边界，每个`hif4_scale`由2个相邻半元素组成。

## 使用示例

```cpp
#include "tensor_api/tensor.h"

using namespace asc::te;

// scale_k以hif4_scale为单位：scale_k = ceil_div(k, 64)，无需乘以4换算为e8m0个数，也无需按2对齐
auto l1_scalea = make_tensor(make_mem_ptr(l1_scalea_addr),
    make_frame_layout<zz_layout_ptn, c0_element_half>(m, scale_k));
auto l1_scaleb = make_tensor(make_mem_ptr(l1_scaleb_addr),
    make_frame_layout<nn_layout_ptn, c0_element_half>(scale_k, n));

// GM -> L1、L1 -> L0ScaleA/L0ScaleB搬运调用形式保持不变，接口自动适配半元素粒度Layout
auto copy_gm_to_l1_atom = make_copy(copy_gm_to_l1{}, gm_to_l1_trait_default{});
copy(copy_gm_to_l1_atom, l1_scalea, gm_scalea);

auto copy_l1_to_l0scalea_atom = make_copy(copy_l1_to_l0scalea{}, l1_to_l0scalea_trait_default{});
copy(copy_l1_to_l0scalea_atom, l0scalea, l1_scalea);

// slice的坐标和形状直接以hif4_scale为单位，接口内部自动换算为半元素
auto sub = slice(l1_scalea, make_coord(0, 2), make_shape(8, 3));
```

## 约束说明

- 该特性仅用于`hif4_scale`类型Scale数据的`Zz`/`Nn`分形Layout，`hif4_scale`仅Ascend 960DT系列产品支持。
- `c0_element_half`在数值上等价于1，表示分形内C0维为1个半元素（2字节）；1个`hif4_scale`对应2个半元素。
- GM上ScaleA/ScaleB的`ScaleAND`/`ScaleADN`/`ScaleBND`/`ScaleBDN`布局仍以e8m0粒度排布，4字节`hif4_scale`会被拆分为低2字节与高2字节两个half。
- L0ScaleA/L0ScaleB的目的地址仍由对应L0A/L0B矩阵地址按地址编码关系推导得到，不能将普通L0A/L0B地址直接作为L0ScaleA/L0ScaleB地址使用。
