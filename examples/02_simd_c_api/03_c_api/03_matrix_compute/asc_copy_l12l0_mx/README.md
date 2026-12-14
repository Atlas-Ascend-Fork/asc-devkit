# asc_copy_l12l0_mx样例

## 概述

本样例展示MX量化矩阵乘法中，如何使用C API完成L1到L0的数据搬运。

样例以FP4 / FP8类型的A / B矩阵和fp8_e8m0_t类型的scaleA / scaleB矩阵为输入，覆盖A / B矩阵转置和不转置输入场景。主要演示：

1. 使用`asc_copy_l12l0a`/`asc_copy_l12l0b`及其`_transpose`接口将A / B数据搬到L0A / L0B。
2. 使用`asc_copy_l12l0a_mx`/`asc_copy_l12l0b_mx`将scale A / scale B搬到L0A_MX / L0B_MX。
3. 使用`asc_mmad_mx`执行矩阵乘法，并通过`asc_copy_l0c2gm`将结果搬出到GM。

## 本样例支持的产品及CANN软件版本

| 产品 | CANN软件版本 |
|------|-------------|
| Ascend 950PR&950DT系列产品 | > CANN 9.3.0 |

## 目录结构介绍

```
├── asc_copy_l12l0_mx
│   ├── scripts
│   │   ├── gen_data.py             // 输入数据和真值数据生成脚本
│   │   └── verify_result.py        // 验证输出数据和真值数据是否一致的验证脚本
│   ├── CMakeLists.txt              // 编译工程文件
│   ├── data_utils.h                // 数据读入写出函数
│   ├── figures                     // 图示
│   ├── asc_copy_l12l0_mx.asc       // Ascend C样例实现 & 调用样例
│   ├── README_en.md                // 英文样例说明文档
│   └── README.md                   // 中文样例说明文档
```

## 样例描述

### 1. 整体流程

MX矩阵乘整体流程如下所示：

```
GM (ND) --> L1 (Nz / Zz / Nn)
        --> L0A (Nz) / L0B (Zn) / L0A_MX (Zz) / L0B_MX (Nn)
        --> L0C (Nz) --> GM (ND)
```

1. **GM -> L1**。A / B数据使用`asc_copy_gm2l1_nd2nz`。scale A / scale B按B16视图使用`asc_copy_gm2l1_nd2nz`或 `asc_copy_gm2l1_dn2nz`转为Zz / Nn。使用`asc_fill_l1`补齐K方向尾部。
2. **L1 -> L0**。按输入排布选用A / B数据搬运接口，再用对应的MX接口搬运scale。MX接口按既定布局直接搬运系数，所需的数据排布在GM -> L1阶段准备。
3. **矩阵乘**。使用`asc_mmad_mx`执行MX矩阵乘法。
4. **L0C -> GM**。使用`asc_copy_l0c2gm`将有效结果转为行主序ND。

通过`asc_sync_notify`和`asc_sync_wait`建立`PIPE_MTE2 -> PIPE_MTE1 -> PIPE_M -> PIPE_FIX`的依赖。

<a name="表1"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">📌 表1：不同存储单元的数据排布格式</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">GM</span></td>
    <td align="center"><span style="font-weight: bold;">L1</span></td>
    <td align="center"><span style="font-weight: bold;">L0A</span></td>
    <td align="center"><span style="font-weight: bold;">L0A_MX</span></td>
    <td align="center"><span style="font-weight: bold;">L0B</span></td>
    <td align="center"><span style="font-weight: bold;">L0B_MX</span></td>
    <td align="center"><span style="font-weight: bold;">L0C</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A矩阵</span></td>
    <td align="center">ND</td>
    <td align="center">Nz</td>
    <td align="center">Nz</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">B矩阵</span></td>
    <td align="center">ND</td>
    <td align="center">Nz</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">Zn</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">scale A矩阵</span></td>
    <td align="center">ND</td>
    <td align="center">Zz</td>
    <td align="center">-</td>
    <td align="center">Zz</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">scale B矩阵</span></td>
    <td align="center">ND</td>
    <td align="center">Nn</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">Nn</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">C矩阵</span></td>
    <td align="center">ND</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">Nz</td>
  </tr>
</table>

