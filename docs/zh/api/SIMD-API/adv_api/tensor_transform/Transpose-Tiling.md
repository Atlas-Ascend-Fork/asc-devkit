---
type: API
title: Transpose Tiling
description: 用于获取Transpose Tiling参数。
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.data_movement.layout_transform
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/tensor_transform/Transpose-Tiling.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms: []
---

# Transpose Tiling

## 功能说明

用于获取Transpose Tiling参数。

## 函数原型

> [!NOTE]说明
>GetConfusionTransposeMaxMinTmpSize、GetConfusionTransposeTilingInfo、GetConfusionTransposeOnlyTilingInfo接口废弃，并将在后续版本移除，请不要使用该接口。请使用GetTransposeMaxMinTmpSize、GetTransposeTilingInfo接口。

- 获取最小临时空间大小

    ```cpp
    void GetTransposeMaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const uint32_t transposeTypeIn, uint32_t& maxValue, uint32_t& minValue)
    ```

    ```cpp
    void GetConfusionTransposeMaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const uint32_t transposeTypeIn, uint32_t& maxValue, uint32_t& minValue)
    ```

- 获取Transpose Tiling

    ```cpp
    void GetTransposeTilingInfo(const AscendC::TensorShape& srcShape, const uint32_t stackBufferSize, const uint32_t typeSize, const uint32_t transposeTypeIn, optiling::ConfusionTransposeTiling& tiling)
    ```

    ```cpp
    void GetTransposeTilingInfo(const AscendC::TensorShape& srcShape, const uint32_t stackBufferSize, const uint32_t typeSize, const uint32_t transposeTypeIn, AscendC::tiling::ConfusionTransposeTiling& tiling)
    ```

    ```cpp
    void GetConfusionTransposeOnlyTilingInfo(const AscendC::TensorShape& srcShape, const uint32_t stackBufferSize, const uint32_t typeSize, optiling::ConfusionTransposeTiling& tiling)
    ```

    ```cpp
    void GetConfusionTransposeOnlyTilingInfo(const AscendC::TensorShape& srcShape, const uint32_t stackBufferSize, const uint32_t typeSize, AscendC::tiling::ConfusionTransposeTiling& tiling)
    ```

    ```cpp
    void GetConfusionTransposeTilingInfo(const AscendC::TensorShape& srcShape, const uint32_t stackBufferSize, const uint32_t typeSize, const uint32_t transposeTypeIn, optiling::ConfusionTransposeTiling& tiling)
    ```

    ```cpp
    void GetConfusionTransposeTilingInfo(const AscendC::TensorShape& srcShape, const uint32_t stackBufferSize, const uint32_t typeSize, const uint32_t transposeTypeIn, AscendC::tiling::ConfusionTransposeTiling& tiling)
    ```

## 参数说明

**表1** **GetTransposeMaxMinTmpSize接口参数说明**

| 参数名 | 输入/输出 | 含义 |
| --- | --- | --- |
| srcShape | 输入 | 输入Tensor的shape信息，参数类型为[AscendC::TensorShape](../data_structures/TensorShape.md)，具体srcShape传入格式为：<br><br>场景1：[B, N, S, H/N]<br><br>场景2：[B, N, S, H/N]<br><br>场景3：[B, N, S, H/N]<br><br>场景4：[B, N, S, H/N]<br><br>场景5：[B, N, S, H/N]<br><br>场景6：[B, N, S, H/N]<br><br>场景7：[H, W]<br><br>场景13：[H, W]或者[N, H, W]。支持如下产品：<!-- npu="960" id2 --><br>&bull; Ascend 960DT系列产品<!-- end id2 --><!-- npu="950" id3 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id3 --><br><br>场景14：[N, H, W]。支持如下产品：<!-- npu="960" id4 --><br>&bull; Ascend 960DT系列产品<!-- end id4 --><!-- npu="950" id5 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id5 --><br><br>场景15：[N, H, W]。支持如下产品：<!-- npu="960" id6 --><br>&bull; Ascend 960DT系列产品<!-- end id6 --><!-- npu="950" id7 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id7 --><br><br>场景16：[H, W]。支持如下产品：<!-- npu="960" id8 --><br>&bull; Ascend 960DT系列产品<!-- end id8 --><!-- npu="950" id9 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id9 --> |
| typeSize | 输入 | 输入的数据类型大小，单位为字节。比如输入的数据类型为half，此处应传入2。 |
| transposeTypeIn | 输入 | 用于指定数据排布及reshape的类型。取值为场景编号，范围为[1, 7]<!-- npu="950,960" id10 -->或[13, 16]<!-- end id10 -->。<br><br>场景1（NZ2ND，1、2轴互换）：1<br><br>场景2（NZ2NZ，1、2轴互换）：2<br><br>场景3（NZ2NZ，尾轴切分）：3<br><br>场景4（NZ2ND，尾轴切分）：4<br><br>场景5（NZ2ND，尾轴合并）：5<br><br>场景6（NZ2NZ，尾轴合并）：6<br><br>场景7（二维转置）：7<!-- npu="950,960" id11 --><br><br>场景13 （二维转置或者三维转置中后两维转置）：13。支持如下产品：<!-- npu="960" id12 --><br>&bull; Ascend 960DT系列产品<!-- end id12 --><!-- npu="950" id13 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id13 --><br><br>场景14 （三维转置中第一维和第二维互换）：14。支持如下产品：<!-- npu="960" id14 --><br>&bull; Ascend 960DT系列产品<!-- end id14 --><!-- npu="950" id15 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id15 --><br><br>场景15 （三维转置中第一维和第三维互换）：15。支持如下产品：<!-- npu="960" id16 --><br>&bull; Ascend 960DT系列产品<!-- end id16 --><!-- npu="950" id17 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id17 --><br><br>场景16 （使用交织指令进行两维ND2NZ转置）：16。支持如下产品：<!-- npu="960" id18 --><br>&bull; Ascend 960DT系列产品<!-- end id18 --><!-- npu="950" id19 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id19 --><!-- end id11 --> |
| maxValue | 输出 | Transpose接口能完成计算所需的最大临时空间大小，单位为字节，超出该值的空间不会被该接口使用。在最小临时空间-最大临时空间范围内，随着临时空间增大，核函数（Kernel）侧接口计算性能会有一定程度的优化提升。为了达到更好的性能，开发者可以根据实际的内存使用情况进行空间预留/申请。<br>maxValue仅作为参考值，有可能大于Unified Buffer（UB）剩余空间的大小，该场景下，开发者需要根据UB剩余空间的大小来选取合适的临时空间大小。 |
| minValue | 输出 | Transpose接口能完成计算所需最小临时空间大小，单位为字节。为保证功能正确，接口计算时预留/申请的临时空间不能小于该数值。 |

