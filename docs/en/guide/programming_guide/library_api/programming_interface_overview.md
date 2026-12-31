# Programming API Overview<a name="ZH-CN_TOPIC_0000001976190182"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:59:30.436Z pushedAt=2026-12-29T02:20:27.223Z nl=2 -->

>[!NOTE] Note 
>This chapter provides an overview of the programming APIs. For details about specific APIs, see [Ascend C API](../../../api/api_list.md).

Ascend C provides a set of library APIs. Developers use standard C++ syntax and library APIs for programming. The following figure shows the Ascend C programming library APIs, which are classified into:

- **Language extension layer C API**: Opens up the complete chip programming capabilities, supports array memory allocation, is generally pointer-based, and provides a C language programming experience consistent with the industry.

- **Basic API**: Abstracts hardware capabilities and opens up chip capabilities to ensure completeness and compatibility. APIs marked as Instruction Set Architecture Special Interface (ISASI) cannot guarantee cross-hardware-version compatibility.
- **Advanced API**: Implements some common computing algorithms to improve programming and development efficiency, and usually calls multiple basic APIs for implementation. Advanced APIs include math libraries, Matmul, Softmax, and other APIs. Advanced APIs guarantee compatibility.
- **Utils API (public helper functions)**: A rich set of general-purpose utility classes covering standard libraries, platform information acquisition, runtime compilation, and log output, helping developers efficiently implement operator development and performance optimization.

<img src="../../figures/architecture_ascendc.png" alt="Architecture diagram" width="1000px">

>[!NOTE] Note
>The header file directories of Ascend C APIs are as follows:
>
> - Language extension layer C API: `${INSTALL_DIR}/asc/include/c_api`
> - Foundation API: `${INSTALL_DIR}/asc/include/basic_api`
> - Advanced API: (Note that if the APIs contained in the header files in the following directories are not declared in the documentation, they are indirect call APIs and developers do not need to pay attention to them.)
>    - `${INSTALL_DIR}/asc/include/adv_api`
>    - `${INSTALL_DIR}/asc/include/tiling`,
> - Utils API: `${INSTALL_DIR}/asc/include/utils`
>Replace `${INSTALL_DIR}` with the file storage path after the CANN software is installed. For example, when installed as the root user, the default file storage path is /usr/local/Ascend/cann.
> 
> The library files that Ascend C APIs depend on are described as follows:
>
> - Language extension layer C API: not involved 
> - Foundation API: not involved
> - Advanced API: because the high-level API is paired with the Host Tiling API, it needs to be linked to libtiling\_api.a.
> - Utils API: not involved