本样例固定矩阵乘规格为`[m, n, k] = [40, 50, 70]`，输出C矩阵为`[40, 50]`，float类型，ND格式。编译选项`SCENARIO_NUM`选择不同场景，具体输入shape和L1 -> L0搬运方式见[表2](#表2)。

6 个场景覆盖不同的FP4 / FP8输入类型、A / B输入排布以及A的两种转置搬运方式。表中的转置标记同时适用于对应的scale。场景5 / 6用循环转置，使矩阵乘可以按M向16对齐的布局读取L0A。

<a name="表2"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">📌 表2：scenario_num不同取值、输入shape及L1 -> L0搬运方式</span></caption>
  <tr>
    <td><span style="font-weight: bold;">scenario_num</span></td>
    <td><span style="font-weight: bold;">A / B数据类型</span></td>
    <td><span style="font-weight: bold;">A矩阵类型</span></td>
    <td><span style="font-weight: bold;">B矩阵类型</span></td>
    <td><span style="font-weight: bold;">输入shape</span></td>
    <td><span style="font-weight: bold;">is_a_transpose</span></td>
    <td><span style="font-weight: bold;">is_b_transpose</span></td>
    <td><span style="font-weight: bold;">A矩阵搬运</span></td>
    <td><span style="font-weight: bold;">B矩阵搬运</span></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">1</span></td>
    <td>FP4</td>
    <td>fp4x2_e1m2_t</td>
    <td>fp4x2_e2m1_t</td>
    <td>A [40, 70]<br>B [50, 70]<br>scale A [40, 4]<br>scale B [50, 4]</td>
    <td align="center">false</td>
    <td align="center">true</td>
    <td><code>asc_copy_l12l0a</code></td>
    <td><code>asc_copy_l12l0b</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">2</span></td>
    <td>FP4</td>
    <td>fp4x2_e2m1_t</td>
    <td>fp4x2_e1m2_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code></td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">3</span></td>
    <td>FP8</td>
    <td>fp8_e4m3fn_t</td>
    <td>fp8_e5m2_t</td>
    <td>A [40, 70]<br>B [50, 70]<br>scale A [40, 4]<br>scale B [50, 4]</td>
    <td align="center">false</td>
    <td align="center">true</td>
    <td><code>asc_copy_l12l0a</code></td>
    <td><code>asc_copy_l12l0b</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">4</span></td>
    <td>FP8</td>
    <td>fp8_e5m2_t</td>
    <td>fp8_e4m3fn_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code></td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">5</span></td>
    <td>FP4</td>
    <td>fp4x2_e2m1_t</td>
    <td>fp4x2_e1m2_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code>（循环）</td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">6</span></td>
    <td>FP8</td>
    <td>fp8_e5m2_t</td>
    <td>fp8_e4m3fn_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code>（循环）</td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
</table>

### 2. 场景说明

各场景的输入shape见[表2](#表2)。本节只说明不同场景在L1 -> L0搬运、补零和后续计算参数上的差异。

**场景1：输入FP4数据类型，is_a_transpose=false，is_b_transpose=true**

- A矩阵不转置输入`[m, k]`，L1 -> L0A不需要转置。
- B矩阵转置输入`[n, k]`，L1 -> L0B不需要转置。
- scale A输入shape为`[m, scale_k]`，scale B输入shape为`[n, scale_k]`。

<div align="center">
  <img src="figures/whole_process/B4_A_scaleA_.png" width="1000"><br>
  图1：场景1 MX矩阵乘GM -> L1 -> L0A / L0A_MX流程图
</div>

<div align="center">
  <img src="figures/whole_process/B4_B_scaleB_NK.png" width="1000"><br>
  图2：场景1 MX矩阵乘GM -> L1 -> L0B / L0B_MX流程图
</div>

**场景2：输入FP4数据类型，is_a_transpose=true，is_b_transpose=false**

- A矩阵转置输入`[k, m]`，L1 -> L0A需要转置。
- B矩阵不转置输入`[k, n]`，L1 -> L0B需要转置。
- scale A输入shape为`[scale_pairs, m, 2]`，scale B输入shape为`[scale_pairs, n, 2]`。
- A 矩阵的单次转置按方型写入 L0A，`asc_mmad_mx`需设置`compute_m = a_l0_rows`，`asc_copy_l0c2gm`搬出时跳过无效分形参与计算的结果。

<div align="center">
  <img src="figures/whole_process/B4_A_scaleA_trans_KM.png" width="1000"><br>
  图3：场景2 MX矩阵乘GM -> L1 -> L0A / L0A_MX流程图
</div>

<div align="center">
  <img src="figures/whole_process/B4_B_scaleB_trans_KN.png" width="1000"><br>
  图4：场景2 MX矩阵乘GM -> L1 -> L0B / L0B_MX流程图
</div>

**场景3：输入FP8数据类型，is_a_transpose=false，is_b_transpose=true**

与场景1类似，但数据类型为FP8。

- A矩阵和B矩阵的L1 -> L0搬运均不需要转置。
- scale A输入shape为`[m, scale_k]`，scale B输入shape为`[n, scale_k]`。
- FP8数据类型下，A矩阵不转置输入`[m, k]`、B矩阵转置输入`[n, k]`时k在col方向，`asc_copy_gm2l1_nd2nz`仅将k方向向32B对齐，需要在L1上将k方向尾数据刷为0，防止脏数据参与计算。

<div align="center">
  <img src="figures/whole_process/B8_A_scaleA_.png" width="1000"><br>
  图5：场景3 MX矩阵乘GM -> L1 -> L0A / L0A_MX流程图
</div>

<div align="center">
  <img src="figures/whole_process/B8_B_scaleB_NK.png" width="1000"><br>
  图6：场景3 MX矩阵乘GM -> L1 -> L0B / L0B_MX流程图
</div>

**场景4：输入FP8数据类型，is_a_transpose=true，is_b_transpose=false**

与场景2类似，但数据类型为FP8。

- A矩阵转置输入`[k, m]`，B矩阵不转置输入`[k, n]`，L1 -> L0搬运均需要转置。
- scale A输入shape为`[scale_pairs, m, 2]`，scale B输入shape为`[scale_pairs, n, 2]`。
- A 矩阵的单次转置按方型写入 L0A，`asc_mmad_mx`需设置`compute_m = a_l0_rows`。
- A矩阵转置输入`[k, m]`、B矩阵不转置输入`[k, n]`时，均需要在L1上将k方向剩余脏数据刷为0。

<div align="center">
  <img src="figures/whole_process/B8_A_scaleA_trans_KM.png" width="1000"><br>
  图7：场景4 MX矩阵乘GM -> L1 -> L0A / L0A_MX流程图
</div>

<div align="center">
  <img src="figures/whole_process/B8_B_scaleB_trans_KN.png" width="1000"><br>
  图8：场景4 MX矩阵乘GM -> L1 -> L0B / L0B_MX流程图
</div>

**场景5：输入FP4数据类型，is_a_transpose=true，is_b_transpose=false**

- A矩阵转置输入`[k, m]`，L1 -> L0A需要转置，使用for循环方式调用`asc_copy_l12l0a_transpose`搬运。
- 下一轮从上一块在 L0A 上的 M 方向无效尾部开始写入。
- B矩阵不转置输入`[k, n]`，L1 -> L0B需要转置，调用 `asc_copy_l12l0b_transpose` 搬运。
- scale A输入shape为`[scale_pairs, m, 2]`，scale B输入shape为`[scale_pairs, n, 2]`。
- A矩阵和B矩阵均需要在L1上将k方向剩余脏数据刷为0。

<div align="center">
  <img src="figures/whole_process/B4_A_scaleA_for_trans_KM.png" width="1000"><br>
  图9：场景5 MX矩阵乘GM -> L1 -> L0A / L0A_MX流程图
</div>

<div align="center">
  <img src="figures/whole_process/B4_B_scaleB_trans_KN.png" width="1000"><br>
  图10：场景5 MX矩阵乘GM -> L1 -> L0B / L0B_MX流程图
</div>

**场景6：输入FP8数据类型，is_a_transpose=true，is_b_transpose=false**

与场景5类似，但数据类型为FP8。

- A矩阵转置输入`[k, m]`，L1 -> L0A需要转置，使用for循环方式调用`asc_copy_l12l0a_transpose`搬运，L0A 步长按 M 向 16 对齐。
- B矩阵不转置输入`[k, n]`，L1 -> L0B需要转置，调用 `asc_copy_l12l0b_transpose` 搬运。
- scale A输入shape为`[scale_pairs, m, 2]`，scale B输入shape为`[scale_pairs, n, 2]`。
- A矩阵和B矩阵均需要在L1上将k方向剩余脏数据刷为0。

<div align="center">
  <img src="figures/whole_process/B8_A_scaleA_for_trans_KM.png" width="1000"><br>
  图11：场景6 MX矩阵乘GM -> L1 -> L0A / L0A_MX流程图
</div>

<div align="center">
  <img src="figures/whole_process/B8_B_scaleB_trans_KN.png" width="1000"><br>
  图12：场景6 MX矩阵乘GM -> L1 -> L0B / L0B_MX流程图
</div>

### 3. 参数说明

- `fractal_rows`和`fractal_cols`表示A / B数据小分形的行数和列数FP4为16 × 64，FP8为16 × 32，两者均占512B。
- `square_fractals = fractal_cols / fractal_rows`表示转置时组成一个方型所需的小分形数，FP4取4，FP8取2。
- `packed_m`、`packed_n`和 `packed_k`表示相应维度按B8视图搬运时的字节数。FP4每两个元素合为一个字节，FP8每个元素占一个字节。
- `k_aligned = align_up(matrix_k, 64) = 128`用作矩阵乘的K参数。`scale_pairs = k_aligned / 64 = 2`表示K方向的系数对数。每个系数覆盖32个K元素，所以`scale_k = scale_pairs * 2 = 4`。
- `m_aligned`和`n_aligned`将M、N向16对齐。`a_wide`和`b_wide`将 M、N向`fractal_cols`对齐。`a_l0_rows`和`b_l0_cols`分别表示L0A / L0B布局使用的M / N对齐值。

<a name="表3"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">📌 表3：不同数据类型分形相关信息</span></caption>
  <tr>
    <td></td>
    <td align="center">本样例用途</td>
    <td align="center"><code>fractal_rows × fractal_cols</code></td>
    <td align="center">分形元素数</td>
    <td align="center"><code>square_fractals</code></td>
    <td align="center"><code>packed_k</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">FP4</span></td>
    <td align="center">A / B矩阵FP4输入</td>
    <td align="center">[16, 64]</td>
    <td align="center">1024</td>
    <td align="center">4</td>
    <td align="center"><code>ceil_div(k, 2)</code></td>
  </tr>
    <tr>
    <td align="center"><span style="font-weight: bold;">FP8</span></td>
    <td align="center">A / B矩阵FP8输入</td>
    <td align="center">[16, 32]</td>
    <td align="center">512</td>
    <td align="center">2</td>
    <td align="center"><code>k</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">B16</span></td>
    <td align="center">scale矩阵按B16视图搬运</td>
    <td align="center">[16, 16]</td>
    <td align="center">256</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
</table>

### 4. 对齐要求

A / B数据和scale在L1与L0上的各轴对齐要求见表4至表6。数据矩阵的K统一对齐到64，M / N按输入排布及转置方式对齐。场景5 / 6的L0A步长按M对齐到16计算，实际缓冲区为最后一次转置可能写入的方型尾部预留空间。

<a name="表4"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">📌 表4：A、B矩阵在L1上m轴 / n轴的对齐要求（L1排布格式为Nz）</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">FP4（<code>square_fractals = 4</code>）</span></td>
    <td align="center"><span style="font-weight: bold;">FP8（<code>square_fractals = 2</code>）</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A矩阵不转置输入[m, k]</span></td>
    <td colspan="2" align="center"><code>m_alignment = fractal_rows</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A矩阵转置输入[k, m]</span></td>
    <td align="center" ><code>m_alignment = fractal_cols = 64</code></td>
    <td align="center" ><code>m_alignment = fractal_cols = 32</code></td>
  </tr>
    <tr>
    <td align="center"><span style="font-weight: bold;">B矩阵不转置输入[k, n]</span></td>
    <td align="center" ><code>n_alignment = fractal_cols = 64</code></td>
    <td align="center" ><code>n_alignment = fractal_cols = 32</code></td>
  </tr>
 <tr>
    <td align="center"><span style="font-weight: bold;">B矩阵转置输入[n, k]</span></td>
    <td colspan="2" align="center"><code>n_alignment = fractal_rows</code></td>
  </tr>
</table>

<a name="表5"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">📌 表5：A、B矩阵在L0上m轴 / n轴的对齐要求</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">FP4（<code>square_fractals = 4</code>）</span></td>
    <td align="center"><span style="font-weight: bold;">FP8（<code>square_fractals = 2</code>）</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A矩阵不转置输入[m, k]，L1 -> L0A不需要转置<br>（场景1 / 3）</span></td>
    <td colspan="2" align="center"><code>m_alignment = fractal_rows</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A矩阵转置输入[k, m]，L1 -> L0A需要转置<br>（场景2 / 4，单次调用）</span></td>
    <td align="center"><code>m_alignment = fractal_rows * square_fractals = 64</code></td>
    <td align="center"><code>m_alignment = fractal_rows * square_fractals = 32</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A矩阵转置输入[k, m]，L1 -> L0A需要转置<br>（场景5 / 6，for循环调用）</span></td>
    <td colspan="2" align="center"><code>m_alignment = fractal_rows</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">B矩阵不转置输入[k, n]，L1 -> L0B需要转置<br>（场景2 / 4 / 5 / 6）</span></td>
    <td align="center"><code>n_alignment = fractal_rows * square_fractals = 64</code></td>
    <td align="center"><code>n_alignment = fractal_rows * square_fractals = 32</code></td>
  </tr>
 <tr>
    <td align="center"><span style="font-weight: bold;">B矩阵转置输入[n, k]，L1 -> L0B不需要转置<br>（场景1 / 3）</span></td>
    <td colspan="2" align="center"><code>n_alignment = fractal_rows</code></td>
  </tr>
</table>

<a name="表6"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">📌 表6：scale A / scale B矩阵在L1 / L0上各个轴的对齐要求</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">scale A矩阵（L1排布格式为Zz）</span></td>
    <td align="center"><span style="font-weight: bold;">scale B矩阵（L1排布格式为Nn）</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">m轴 / n轴对齐</span></td>
    <td align="center"><code>m_aligned = align_up(m, fractal_rows)</code></td>
    <td align="center"><code>n_aligned = align_up(n, fractal_rows)</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">k轴对齐</span></td>
    <td align="center"><code>scale_k = ceil_div(k, 64) * 2</code></td>
    <td align="center"><code>scale_k = ceil_div(k, 64) * 2</code></td>
  </tr>
</table>


### 5. GM到L1 (`asc_copy_gm2l1_nd2nz` / `asc_copy_gm2l1_dn2nz` / `asc_fill_l1`)

`asc_set_gm2l1_nz_para(1, 1, dst_c0_stride, 0)`设置单矩阵搬运，Nz中相邻行相距一个32B块，`dst_c0_stride`表示相邻C0列块之间的32B块数。`asc_copy_gm2l1_nd2nz`和`asc_copy_gm2l1_dn2nz`的`src_d_value`按字节配置，行列长度按指针类型的元素数配置。

数据使用B8视图，scale使用B16视图。`asc_sync_pipe(PIPE_MTE2)`确保GM -> L1搬运完成后再执行补零。

`asc_fill_l1`的`blk_num`和`dst_gap`以32B为单位。K在外轴时，从首个C0列块的`matrix_k * 32`字节处开始，令`blk_num = k_aligned - matrix_k`、`dst_gap = matrix_k`。K在连续轴且为FP8时，令`blk_num = 1`、`dst_gap = 0`，按对齐后的行数重复填充。

#### 5.1. A矩阵GM -> L1

##### 5.1.1. A矩阵GM上输入为[m, k]

<div align="center">
  <img src="figures/GM2L1/FP4_A_GM2L1_MK.png" width="900"><br>
  图13：FP4数据类型下，A矩阵[m, k]输入，GM -> L1，ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_A_GM2L1_MK.png" width="900"><br>
  图14：FP8数据类型下，A矩阵[m, k]输入，GM -> L1，ND -> Nz
</div>

K是连续轴。`asc_copy_gm2l1_nd2nz`按`packed_k`字节读取一行，Nz的 C0步长为`m_aligned`。场景3的FP8输入需要额外补齐最后一个32B列块。场景1的FP4数据按32B对齐后已满足K的64元素对齐要求。

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)a_l1, a, matrix_m, packed_k, m_aligned);
asc_sync_pipe(PIPE_MTE2);
if constexpr (!is_fp4) {
    pad_inner_k((__cbuf__ uint8_t*)a_l1, m_aligned);
}
```

##### 5.1.2. A矩阵GM上输入为[k, m]

<div align="center">
  <img src="figures/GM2L1/FP4_A_GM2L1_TRANS_KM.png" width="700"><br>
  图15：FP4数据类型下，A矩阵[k, m]输入，GM -> L1，ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_A_GM2L1_TRANS_KM.png" width="700"><br>
  图16：FP8数据类型下，A矩阵[k, m]输入，GM -> L1，ND -> Nz
</div>

K是外轴。每行读取`packed_m`字节，C0步长为`k_aligned`。每个C0列块的第70至127行通过`asc_fill_l1`写零，块内以32B为单位，重复次数取 `ceil_div(packed_m, 32)`。

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)a_l1, a, matrix_k, packed_m, k_aligned);
asc_sync_pipe(PIPE_MTE2);
pad_outer_k((__cbuf__ uint8_t*)a_l1, packed_m);
```