**表2** **GetTransposeTilingInfo接口参数列表**

| 参数名 | 输入/输出 | 含义 |
| --- | --- | --- |
| srcShape | 输入 | 输入的shape信息，参数类型为[AscendC::TensorShape](../data_structures/TensorShape.md)，具体srcShape传入格式为：<br><br>场景1：[B, N, S, H/N]<br><br>场景2：[B, N, S, H/N]<br><br>场景3：[B, N, S, H/N]<br><br>场景4：[B, N, S, H/N]<br><br>场景5：[B, N, S, H/N]<br><br>场景6：[B, N, S, H/N]<br><br>场景7：[H, W]<br><br>场景13：[H, W]或者[N, H, W]。支持如下产品：<!-- npu="960" id21 --><br>&bull; Ascend 960DT系列产品<!-- end id21 --><!-- npu="950" id22 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id22 --><br><br>场景14：[N, H, W]。支持如下产品：<!-- npu="960" id23 --><br>&bull; Ascend 960DT系列产品<!-- end id23 --><!-- npu="950" id24 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id24 --><br><br>场景15：[N, H, W]。支持如下产品：<!-- npu="960" id25 --><br>&bull; Ascend 960DT系列产品<!-- end id25 --><!-- npu="950" id26 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id26 --><br><br>场景16 ：[H, W]。支持如下产品：<!-- npu="960" id27 --><br>&bull; Ascend 960DT系列产品<!-- end id27 --><!-- npu="950" id28 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id28 --> |
| stackBufferSize | 输入 | 可供Transpose接口计算的空间大小，单位Byte。 |
| typeSize | 输入 | 输入的数据类型大小，单位为字节。比如输入的数据类型为half，此处应传入2。 |
| transposeTypeIn | 输入 | 用于指定数据排布及reshape的类型。取值为场景编号，范围为[1, 7]<!-- npu="950,960" id29 -->或[13, 16]<!-- end id29 -->。<br><br>场景1（NZ2ND，1、2轴互换）：1<br><br>场景2（NZ2NZ，1、2轴互换）：2<br><br>场景3（NZ2NZ，尾轴切分）：3<br><br>场景4（NZ2ND，尾轴切分）：4<br><br>场景5（NZ2ND，尾轴合并）：5<br><br>场景6（NZ2NZ，尾轴合并）：6<br><br>场景7（二维转置）：7<!-- npu="950,960" id30 --><br><br>场景13 （二维转置或者三维转置中后两维转置）：13。支持如下产品：<!-- npu="960" id31 --><br>&bull; Ascend 960DT系列产品<!-- end id31 --><!-- npu="950" id32 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id32 --><br><br>场景14 （三维转置中第一维和第二维互换）：14。支持如下产品：<!-- npu="960" id33 --><br>&bull; Ascend 960DT系列产品<!-- end id33 --><!-- npu="950" id34 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id34 --><br><br>场景15 （三维转置中第一维和第三维互换）：15。支持如下产品：<!-- npu="960" id35 --><br>&bull; Ascend 960DT系列产品<!-- end id35 --><!-- npu="950" id36 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id36 --><br><br>场景16（使用交织指令进行两维ND2NZ转置）：16。支持如下产品：<!-- npu="960" id37 --><br>&bull; Ascend 960DT系列产品<!-- end id37 --><!-- npu="950" id38 --><br>&bull; Ascend 950PR&950DT系列产品<!-- end id38 --><!-- end id30 --> |
| tiling | 输出 | 输入数据的切分信息。 |

