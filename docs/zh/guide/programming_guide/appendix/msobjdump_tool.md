# msobjdump工具<a name="ZH-CN_TOPIC_0000002028951292"></a>

本工具主要针对工程编译生成的算子ELF文件（Executable and Linkable Format）提供解析、解压和AI Core指令反汇编功能，并将结果信息以可读形式呈现，方便开发者直观获得核函数（Kernel）文件信息。当前支持解析核函数（Kernel）直调工程和自定义算子工程生成的相关产物。

>[!NOTE]说明
> 
>- ELF文件是一种用于二进制文件、可执行文件、目标代码、共享库和核心转储的文件格式，包括常见的\*.a、\*.so文件等。ELF文件常见构成如下：
>    - ELF头部：描述了整个文件的组织结构，包括文件类型、机器类型、版本号等信息。
>    - 程序头部表：描述了文件中各种段（segments）信息，包括程序如何加载到内存中执行的信息。
>    - 节区头部表：描述了文件中各个节（sections）信息，包括程序的代码、数据、符号表等。
>- 工具使用过程中，若出现如下场景，请根据日志提示信息，分析排查问题。
>    - ELF文件未找到
>    - ELF文件权限错误
>    - ELF文件存在但不支持解析或解压
>

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品：支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：支持
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/guide/programming_guide/appendix/msobjdump_tool_res.md#id1 -->

## 工具安装<a name="section2423188195113"></a>

