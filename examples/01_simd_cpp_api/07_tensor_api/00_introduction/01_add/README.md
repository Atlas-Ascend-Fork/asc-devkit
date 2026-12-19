# Add样例

## 概述

本样例基于Tensor API实现向量加法，通过GM→UB→GM数据搬运与寄存器矢量计算完成逐元素相加。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | >= CANN 9.3.0 |

## 目录结构介绍

```text
├── add
│   ├── CMakeLists.txt      // 编译工程文件
│   ├── add.asc             // Tensor API样例实现与调用
│   └── README.md           // 样例说明文档
```

## 算子概述

Add算子实现两个向量的逐元素加法运算，计算公式为：

$$
z_i = x_i + y_i
$$

- x：输入，形状为[8, 2048]，数据类型为float，数据排布格式为ND；
- y：输入，形状为[8, 2048]，数据类型为float，数据排布格式为ND；
- z：输出，形状为[8, 2048]，数据类型为float，数据排布格式为ND；

样例运行参数：本样例使用8个核完成计算，每个核处理2048个元素（`blockLength = 2048`），数据总量为8×2048=16384个float元素。

## 算子实现

Add算子的计算逻辑遵循"搬入-计算-搬出"三段式流水结构：

1. 使用`make_tensor`和`make_frame_layout`描述GM与UB上的输入/输出Tensor，使用`make_layout`描述寄存器访问使用的向量布局；
2. 通过`make_copy(copy_gm_to_ub{})`将x和y从GM搬运到UB；
3. 在`__simd_vf__`函数中按寄存器宽度（64个float）循环执行`experimental::load`、`src0 + src1`和`experimental::store`，完成逐元素加法；
4. 通过`make_copy(copy_ub_to_gm{})`将结果从UB搬运回GM。

**前置说明**：

- `make_frame_layout<nd_ext_layout_ptn>(1, blockLength)`：描述GM/UB搬运使用的连续布局；
- `make_layout(make_shape(blockLength))`：描述从UB访问寄存器时使用的向量布局；
- `make_mem_ptr<location::ub, float>(offset)`：以字节偏移在UB上划分x、y、z三块独立缓冲区；
- `mutex<PIPE_MTE2/PIPE_V/PIPE_MTE3>`：按流水线阶段对同一缓冲区加锁和解锁，保证搬入、计算、搬出按顺序完成；
- `experimental::update_mask<float>(remain)`：根据剩余元素数生成有效元素掩码并更新`remain`；
- `block_idx`：当前核编号，用于计算多核并行时每个核的数据偏移。

核心代码如下：

