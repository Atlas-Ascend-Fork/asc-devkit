# SIMD算子性能优化

- [优化建议总览表](./optimization_summary.md)
- [Tiling策略](./tiling_strategy/tiling_strategy.md)
  - [核间负载均衡](./tiling_strategy/inter_core_load_balance.md)
- [头尾开销优化](./overhead_optimization/overhead_optimization.md)
  - [设置合适的核数和算子Kernel类型](./overhead_optimization/core_count_kernel_type.md)
  - [限制TilingData结构大小](./overhead_optimization/limit_tiling_data_size.md)
  - [避免TPipe在对象内创建和初始化](./overhead_optimization/avoid_tpipe_init_in_object.md)
  - [核函数内删除Workspace相关冗余操作](./overhead_optimization/remove_workspace_redundancy.md)
  - [设置DCI编译选项来减少算子尾开销](./overhead_optimization/dci_compile_option.md)
- [流水编排](./pipeline_scheduling/pipeline_scheduling.md)
  - [开启Double Buffer](./pipeline_scheduling/enable_double_buffer.md)
  - [启用Iterate或IterateAll异步接口避免AIC/AIV同步依赖](./pipeline_scheduling/enable_iterate_avoid_sync.md)
  <!-- npu="960" id1 -->
  - [启用Pre-Allocation减少MTE2流水间隙](./pipeline_scheduling/enable_pre_allocation_reduce_mte2_pipeline_gap.md)
  <!-- end id1 -->
  <!-- npu="960" id2 -->
  - [使用组同步缩小核间等待范围](./pipeline_scheduling/use_group_sync.md)
  <!-- end id2 -->
- [内存访问](./memory_access/memory_access.md)
  - [尽量一次搬运较大的数据块](./memory_access/transfer_larger_data_blocks.md)
  - [GM地址尽量512B对齐](./memory_access/gm_address_512b_alignment.md)
  - [高效地使用搬运API](./memory_access/efficient_transfer_api.md)
  - [非对齐场景减少无效数据的搬运](./memory_access/reduce_invalid_data_transfer.md)
  - [非连续搬运场景减少搬运次数](./memory_access/reduce_non_contiguous_transfer.md)
  - [避免同地址访问](./memory_access/avoid_same_address_access.md)
  - [设置合理的L2 CacheMode](./memory_access/l2_cache_mode_config.md)
  - [算子与高阶API共享临时Buffer](./memory_access/shared_temp_buffer.md)
  - [纯搬运类算子VECIN和VECOUT建议复用](./memory_access/vecin_vecout_reuse.md)
  - [通过缩减Tensor ShapeInfo维度，优化栈空间](./memory_access/reduce_shapeinfo_optimize_stack.md)
  - [避免UB的bank冲突](./memory_access/avoid_ub_bank_conflict/avoid_ub_bank_conflict.md)
    - [概述](./memory_access/avoid_ub_bank_conflict/overview.md)
    - [避免bank冲突（NPU架构版本2201）](./memory_access/avoid_ub_bank_conflict/avoid_bank_conflict_npu_arch_2201.md)
    - [避免bank冲突（NPU架构版本3510）](./memory_access/avoid_ub_bank_conflict/avoid_bank_conflict_npu_arch_3510.md)
    <!-- npu="960" id3 -->
    - [避免bank冲突（NPU架构版本9201）](./memory_access/avoid_ub_bank_conflict/avoid_bank_conflict_npu_arch_9201.md)
    <!-- end id3 -->
  - [L2 Cache切分](./memory_access/l2_cache_split.md)
  <!-- npu="960" id4 -->
  - [L2 Cache预取](./memory_access/l2_cache_prefetch.md)
  <!-- end id4 -->
- [矢量计算](./vector_compute/vector_compute.md)
  - [通过Unified Buffer融合实现连续vector计算](./vector_compute/ub_fusion_vector_compute.md)
  - [Vector算子灵活运用Counter模式](./vector_compute/vector_counter_mode.md)
  - [选择低延迟指令，优化归约操作性能](./vector_compute/low_latency_instruction.md)
  - [VF性能优化](./vector_compute/vf_optimization/vf_optimization.md)
    - [VF循环优化](./vector_compute/vf_optimization/vf_loop_optimization.md)
    - [指令双发优化](./vector_compute/vf_optimization/dual_issue_optimization.md)
    - [连续非对齐场景优化](./vector_compute/vf_optimization/continuous_unaligned_optimization.md)
    - [VF融合优化](./vector_compute/vf_optimization/vf_fusion_optimization.md)
  - [基于全局掩码复用的计算性能优化](./vector_compute/mask_reuse_optimization.md)
- [矩阵计算](./matrix_compute/matrix_compute.md)
  - [使用hifloat8_t实现Matmul性能优化](./matrix_compute/hifloat8_matmul_optimization.md)
  <!-- npu="960" id5 -->
  - [使用低bit量化加速矩阵计算](./matrix_compute/low_bit_quantization_matmul_optimization.md)
  <!-- end id5 -->
  - [通过BT Buffer实现高效的bias计算](./matrix_compute/bt_buffer_bias_compute.md)
  - [通过FP Buffer存放量化参数实现高效随路量化](./matrix_compute/fp_buffer_quantization.md)
  - [通过L0C Buffer数据暂存实现高效的矩阵乘结果累加](./matrix_compute/l0c_buffer_matmul_accumulate.md)
  - [较小矩阵长驻L1 Buffer，仅分次搬运较大矩阵](./matrix_compute/small_matrix_l1_buffer.md)
  - [Matmul开启AtomicAdd选项](./matrix_compute/matmul_atomic_add.md)