1. 安装msobjdump工具。

    工具跟随CANN软件包发布（参考[环境准备](../../getting_started/environment_setup.md)完成CANN安装），其路径默认为`${INSTALL_DIR}/tools/msobjdump`，其中`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。以root用户安装为例，安装后文件默认存储路径为：/usr/local/Ascend/cann。

2. 设置环境变量。
   - root用户安装Ascend-cann-toolkit包时

       ```bash
       source /usr/local/Ascend/cann/set_env.sh
       ```

   - 非root用户安装Ascend-cann-toolkit包时

       ```bash
       source ${HOME}/Ascend/cann/set_env.sh
       ```

3. 检查工具是否安装成功。

    执行如下命令，若能正常显示--help或-h信息，则表示工具环境正常，功能可正常使用。

    ```bash
    msobjdump -h
    ```

## 命令格式<a name="section101202511916"></a>

- **解析ELF文件的命令**

    ```bash
    msobjdump --dump-elf <elf_file> [--verbose]
    ```

    **表1**  参数说明<a name="table167911947163519"></a>

    | 参数（区分大小写） | 可选/必选 | 说明 |
    | ---- | ---- | ---- |
    | `--dump-elf <elf_file>`，`-d` | 必选 | 解析ELF文件中包含的device信息，如文件名、文件类型、文件长度、符号表等，并终端打屏显示。<br>`<elf_file>`表示待解析ELF文件路径，如`/home/op_api/lib_api.so`。支持两种打印模式：<br>简单打印：默认仅打印部分device信息。<br>全量打印：与`--verbose`配套使用，开启全量device信息打屏显示。<br>核函数（Kernel）直调工程和自定义算子工程的打印字段分别参见<a href="#table94384560259">表4</a>和<a href="#table-aclnn-meta-fields">表5</a>。 |
    | `--verbose`，`-V` | 可选 | 必须与`--dump-elf`配套使用，用于开启ELF文件中全量打印device信息功能。 |

- **解压ELF文件的命令**

    ```bash
    msobjdump --extract-elf <elf_file> [--out-dir <out_path>]
    ```

    **表2**  参数说明<a name="table131531242133819"></a>

    | 参数（区分大小写） | 可选/必选 | 说明 |
    | ---- | ---- | ---- |
    | `--extract-elf <elf_file>`，`-e` | 必选 | 解压ELF文件中包含的device信息，并按解析结果落盘到输出路径下。<br>`<elf_file>`表示待解压ELF文件路径，如`/home/op_api/lib_api.so`。<br>默认路径：解压结果文件默认落盘到当前执行路径下。<br>自定义路径：可与`--out-dir`配套使用，设置落盘路径。 |
    | `--out-dir <out_path>`，`-o` | 可选 | 必须与`--extract-elf`配套使用，用于设置解压文件的落盘路径。<br>`<out_path>`为落盘文件目录，如`/home/extract/`。<br>**请注意**：`msobjdump`支持多用户并发调用，但需要指定不同的`--out-dir`，否则可能出现落盘内容被覆盖的问题。 |

- **获取ELF文件列表的命令**

    ```bash
    msobjdump --list-elf <elf_file>
    ```

    **表3**  参数说明<a name="table121952819427"></a>

    | 参数（区分大小写） | 可选/必选 | 说明 |
    | ---- | ---- | ---- |
    | `--list-elf <elf_file>`，`-l` | 必选 | 获取ELF文件中包含的device信息文件列表，并打印显示。<br>`<elf_file>`表示待打印的ELF文件路径，如`/home/op_api/lib_api.so`。 |

- **反汇编AI Core指令的命令**

    ```bash
    msobjdump --sass <input_file> [--lineinfo] [--source]
    ```

    **参数说明**

    | 参数（区分大小写） | 可选/必选 | 说明 |
    | ---- | ---- | ---- |
    | `--sass <input_file>` | 必选 | 反汇编输入的ELF文件，显示Device侧的AI Core指令；`<input_file>`表示待反汇编的文件路径。 |
    | `--lineinfo` | 可选 | 与`--sass`配套使用，在反汇编结果中显示源文件名和行号。编译算子时需添加`-g`生成调试信息。 |
    | `--source`，`-s` | 可选 | 与`--sass`配套使用，在反汇编结果中显示对应源码。编译算子时需添加`-g`生成调试信息，并确保源文件能够按调试信息中记录的路径访问。 |

    `--sass`不支持与`--dump-elf`、`--extract-elf`、`--list-elf`、`--verbose`或`--out-dir`组合使用；输出默认写入标准输出，如需保存结果可使用Shell重定向。

    `--lineinfo`和`--source`依赖Device ELF中的调试信息。编译算子时请使用`-g`生成调试信息，配置方法请参见[AI Core编译中的常用编译选项](../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461)和[自定义编译选项](../advanced_programming/aclnn_operator_development/compilation_and_deployment/basic_process.md#custom-compile-options)。即使ELF不含调试信息，仍可使用`--sass`输出反汇编指令；此时`--lineinfo`无法显示源码位置，`--source`无法显示源码。使用`--source`时，若调试信息记录的源文件无法访问，工具会输出告警并继续反汇编，但不显示对应源码。

**表4**  核函数（Kernel）直调工程支持的ELF解析字段说明<a name="table94384560259"></a>

| 字段名 | 含义 | 是否必选 | 打印说明 |
| ---- | ---- | ---- | ---- |
| `.ascend.meta. ${id}` | 表示算子核函数（Kernel）名称，其中`${id}`表示meta信息的索引值。 | 是 | 不设置`--verbose`，默认打印。 |
| `VERSION` | 表示版本号。 | 是 | 不设置`--verbose`，默认打印。 |
| `RUNTIME_IMPLICIT_INFO` | 表示运行时隐式信息标志。取值如下：<br>`1`：`SIMD Printf Flag`，表示SIMD侧Printf标志。<br>`2`：`Hardware Sync Flag`，表示硬同步标志。<br>`3`：`L2Cache Hint Flag`，表示L2 Cache命中标志。<br>`4`：`SIMT Printf Flag`，表示SIMT侧Printf标志。<br>`5`：`SIMD Assert Flag`，表示SIMD侧Assert标志。<br>其他取值打印原始数值。 | 否 | 不设置`--verbose`，默认打印。 |
| `KERNEL_TYPE` | 表示核函数（Kernel）运行时core类型，取值参见<a href="#table187419221164">表6</a>。 | 否 | 不设置`--verbose`，默认打印。 |
| `CROSS_CORE_SYNC` | 表示硬同步syncall类型。<br>`USE_SYNC`：使用硬同步。<br>`NO_USE_SYNC`：不使用硬同步。<br><!-- npu="960" id8 -->Ascend 960DT系列产品：不支持<br><!-- end id8 --><!-- npu="950" id9 -->Ascend 950PR&950DT系列产品：不支持<br><!-- end id9 --><!-- npu="A3" id10 -->Atlas A3系列产品：支持<br><!-- end id10 --><!-- npu="910b" id11 -->Atlas A2系列产品：支持<br><!-- end id11 --><!-- npu="310b" id12 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id12 --><!-- npu="310p" id13 -->Atlas推理系列产品：不支持<br><!-- end id13 --><!-- npu="910" id14 -->Atlas训练系列产品：不支持<!-- end id14 --> | 否 | 不设置`--verbose`，默认打印。 |
| `MIX_TASK_RATION` | 表示核函数（Kernel）运行时的Cube核/Vector核占比分配类型。 | 否 | 不设置`--verbose`，默认打印。 |
| `SK_INFO` | SuperKernel的核函数与子函数绑定信息，包含以下字段：<br>`reserved`：保留字段。<br>`cap`：SuperKernel特性位图，各位含义参见[SK_BIND参数说明](../../../api/Utils-API/SuperKernel/SK_BIND.md)。<br>`global`：Kernel函数入口地址。<br>`sk0`～`sk3`：绑定的SK子函数入口地址。<br><!-- npu="960" id15 -->Ascend 960DT系列产品：支持<br><!-- end id15 --><!-- npu="950" id16 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id16 --><!-- npu="A3" id17 -->Atlas A3系列产品：支持<br><!-- end id17 --><!-- npu="910b" id18 -->Atlas A2系列产品：支持<br><!-- end id18 --><!-- npu="310b" id19 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id19 --><!-- npu="310p" id20 -->Atlas推理系列产品：不支持<br><!-- end id20 --><!-- npu="910" id21 -->Atlas训练系列产品：不支持<!-- end id21 --> | 否 | 不设置`--verbose`，默认打印。 |
| `ICACHE_PRELOAD` | 指令缓存预加载信息。<br>`flag`：`0`表示不预加载，`1`表示预加载。<br>`reserved`：保留字段。<br><!-- npu="960" id22 -->Ascend 960DT系列产品：支持<br><!-- end id22 --><!-- npu="950" id23 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id23 --><!-- npu="A3" id24 -->Atlas A3系列产品：支持<br><!-- end id24 --><!-- npu="910b" id25 -->Atlas A2系列产品：支持<br><!-- end id25 --><!-- npu="310b" id26 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id26 --><!-- npu="310p" id27 -->Atlas推理系列产品：不支持<br><!-- end id27 --><!-- npu="910" id28 -->Atlas训练系列产品：不支持<!-- end id28 --> | 否 | 不设置`--verbose`，默认打印。 |
| `COMPILER_ALLOC_UB_SIZE` | 编译器分配的UB大小。<br><!-- npu="960" id29 -->Ascend 960DT系列产品：支持<br><!-- end id29 --><!-- npu="950" id30 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id30 --><!-- npu="A3" id31 -->Atlas A3系列产品：不支持<br><!-- end id31 --><!-- npu="910b" id32 -->Atlas A2系列产品：不支持<br><!-- end id32 --><!-- npu="310b" id33 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id33 --><!-- npu="310p" id34 -->Atlas推理系列产品：不支持<br><!-- end id34 --><!-- npu="910" id35 -->Atlas训练系列产品：不支持<!-- end id35 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SU_STACK_SIZE` | 核函数所需的Scalar Unit（SU）栈大小。<br><!-- npu="960" id36 -->Ascend 960DT系列产品：支持<br><!-- end id36 --><!-- npu="950" id37 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id37 --><!-- npu="A3" id38 -->Atlas A3系列产品：不支持<br><!-- end id38 --><!-- npu="910b" id39 -->Atlas A2系列产品：不支持<br><!-- end id39 --><!-- npu="310b" id40 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id40 --><!-- npu="310p" id41 -->Atlas推理系列产品：不支持<br><!-- end id41 --><!-- npu="910" id42 -->Atlas训练系列产品：不支持<!-- end id42 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SIMT_WARP_STACK_SIZE` | SIMT通用栈大小。<br><!-- npu="960" id43 -->Ascend 960DT系列产品：支持<br><!-- end id43 --><!-- npu="950" id44 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id44 --><!-- npu="A3" id45 -->Atlas A3系列产品：不支持<br><!-- end id45 --><!-- npu="910b" id46 -->Atlas A2系列产品：不支持<br><!-- end id46 --><!-- npu="310b" id47 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id47 --><!-- npu="310p" id48 -->Atlas推理系列产品：不支持<br><!-- end id48 --><!-- npu="910" id49 -->Atlas训练系列产品：不支持<!-- end id49 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SIMT_DVG_WARP_STACK_SIZE` | SIMT Divergence（分支）栈大小。<br><!-- npu="960" id50 -->Ascend 960DT系列产品：支持<br><!-- end id50 --><!-- npu="950" id51 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id51 --><!-- npu="A3" id52 -->Atlas A3系列产品：不支持<br><!-- end id52 --><!-- npu="910b" id53 -->Atlas A2系列产品：不支持<br><!-- end id53 --><!-- npu="310b" id54 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id54 --><!-- npu="310p" id55 -->Atlas推理系列产品：不支持<br><!-- end id55 --><!-- npu="910" id56 -->Atlas训练系列产品：不支持<!-- end id56 --> | 否 | 不设置`--verbose`，默认打印。 |
| `AIV_TYPE_FLAG` | AIV执行类型。SU（Scalar Unit），负责标量运算及向其他计算单元发射指令。<br>`1`：Scalar Unit（SU）。<br>`2`：Scalar Unit（SU）+ SIMD。<br>`3`：Scalar Unit（SU）+ SIMT。<br>`4`：Scalar Unit（SU）+ SIMD + SIMT。<br><!-- npu="960" id57 -->Ascend 960DT系列产品：支持<br><!-- end id57 --><!-- npu="950" id58 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id58 --><!-- npu="A3" id59 -->Atlas A3系列产品：不支持<br><!-- end id59 --><!-- npu="910b" id60 -->Atlas A2系列产品：不支持<br><!-- end id60 --><!-- npu="310b" id61 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id61 --><!-- npu="310p" id62 -->Atlas推理系列产品：不支持<br><!-- end id62 --><!-- npu="910" id63 -->Atlas训练系列产品：不支持<!-- end id63 --> | 否 | 不设置`--verbose`，默认打印。 |
| `PARAM_SUMMARY` | 参数汇总。<br>`paraNums`：参数数量。<br>`paramTotalSize`：参数区总大小。 与`PARAM_INFO`配合描述参数布局。<br><!-- npu="960" id64 -->Ascend 960DT系列产品：支持<br><!-- end id64 --><!-- npu="950" id65 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id65 --><!-- npu="A3" id66 -->Atlas A3系列产品：支持<br><!-- end id66 --><!-- npu="910b" id67 -->Atlas A2系列产品：支持<br><!-- end id67 --><!-- npu="310b" id68 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id68 --><!-- npu="310p" id69 -->Atlas推理系列产品：不支持<br><!-- end id69 --><!-- npu="910" id70 -->Atlas训练系列产品：不支持<!-- end id70 --> | 否 | 不设置`--verbose`，默认打印。 |
| `PARAM_INFO` | 单个参数的布局。<br>`ordinal`：参数序号，从0开始。<br>`offset`：参数在参数区内的偏移。<br>`size`：参数槽位大小。<br>`align`：参数槽位对齐要求。<br>`paramType`取值：`1`为标量，`2`为指针。<br>`index`、`spaceIndex`、`spaceType`、`space`、`resv`：保留字段，当前未使用。<br><!-- npu="960" id71 -->Ascend 960DT系列产品：支持<br><!-- end id71 --><!-- npu="950" id72 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id72 --><!-- npu="A3" id73 -->Atlas A3系列产品：支持<br><!-- end id73 --><!-- npu="910b" id74 -->Atlas A2系列产品：支持<br><!-- end id74 --><!-- npu="310b" id75 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id75 --><!-- npu="310p" id76 -->Atlas推理系列产品：不支持<br><!-- end id76 --><!-- npu="910" id77 -->Atlas训练系列产品：不支持<!-- end id77 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SCHED_MODE` | 核函数调度模式。`0`为普通模式，`1`为Batch模式。<br><!-- npu="960" id78 -->Ascend 960DT系列产品：支持<br><!-- end id78 --><!-- npu="950" id79 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id79 --><!-- npu="A3" id80 -->Atlas A3系列产品：支持<br><!-- end id80 --><!-- npu="910b" id81 -->Atlas A2系列产品：支持<br><!-- end id81 --><!-- npu="310b" id82 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id82 --><!-- npu="310p" id83 -->Atlas推理系列产品：不支持<br><!-- end id83 --><!-- npu="910" id84 -->Atlas训练系列产品：不支持<!-- end id84 --> | 否 | 不设置`--verbose`，默认打印。 |
| `DEVICE_FUNC_TYPE` | 非Kernel函数类型。<br>`1`：融合架构主标量函数（MainScalar）。<br>`2`：分离架构Cube侧主标量函数。<br>`3`：分离架构Vector侧主标量函数。<br>`4`：SIMD函数。<br>`5`：SIMT入口函数。<br>`6`：SIMT子函数。<br>当前未启用。 | 否 | 不设置`--verbose`，默认打印。 |
| `SIMT_LAUNCH_BOUNDS` | SIMT最大线程数。<br><!-- npu="960" id85 -->Ascend 960DT系列产品：支持<br><!-- end id85 --><!-- npu="950" id86 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id86 --><!-- npu="A3" id87 -->Atlas A3系列产品：不支持<br><!-- end id87 --><!-- npu="910b" id88 -->Atlas A2系列产品：不支持<br><!-- end id88 --><!-- npu="310b" id89 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id89 --><!-- npu="310p" id90 -->Atlas推理系列产品：不支持<br><!-- end id90 --><!-- npu="910" id91 -->Atlas训练系列产品：不支持<!-- end id91 --> | 否 | 不设置`--verbose`，默认打印。 |
| `elf header infos` | 包括ELF Header、Section Headers、Key to Flags、Program Headers、Symbol表等信息。 | 否 | 设置`--verbose`，开启全量打印。 |

**表5**  自定义算子工程支持的ELF解析字段说明<a name="table-aclnn-meta-fields"></a>

| 字段名 | 含义 | 是否必选 | 打印说明 |
| ---- | ---- | ---- | ---- |
| `.ascend.meta. ${id}` | 表示算子核函数（Kernel）名称，其中`${id}`表示meta信息的索引值。 | 是 | 不设置`--verbose`，默认打印。 |
| `VERSION` | 表示版本号。<br><!-- npu="960" id92 -->Ascend 960DT系列产品：支持<br><!-- end id92 --><!-- npu="950" id93 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id93 --><!-- npu="A3" id94 -->Atlas A3系列产品：不支持<br><!-- end id94 --><!-- npu="910b" id95 -->Atlas A2系列产品：不支持<br><!-- end id95 --><!-- npu="310b" id96 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id96 --><!-- npu="310p" id97 -->Atlas推理系列产品：不支持<br><!-- end id97 --><!-- npu="910" id98 -->Atlas训练系列产品：不支持<!-- end id98 --> | 否 | 不设置`--verbose`，默认打印。 |
| `DEBUG` | 调试相关信息，包含如下两部分内容：<br>`debugBufSize`：调试信息需要的内存空间。<br>`debugOptions`：调试开关状态。取值如下：<br>`0`：调试开关关闭。<br>`1`：通过DumpTensor、printf打印进行调试。<br>`2`：通过assert断言进行调试。<br>`4`：通过时间戳打点功能进行调试。<br>`8`：通过内存越界检测进行调试。<br><!-- npu="960" id99 -->Ascend 960DT系列产品：支持<br><!-- end id99 --><!-- npu="950" id100 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id100 --><!-- npu="A3" id101 -->Atlas A3系列产品：不支持<br><!-- end id101 --><!-- npu="910b" id102 -->Atlas A2系列产品：不支持<br><!-- end id102 --><!-- npu="310b" id103 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id103 --><!-- npu="310p" id104 -->Atlas推理系列产品：不支持<br><!-- end id104 --><!-- npu="910" id105 -->Atlas训练系列产品：不支持<!-- end id105 --> | 否 | 不设置`--verbose`，默认打印。 |
| `DYNAMIC_PARAM` | 算子核函数（Kernel）是否启用动态参数。取值分别为：<br>`0`：关闭动态参数模式。<br>`1`：开启动态参数模式。<br><!-- npu="960" id106 -->Ascend 960DT系列产品：支持<br><!-- end id106 --><!-- npu="950" id107 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id107 --><!-- npu="A3" id108 -->Atlas A3系列产品：不支持<br><!-- end id108 --><!-- npu="910b" id109 -->Atlas A2系列产品：不支持<br><!-- end id109 --><!-- npu="310b" id110 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id110 --><!-- npu="310p" id111 -->Atlas推理系列产品：不支持<br><!-- end id111 --><!-- npu="910" id112 -->Atlas训练系列产品：不支持<!-- end id112 --> | 否 | 不设置`--verbose`，默认打印。 |
| `OPTIONAL_PARAM` | 可选参数信息，包含如下两部分内容：<br>`optionalInputMode`：可选输入在算子核函数（Kernel）中是否需要占位。<br>`0`：可选输入不占位。<br>`1`：可选输入占位。<br>`optionalOutputMode`：可选输出在算子核函数（Kernel）中是否需要占位。<br>`0`：可选输出不占位。<br>`1`：可选输出占位。<br><!-- npu="960" id113 -->Ascend 960DT系列产品：支持<br><!-- end id113 --><!-- npu="950" id114 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id114 --><!-- npu="A3" id115 -->Atlas A3系列产品：不支持<br><!-- end id115 --><!-- npu="910b" id116 -->Atlas A2系列产品：不支持<br><!-- end id116 --><!-- npu="310b" id117 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id117 --><!-- npu="310p" id118 -->Atlas推理系列产品：不支持<br><!-- end id118 --><!-- npu="910" id119 -->Atlas训练系列产品：不支持<!-- end id119 --> | 否 | 不设置`--verbose`，默认打印。 |
| `RUNTIME_IMPLICIT_INFO` | 表示运行时隐式信息标志。取值如下：<br>`1`：`SIMD Printf Flag`，表示SIMD侧Printf标志。<br>`2`：`Hardware Sync Flag`，表示硬同步标志。<br>`3`：`L2Cache Hint Flag`，表示L2 Cache命中标志。<br>`4`：`SIMT Printf Flag`，表示SIMT侧Printf标志。<br>`5`：`SIMD Assert Flag`，表示SIMD侧Assert标志。<br>其他取值打印原始数值。 | 否 | 不设置`--verbose`，默认打印。 |
| `KERNEL_TYPE` | 表示核函数（Kernel）运行时core类型，取值参见<a href="#table187419221164">表6</a>。 | 否 | 不设置`--verbose`，默认打印。 |
| `CROSS_CORE_SYNC` | 表示硬同步syncall类型。<br>`USE_SYNC`：使用硬同步。<br>`NO_USE_SYNC`：不使用硬同步。<br><!-- npu="960" id120 -->Ascend 960DT系列产品：不支持<br><!-- end id120 --><!-- npu="950" id121 -->Ascend 950PR&950DT系列产品：不支持<br><!-- end id121 --><!-- npu="A3" id122 -->Atlas A3系列产品：支持<br><!-- end id122 --><!-- npu="910b" id123 -->Atlas A2系列产品：支持<br><!-- end id123 --><!-- npu="310b" id124 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id124 --><!-- npu="310p" id125 -->Atlas推理系列产品：不支持<br><!-- end id125 --><!-- npu="910" id126 -->Atlas训练系列产品：不支持<!-- end id126 --> | 否 | 不设置`--verbose`，默认打印。 |
| `MIX_TASK_RATION` | 表示核函数（Kernel）运行时的Cube核/Vector核占比分配类型。 | 否 | 不设置`--verbose`，默认打印。 |
| `DETERMINISTIC_INFO` | 表示算子是否为确定性计算。<br>`0`：不确定计算。<br>`1`：确定性计算。<br><!-- npu="960" id127 -->Ascend 960DT系列产品：支持<br><!-- end id127 --><!-- npu="950" id128 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id128 --><!-- npu="A3" id129 -->Atlas A3系列产品：不支持<br><!-- end id129 --><!-- npu="910b" id130 -->Atlas A2系列产品：不支持<br><!-- end id130 --><!-- npu="310b" id131 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id131 --><!-- npu="310p" id132 -->Atlas推理系列产品：不支持<br><!-- end id132 --><!-- npu="910" id133 -->Atlas训练系列产品：不支持<!-- end id133 --> | 否 | 不设置`--verbose`，默认打印。 |
| `BLOCK_NUM` | 表示算子执行核数，`0xFFFFFFFF`为默认值，当前未启用。<br><!-- npu="960" id134 -->Ascend 960DT系列产品：支持<br><!-- end id134 --><!-- npu="950" id135 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id135 --><!-- npu="A3" id136 -->Atlas A3系列产品：不支持<br><!-- end id136 --><!-- npu="910b" id137 -->Atlas A2系列产品：不支持<br><!-- end id137 --><!-- npu="310b" id138 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id138 --><!-- npu="310p" id139 -->Atlas推理系列产品：不支持<br><!-- end id139 --><!-- npu="910" id140 -->Atlas训练系列产品：不支持<!-- end id140 --> | 否 | 不设置`--verbose`，默认打印。 |
| `FUNCTION_ENTRY` | 算子TilingKey的值。<br><!-- npu="960" id141 -->Ascend 960DT系列产品：支持<br><!-- end id141 --><!-- npu="950" id142 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id142 --><!-- npu="A3" id143 -->Atlas A3系列产品：不支持<br><!-- end id143 --><!-- npu="910b" id144 -->Atlas A2系列产品：不支持<br><!-- end id144 --><!-- npu="310b" id145 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id145 --><!-- npu="310p" id146 -->Atlas推理系列产品：不支持<br><!-- end id146 --><!-- npu="910" id147 -->Atlas训练系列产品：不支持<!-- end id147 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SK_INFO` | SuperKernel的核函数与子函数绑定信息，包含以下字段：<br>`reserved`：保留字段。<br>`cap`：SuperKernel特性位图，各位含义参见[SK_BIND参数说明](../../../api/Utils-API/SuperKernel/SK_BIND.md)。<br>`global`：Kernel函数入口地址。<br>`sk0`～`sk3`：绑定的SK子函数入口地址。<br><!-- npu="960" id148 -->Ascend 960DT系列产品：支持<br><!-- end id148 --><!-- npu="950" id149 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id149 --><!-- npu="A3" id150 -->Atlas A3系列产品：支持<br><!-- end id150 --><!-- npu="910b" id151 -->Atlas A2系列产品：支持<br><!-- end id151 --><!-- npu="310b" id152 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id152 --><!-- npu="310p" id153 -->Atlas推理系列产品：不支持<br><!-- end id153 --><!-- npu="910" id154 -->Atlas训练系列产品：不支持<!-- end id154 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SPECIALIZATION_RESOURCE_ID` | 算子二进制资源标识，显示为64个字符的SHA-256摘要。<br><!-- npu="960" id155 -->Ascend 960DT系列产品：支持<br><!-- end id155 --><!-- npu="950" id156 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id156 --><!-- npu="A3" id157 -->Atlas A3系列产品：支持<br><!-- end id157 --><!-- npu="910b" id158 -->Atlas A2系列产品：支持<br><!-- end id158 --><!-- npu="310b" id159 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id159 --><!-- npu="310p" id160 -->Atlas推理系列产品：不支持<br><!-- end id160 --><!-- npu="910" id161 -->Atlas训练系列产品：不支持<!-- end id161 --> | 否 | 不设置`--verbose`，默认打印。 |
| `ICACHE_PRELOAD` | 指令缓存预加载信息。<br>`flag`：`0`表示不预加载，`1`表示预加载。<br>`reserved`：保留字段。<br><!-- npu="960" id162 -->Ascend 960DT系列产品：支持<br><!-- end id162 --><!-- npu="950" id163 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id163 --><!-- npu="A3" id164 -->Atlas A3系列产品：支持<br><!-- end id164 --><!-- npu="910b" id165 -->Atlas A2系列产品：支持<br><!-- end id165 --><!-- npu="310b" id166 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id166 --><!-- npu="310p" id167 -->Atlas推理系列产品：不支持<br><!-- end id167 --><!-- npu="910" id168 -->Atlas训练系列产品：不支持<!-- end id168 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SPECIALIZATION_FLAG` | 二进制算子常量化状态。<br>`0`：静态。<br>`1`：动态。<br><!-- npu="960" id169 -->Ascend 960DT系列产品：支持<br><!-- end id169 --><!-- npu="950" id170 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id170 --><!-- npu="A3" id171 -->Atlas A3系列产品：支持<br><!-- end id171 --><!-- npu="910b" id172 -->Atlas A2系列产品：支持<br><!-- end id172 --><!-- npu="310b" id173 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id173 --><!-- npu="310p" id174 -->Atlas推理系列产品：不支持<br><!-- end id174 --><!-- npu="910" id175 -->Atlas训练系列产品：不支持<!-- end id175 --> | 否 | 不设置`--verbose`，默认打印。 |
| `DFX_INFO` | 异常调测时使用的参数信息，由多个`DFX_ARG_INFO`记录组成，按参数展开打印。<br><!-- npu="960" id176 -->Ascend 960DT系列产品：支持<br><!-- end id176 --><!-- npu="950" id177 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id177 --><!-- npu="A3" id178 -->Atlas A3系列产品：支持<br><!-- end id178 --><!-- npu="910b" id179 -->Atlas A2系列产品：支持<br><!-- end id179 --><!-- npu="310b" id180 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id180 --><!-- npu="310p" id181 -->Atlas推理系列产品：不支持<br><!-- end id181 --><!-- npu="910" id182 -->Atlas训练系列产品：不支持<!-- end id182 --> | 否 | 不设置`--verbose`，默认打印。 |
| `DFX_ARG_INFO` | 单个参数的异常调测信息。<br>`args_type`：参数类别和指针层级的编码值。<br>`param_type`：参数类别。<br>`1`：Tensor。<br>`2`：输入。<br>`3`：输出。<br>`4`：工作空间。<br>`5`：Ascend C日志参数。<br>`6`：MC2通信上下文。<br>`7`：Tiling。<br>`8`：L1。<br>`9`：L2。<br>`10`：溢出检测参数。<br>`11`：FFTS硬同步参数。<br>`12`：形状Tensor。<br>`point_type`：指针层级及形状信息。<br>`1`：一级指针。<br>`2`：二级指针。<br>`3`：携带形状信息的二级指针。<br>`4`：形状Tensor的一级指针。<br>`param_size`：参数所指数据大小。<br>`param_dtype`：单个元素的存储宽度。<br>`param_dim`：维数。<br>`param_shape`：各维长度。<br>根据记录长度打印对应字段；字段值为`-1`时表示未指定。<br><!-- npu="960" id183 -->Ascend 960DT系列产品：支持<br><!-- end id183 --><!-- npu="950" id184 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id184 --><!-- npu="A3" id185 -->Atlas A3系列产品：支持<br><!-- end id185 --><!-- npu="910b" id186 -->Atlas A2系列产品：支持<br><!-- end id186 --><!-- npu="310b" id187 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id187 --><!-- npu="310p" id188 -->Atlas推理系列产品：不支持<br><!-- end id188 --><!-- npu="910" id189 -->Atlas训练系列产品：不支持<!-- end id189 --> | 否 | 不设置`--verbose`，默认打印。 |
| `L0_EXCEPTION_DFX_IS_TIK` | 是否为TIK算子的标志。<br>`0`：非TIK。<br>`1`：TIK。<br><!-- npu="960" id190 -->Ascend 960DT系列产品：不支持<br><!-- end id190 --><!-- npu="950" id191 -->Ascend 950PR&950DT系列产品：不支持<br><!-- end id191 --><!-- npu="A3" id192 -->Atlas A3系列产品：支持<br><!-- end id192 --><!-- npu="910b" id193 -->Atlas A2系列产品：支持<br><!-- end id193 --><!-- npu="310b" id194 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id194 --><!-- npu="310p" id195 -->Atlas推理系列产品：不支持<br><!-- end id195 --><!-- npu="910" id196 -->Atlas训练系列产品：不支持<!-- end id196 --> | 否 | 不设置`--verbose`，默认打印。 |
| `COMPILER_ALLOC_UB_SIZE` | 编译器分配的UB大小。<br><!-- npu="960" id197 -->Ascend 960DT系列产品：支持<br><!-- end id197 --><!-- npu="950" id198 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id198 --><!-- npu="A3" id199 -->Atlas A3系列产品：不支持<br><!-- end id199 --><!-- npu="910b" id200 -->Atlas A2系列产品：不支持<br><!-- end id200 --><!-- npu="310b" id201 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id201 --><!-- npu="310p" id202 -->Atlas推理系列产品：不支持<br><!-- end id202 --><!-- npu="910" id203 -->Atlas训练系列产品：不支持<!-- end id203 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SU_STACK_SIZE` | 核函数所需的Scalar Unit（SU）栈大小。<br><!-- npu="960" id204 -->Ascend 960DT系列产品：支持<br><!-- end id204 --><!-- npu="950" id205 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id205 --><!-- npu="A3" id206 -->Atlas A3系列产品：不支持<br><!-- end id206 --><!-- npu="910b" id207 -->Atlas A2系列产品：不支持<br><!-- end id207 --><!-- npu="310b" id208 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id208 --><!-- npu="310p" id209 -->Atlas推理系列产品：不支持<br><!-- end id209 --><!-- npu="910" id210 -->Atlas训练系列产品：不支持<!-- end id210 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SIMT_WARP_STACK_SIZE` | SIMT通用栈大小。<br><!-- npu="960" id211 -->Ascend 960DT系列产品：支持<br><!-- end id211 --><!-- npu="950" id212 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id212 --><!-- npu="A3" id213 -->Atlas A3系列产品：不支持<br><!-- end id213 --><!-- npu="910b" id214 -->Atlas A2系列产品：不支持<br><!-- end id214 --><!-- npu="310b" id215 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id215 --><!-- npu="310p" id216 -->Atlas推理系列产品：不支持<br><!-- end id216 --><!-- npu="910" id217 -->Atlas训练系列产品：不支持<!-- end id217 --> | 否 | 不设置`--verbose`，默认打印。 |
| `SIMT_DVG_WARP_STACK_SIZE` | SIMT Divergence（分支）栈大小。<br><!-- npu="960" id218 -->Ascend 960DT系列产品：支持<br><!-- end id218 --><!-- npu="950" id219 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id219 --><!-- npu="A3" id220 -->Atlas A3系列产品：不支持<br><!-- end id220 --><!-- npu="910b" id221 -->Atlas A2系列产品：不支持<br><!-- end id221 --><!-- npu="310b" id222 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id222 --><!-- npu="310p" id223 -->Atlas推理系列产品：不支持<br><!-- end id223 --><!-- npu="910" id224 -->Atlas训练系列产品：不支持<!-- end id224 --> | 否 | 不设置`--verbose`，默认打印。 |
| `AIV_TYPE_FLAG` | AIV执行类型。SU（Scalar Unit），负责标量运算及向其他计算单元发射指令。<br>`1`：Scalar Unit（SU）。<br>`2`：Scalar Unit（SU）+ SIMD。<br>`3`：Scalar Unit（SU）+ SIMT。<br>`4`：Scalar Unit（SU）+ SIMD + SIMT。<br><!-- npu="960" id225 -->Ascend 960DT系列产品：支持<br><!-- end id225 --><!-- npu="950" id226 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id226 --><!-- npu="A3" id227 -->Atlas A3系列产品：不支持<br><!-- end id227 --><!-- npu="910b" id228 -->Atlas A2系列产品：不支持<br><!-- end id228 --><!-- npu="310b" id229 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id229 --><!-- npu="310p" id230 -->Atlas推理系列产品：不支持<br><!-- end id230 --><!-- npu="910" id231 -->Atlas训练系列产品：不支持<!-- end id231 --> | 否 | 不设置`--verbose`，默认打印。 |
| `PARAM_SUMMARY` | 参数汇总。<br>`paraNums`：参数数量。<br>`paramTotalSize`：参数区总大小。 与`PARAM_INFO`配合描述参数布局。<br><!-- npu="960" id232 -->Ascend 960DT系列产品：支持<br><!-- end id232 --><!-- npu="950" id233 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id233 --><!-- npu="A3" id234 -->Atlas A3系列产品：支持<br><!-- end id234 --><!-- npu="910b" id235 -->Atlas A2系列产品：支持<br><!-- end id235 --><!-- npu="310b" id236 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id236 --><!-- npu="310p" id237 -->Atlas推理系列产品：不支持<br><!-- end id237 --><!-- npu="910" id238 -->Atlas训练系列产品：不支持<!-- end id238 --> | 否 | 不设置`--verbose`，默认打印。 |
| `PARAM_INFO` | 单个参数的布局。<br>`ordinal`：参数序号，从0开始。<br>`offset`：参数在参数区内的偏移。<br>`size`：参数槽位大小。<br>`align`：参数槽位对齐要求。<br>`paramType`取值：`1`为标量，`2`为指针。<br>`index`、`spaceIndex`、`spaceType`、`space`、`resv`：保留字段，当前未使用。<br><!-- npu="960" id239 -->Ascend 960DT系列产品：支持<br><!-- end id239 --><!-- npu="950" id240 -->Ascend 950PR&950DT系列产品：支持<br><!-- end id240 --><!-- npu="A3" id241 -->Atlas A3系列产品：支持<br><!-- end id241 --><!-- npu="910b" id242 -->Atlas A2系列产品：支持<br><!-- end id242 --><!-- npu="310b" id243 -->Atlas 200I/500 A2推理产品：不支持<br><!-- end id243 --><!-- npu="310p" id244 -->Atlas推理系列产品：不支持<br><!-- end id244 --><!-- npu="910" id245 -->Atlas训练系列产品：不支持<!-- end id245 --> | 否 | 不设置`--verbose`，默认打印。 |
| `DEVICE_FUNC_TYPE` | 非Kernel函数类型。<br>`1`：融合架构主标量函数（MainScalar）。<br>`2`：分离架构Cube侧主标量函数。<br>`3`：分离架构Vector侧主标量函数。<br>`4`：SIMD函数。<br>`5`：SIMT入口函数。<br>`6`：SIMT子函数。<br>当前未启用。 | 否 | 不设置`--verbose`，默认打印。 |
| `elf header infos` | 包括ELF Header、Section Headers、Key to Flags、Program Headers、Symbol表等信息。 | 否 | 设置`--verbose`，开启全量打印。 |

