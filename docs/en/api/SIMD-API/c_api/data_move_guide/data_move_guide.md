# Data Movement Overview

<!-- md-trans-meta sourceCommit=a5710bf3f79bd344e7d43939c591ad06eba17605 translatedAt=2026-12-28T14:57:12.999Z pushedAt=2026-12-29T08:12:46.112Z nl=2 -->

This chapter describes how to select C API data movement APIs based on the source and destination storage units, data layout, and inline processing requirements, using the data paths and API capabilities of NPU architecture version 3510 as an example. For other architectures, refer to the specific API documentation for product support and API capabilities. You need to explicitly manage addresses, movement parameters, configuration states, and pipeline synchronization. When using the APIs described in this chapter, unless otherwise specified in the API documentation, you can include the header file `c_api/asc_simd.h`.

## Reading Guide

1. Read [Overview](overview/overview.md) to understand the storage hierarchy, API classification, and the division of responsibilities among PIPE_MTE1, PIPE_MTE2, PIPE_MTE3, PIPE_FIX, and PIPE_V.
2. Read [Data Movement Concepts](overview/data_move_concept.md) to distinguish movement forms such as contiguous, high-dimensional slicing, multi-dimensional slicing, unaligned, inline conversion, cube fractal, and NDDMA.
3. Read [Data Paths](overview/data_path.md) to confirm, based on the source and destination storage units, whether a direct path exists in NPU architecture version 3510, and to find the corresponding C API.
4. Based on the following table, proceed to the specific path chapter to verify the parameter units, prerequisite configuration, and synchronization requirements of each mode.
5. Before coding, check [Overall Constraints](overview/overall_constraints.md), and follow the product support, parameter values, and constraints in the specific API documentation.

## Selecting by Data Path

| Data Path | Main Capabilities Supported by NPU Architecture Version 3510 | Detailed Description |
| --- | --- | --- |
| GM and L1/L0 | GM to L1 contiguous/slicing, two-dimensional fractal, ND2Nz, DN2Nz, unaligned; L0C to GM inline processing | [GM and L1/L0 Data Movement](GM_L1_or_L0_data_move.md) |
| GM and UB | Bidirectional contiguous/slicing, bidirectional unaligned, GM to UB five-dimensional NDDMA | [GM and UB Data Movement](GM_UB_data_move.md) |
| L1 and L0 | L1 to L0A/L0B two-dimensional, three-dimensional, transpose, and MX; L0C to L1 inline processing | [L1 and L0 Data Movement](L1_L0_data_move.md) |
| L1/L0C and UB | L1 to UB, UB to L1, L0C to UB inline processing, and dual-destination write | [L1/L0C and UB Data Movement](L1_or_L0C_UB_data_move.md) |
| L1 to BiasTable | Contiguous or high-dimensional slicing bias movement, supporting specified type conversion | [L1 to BiasTable Data Movement](L1_BiasTable_data_move.md) |
| L1 to Fixpipe Buffer | Contiguous or high-dimensional slicing loading of quantize and ReLU parameters | [L1 to Fixpipe Buffer Data Movement](L1_Fixpipe_data_move.md) |
| UB and UB | Contiguous or high-dimensional slicing copy | [UB and UB Data Movement](UB_UB_data_move.md) |
| Reg and UB | Aligned/unaligned load, store, broadcast, interleave, compress, and Post Update | [Reg and UB Data Movement](Reg_UB_data_move.md) |

## API Selection Principles

- First determine the physical path based on the source and destination storage units. NPU architecture version 3510 has no direct path from GM to L0A/L0B or from L1 to GM, so do not guess the API based solely on address types.
- For a contiguous block of data, prefer the contiguous prototype. When multiple equal-length data blocks are separated by fixed intervals, select the high-dimensional slicing prototype. When Padding, Transpose, Broadcast, or Slice of up to five dimensions is required, select NDDMA.
- The length of ordinary GM and UB APIs is expressed in bytes and only needs to satisfy data type byte alignment. Do not necessarily switch to the `*_align` API just because the effective length is not a multiple of 32 bytes. However, GM to UB pads the write at the UB destination, and UB to GM also reads the padded range from UB. Therefore, UB must still reserve space for the actual access range after 32-byte padding. Select the corresponding `*_align` high-dimensional slicing prototype only when explicit control of the padding layout, left/right Padding, or L2 Cache policy is required. For non-32-byte block lengths from GM to L1, use `asc_copy_gm2l1_align`.
- When the cube layout, data type, or quantize activation needs to be changed during movement, select the GM to L1 or L0C move-out API with inline processing capability, and complete the associated register configuration first.
- When the data producer and consumer are in different pipelines or on different execution cores, synchronize explicitly based on data dependencies. When multiple movements write to overlapping destination regions, serialization must also be ensured.

> [!NOTE] Note
> For versions earlier than CANN 9.3.0, it is recommended to call [asc_init](../utils/sys_init/asc_init.md) at the kernel entry to complete initialization. For CANN 9.3.0 and later, the compiler manages initialization at the kernel entry, so manual invocation is not required. The padding, loop, format conversion, quantization, and activation states set by the configuration API may affect subsequent instructions and should be re-confirmed according to the current task before reuse.
