# How to Use the Header File Required by Tiling<a name="ZH-CN_TOPIC_0000002522860379"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:59:39.856Z pushedAt=2026-12-29T02:20:27.224Z nl=2 -->

Because the Scalar computing unit of the AI processor has limited execution capability, to reduce Scalar computation on the operator kernel function side, some computation is performed on the host side, which requires writing [host-side tiling code](../../../advanced_programming/aclnn_operator_development/design_and_implementation/host_tiling_implementation.md). Note that when calling the Tiling APIs of the advanced APIs or using the Tiling structure parameters of the advanced APIs in a program, you need to include the dependent header files. Specifically, under different Tiling implementation methods:

- [Defining the tiling structure using standard C++ syntax](../../../advanced_programming/aclnn_operator_development/design_and_implementation/host_tiling_implementation.md#define-tilingdata-structure)

    In this method, the dependent header file to be included is as follows. All tiling structures of the advanced API are defined in the **AscendC::tiling** namespace, so you need to access the tiling structure of a specific API through **AscendC::tiling**.

    ```cpp
    #include "kernel_tiling/kernel_tiling.h"
    
    // ...
    AscendC::tiling::TCubeTiling cubeTilingData;
    ```

- [Defining the tiling structure using the TILING\_DATA\_DEF macro](../../../advanced_programming/aclnn_operator_development/design_and_implementation/tiling_with_advanced_api.md)

    In this method, the dependent header file to be included is as follows. All tiling structures and tiling functions of the advanced API are defined in the **optiling** namespace.

    ```cpp
    #include "tiling/tiling_api.h"
    
    namespace optiling {
    // ...
    }
    ```