## 返回值说明

无

## 约束说明

<!-- npu="950,960" id39 -->
- 场景16仅支持二维\[H, W\]输入，且数据类型仅支持int8_t、uint8_t。
- 场景16要求H、W均大于0，H为16的整数倍，W为2的整数倍，且H \* W不超过uint32_t的最大值。
- 场景16的输出为NZ格式，输出shape为\[W/2, H/16, 16, 2\]，其中W1 = W/2，H1 = H/16，H0 = 16，W0 = 2。
- 场景16无需临时空间，GetTransposeMaxMinTmpSize接口返回的maxValue、minValue均为0。
<!-- end id39 -->

## 调用示例

如下样例介绍了使用Transpose高阶API时host侧获取Tiling参数的流程以及该参数如何在核函数（Kernel）侧使用。样例中为场景1，输入Tensor的shape大小为\[1, 2, 64, 32\]，输入的数据类型为half。

1. 将ConfusionTransposeTiling结构体参数增加至TilingData结构体，作为TilingData结构体的一个字段。

    ```cpp
    BEGIN_TILING_DATA_DEF(TilingData)         // 注册一个tiling的类，以tiling的名字作为入参
        TILING_DATA_FIELD_DEF(uint32_t, tileNum); // 添加tiling字段，每个核上总计算数据分块个数
        ...                                       // 添加其他tiling字段
        TILING_DATA_FIELD_DEF_STRUCT(
            ConfusionTransposeTiling,
            confusionTransposeTilingData); // 将ConfusionTransposeTiling结构体参数增加至TilingData结构体
    END_TILING_DATA_DEF;
    ```

2. Tiling实现函数中，首先调用**GetTransposeMaxMinTmpSize**接口获取Transpose接口能完成计算所需最大和最小临时空间大小，根据该范围结合实际的内存使用情况设置合适的空间大小；然后根据输入shape、剩余的可供计算的空间大小等信息获取Transpose核函数（Kernel）侧接口所需Tiling参数。

    ```cpp
    namespace optiling {
    const uint32_t NUM_BLOCKS = 8;
    const uint32_t TILE_NUM = 8;
    static ge::graphStatus TilingFunc(gert::TilingContext* context)
    {
        TilingData tiling;
        uint32_t totalLength = context->GetInputTensor(0)->GetShapeSize();
        context->SetSimdNumBlocks(NUM_BLOCKS);
        tiling.set_tileNum(TILE_NUM);
        // 设置其他Tiling参数
        ...
        std::vector<int64_t> shapeVec = {1, 2, 64, 32};
        AscendC::TensorShape srcShape(shapeVec);

        uint32_t transposeTypeIn = 1;
        uint32_t maxValue = 0;
        uint32_t minValue = 0;
        AscendC::GetTransposeMaxMinTmpSize(srcShape, sizeof(half), transposeTypeIn, maxValue, minValue);
        // 本样例为保证功能正确，传入最小临时空间大小，开发者可以根据需要传入合适的空间大小
        const uint32_t stackBufferSize = minValue;
        // 获取Transpose接口所需的Tiling参数
        AscendC::GetTransposeTilingInfo(
            srcShape, stackBufferSize, sizeof(half), transposeTypeIn, tiling.confusionTransposeTilingData);
        ...
        // 其他逻辑
        tiling.SaveToBuffer(context->GetRawTilingData()->GetData(), context->GetRawTilingData()->GetCapacity());
        context->GetRawTilingData()->SetDataSize(tiling.GetDataSize());
        context->SetTilingKey(1);
        return ge::GRAPH_SUCCESS;
    }
    } // namespace optiling
    ```

3. 对应的核函数（Kernel）侧通过在核函数（Kernel）中调用GET\_TILING\_DATA获取TilingData，继而将TilingData中的ConfusionTransposeTiling信息传入Transpose接口参与计算。完整的核函数（Kernel）侧样例请参考[Transpose](Transpose.md)。

    ```cpp
    extern "C" __global__ __aicore__ void func_custom(GM_ADDR src_gm, GM_ADDR dst_gm, GM_ADDR workspace, GM_ADDR tiling)
    {
        GET_TILING_DATA(TilingData, tiling);
        KernelTranspose<half> op;
        op.Init(src_gm, dst_gm, TilingData.confusionTransposeTilingData);
        op.Process();
    }
    ```
