# 使用低bit量化加速矩阵计算

【优先级】高

>[!NOTE]说明
>该性能优化建议适用于如下产品型号：
><!-- npu="960" id1 -->
>- Ascend 960DT系列产品
><!-- end id1 -->

【描述】算子实现中进行矩阵乘计算时，在精度允许的前提下，可将高比特位宽的输入矩阵（如half/bfloat16）量化为低比特数据类型（如HiF4、FP8、FP4），并配合MX（Microscaling）微缩放格式，通过`MmadMx`完成矩阵乘计算。相比于使用half/bfloat16进行矩阵乘，低bit量化后单个元素占用的存储更小，CUBE单次计算吞吐的数据量更大，可有效降低数据搬运带宽压力、提升矩阵计算吞吐，从而加速矩阵计算。

## 背景介绍

低bit量化结合MX微缩放格式是一种兼顾性能与精度的矩阵计算加速手段。其核心思想是：将矩阵数据以低比特格式（4bit/8bit）存放，同时引入一小块共享的缩放因子（Scale）来恢复数值动态范围，缩放因子按固定数量的元素共享，从而在大幅压缩数据位宽的同时尽量保持精度。

以HiF4为例，其计算特性如下：

- L0A中的分形矩阵数据类型为HiF4，L0B中的分形矩阵数据类型为HiF4；L0C输出矩阵数据类型为float。
- L0A MX与L0B MX中的Scale矩阵（即`hif4_scale`类型）由三部分组成：E6M2、E1\_8和E1\_16，每64个元素共享一组Scale。
- K方向分形大小K0为64；L0A buffer的分形排布为'Nz'，L0A MX buffer的分形排布为'Zz'。
- 每个Scale分形由两个小分形组成，每个小分形大小为16\*2Byte：第一个分形包含E6M2和E1\_8（E6M2占用低字节，E1\_8占用高字节），第二个分形包含E1\_16。计算时对应的数据分形与Scale分形成对送入CUBE。
- 当K不是64的整数倍时，未对齐部分的E1\_8和E1\_16必须为0，否则计算结果可能错误。

**图1**  MmadMx接口矩阵示意图<br>
![](../../../../api/figures/mxmmad_demo_960.svg "MmadMx接口矩阵示意图")

<!-- npu="960" id2 -->

**表1** 矩阵信息说明

| 矩阵 | 存储位置 | 形状（行数×列数） | 数据格式 | 分形大小（行数×列数） |
| --- | --- | --- | --- | --- |
| A | L0A Buffer | M×K | Nz | 16×K0_A |
| ScaleA | L0A_MX Buffer | M×(K / 32) | Zz | 16×2 |
| B | L0B Buffer | K×N | Zn | K0_B×16 |
| ScaleB | L0B_MX Buffer | (K / 32)×N | Nn | 2×16 |
| C | L0C Buffer | M×N | Nz | 16×16 |
| Bias（用于C矩阵初始化） | BiasTable Buffer | 1×N，使用时通过广播复制M行来初始化C矩阵 | ND | - |

> [!NOTE]说明
> 表格中K0_A、K0_B的取值分别为`32B / sizeof(dtype_A)`、`32B / sizeof(dtype_B)`，`dtype_A`、`dtype_B`分别为A矩阵和B矩阵的数据类型。
<!-- end id2 -->

MmadMx接口支持的左矩阵、右矩阵、Scale矩阵、偏置Bias与结果矩阵的精度类型组合如下表所示（更多详细说明请参考[MmadMx](../../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/MmadMx.md)接口说明）：

**表2** MmadMx接口左矩阵、右矩阵、Scale矩阵、Bias矩阵、结果矩阵支持的精度类型组合

