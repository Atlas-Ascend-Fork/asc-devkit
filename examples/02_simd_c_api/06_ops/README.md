# 算子样例

## 概述

本目录提供基于Ascend C C API的典型算子样例，介绍激活函数、归一化、归一化与量化融合、注意力计算的实现及优化方法。

各样例针对其文档约定的数据类型、shape范围和运行条件实现，展示特定场景下的算子实现与优化，不作为泛化算子实现。

## 样例列表

| 目录 | 功能描述 |
| --- | --- |
| [activation](./activation) | 基于C API实现bfloat16_t类型的SiLU、GELU、SwiGLU和GeGLU，支持动态多维shape、Erf分段多项式、寄存器融合及多核双缓冲流水 |
| [normalization](./normalization) | 基于C API实现float类型的LayerNorm，支持动态多维shape、中心化方差、二分折叠归约、双行参数复用及输入输出双缓冲，输出y、mean和rstd |
| [rms_norm_quant](./rms_norm_quant) | 基于C API实现half类型的RMSNorm与int8_t标量量化，支持整行加载、四种归约路径、rstd精度修正及多核双缓冲 |
| [attention](./attention) | 基于C API实现bfloat16_t类型、D=128的因果FlashAttention，支持动态B/N/S、五代延迟流水、四槽L0C队列、融合Softmax与NZ打包及单核跨任务双缓冲 |
| [moe_gating](./moe_gating) | 基于 SIMD C API 实现 FP32 MoE Top-6 路由，支持 384 专家、偏置排名和双缓冲 |