#### 5.2. B矩阵GM -> L1

##### 5.2.1. B矩阵GM上输入为[k, n]

<div align="center">
  <img src="figures/GM2L1/FP4_B_GM2L1_TRANS_KN.png" width="700"><br>
  图17：FP4数据类型下，B矩阵[k, n]输入，GM -> L1，ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_B_GM2L1_TRANS_KN.png" width="700"><br>
  图18：FP8数据类型下，B矩阵[k, n]输入，GM -> L1，ND -> Nz
</div>

K是外轴。每行读取`packed_n`字节，C0步长为`k_aligned`。每个C0列块的第70至127行补零，重复次数取`ceil_div(packed_n, 32)`。

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)b_l1, b, matrix_k, packed_n, k_aligned);
asc_sync_pipe(PIPE_MTE2);
pad_outer_k((__cbuf__ uint8_t*)b_l1, packed_n);
```

##### 5.2.2. B矩阵GM上输入为[n, k]

<div align="center">
  <img src="figures/GM2L1/FP4_B_GM2L1_NK.png" width="800"><br>
  图19：FP4数据类型下，B矩阵[n, k]输入，GM -> L1，ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_B_GM2L1_NK.png" width="800"><br>
  图20：FP8数据类型下，B矩阵[n, k]输入，GM -> L1，ND -> Nz
</div>

K是连续轴。每行读取`packed_k`字节，C0步长为`n_aligned`。场景3的FP8输入与A一样补齐最后一个32B列块。

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)b_l1, b, matrix_n, packed_k, n_aligned);
asc_sync_pipe(PIPE_MTE2);
if constexpr (!is_fp4) {
    pad_inner_k((__cbuf__ uint8_t*)b_l1, n_aligned);
}
```