| 左矩阵数据类型 | 右矩阵数据类型 | Scale左矩阵数据类型 | Scale右矩阵数据类型 | Bias数据类型 | 结果矩阵数据类型 |
| ------------ | ------------ | ---------- | ---------- | -------- | ----------- |
| hifloat4x2_t   | hifloat4x2_t   | hif4_scale | hif4_scale | float | float |
| fp4x2_e1m2_t | fp4x2_e1m2_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp4x2_e2m1_t | fp4x2_e1m2_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp4x2_e1m2_t | fp4x2_e2m1_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp4x2_e2m1_t | fp4x2_e2m1_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp8_e4m3fn_t | hifloat4x2_t   | fp8_e8m0_t | hif4_scale | float | float |
| fp8_e4m3fn_t | fp4x2_e2m1_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp8_e4m3fn_t | fp8_e4m3fn_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp8_e4m3fn_t | fp8_e5m2_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp8_e5m2_t | fp8_e4m3fn_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| fp8_e5m2_t | fp8_e5m2_t | fp8_e8m0_t | fp8_e8m0_t | float | float |
| half         | fp4x2_e2m1_t | - | fp8_e8m0_t | float | float |
| half         | hifloat4x2_t   | - | hif4_scale | float | float |
| bfloat16_t   | fp4x2_e2m1_t | - | fp8_e8m0_t | float | float |
| bfloat16_t   | hifloat4x2_t   | - | hif4_scale | float | float |

## Scale矩阵介绍

低bit量化中，Scale矩阵（缩放因子矩阵）用于恢复低比特数据的数值动态范围。Scale矩阵与数据矩阵对应，按固定数量的元素共享一组Scale，其编码规则由微缩放格式规范决定。表2中Scale矩阵存在`hif4_scale`与`fp8_e8m0_t`两种数据类型。本节以`hif4_scale`类型为例介绍Scale矩阵的组成、编码规则与取值范围。

### hif4_scale的组成

`hif4_scale`缩放因子X由E6M2、E1\_8、E1\_16三部分组成，由连续64个元素共享一组：

- 1个8bit的E6M2（记为Ea），由全部64个元素共享；
- 8个1bit的指数E1\_8（记为Eb\_i，i∈\{0, ..., 7\}），每个由8个元素共享；
- 16个1bit的指数E1\_16（记为Ec\_j，j∈\{0, ..., 15\}），每个由4个元素共享。

### hif4_scale的位宽与编码规则

`hif4_scale`总位宽为32bit。各部分编码如下：

- E6M2（Ea）：8bit，6bit指数 + 2bit尾数；
- E1\_8：共8bit，每1bit对应1个Eb\_i（i∈\{0, ..., 7\}）；
- E1\_16：共16bit，每1bit对应1个Ec\_j（j∈\{0, ..., 15\}）。

各部分比特排布如下表所示：

| 部分 | bit 7 | bit 6 | bit 5 | bit 4 | bit 3 | bit 2 | bit 1 | bit 0 |
|---|---|---|---|---|---|---|---|---|
| E6M2 | Ea | Ea | Ea | Ea | Ea | Ea | Ea | Ea |
| E1\_8 | Eb7 | Eb6 | Eb5 | Eb4 | Eb3 | Eb2 | Eb1 | Eb0 |
| E1\_16（低8bit） | Ec7 | Ec6 | Ec5 | Ec4 | Ec3 | Ec2 | Ec1 | Ec0 |
| E1\_16（高8bit） | Ec15 | Ec14 | Ec13 | Ec12 | Ec11 | Ec10 | Ec9 | Ec8 |

> [!NOTE]说明
> E6M2的8bit全部用于表示Ea；E1\_8的8bit依次为Eb7~Eb0；E1\_16共16bit，分为高8bit（Ec15~Ec8）与低8bit（Ec7~Ec0）两段存放。

### hif4_scale的共享粒度与Scale计算

对于每组中的数据N（N∈\{0, ..., 63\}），其对应的缩放因子计算公式为：

$X = Ea \times 2^{Eb_i + Ec_j}$，其中$i = \lfloor N/8 \rfloor$，$j = \lfloor N/4 \rfloor$。

即Ea为一级缩放（全部64元素共享），Eb\_i为二级缩放（每8元素共享），Ec\_j为三级缩放（每4元素共享）。各缩放因子与所作用的数据范围对应关系如下表所示：

