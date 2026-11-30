# merge_mode

## 功能说明

头文件路径：`"tensor_api/experimental/arch/vector/defs/reg_enum.h"`。

`merge_mode`用于指定带Mask的寄存器写入操作中，目的寄存器未被Mask选中的元素如何处理。

## 类型定义

```cpp
enum class merge_mode {
    zeroing,
    merging,
};
```

## 枚举值说明

| 枚举值 | 说明 |
| :-- | :-- |
| zeroing | Mask未选择的元素在目的寄存器中置0。 |
| merging | Mask未选择的元素在目的寄存器中保留原值。 |

## 使用说明

`merge_mode`作为模板参数使用。以[fill](../register_broadcast/fill.md)接口为例，默认采用`merge_mode::zeroing`；需要保留目的寄存器中Mask未选中的元素时，按如下方式指定`merge_mode::merging`：

```cpp
dst = asc::te::experimental::fill<asc::te::experimental::merge_mode::merging>(dst, value, mask);
```

以`fill`接口为例，zeroing和merging模式分别如下图所示。Tensor API通过`merge_mode`模板参数选择合并模式：`zeroing`模式下Mask未选中的元素置0，`merging`模式下Mask未选中的元素保留`dst`原值。

**图1** zeroing模式<a id="fig1"></a>

![](../../../../figures/zeroing_tensor_api.svg "zeroing模式")

**图2** merging模式<a id="fig2"></a>

![](../../../../figures/merging_tensor_api.svg "merging模式")
