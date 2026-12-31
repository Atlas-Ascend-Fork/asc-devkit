# Register Types

<!-- md-trans-meta sourceCommit=3a21d6f39e5834bdb658f91239319418748a1bbe translatedAt=2026-12-28T15:00:09.171Z pushedAt=2026-12-29T08:12:46.118Z nl=2 -->

The C API of Ascend 950PR&950DT products (NPU architecture version 3510) provides vector data register, mask register, unaligned move register, and address register types. Register types are mainly used in the Vector Function of the AIV (functions marked with `__simd_vf__`), and the finest-grained public header file is `c_api/defs/type.h`.

The purposes of each register type are as follows.

| C API Type | Purpose |
| --- | --- |
| `vector_<dtype>`, for example, `vector_int8_t`, `vector_half`, `vector_float` | Stores the operands and results of vector computation. The vector data register length of NPU architecture version 3510 is 256 bytes. |
| `vector_bool` | Controls whether a vector instruction takes effect on an element-by-element basis. The mask register length is 256 bit. |
| `vector_load_unalign` | Stores the intermediate state of UB unaligned load. |
| `vector_store_unalign` | Stores the intermediate state of UB unaligned store. |
| `addr_reg` | Stores the address offset and is used with the Reg API that supports address registers. |

## Usage

- Vector data register types are classified into b8, b16, b32, and b64 categories based on element bit width. For the complete type list and packed type description, see [Register Type Definition](data_type_definition.md).
- `vector_bool` can be constructed by the mask generation API or obtained by reading the mask value in a special register via [asc_get_mask_spr](../../reg_compute/reg_mask/asc_get_mask_spr.md).
- Data exchange between Reg and UB is completed via the [Reg load](../../reg_compute/load/overview.md) and [Reg store](../../reg_compute/store/overview.md) APIs. Data in GM cannot be directly loaded into Reg and must first be moved to UB.
- `vector_load_unalign` and `vector_store_unalign` are used only in the corresponding unaligned load and store API sequences, not for general vector computation.
- `addr_reg` can be updated via [asc_update_addr_reg](../../reg_compute/reg_addr_reg/asc_update_addr_reg.md). The valid scope of a register object is determined by the Vector Function and the constraints of the specific API.