| Ea | Eb | Ec | 缩放因子X | 作用的数据范围 |
|---|---|---|---|---|
| Ea | Eb0 | Ec0 | $Ea \times 2^{Eb0+Ec0}$ | data 0 ~ 3 |
| Ea | Eb0 | Ec1 | $Ea \times 2^{Eb0+Ec1}$ | data 4 ~ 7 |
| Ea | Eb1 | Ec2 | $Ea \times 2^{Eb1+Ec2}$ | data 8 ~ 11 |
| Ea | Eb1 | Ec3 | $Ea \times 2^{Eb1+Ec3}$ | data 12 ~ 15 |
| Ea | Eb2 | Ec4 | $Ea \times 2^{Eb2+Ec4}$ | data 16 ~ 19 |
| Ea | Eb2 | Ec5 | $Ea \times 2^{Eb2+Ec5}$ | data 20 ~ 23 |
| Ea | Eb3 | Ec6 | $Ea \times 2^{Eb3+Ec6}$ | data 24 ~ 27 |
| Ea | Eb3 | Ec7 | $Ea \times 2^{Eb3+Ec7}$ | data 28 ~ 31 |
| Ea | Eb4 | Ec8 | $Ea \times 2^{Eb4+Ec8}$ | data 32 ~ 35 |
| Ea | Eb4 | Ec9 | $Ea \times 2^{Eb4+Ec9}$ | data 36 ~ 39 |
| Ea | Eb5 | Ec10 | $Ea \times 2^{Eb5+Ec10}$ | data 40 ~ 43 |
| Ea | Eb5 | Ec11 | $Ea \times 2^{Eb5+Ec11}$ | data 44 ~ 47 |
| Ea | Eb6 | Ec12 | $Ea \times 2^{Eb6+Ec12}$ | data 48 ~ 51 |
| Ea | Eb6 | Ec13 | $Ea \times 2^{Eb6+Ec13}$ | data 52 ~ 55 |
| Ea | Eb7 | Ec14 | $Ea \times 2^{Eb7+Ec14}$ | data 56 ~ 59 |
| Ea | Eb7 | Ec15 | $Ea \times 2^{Eb7+Ec15}$ | data 60 ~ 63 |

### hif4_scale的取值范围

E6M2、E1\_8、E1\_16的编码与取值如下表所示：

| 类型 | 编码（E） | 编码（M） | 表示的数值 |
|---|---|---|---|
| Zeros | - | - | - |
| 最小值 | 000000 | 00 | $1 \times 2^{-48}$ |
| 最大值 | 111111 | 10 | $(1 + 2^{-1}) \times 2^{15}$ |
| NaN | 111111 | 11 | not a number |

| 类型 | 编码（E1\_8 / E1\_16） | 表示的数值 |
|---|---|---|
| 最小值 | 0 | 0 |
| 最大值 | 1 | 1 |

对于E6M2，指数Bias为48，其值计算公式为：$Value = 2^{E-48} \times (1 + \sum m_i \times 2^{-2+i})$，其中$i \in \{0, 1\}$。E6M2没有subnormal定义，也没有0的表达。

综上，`hif4_scale`的缩放因子$X = E6M2 \times 2^{E1\_8 + E1\_16}$的取值范围为：

- 最小值：$1 \times 2^{-48}$
- 最大值：$(1 + 2^{-1}) \times 2^{17}$

【反例】

该算子进行矩阵乘计算时，输入矩阵使用half数据类型，过程如下：

- 将矩阵A、矩阵B以half类型从GM搬运到L1，再从L1搬运到L0A/L0B；
- 调用`Mmad`接口完成half矩阵乘，结果存入L0C（float）；
- 通过Fixpipe将结果搬运到GM。

由于half为16bit数据类型，单个元素占用空间大，矩阵搬运带宽压力较高，且CUBE单拍可参与计算的数据量相对低bit类型更少，矩阵乘吞吐受限。

