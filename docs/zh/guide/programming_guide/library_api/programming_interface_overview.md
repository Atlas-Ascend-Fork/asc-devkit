# 编程接口概述<a name="ZH-CN_TOPIC_0000001976190182"></a>

>[!NOTE]说明 
>本章提供编程API的概述。具体API参考见[Ascend C API](../../../api/api_list.md)。

Ascend C提供一组类库API，开发者使用标准C++语法和类库API进行编程。Ascend C编程类库API示意图如下所示，分为：

-   **语言扩展层C API**：开放芯片完备编程能力，支持数组分配内存，一般基于指针编程，提供与业界一致的C语言编程体验。

-   **基础API**：实现对硬件能力的抽象，开放芯片的能力，保证完备性和兼容性。标注为ISASI（Instruction Set Architecture Special Interface，硬件体系结构相关的接口）类别的API，不能保证跨硬件版本兼容。
-   **高阶API**：实现一些常用的计算算法，用于提高编程开发效率，通常会调用多种基础API实现。高阶API包括数学库、Matmul、Softmax等API。高阶API可以保证兼容性。
-   **Utils API（公共辅助函数）**：丰富的通用工具类，涵盖标准库、平台信息获取、运行时编译及日志输出等功能，支持开发者高效实现算子开发与性能优化。

<img src="../../figures/architecture_ascendc.png" alt="架构图" width="1000px">

>[!NOTE]说明 
>Ascend C API所在头文件目录为：
>
> - 语言扩展层C API：`${INSTALL_DIR}/asc/include/c_api`
> - 基础API：`${INSTALL_DIR}/asc/include/basic_api`
> - 高阶API：（注意，如下目录头文件中包含的接口如果未在资料中声明，属于间接调用接口，开发者无需关注）
>    - `${INSTALL_DIR}/asc/include/adv_api`
>    - `${INSTALL_DIR}/asc/include/tiling`，
> - Utils API：`${INSTALL_DIR}/asc/include/utils`
>
>`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。以root用户安装为例，安装后文件默认存储路径为：/usr/local/Ascend/cann。
>
上述路径为CANN 9.2.0及后续版本的推荐对外路径，与NPU架构无关。旧版本或历史工程中常见的等价软链路径见下表；旧路径仅用于兼容，不建议在新代码中使用。

| API类别 | 推荐路径 | 等价历史路径 |
| --- | --- | --- |
| 基础API | `${INSTALL_DIR}/asc/include/basic_api` | `${INSTALL_DIR}/asc/include/interface`<br>`${INSTALL_DIR}/aarch64-linux/ascendc/include/basic_api/interface`<br>`${INSTALL_DIR}/compiler/tikcpp/tikcfw/interface`<br>`${INSTALL_DIR}/aarch64-linux/include/ascendc/basic_api/interface` |
| 高阶API | `${INSTALL_DIR}/asc/include/adv_api` | `${INSTALL_DIR}/aarch64-linux/ascendc/include/highlevel_api/lib`<br>`${INSTALL_DIR}/compiler/tikcpp/tikcfw/lib`<br>`${INSTALL_DIR}/aarch64-linux/include/ascendc/highlevel_api/lib` |

`asc/include/interface`中的大部分头文件是`asc/include/basic_api`中同名头文件的软链接，用于兼容历史包含路径；新代码请优先使用`asc/include/basic_api`。`adv_api`是`highlevel_api/lib`统一后的目录名，二者指向同一类高阶API接口。

>[!NOTE]说明 
>使用Ascend C API依赖的库文件说明如下：
>
> - 语言扩展层C API：不涉及 
> - 基础API：不涉及
> - 高阶API：因高阶API配套Host Tiling接口，需要链接libtiling\_api.a。
> - Utils API：不涉及
