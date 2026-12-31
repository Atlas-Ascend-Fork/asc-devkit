# Register Data Types<a name="ZH-CN_TOPIC_0000001952211245"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:17:12.082Z pushedAt=2026-12-29T08:12:46.026Z nl=2 -->

The basic register data types operated by the Reg vector computation APIs are described as follows:

- **[RegTensor](RegTensor.md)**  
A vector data register, the basic storage unit for Reg vector computation, used for vector computation. The bit width of RegTensor is VL (Vector Length), with a length of 256B, capable of storing VL/sizeof(T) data elements (where T denotes the data type). For the b64 or complex32 type, extended storage of 2VL is supported for complex computation.

- **[MaskReg](MaskReg.md)**  
Mask register, used to select the elements that participate in vector computation. The bit width of **MaskReg** is **VL**/8, with a length of 32B.

- **[UnalignRegForLoad & UnalignRegForStore](UnalignRegForLoad-UnalignRegForStore.md)**  
Unaligned register, used as a buffer to optimize the overhead of consecutive unaligned address access between the Unified Buffer (UB) and **RegTensor**.

- **[AddrReg](AddrReg.md)**  
Address register, used to store address offsets. **AddrReg** auto-increments the address offset based on the stride set for each loop level by calling the **CreateAddrReg** API.
