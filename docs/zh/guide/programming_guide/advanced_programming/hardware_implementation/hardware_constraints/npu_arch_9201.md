# NPU架构版本9201

本节介绍硬件约束以及解决方案建议。对应的产品型号为：

<!-- npu="960" id1 -->
- Ascend 960DT系列产品
<!-- end id1 -->

**表1**  硬件约束以及解决方案建议

| 分类 | 硬件约束描述 | 解决方案建议 |
| --- | --- | --- |
| 硬件规格约束 | AICore内Cube Core与Vector Core配比修改为1:1 | 重写mix(1,2)融合算子的计算与Tiling逻辑为mix(1,1)或使用牺牲性能的兼容方案。 |
| 内存访问对齐约束 | 各存储单元的最小访问粒度/地址对齐要求：<br> Unified Buffer：32Byte对齐。<br> L1 Buffer：32Byte对齐。<br> L0A Buffer/L0B Buffer：512Byte对齐。<br> L0C Buffer：64/1024Byte对齐。<br> BiasTable Buffer：64Byte对齐。<br> Fixpipe Buffer：64/128Byte对齐。 | 进行数据搬运时，需要感知对齐约束。<br> 针对UB，对于非对齐场景，可使用非对齐搬入LoadUnAlign和非对齐搬出StoreUnAlign指令进行处理，可支持1Byte对齐访问。其中首地址非对齐连续访问时性能与对齐场景基本一致，首地址非对齐非连续访问时，计算bound场景下不受影响，UB访存bound会受影响。<br> 针对L0C Buffer，Mmad计算时以1024B对齐，矩阵计算搬出时以64B对齐。<br> 针对Fixpipe Buffer，relu场景下以64B对齐，quant场景以128B对齐。 |
| API通用约束 | 使用Ascend C基础API时，源操作数和目的操作数的地址重叠通用约束。 | 使用基础API的Tensor高维切分计算接口时，为了节省地址空间，开发者可以定义一个Tensor，供源操作数与目的操作数同时使用（即地址重叠）。使用时需要注意以下约束：<br> - 单次迭代内：源操作数与目的操作数必须100%完全重叠，不支持部分重叠。<br>- 多次迭代间：不支持前序迭代的目的操作数与后序迭代的源操作数重叠。例如，第N次迭代的目的操作数是第N+1次的源操作数。在这种情况下，第N次迭代可能会改写覆盖源操作数的数值，导致无法得到预期结果。特别地，对于部分双目计算类的API（Add、Sub、Mul、Max、Min、AddRelu、SubRelu），当数据类型为half、int32_t、float时，支持前序迭代的目的操作数与后序迭代的源操作数重叠：仅针对目的操作数和第二个源操作数重叠的情况，且src1RepStride或者dstRepStride必须为0。 |
| 内存访问（GM） | 单次搬运数据长度16KB以上时，可发挥带宽的最佳性能。 | 根据实测经验，单次搬运数据长度16KB以上时，通常能较好地发挥出带宽的最佳性能。因此对于单次搬运，应考虑尽可能的搬运较大的数据块（不同芯片不一样）。<br> 具体解决方案可参考[尽量一次搬运较大的数据块](../../../../operator_practice/simd_operator_optimization/memory_access/transfer_larger_data_blocks.md)章节。 |
| 内存访问（GM） | 数据搬运会被拆成128B/256B/512B不同长度进行搬运，非对齐会向上取整。 | Tiling尽量让搬运的内轴128B、256B、512B对齐。<br> 具体解决方案可参考[GM地址尽量512B对齐](../../../../operator_practice/simd_operator_optimization/memory_access/gm_address_512b_alignment.md)章节。 |
| 内存访问（UB） | UB bank访问冲突（Vector计算访问/搬运访问）。 | UB需要按照芯片要求，在软件实现时错开处理的地址，从而解决bank冲突。具体读写约束可参考[9201架构的存储单元访问冲突](../architecture_spec/npu_arch_9201.md#ub_bank_conflict)章节。 |
| 指令队列深度 | Cube/Vector计算单元和搬运单元的指令队列存在深度规格，对应的指令队列达到最大深度时会阻塞该Cube/Vector核上其他全部指令下发，可能引起流水断流。 | 队列深度表示同一指令队列中可缓存的待执行指令数量。当其中任一待执行指令（Vector指令队列、Cube指令队列、MTE1/MTE2/MTE3指令队列等）数量达到队列深度时，对应的Scalar单元如果再次向该指令队列发射指令会被阻塞，导致Scalar单元无法继续顺序发射后续指令，可通过优化指令数量等方式进行性能优化，更多说明请参考[典型的指令流](../basic_architecture.md#典型的指令流)，具体的规格请参考[9201指令队列深度](../architecture_spec/npu_arch_9201.md#指令队列深度)。 |
| 流水同步（核内） | set/wait同步不匹配，状态会残留，影响后续算子。 | 通过孪生调试/mssanitizer工具，提前识别此类问题。 |
| 流水同步（核内） | 相同流水、相同eventID下，连续使用SetFlag会引发未定义行为，例如：<br> AscendC::SetFlag&lt;AscendC::HardEvent::M_MTE1&gt;(0);<br> AscendC::SetFlag&lt;AscendC::HardEvent::M_MTE1&gt;(0); | 通过孪生调试/mssanitizer工具，提前识别此类问题。 |
| 流水同步（核间） | 使用核间同步接口的核函数必须用[mix函数限定符](../../../language_extension/simd_builtin_keywords.md#函数执行空间限定符)。 | 通过孪生调试/mssanitizer工具，提前识别此类问题。 |
| 流水同步（核间） | [CrossCoreSetFlag](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md)和[CrossCoreWaitFlag](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreWaitFlag_ISASI.md)模式为0、1、2时，模板参数pipe不支持设置为PIPE_ALL，PIPE_S。模式4不支持PIPE_ALL。 | 通过孪生调试/mssanitizer工具，提前识别此类问题。 |
| 流水同步（核间） | CrossCoreSetFlag计数器存在限制，超出15次需要做一次反向同步，否则会出现卡死。 | 通过孪生调试/mssanitizer工具，超出场景提前报错。 |
| Scalar | 标量写GM时，数据会被缓存在DCache。硬件不保证DCache和GM一致性，需要用户保证。 | 可使用[DataCacheCleanAndInvalid](../../../../../api/SIMD-API/basic_api/cache_control/DataCacheCleanAndInvalid.md)来保证一致性，若预期不通过DCache读写数据，可通过[ReadGmBypassDCache](../../../../../api/SIMD-API/basic_api/scalar_compute/ReadGmBypassDCache_ISASI.md)/[WriteGmBypassDCache](../../../../../api/SIMD-API/basic_api/scalar_compute/WriteGmBypassDCache_ISASI.md)接口进行调用。详情参考[缓存一致性](../../memory_model/cache_coherence.md)。 |
| ICache | AIC ICache硬件规格限制32KB，AIV ICache硬件规格限制16KB。 | ICache位置在Scalar取指缓存，ICache大小在AIC和AIV侧存在差异，缓存一致性内容可参考[缓存一致性](../../memory_model/cache_coherence.md)章节。拆分Tiling_key或使用模板函数来减少代码段。详情见[多分支策略](../../aclnn_operator_development/design_and_implementation/multi_branch_strategy.md)。 |
| ICache | 不同核从同一个GM上访问指令数据并加载到ICache时，并行访问读取性能会下降。 | 小shape场景下可采取减少启动核数等优化手段，减少多核访问同一个GM上的数据。 |
| DCache | SIMD DCache硬件规格限制32KB，SIMT DCache硬件规格限制128KB。 | DCache位置在Scalar数据缓存，缓存一致性内容可参考[缓存一致性](../../memory_model/cache_coherence.md)章节。 |
| 核间通信 | 删除SSBuffer硬件单元 | 使用Scalar读写GM替换SSBuffer进行核间通信。 |
| Reg矢量计算 | ShiftLefts、ShiftRights对于uint8_t、int8_t类型的操作数，新增scalarValue为uint8_t类型的支持；原有scalarValue为uint16_t类型功能兼容，但性能可能下降。详细参考[ShiftLefts](../../../../../api/SIMD-API/basic_api/reg_vector_compute/logical_compute/ShiftLefts.md)、[ShiftRights](../../../../../api/SIMD-API/basic_api/reg_vector_compute/logical_compute/ShiftRights.md)。 | 对于uint8_t、int8_t数据类型的移位操作，优先使用scalarValue为uint8_t的API原型。 |
