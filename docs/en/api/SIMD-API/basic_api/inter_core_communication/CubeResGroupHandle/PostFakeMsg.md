# PostFakeMsg<a name="ZH-CN_TOPIC_0000001960384800"></a>

<!-- md-trans-meta sourceCommit=a986a96353685a65c2fa527df7d5cf4911ac2afc translatedAt=2026-12-09T04:54:07.155Z pushedAt=2026-12-28T11:34:27.318Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/inter_core_communication/CubeResGroupHandle/PostFakeMsg_res.md#id1 -->

## Description<a name="zh-cn_topic_0000001526206862_section212607105720"></a>

After obtaining the message space address through the AllocMessage API, the AIV sends a fake message and refreshes the message state msgState to FAKE.

When the content of the message of multiple AIVs is identical, the AIC only needs to read the first message at the front position once. By setting the custom parameter skipCnt in the message structure to n, the AIC is notified that the subsequent n messages do not need to be handled and can be skipped directly. The skipped AIVs need to use this API to send fake messages. This is called the message merging mechanism or message merging scenario.

As shown in the following figure, assume that the 0th message of Queue1, 2, and 3 is the same as the 0th message of Queue0. In the message merging scenario, from the perspective of the AIC, Queue0\(0\), Queue4\(0\) messages will be handled, and the corresponding computation on the AIC is completed based on the custom content of the message. Queue1\(0\), Queue2\(0\), Queue3\(0\) Because a fake message is sent, the AIC will not read the content of the message for computation and directly releases the message.

**Figure 1**  PostFakeMessage diagram<a name="fig6289195515216"></a>  
![](../../../../figures/postfakemessage_diagram.png "PostFakeMessage diagram")

## Prototype<a name="section765814724715"></a>

```cpp
__aicore__ inline uint16_t PostFakeMsg(__gm__ CubeMsgType* msg)
```

## Parameters<a name="zh-cn_topic_0000001526206862_section129451113125413"></a>

**Table 1**  API parameters

<a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_table111938719446"></a>
<table><thead align="left"><tr id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_row6223476444"><th class="cellrowborder" valign="top" width="9.09%" id="mcps1.2.4.1.1"><p id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p10223674448"><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p10223674448"></a><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p10223674448"></a>Parameter</p>
</th>
<th class="cellrowborder" valign="top" width="7.93%" id="mcps1.2.4.1.2"><p id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p645511218169"><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p645511218169"></a><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p645511218169"></a>Input/Output</p>
</th>
<th class="cellrowborder" valign="top" width="82.98%" id="mcps1.2.4.1.3"><p id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p1922337124411"><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p1922337124411"></a><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p1922337124411"></a>Description</p>
</th>
</tr>
</thead>
<tbody><tr id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_row152234713443"><td class="cellrowborder" valign="top" width="9.09%" headers="mcps1.2.4.1.1 "><p id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p2340183613156"><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p2340183613156"></a><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p2340183613156"></a>msg</p>
</td>
<td class="cellrowborder" valign="top" width="7.93%" headers="mcps1.2.4.1.2 "><p id="p19741912147"><a name="p19741912147"></a><a name="p19741912147"></a>Input</p>
</td>
<td class="cellrowborder" valign="top" width="82.98%" headers="mcps1.2.4.1.3 "><p id="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p2684123934216"><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p2684123934216"></a><a name="zh-cn_topic_0000001526206862_zh-cn_topic_0000001389783361_p2684123934216"></a>Message space address of a task in the CubeResGroupHandle.</p>
</td>
</tr>
</tbody>
</table>

## Return Value<a name="section640mcpsimp"></a>

The address offset between the current message space and the head space of the message queue.

## Constraints<a name="zh-cn_topic_0000001526206862_section65498832"></a>

None

## Examples<a name="zh-cn_topic_0000001526206862_section97001499599"></a>

```cpp
hanndle.AssignQueue(queIdx);  
auto msgPtr = handle.AllocMessage();        // Obtain the message space pointer msgPtr.
auto offset = handle.PostFakeMsg(msgPtr);           // Send a fake message at the location pointed to by msgPtr.
```