#### 5.3. scale A矩阵GM -> L1

每两个连续的K系数按一个B16元素搬运，目标C0步长为`scale_pairs`。布局转换在这一阶段完成。

##### 5.3.1. scale A矩阵GM上输入为[m, scale_k]（is_a_transpose=false）

<div align="center">
  <img src="figures/GM2L1/scaleA_GM2L1_MK.png" width="900"><br>
  图21：scale A矩阵[m, scale_k]输入，GM -> L1，ND -> Zz
</div>

GM中A的系数按`[m, scale_k]`排布。B16视图下用DN -> Nz指令将`[m, scale_pairs]`变为L1上的Zz排布。

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_dn2nz(
    (__cbuf__ half*)scale_a_l1, (__gm__ half*)scale_a, scale_pairs * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_m, 0, false);
```

##### 5.3.2. scale A矩阵GM上输入为[scale_pairs, m, 2]（is_a_transpose=true）

<div align="center">
  <img src="figures/GM2L1/scaleA_GM2L1_KM.png" width="1000"><br>
  图22：scale A矩阵[scale_pairs, m, 2]输入，GM -> L1，ND -> Zz
</div>

GM中A的系数已按`[scale_pairs, m, 2]`排布。B16视图下用ND -> Nz指令搬运`[scale_pairs, m]`。

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_nd2nz(
    (__cbuf__ half*)scale_a_l1, (__gm__ half*)scale_a, matrix_m * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_m, 0, false);
```

