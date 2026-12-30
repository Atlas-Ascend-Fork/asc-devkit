# Operator Examples

## Overview

This directory provides typical operator examples using the Ascend C C API, demonstrating implementation and optimization methods for activation functions, normalization, fused normalization and quantization, and attention computation.

Each example targets the data types, shape ranges, and execution conditions specified in its documentation. These examples demonstrate implementation and optimization for specific scenarios and are not general-purpose operator implementations.

## Examples

| Directory | Description |
| --- | --- |
| [activation](./activation) | Implements bfloat16_t SiLU, GELU, SwiGLU and GeGLU using the C API, with runtime multidimensional shapes, piecewise Erf polynomials, register fusion and a multicore double-buffered pipeline |
| [normalization](./normalization) | Implements float LayerNorm using the C API, with runtime multidimensional shapes, centered variance, binary-fold reduction, paired-row parameter reuse and input/output double buffering; outputs y, mean and rstd |
| [rms_norm_quant](./rms_norm_quant) | Implements half RMSNorm and scalar int8_t quantization using the C API, with full-row loading, four reduction paths, refined rstd and multicore double buffering |
| [attention](./attention) | Implements bfloat16_t causal FlashAttention with D=128 using the C API, supporting dynamic B/N/S, a five-generation delayed pipeline, a four-slot L0C queue, fused Softmax/NZ packing, and inter-task double buffering within a single core |
| [moe_gating](./moe_gating) | SIMD C API FP32 MoE Top-6 routing for 384 experts with bias ranking and double buffering |