**表6**  核函数（Kernel）类型信息<a name="table187419221164"></a>

| KERNEL_TYPE | 说明 |
| ---- | ---- |
| `AICORE` | **该参数为预留参数，当前版本暂不支持。**<br>算子执行时仅会启动AI Core，比如用户在host侧设置blocknum为5，则会启动5个AI Core。 |
| `AIC` | 算子执行时仅启动AI Core上的Cube核，比如用户在host侧设置blocknum为10，则会启动10个Cube核。 |
| `AIV` | 算子执行时仅启动AI Core上的Vector核，比如用户在host侧设置blocknum为10，则会启动10个Vector核。 |
| `MIX_AIC_MAIN` | AIC、AIV混合场景下，设置核函数（Kernel）的类型为MIX，算子执行时会同时启动AI Core上的Cube核和Vector核，比如用户在host侧设置blocknum为10，且设置task_ration为1：2，则会启动10个Cube核和20个Vector核。 |
| `MIX_AIV_MAIN` | AIC、AIV混合场景下，使用了多核控制相关指令时，设置核函数（Kernel）的类型为MIX，算子执行时会同时启动AI Core上的Cube核和Vector核，比如用户在host侧设置blocknum为10，且设置task_ration为1：2，则会启动10个Vector核和20个Cube核。 |
| `AIC_ROLLBACK` | 算子执行时会同时启动AI Core和Vector Core，此时AI Core会当成Cube Core使用。 |
| `AIV_ROLLBACK` | 算子执行时会同时启动AI Core和Vector Core，此时AI Core会当成Vector Core使用。 |

