# UnknownShapeFormat (Deprecated)<a name="ZH-CN_TOPIC_0000002078497970"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T16:17:05.318Z pushedAt=2026-12-29T08:12:46.277Z nl=2 -->

## Description<a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section36583473819"></a>

> [!CAUTION] Caution 
>
>- This API is deprecated and will be removed in a later version. Do not use it. There is no need to set the format separately for dynamic or static shapes. Use the [Format](Format.md) API to set it uniformly.
>- If you use this API and enable the -Werror -Wall compilation options to treat all warnings as errors, a compilation error will be reported. In this case, you can add the -Wno-deprecated compilation option to eliminate it. However, there is a risk of compilation errors after the API is removed in a later version. Therefore, do not use this API. Use the [Format](Format.md) API to set it uniformly.
>    Add the compilation options to the op\_host/CMakeLists.txt, cust\_optiling, and cust\_opproto compilation targets in the custom operator project directory. The following is an example:
>
>    ```cmake
>    target_compile_options(cust_optiling PRIVATE
>            -Wno-deprecated
>    )
>    ```

Default value of Format when the shape is unknown.

## Prototype<a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section13230182415108"></a>

```cpp
OpParamDef &UnknownShapeFormat(std::vector<ge::Format> formats)
```

## Parameters<a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section75395119104"></a>

<a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_table111938719446"></a>
<table><thead align="left"><tr id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_row6223476444"><th class="cellrowborder" valign="top" width="17.22%" id="mcps1.1.4.1.1"><p id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p10223674448"><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p10223674448"></a><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p10223674448"></a>Parameter</p>
</th>
<th class="cellrowborder" valign="top" width="15.340000000000002%" id="mcps1.1.4.1.2"><p id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p645511218169"><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p645511218169"></a><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p645511218169"></a>Input/Output</p>
</th>
<th class="cellrowborder" valign="top" width="67.44%" id="mcps1.1.4.1.3"><p id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p1922337124411"><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p1922337124411"></a><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p1922337124411"></a>Description</p>
</th>
</tr>
</thead>
<tbody><tr id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_row152234713443"><td class="cellrowborder" valign="top" width="17.22%" headers="mcps1.1.4.1.1 "><p id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p318615392613"><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p318615392613"></a><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p318615392613"></a>formats</p>
</td>
<td class="cellrowborder" valign="top" width="15.340000000000002%" headers="mcps1.1.4.1.2 "><p id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p320343694214"><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p320343694214"></a><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001575944081_p320343694214"></a>Input</p>
</td>
<td class="cellrowborder" valign="top" width="67.44%" headers="mcps1.1.4.1.3 "><p id="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_p43231148103313"><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_p43231148103313"></a><a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_p43231148103313"></a>Data format of the operator parameters.</p>
</td>
</tr>
</tbody>
</table>

## Return Value<a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section25791320141317"></a>

Returns a reference to the current operator parameter definition object (OpParamDef &). For details about OpParamDef, see [OpParamDef](OpParamDef.md).

## Constraints<a name="zh-cn_topic_0000001549347680_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section19165124931511"></a>

None