```cpp
template <typename Src0TensorType, typename Src1TensorType, typename DstTensorType>
__simd_vf__ inline void compute_add(
    Src0TensorType src0_tensor, Src1TensorType src1_tensor, DstTensorType dst_tensor, uint32_t length)
{
    using namespace asc::te;
    uint32_t remain = length;
    for (uint32_t offset = 0; offset < length; offset += register_lanes) {
        auto mask = experimental::update_mask<float>(remain);
        auto coord = make_coord(offset);
        auto src0 = experimental::load(src0_tensor, coord).with_mask(mask);
        auto src1 = experimental::load(src1_tensor, coord).with_mask(mask);
        auto dst = src0 + src1;
        experimental::store(dst_tensor, coord, dst);
    }
}

template <uint32_t blockLength>
__vector__ __global__ void add_custom(__gm__ float* x, __gm__ float* y, __gm__ float* z)
{
    using namespace asc::te;
    init_soc_state();

    constexpr uint32_t tensor_bytes = blockLength * sizeof(float);
    constexpr uint32_t x_offset = 0;
    constexpr uint32_t y_offset = x_offset + tensor_bytes;
    constexpr uint32_t z_offset = y_offset + tensor_bytes;

    auto copy_layout = make_frame_layout<nd_ext_layout_ptn>(1, blockLength);
    auto vector_layout = make_layout(make_shape(blockLength));

    auto x_gm = make_tensor(make_mem_ptr(x + block_idx * blockLength), copy_layout);
    auto y_gm = make_tensor(make_mem_ptr(y + block_idx * blockLength), copy_layout);
    auto z_gm = make_tensor(make_mem_ptr(z + block_idx * blockLength), copy_layout);

    auto x_mem = make_mem_ptr<location::ub, float>(x_offset);
    auto y_mem = make_mem_ptr<location::ub, float>(y_offset);
    auto z_mem = make_mem_ptr<location::ub, float>(z_offset);
    auto x_copy_ub = make_tensor(x_mem, copy_layout);
    auto y_copy_ub = make_tensor(y_mem, copy_layout);
    auto z_copy_ub = make_tensor(z_mem, copy_layout);
    auto x_ub = make_tensor(x_mem, vector_layout);
    auto y_ub = make_tensor(y_mem, vector_layout);
    auto z_ub = make_tensor(z_mem, vector_layout);

    mutex<pipe_t::PIPE_MTE2> copy_in_mutex(buffer_lock_id);
    copy_in_mutex.lock();
    auto copy_in = make_copy(copy_gm_to_ub{});
    copy(copy_in, x_copy_ub, x_gm);
    copy(copy_in, y_copy_ub, y_gm);
    copy_in_mutex.unlock();

    mutex<pipe_t::PIPE_V> compute_mutex(buffer_lock_id);
    compute_mutex.lock();
    compute_add(x_ub, y_ub, z_ub, blockLength);
    compute_mutex.unlock();

    mutex<pipe_t::PIPE_MTE3> copy_out_mutex(buffer_lock_id);
    copy_out_mutex.lock();
    auto copy_out = make_copy(copy_ub_to_gm{});
    copy(copy_out, z_gm, z_copy_ub);
    copy_out_mutex.unlock();
}
```

调用方式：使用内核调用符`<<<numBlocks, 0, stream>>>`调用核函数，`numBlocks=8`指定使用8个核并行执行。

## 实现流程解析

| 阶段 | 数据流动/行为 | 实现目的/原因 |
|:---:|:---|:---|
| 初始化 | `init_soc_state()` | 初始化AI Core硬件状态，为后续操作做准备 |
| Tensor构建 | `make_tensor`、`make_frame_layout`、`make_layout`、`make_mem_ptr` | 为GM、UB和寄存器访问建立布局与地址描述，每个核按`block_idx`偏移处理各自的数据段 |
| UB空间分配 | `make_mem_ptr<location::ub, float>(offset)` | 在UB上按字节偏移为x、y、z各划分一块连续内存，供搬运和向量计算使用 |
| 搬入（Stage 1） | GM→UB：`copy_gm_to_ub`搬运x、y | 将输入数据从GM搬运到UB，因为向量计算单元只能访问UB上的数据 |
| 计算（Stage 2） | `__simd_vf__ compute_add`：`experimental::load`、`operator+`、`experimental::store` | 在寄存器中按64个float循环完成逐元素加法，尾块由`update_mask`控制有效长度 |
| 搬出（Stage 3） | UB→GM：`copy_ub_to_gm`搬运z | 将计算结果从UB搬运回GM，供后续使用或输出 |
| 流水同步 | `mutex<PIPE_MTE2/PIPE_V/PIPE_MTE3>` | 保证搬入、计算、搬出按顺序完成，避免读写冲突 |

## 可优化方向分析