```cpp
...
// 该样例仅做示例说明，非完整代码，省略了部分同步控制代码
public:
    __aicore__ inline KernelSample()
    {
        aSize = m * k;
        bSize = k * n;
        cSize = m * n;
    }
    __aicore__ inline void Init(__gm__ uint8_t *a, __gm__ uint8_t *b, __gm__ uint8_t *c)
    {
        aGM.SetGlobalBuffer((__gm__ half *)a);
        bGM.SetGlobalBuffer((__gm__ half *)b);
        cGM.SetGlobalBuffer((__gm__ float *)c);
        pipe.InitBuffer(inQueueA1, 1, aSize * sizeof(half));
        pipe.InitBuffer(inQueueA2, 1, aSize * sizeof(half));
        pipe.InitBuffer(inQueueB1, 1, bSize * sizeof(half));
        pipe.InitBuffer(inQueueB2, 2, bSize * sizeof(half));
        pipe.InitBuffer(outQueueCO1, 1, cSize * sizeof(float));
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        SplitA();
        SplitB();
        Compute();
        CopyOut();
    }
private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<half> a1Local = inQueueA1.AllocTensor<half>();
        LocalTensor<half> b1Local = inQueueB1.AllocTensor<half>();
        // 以half类型搬运矩阵A、B，单个元素占用16bit，搬运数据量较大
        DataCopy(a1Local, aGM, aSize);
        DataCopy(b1Local, bGM, bSize);
        inQueueA1.EnQue(a1Local);
        inQueueB1.EnQue(b1Local);
    }
    __aicore__ inline void SplitA()
    {
        ...
    }
    __aicore__ inline void SplitB()
    {
        ...
    }
    __aicore__ inline void Compute()
    {
        LocalTensor<half> a2Local = inQueueA2.DeQue<half>();
        LocalTensor<half> b2Local = inQueueB2.DeQue<half>();
        LocalTensor<float> c1Local = outQueueCO1.AllocTensor<float>();
        MmadParams mmadParams;
        mmadParams.m = m;
        mmadParams.n = n;
        mmadParams.k = k;
        // 使用half进行矩阵乘，CUBE单拍计算吞吐受限于16bit位宽
        Mmad(c1Local, a2Local, b2Local, mmadParams);
        outQueueCO1.EnQue<float>(c1Local);
        inQueueA2.FreeTensor(a2Local);
        inQueueB2.FreeTensor(b2Local);
    }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<float> c1Local = outQueueCO1.DeQue<float>();
        FixpipeParamsV220 fixpipeParams;
        fixpipeParams.nSize = n;
        fixpipeParams.mSize = m;
        fixpipeParams.srcStride = m;
        fixpipeParams.dstStride = n;
        fixpipeParams.ndNum = 1;
        fixpipeParams.srcNdStride = 0;
        fixpipeParams.dstNdStride = 0;
        Fixpipe(cGM, c1Local, fixpipeParams);
        outQueueCO1.FreeTensor(c1Local);
    }
private:
    TPipe pipe;
    TQue<TPosition::A1, 1> inQueueA1;
    TQue<TPosition::A2, 1> inQueueA2;
    TQue<TPosition::B1, 1> inQueueB1;
    TQue<TPosition::B2, 1> inQueueB2;
    TQue<TPosition::CO1, 1> outQueueCO1;

    GlobalTensor<half> aGM;
    GlobalTensor<half> bGM;
    GlobalTensor<float> cGM;
    uint16_t m = 32, k = 64, n = 32;
    uint16_t aSize, bSize, cSize;
    ...
```

【正例】

该算子进行矩阵乘计算时，在精度允许的前提下，将输入矩阵量化为HiF4（4bit）数据类型，并按MX微缩放格式组织Scale矩阵（E6M2+E1\_8+E1\_16，每64个元素共享一组Scale）。调用`MmadMx`接口完成HiF4矩阵乘，结果存入L0C（float），再通过Fixpipe搬运到GM。

- 由于HiF4单个元素仅占用4bit（相比half的16bit，数据量降为1/4），矩阵搬运带宽压力显著降低；
- CUBE单拍可参与计算的HiF4元素数量更多，矩阵乘吞吐提升；
- Scale矩阵数据量很小（每64个元素共享一组），额外搬运与计算开销可忽略。