#### 5.4. scale B矩阵GM -> L1

每两个连续的K系数按一个B16元素搬运，目标C0步长为`scale_pairs`。布局转换在这一阶段完成。

##### 5.4.1. scale B矩阵GM上输入为[scale_pairs, n, 2]（is_b_transpose=false）

<div align="center">
  <img src="figures/GM2L1/scaleB_GM2L1_KN.png" width="1000"><br>
  图23：scale B矩阵[scale_pairs, n, 2]输入，GM -> L1，ND -> Nn
</div>

GM中B的系数已按`[scale_pairs, n, 2]`排布。B16视图下用ND -> Nz指令搬运`[scale_pairs, n]`到L1，形成Nn排布。

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_nd2nz(
    (__cbuf__ half*)scale_b_l1, (__gm__ half*)scale_b, matrix_n * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_n, 0, false);
```

##### 5.4.2. scale B矩阵GM上输入为[n, scale_k]（is_b_transpose=true）

<div align="center">
  <img src="figures/GM2L1/scaleB_GM2L1_NK.png" width="1000"><br>
  图24：scale B矩阵[n, scale_k]输入，GM -> L1，ND -> Nn
</div>

GM中B的系数按`[n, scale_k]`排布。B16视图下用DN -> Nz指令将`[n, scale_pairs]`变为L1上的Nn排布。

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_dn2nz(
    (__cbuf__ half*)scale_b_l1, (__gm__ half*)scale_b, scale_pairs * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_n, 0, false);
```