| 序号 | 可优化方向 | 当前实现的问题 | 预期优化收益 |
|------|-----------|--------------|------------|
| 1 | 多核动态分配 | 固定使用8个核，未根据实际可用核数动态分配 | 动态获取可用核数，充分利用多核并行能力，减少端到端耗时 |
| 2 | 增大搬运粒度 | 每次搬运2048个float元素（8KB），搬运粒度较小 | 增大单次搬运数据量，减少搬运次数，摊薄启动开销，提升带宽利用率 |
| 3 | 双缓冲流水线并行 | 搬入、计算、搬出三个阶段严格串行执行，各硬件单元（MTE2/V/MTE3）无法同时工作 | 采用Ping-Pong双缓冲机制，使搬入、计算、搬出可并行执行，隐藏搬运延迟 |
| 4 | L2 Cache bypass | Add输入数据只读取一次，但默认经过L2 Cache，增加了Cache污染 | 对流式访问数据设置L2 Cache bypass，减少不必要的Cache开销，提升搬运效率 |

## 调试参考

Tensor API样例的调试接口使用方式可参考以下同目录样例：

- [printf样例](../../01_utilities/00_printf/README.md)：使用Tensor API `print`打印调试信息；
- [Dump样例](../../01_utilities/02_dump/README.md)：使用Tensor API `print_tensor`打印Tensor数据。

## 性能调试

### msOpProf工具介绍

msOpProf工具是单算子性能分析工具。包含msopprof和msopprof simulator两种使用方式。该工具协助用户定位算子内存、算子代码以及算子指令的异常，实现全方位的算子调优。当前支持基于不同运行模式（上板或仿真）和不同文件形式（可执行文件或算子二进制.o文件）进行性能数据的采集和自动解析。

- 上板性能采集

    通过上板性能采集，可以直接测定算子昇腾AI处理器上的运行时间。该方式适合在板环境中快速定位算子性能问题。

    基于可执行文件demo通过msopprof执行算子调优：

    ```text
    msopprof ./demo
    ```

    - 性能数据说明
      命令完成后，会在默认目录下生成以“OPPROF_{timestamp}_XXX”命名的文件夹，性能数据文件夹结构示例如下：

      ```bash
      ├──dump                       # 原始的性能数据，用户无需关注
      ├──ArithmeticUtilization.csv  # cube/vector指令cycle占比
      ├──L2Cache.csv                # L2 Cache命中率，影响MTE2，建议合理规划数据搬运逻辑，增加命中率
      ├──Memory.csv                 # UB，L1和主存储器读写带宽速率
      ├──MemoryL0.csv               # L0A，L0B，和L0C读写带宽速率
      ├──MemoryUB.csv               # Vector和Scalar到UB的读写带宽速率
      ├──OpBasicInfo.csv            # 算子基础信息
      ├──PipeUtilization.csv        # 采集计算单元和搬运单元耗时和占比
      ├──ResourceConflictRatio.csv  # UB上的bank group、bank conflict和资源冲突率在所有指令中的占比
      └──visualize_data.bin         # MindStudio Insight呈现文件
      ```

查看具体的性能分析结果：

```bash
# 查看Task Duration 以及各项数据
cat ./OPPROF_*/PipeUtilization.csv
```

请参考 [《msOpProf用户指南》](https://gitcode.com/Ascend/msopprof/blob/master/docs/zh/user_guide/msopprof_user_guide.md)算子调优（msOpProf）中的内容。

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。

- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。

- 样例执行

  在本样例目录下执行如下命令。

  ```bash
  mkdir -p build && cd build;      # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;    # 编译工程，默认npu模式
  ./demo                           # 执行样例
  ```

  Tensor API 样例仅支持 NPU 上板运行和 NPU 仿真，不支持 CPU 调试模式。

  使用 NPU 仿真模式时，添加 `-DCMAKE_ASC_RUN_MODE=sim` 参数即可。

  示例如：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j; # NPU仿真模式
  ```

  > **注意：** 切换编译模式前需清理 cmake 缓存，可在 build 目录下执行 `rm CMakeCache.txt` 后重新 cmake。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | NPU架构：dav-3510 对应 Ascend 950PR&950DT系列产品 |

- 执行结果
  执行结果如下，说明精度对比成功。

  ```bash
  test pass!
  ```