```cpp
...
// 该样例仅做示例说明，非完整代码，省略了部分同步控制代码
public:
    __aicore__ inline KernelSample()
    {
        aSize = m * k;          // HiF4元素个数，两个4bit元素打包为一个hif4x2_t(1byte)存储单元
        bSize = k * n;
        cSize = m * n;
        // HiF4的Scale由E6M2+E1_8+E1_16组成，每64个K方向元素共享一组Scale
        scaleASize = m * (k / K0_HIF4);
        scaleBSize = n * (k / K0_HIF4);
    }
    __aicore__ inline void Init(__gm__ uint8_t *a, __gm__ uint8_t *b, __gm__ uint8_t *scaleA,
                                __gm__ uint8_t *scaleB, __gm__ uint8_t *c)
    {
        aGM.SetGlobalBuffer((__gm__ hif4x2_t *)a);
        bGM.SetGlobalBuffer((__gm__ hif4x2_t *)b);
        scaleAGM.SetGlobalBuffer((__gm__ hif4_scale *)scaleA);
        scaleBGM.SetGlobalBuffer((__gm__ hif4_scale *)scaleB);
        cGM.SetGlobalBuffer((__gm__ float *)c);
        pipe.InitBuffer(inQueueA1, 1, aSize * sizeof(hif4x2_t));
        pipe.InitBuffer(inQueueA2, 1, aSize * sizeof(hif4x2_t));
        pipe.InitBuffer(inQueueB1, 1, bSize * sizeof(hif4x2_t));
        pipe.InitBuffer(inQueueB2, 2, bSize * sizeof(hif4x2_t));
        pipe.InitBuffer(inQueueScaleA1, 1, scaleASize * sizeof(hif4_scale));
        pipe.InitBuffer(inQueueScaleA2, 1, scaleASize * sizeof(hif4_scale));
        pipe.InitBuffer(inQueueScaleB1, 1, scaleBSize * sizeof(hif4_scale));
        pipe.InitBuffer(inQueueScaleB2, 1, scaleBSize * sizeof(hif4_scale));
        pipe.InitBuffer(outQueueCO1, 1, cSize * sizeof(float));
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        SplitA();
        SplitB();
        Compute();
        CopyOut();
    }
private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<hif4x2_t> a1Local = inQueueA1.AllocTensor<hif4x2_t>();
        LocalTensor<hif4x2_t> b1Local = inQueueB1.AllocTensor<hif4x2_t>();
        LocalTensor<hif4_scale> scaleA1Local = inQueueScaleA1.AllocTensor<hif4_scale>();
        LocalTensor<hif4_scale> scaleB1Local = inQueueScaleB1.AllocTensor<hif4_scale>();
        // 以HiF4（4bit）搬运矩阵A、B，数据量约为half的1/4，有效降低带宽压力
        DataCopy(a1Local, aGM, aSize);
        DataCopy(b1Local, bGM, bSize);
        // Scale矩阵数据量很小，每64个元素共享一组
        DataCopy(scaleA1Local, scaleAGM, scaleASize);
        DataCopy(scaleB1Local, scaleBGM, scaleBSize);
        inQueueA1.EnQue(a1Local);
        inQueueB1.EnQue(b1Local);
        inQueueScaleA1.EnQue(scaleA1Local);
        inQueueScaleB1.EnQue(scaleB1Local);
    }
    __aicore__ inline void SplitA()
    {
        LocalTensor<hif4x2_t> a1Local = inQueueA1.DeQue<hif4x2_t>();
        LocalTensor<hif4x2_t> a2Local = inQueueA2.AllocTensor<hif4x2_t>();
        LocalTensor<hif4_scale> scaleA1Local = inQueueScaleA1.DeQue<hif4_scale>();
        LocalTensor<hif4_scale> scaleA2Local = inQueueScaleA2.AllocTensor<hif4_scale>();
        LoadData2DParamsV2 loadDataAParams;
        loadDataAParams.mStartPosition = 0;
        loadDataAParams.kStartPosition = 0;
        loadDataAParams.mStep = m;
        loadDataAParams.kStep = k;
        loadDataAParams.srcStride = 0;
        loadDataAParams.dstStride = 0;
        LoadData2DMxParams loadMxAParams(0, 0, 1, 1, 0, 0);
        // 将HiF4数据从L1搬入L0A，同时将Scale从L1搬入L0A MX（Zz排布）
        LoadData(a2Local, a1Local, scaleA2Local, loadDataAParams, loadMxAParams);
        inQueueA2.EnQue<hif4x2_t>(a2Local);
        inQueueScaleA2.EnQue<hif4_scale>(scaleA2Local);
        inQueueA1.FreeTensor(a1Local);
        inQueueScaleA1.FreeTensor(scaleA1Local);
    }
    __aicore__ inline void SplitB()
    {
        LocalTensor<hif4x2_t> b1Local = inQueueB1.DeQue<hif4x2_t>();
        LocalTensor<hif4x2_t> b2Local = inQueueB2.AllocTensor<hif4x2_t>();
        LocalTensor<hif4_scale> scaleB1Local = inQueueScaleB1.DeQue<hif4_scale>();
        LocalTensor<hif4_scale> scaleB2Local = inQueueScaleB2.AllocTensor<hif4_scale>();
        LoadData2DParamsV2 loadDataBParams;
        loadDataBParams.mStartPosition = 0;
        loadDataBParams.kStartPosition = 0;
        loadDataBParams.mStep = k;
        loadDataBParams.kStep = n;
        loadDataBParams.srcStride = 0;
        loadDataBParams.dstStride = 0;
        LoadData2DMxParams loadMxBParams(0, 0, 1, 1, 0, 0);
        // 将HiF4数据从L1搬入L0B，同时将Scale从L1搬入L0B MX（Nn排布）
        LoadData(b2Local, b1Local, scaleB2Local, loadDataBParams, loadMxBParams);
        inQueueB2.EnQue<hif4x2_t>(b2Local);
        inQueueScaleB2.EnQue<hif4_scale>(scaleB2Local);
        inQueueB1.FreeTensor(b1Local);
        inQueueScaleB1.FreeTensor(scaleB1Local);
    }
    __aicore__ inline void Compute()
    {
        LocalTensor<hif4x2_t> a2Local = inQueueA2.DeQue<hif4x2_t>();
        LocalTensor<hif4x2_t> b2Local = inQueueB2.DeQue<hif4x2_t>();
        inQueueScaleA2.DeQue<hif4_scale>();
        inQueueScaleB2.DeQue<hif4_scale>();
        LocalTensor<float> c1Local = outQueueCO1.AllocTensor<float>();
        MmadParams mmadParams;
        mmadParams.m = m;
        mmadParams.n = n;
        mmadParams.k = k;
        // 使用MmadMx进行HiF4矩阵乘，CUBE单拍可计算更多元素，吞吐提升，结果为f32存入L0C
        MmadMx(c1Local, a2Local, b2Local, mmadParams);
        outQueueCO1.EnQue<float>(c1Local);
        inQueueA2.FreeTensor(a2Local);
        inQueueB2.FreeTensor(b2Local);
    }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<float> c1Local = outQueueCO1.DeQue<float>();
        FixpipeParamsV220 fixpipeParams;
        fixpipeParams.nSize = n;
        fixpipeParams.mSize = m;
        fixpipeParams.srcStride = m;
        fixpipeParams.dstStride = n;
        fixpipeParams.ndNum = 1;
        fixpipeParams.srcNdStride = 0;
        fixpipeParams.dstNdStride = 0;
        Fixpipe(cGM, c1Local, fixpipeParams);
        outQueueCO1.FreeTensor(c1Local);
    }
private:
    static constexpr uint16_t K0_HIF4 = 64;
    TPipe pipe;
    TQue<TPosition::A1, 1> inQueueA1;
    TQue<TPosition::A2, 1> inQueueA2;
    TQue<TPosition::B1, 1> inQueueB1;
    TQue<TPosition::B2, 1> inQueueB2;
    TQue<TPosition::A1, 1> inQueueScaleA1;
    TQue<TPosition::A2, 1> inQueueScaleA2;
    TQue<TPosition::B1, 1> inQueueScaleB1;
    TQue<TPosition::B2, 1> inQueueScaleB2;
    TQue<TPosition::CO1, 1> outQueueCO1;

    GlobalTensor<hif4x2_t> aGM;
    GlobalTensor<hif4x2_t> bGM;
    GlobalTensor<hif4_scale> scaleAGM;
    GlobalTensor<hif4_scale> scaleBGM;
    GlobalTensor<float> cGM;
    uint16_t m = 32, k = 64, n = 32;
    uint16_t aSize, bSize, cSize, scaleASize, scaleBSize;
    ...
```

> [!NOTE]说明
>
> - 使用低bit量化加速矩阵计算时，需结合模型精度评估选择合适的低bit数据类型；当左右矩阵不全为低bit时，可仅对一侧矩阵进行量化，另一侧保持高比特类型，Scale仅作用于低bit一侧。
> - 若使用高阶API，可通过`Matmul`模板传入带Scale的`MatmulTypeWithScale`类型，框架会自动完成Scale的搬运与`MMAD MX`指令调用，无需手动组织`LoadData`与`MmadMx`。
> - 当K方向不是Scale共享粒度（HiF4对应`hif4_scale`为64、FP4对应`fp8_e8m0_t`为32）的整数倍时，未对齐部分的对应Scale必须置0，否则计算结果可能错误。