### 6. L1到L0 (`asc_copy_l12l0a_mx` / `asc_copy_l12l0b_mx`)

数据接口将A / B搬到L0A / L0B，MX接口将系数搬到对应的MX Buffer。两类接口均使用`PIPE_MTE1`。

#### 6.1. A / B 数据搬运参数说明

`asc_copy_l12l0a`、`asc_copy_l12l0b`和对应的`_transpose`接口使用下列参数。

| 参数 | 含义 |
| --- | --- |
| `dst` / `src` | L0 目标地址和 L1 源地址 |
| `m_start_position` / `m_step` | 源矩阵行方向起点和长度，单位为 16 个元素 |
| `k_start_position` / `k_step` | 源矩阵列方向起点和长度，单位为 32B |
| `src_stride` / `dst_stride` | 源 / 目的相邻分形的步长，单位为 512B |

转置接口将连续小分形拼成方型后转置，并调整分形排布。

#### 6.2. Scale 搬运参数说明

`asc_copy_l12l0a_mx`和`asc_copy_l12l0b_mx`使用下列参数。每个系数分形占32B，对应16行A或16列B上的两组K系数。

| 参数 | 含义 |
| --- | --- |
| `dst` | 对应 L0A / L0B 数据缓冲区的字节地址除以 16，因为数据分形占 512B、系数分形占 32B |
| `src` | L1 中的 `fp8_e8m0_t` 系数缓冲区地址 |
| `x_start_pos` / `x_step` | M（A）或 N（B）方向的起点和长度，单位为 16 个位置 |
| `y_start_pos` / `y_step` | K 方向的起点和长度，单位为一对 K 系数所对应的 32B 分形 |
| `src_stride` / `dst_stride` | M / N 方向相邻分形起始地址的间隔，单位为 32B，本例取 `scale_pairs` |

A / B数据及对应系数通过目标地址映射配对。

#### 6.3. A矩阵 L1 -> L0A，scale A矩阵 L1 -> L0A_MX

##### 6.3.1. A矩阵 L1 -> L0A 不转置（场景1 / 3）

<div align="center">
  <img src="figures/L12L0/FP4_A_L12L0_MK.png" width="1000"><br>
  图25：FP4数据类型下，A矩阵[m, k]输入，L1 -> L0A不转置
</div>

<div align="center">
  <img src="figures/L12L0/FP8_A_L12L0_MK.png" width="1000"><br>
  图26：FP8数据类型下，A矩阵[m, k]输入，L1 -> L0A不转置
