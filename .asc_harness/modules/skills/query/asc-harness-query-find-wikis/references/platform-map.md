# 平台映射

## `--platform` 的取值

`--platform` 接受受控平台 id 或常见别名，归一化后用于过滤卡片。比较时不区分大小写，写法里的空格、下划线和连字符不参与比较，所以 `dav_c310` 和 `dav-c310` 是同一个写法。

| 归一化平台 | 接受的写法 | 对应的硬件名称 |
| --- | --- | --- |
| `950` | `950`、`950PR`、`950DT`、`3510`、`arch35`、`arch3510`、`A5`、`dav-c310`、`dav-3510`，以及 `Ascend950`、`950PR`、`950DT` 开头的写法 | `dav-c310` |
| `a2` | `a2`、`910B`、`910B1` 到 `910B4`、`Ascend910B`，以及 `910B`、`Ascend910B` 开头的写法 | `dav-c220` |
| `a3` | `a3`、`910_93`、`910C`、`Ascend910_93`、`Ascend910C`，以及 `910_93`、`910C`、`Ascend910_93`、`Ascend910C` 开头的写法 | `dav-c220` |
| `310p` | `310P`、`310P1`、`310P3`、`Ascend310P`、`dav-m200`、`dav_m200`，以及 `310P`、`Ascend310P` 开头的写法 | `dav-m200` |
| `310b` | `310B`、`Ascend310B`、`dav-m300`，以及 `310B`、`Ascend310B` 开头的写法 | `dav-m300` |
| `910` | `910`、`Ascend910`、`dav-c100`，以及 `Ascend910` 开头、不属于上面两行的写法 | `dav-c100` |
| `agnostic` | `agnostic` | 与平台无关 |

A2 和 A3 的硬件名称同为 `dav-c220`，架构号同为 2201。所以 `2201`、`arch22`、`arch2201`、`dav-2201`、`dav-c220` 这类写法不能确定是哪一个，脚本会报参数错误并列出 `a2`、`a3` 两个候选，需要你按目标产品选一个。其他未知写法同样报错并列出可用值，不做猜测。

这张表与卡片树根目录 `wiki.json` 里的 `platform_aliases`、`platform_prefixes`、`ambiguous_platforms` 一致，Harness 仓库的测试会核对。硬件名称与产品的对应关系以 `modules/facts` 的硬件事实为准。

## 过滤规则

卡片的 `platforms` 表示知识适用的范围。`--platform 950` 保留 `platforms` 里有 `950` 或 `agnostic` 的卡片；`--platform agnostic` 只保留 `platforms` 里标了 `agnostic` 的卡片。

一张卡在 `platforms` 里列了多个平台，不代表它在每个平台上都实测过。实测平台和 CANN 版本写在卡片的 `适用条件` 里，采用之前要核对。

## `--exec-model` 与 `--scope`

| 取值 | 含义 |
| --- | --- |
| `exec_model: simd` | SIMD 基础 API 与 C API：数据在 UB 中组织，按向量指令执行 |
| `exec_model: simt` | SIMT VF：以 `__simt_vf__` 编写，线程与 warp 模型 |
| `exec_model: regbase` | RegBase/MicroAPI：数据在寄存器（RegTensor）中计算，以 `__simd_vf__` 编写 |
| `exec_model: cube` | Cube/Matmul：矩阵计算单元及其搬运通路 |
| `scope: host` | 主机侧代码：tiling、workspace、aclnn 接入、启动 |
| `scope: kernel` | 设备侧 kernel 内部 |
| `scope: cross-core` | AI Core 之间的同步、通信与协作 |
| `scope: toolchain` | 编译器、链接器、构建脚本与运行环境 |

`exec_model` 为空的卡片与执行模型无关，带 `--exec-model` 过滤时不会出现。