## 使用样例（核函数（Kernel）直调工程）<a name="section_fusion_compile_msobjdump"></a>

以核函数（Kernel）直调工程生成的可执行文件为例，假设`${build_dir}`为工程构建目录，编译生成的可执行文件名为`demo`。对于该类产物，工具会基于可执行文件中的device相关信息进行解析，其中`--dump-elf`用于展示binary meta与function meta信息，`--list-elf`用于查看可提取的device文件名，`--extract-elf`用于将解析出的device文件落盘。调用样例可参考[msobjdump样例](https://gitcode.com/cann/asc-tools/tree/master/examples/04_msobjdump)。

- **解析核函数（Kernel）直调工程产物**

    支持两种打印方式，请按需选取，解析字段含义参见[表4](#table94384560259)。

  - 简单打印

      ```bash
      msobjdump --dump-elf ${build_dir}/demo
      ```

      执行上述命令，终端打印基础device信息，输出节选如下：

      ```text
      .ascend.meta META INFO
      RUNTIME_IMPLICIT_INFO: L2Cache Hint Flag (3)
      RUNTIME_IMPLICIT_INFO: Hardware Sync Flag (2)
      VERSION: 1
      RUNTIME_IMPLICIT_INFO: SIMD Printf Flag (1)
      .ascend.meta. [0]: _Z23matmul_leakyrelu_customPhS_S_S_S_N7AscendC6tiling11TCubeTilingE_mix_aic
      CROSS_CORE_SYNC: USE_SYNC (1)
      KERNEL_TYPE: MIX_AIC_MAIN (4)
      MIX_TASK_RATION: [1:2]
      .ascend.meta. [1]: _Z23matmul_leakyrelu_customPhS_S_S_S_N7AscendC6tiling11TCubeTilingE_mix_aiv
      CROSS_CORE_SYNC: USE_SYNC (1)
      KERNEL_TYPE: MIX_AIC_MAIN (4)
      MIX_TASK_RATION: [1:2]
      ```

  - 全量打印

      ```bash
      msobjdump --dump-elf ${build_dir}/demo --verbose
      ```

      执行上述命令，除基础device信息外，还会打印提取出的device文件对应的ELF详细信息，示例如下：

      ```text
      ====== [elf header infos] ======
      ELF Header:
        Magic:   7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00 
        Class:                             ELF64
        Data:                              2's complement, little endian
        Version:                           1 (current)
        OS/ABI:                            UNIX - System V
        ABI Version:                       0
        Type:                              EXEC (Executable file)
        Machine:                           <unknown>: 0x1029
        Version:                           0x1
        Entry point address:               0x0
        Start of program headers:          64 (bytes into file)
        Start of section headers:          33504 (bytes into file)
        Flags:                             0x940000
        Size of this header:               64 (bytes)
        Size of program headers:           56 (bytes)
        Number of program headers:         3
        Size of section headers:           64 (bytes)
        Number of section headers:         16
        Section header string table index: 14
    
      Section Headers:
        [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
        [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
        [ 1] .text             PROGBITS        0000000000000000 0000e8 006c94 00  AX  0   0  4
        ......................................................................................
        [15] .strtab           STRTAB          0000000000000000 007ce0 0005fc 00      0   0  1
      Key to Flags:
        W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
        L (link order), O (extra OS processing required), G (group), T (TLS),
        C (compressed), x (unknown), o (OS specific), E (exclude),
        D (mbind), p (processor specific)
    
      There are no section groups in this file.
    
      Program Headers:
        Type           Offset   VirtAddr           PhysAddr           FileSiz  MemSiz   Flg Align
        LOAD           0x0000e8 0x0000000000000000 0x0000000000000000 0x006ca7 0x006ca7 R E 0x1000
        LOAD           0x0070e8 0x0000000000007000 0x0000000000007000 0x000210 0x000210 RW  0x1000
        GNU_STACK      0x000000 0x0000000000000000 0x0000000000000000 0x000000 0x000000 RW  0
    
      ......
      ```

- **获取核函数（Kernel）直调工程产物中的device文件列表**

    ```bash
    msobjdump --list-elf ${build_dir}/demo
    ```

    执行上述命令，终端会打印可提取的device文件名，屏显信息形如：

    ```text
    ELF file    0: demo.aicore.o
    ```

- **解压核函数（Kernel）直调工程产物中的device文件并落盘**

    ```bash
    msobjdump --extract-elf ${build_dir}/demo
    ```

    执行上述命令，默认在当前执行路径下落盘`demo.aicore.o`文件。若需要指定输出路径，可配合`--out-dir`使用。

## 使用样例（自定义算子工程）<a name="section12835815105114"></a>

以[自定义算子工程样例](../../../../../examples/01_simd_cpp_api/02_features/99_acl_based/00_acl_compilation/custom_op/README.md)中的AddCustom算子为例。若样例根目录为`${sample_dir}`，执行如下命令：

```bash
cd ${sample_dir}
mkdir -p build && cd build
cmake .. && make -j binary package
```

编译后，AddCustom算子的Device侧ELF文件位于`build/op_kernel/ascendc_kernels/binary/${soc_version}/add_custom/`目录。文件名中的哈希值由编译输入生成，以实际产物为准。解析字段含义参见[表5](#table-aclnn-meta-fields)。

```bash
msobjdump --dump-elf ${sample_dir}/build/op_kernel/ascendc_kernels/binary/ascend950/add_custom/AddCustom_*.o
```

执行上述命令，终端打印基础device信息，输出节选如下：

```text
.ascend.meta META INFO
VERSION: 1
DEBUG: debugBufSize=0, debugOptions=0
DYNAMIC_PARAM: dynamicParamMode=0
OPTIONAL_PARAM: optionalInputMode=1, optionalOutputMode=1
.ascend.meta. [0]: AddCustom_ab1b6750d7f510985325b603cb06dc8b_1
KERNEL_TYPE: AIV (3)
DETERMINISTIC_INFO: 1
BLOCK_NUM: 0xFFFFFFFF
FUNCTION_ENTRY: 1, flag=0x00
```

如需查看ELF头、Section和Symbol等详细信息，可在上述命令中增加`--verbose`参数。