</div>

<div align="center">
  <img src="figures/L12L0/scaleA_l12l0_KM.png" width="500"><br>
  图27：scale A矩阵 L1 -> L0A_MX
</div>

源矩阵形状为`[m, k]`。`m_step`、`src_stride`和`dst_stride`均按 M 对齐后的分形数设置。`k_step`按K方向32B块数设置。

```cpp
asc_copy_l12l0a(
    a_l0, a_l1, 0, 0, m_aligned / fractal_rows, k_aligned / fractal_cols,
    m_aligned / fractal_rows, a_l0_rows / fractal_rows);
asc_copy_l12l0a_mx((uint64_t)(uintptr_t)a_l0 / 16, scale_a_l1, 0, 0,
                   m_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

##### 6.3.2. A矩阵 L1 -> L0A 转置，单次调用（场景2 / 4）

<div align="center">
  <img src="figures/L12L0/FP4_A_L12L0_TRANS_KM.png" width="900"><br>
  图28：FP4数据类型下，A矩阵[k, m]输入，L1 -> L0A转置
</div>

<div align="center">
  <img src="figures/L12L0/FP8_A_L12L0_TRANS_KM.png" width="900"><br>
  图29：FP8数据类型下，A矩阵[k, m]输入，L1 -> L0A转置
</div>

源矩阵形状为`[k, m]`。`m_step`和`src_stride`取K方向分形数，`k_step`按L1的M方向32B块数配置，`dst_stride`取按方型对齐的M方向分形数。

```cpp
asc_copy_l12l0a_transpose(
    a_l0, a_l1, 0, 0, k_aligned / fractal_rows, a_wide / fractal_cols,
    k_aligned / fractal_rows, a_l0_rows / fractal_rows);
asc_copy_l12l0a_mx((uint64_t)(uintptr_t)a_l0 / 16, scale_a_l1, 0, 0,
                   m_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

##### 6.3.3. A矩阵 L1 -> L0A 转置，for循环调用（场景5 / 6）

<div align="center">
  <img src="figures/L12L0/FP4_A_L12L0_for_TRANS_KM.png" width="900"><br>
  图30：FP4数据类型下，A矩阵[k, m]输入，L1 -> L0A转置
</div>

<div align="center">
  <img src="figures/L12L0/FP8_A_L12L0_for_TRANS_KM.png" width="900"><br>
  图31：FP8数据类型下，A矩阵[k, m]输入，L1 -> L0A转置
</div>

<div align="center">
  <img src="figures/L12L0/scaleA_l12l0_KM.png" width="500"><br>
  图32：scale A矩阵L1 -> L0A_MX
</div>

每次沿源矩阵的K行方向读取`square_fractals`个分形。L0A中相邻两轮起始地址相差`m_aligned * 32`字节，下一轮从前一轮M方向的无效尾部开始写入。相邻迭代之间调用 `asc_sync_pipe(PIPE_MTE1)`，确保重叠写入按顺序完成。循环完成后从A的L0基址计算MX地址，仅调用一次`asc_copy_l12l0a_mx`。

```cpp
constexpr uint16_t tiles = k_aligned / fractal_cols;
constexpr uint16_t dst_tile_elements = m_aligned * fractal_cols / elements_per_byte;
for (uint16_t tile = 0; tile < tiles; ++tile) {
    asc_copy_l12l0a_transpose(
        a_l0 + tile * dst_tile_elements, a_l1, tile * square_fractals, 0, square_fractals,
        a_wide / fractal_cols, k_aligned / fractal_rows, a_l0_rows / fractal_rows);
    if (tile + 1 < tiles) {
        asc_sync_pipe(PIPE_MTE1);
    }
}
asc_copy_l12l0a_mx((uint64_t)(uintptr_t)a_l0 / 16, scale_a_l1, 0, 0,
                   m_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

#### 6.4. B矩阵 L1 -> L0B，scale B矩阵 L1 -> L0B_MX

B / scale B矩阵的搬运方式与A / scale A矩阵类似。差异在于：B矩阵在L0B上为Zn排布，scale B矩阵在L0B_MX上为Nn排布。

##### 6.4.1. B矩阵 L1 -> L0B 不转置（场景1 / 3）

<div align="center">
  <img src="figures/L12L0/FP4_B_L12L0_NK.png" width="900"><br>
  图33：FP4数据类型下，B矩阵[n, k]输入，L1 -> L0B不转置
</div>

<div align="center">
  <img src="figures/L12L0/FP8_B_L12L0_NK.png" width="900"><br>
  图34：FP8数据类型下，B矩阵[n, k]输入，L1 -> L0B不转置
</div>

<div align="center">
  <img src="figures/L12L0/scaleB_l12l0_KN.png" width="700"><br>
  图35：scale B矩阵 L1 -> L0B_MX
</div>

源矩阵形状为`[n, k]`。`m_step`和两个步长均按N对齐后的分形数设置。`k_step`按K方向32B块数设置。

```cpp
asc_copy_l12l0b(
    b_l0, b_l1, 0, 0, n_aligned / fractal_rows, k_aligned / fractal_cols,
    n_aligned / fractal_rows, b_l0_cols / fractal_rows);
asc_copy_l12l0b_mx((uint64_t)(uintptr_t)b_l0 / 16, scale_b_l1, 0, 0,
                   n_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

##### 6.4.2. B矩阵 L1 -> L0B 转置（场景2 / 4 / 5 / 6）

<div align="center">
  <img src="figures/L12L0/FP4_B_L12L0_TRANS_KN.png" width="1000"><br>
  图36：FP4数据类型下，B矩阵[k, n]输入，L1 -> L0B转置
</div>

<div align="center">
  <img src="figures/L12L0/FP8_B_L12L0_TRANS_KN.png" width="1000"><br>
  图37：FP8数据类型下，B矩阵[k, n]输入，L1 -> L0B转置
</div>

源矩阵形状为`[k, n]`。`m_step`和`src_stride`取K方向分形数，`k_step`按L1的N方向32B块数配置，`dst_stride`取按方型对齐的N方向分形数。

```cpp
asc_copy_l12l0b_transpose(
    b_l0, b_l1, 0, 0, k_aligned / fractal_rows, b_wide / fractal_cols,
    k_aligned / fractal_rows, b_l0_cols / fractal_rows);
asc_copy_l12l0b_mx((uint64_t)(uintptr_t)b_l0 / 16, scale_b_l1, 0, 0,
                   n_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

### 7. 矩阵乘 (`asc_mmad_mx`)

`asc_mmad_mx`按`C = (scale_a ⊗ A) × (scale_b ⊗ B)`计算结果。K方向每32个元素共享一个系数，计算参数按M、K、N顺序传入。`c_matrix_init_val = true`使累加从零开始。

场景2 / 4的单次转置会写入方型的完整尾部，因此计算使用`compute_m = a_l0_rows = 64`，搬出时只取40行。场景1 / 3 / 5 / 6使用原始`matrix_m = 40`。所有场景使用`k_aligned = 128`、`matrix_n = 50`。

```cpp
constexpr uint16_t compute_m = transpose_l1_to_l0 && !loop_a ? a_l0_rows : matrix_m;
asc_mmad_mx(
    c_l0, a_l0, b_l0, compute_m, k_aligned, matrix_n, asc_unit_flag_mode::DISABLE, false, false, true);
```

### 8. L0C到GM (`asc_copy_l0c2gm`)

`asc_set_l0c_copy_nz_para(1, 0, 0)`配置单矩阵搬出。`asc_copy_l0c2gm`启用`nz2nd_en`，按行主序搬出40 × 50个有效元素。目标行步长为`matrix_n`，源Nz步长为`a_l0_rows`，在场景2 / 4中为64，在其余场景中为48。步长均以元素为单位。

```cpp
asc_set_l0c_copy_nz_para(1, 0, 0);
asc_copy_l0c2gm(
    c, c_l0, matrix_n, matrix_m, matrix_n, a_l0_rows, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
    asc_unit_flag_mode::DISABLE, QuantMode_t::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
```

## 编译运行

在本样例根目录下执行如下步骤，编译并执行样例。
- 配置环境变量
  请根据当前环境上CANN开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)，配置环境变量。
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **说明：** `${install_path}` 为CANN包安装目录，未指定安装目录时默认安装至 `/usr/local/Ascend` 下。
- 安装Python依赖

  本样例的`gen_data.py`脚本需要使用`ml_dtypes`生成FP8输入数据，使用`en_dtypes`生成FP4输入数据。建议安装如下版本：

  ```bash
  python3 -m pip install ml_dtypes==0.5.4 en_dtypes==0.0.4
  ```

  如果未安装上述依赖，脚本无法正确生成FP4/FP8类型的输入数据和真值数据，可能导致精度校验失败。

- 样例执行

  在本样例目录下执行如下命令。
  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build      # 创建并进入build目录
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;    # 编译工程，默认npu模式
  python3 ../scripts/gen_data.py -scenarioNum=$SCENARIO_NUM   # 生成测试输入数据
  ./demo            # 执行编译生成的可执行程序，执行样例
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin   # 验证输出结果是否正确，确认算法逻辑正确
  ```

使用NPU仿真模式时，添加`-DCMAKE_ASC_RUN_MODE=sim`参数即可。

  示例如下：

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;
  ```

- 编译选项

  | 选项 | 可选值 | 说明 |
  | --- | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | 运行模式：NPU运行、NPU仿真 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510`（默认） | NPU架构：dav-3510 对应 Ascend 950PR&950DT系列产品 |
  | `SCENARIO_NUM` | `1`（默认）、`2`、`3`、`4`、`5`、`6` | 场景编号 |

- 执行结果

  执行结果如下，说明精度对比成功。

  ```bash
  test pass!
  ```
