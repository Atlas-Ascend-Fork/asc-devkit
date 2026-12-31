# ExtendCfgInfo<a name="ZH-CN_TOPIC_0000002114097093"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T16:12:40.173Z pushedAt=2026-12-29T08:12:46.265Z nl=2 -->

## Description<a name="zh-cn_topic_0000001600884192_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section36583473819"></a>

Used to extend operator-related parameter configuration, providing more flexible parameter configuration capabilities.

## Prototype<a name="zh-cn_topic_0000001600884192_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section13230182415108"></a>

```text
OpAICoreConfig &OpAICoreConfig::ExtendCfgInfo(const char *key, const char *value) 
```

## Parameters<a name="zh-cn_topic_0000001600884192_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section75395119104"></a>

**Table 1**  Parameters

| Parameter | Description |
|:-------|:-----|
| key | Configuration item, for example, "aclnnSupport.value". |
| value | Value corresponding to the configuration item key. For example, when key is "aclnnSupport.value", value can be "support_aclnn" or "aclnn_only". |

The parameters supported by ExtendCfgInfo are as follows:

**Table 2** Parameters supported by ExtendCfgInfo

| Parameter | Description |
|:-------|:---------|
| aclnnSupport.value | - support_aclnn: In this mode, in static Shape scenarios, the operator is executed through model sinking. In dynamic Shape scenarios, the operator is delivered on the Host side by calling the fallback function. If [EnableFallBack](../OpDef/EnableFallBack.md) is called, this mode is used by default.<br>- aclnn_only: In this mode, in both dynamic and static Shape scenarios, operators are all delivered in the form of fallback. This mode is not recommended for users and will be deprecated in later versions.<br>For details about delivering operators through fallback, see [Graph Development](https://gitcode.com/cann/ge/blob/9.3.0/docs/en/user_guides/graph_dev/README.md). |

Example of using support_aclnn:

```cpp
// The following is an example of a dynamic shape scenario.
OpAICoreConfig aicore_config;
aicore_config.DynamicShapeSupportFlag(true)   // Set DynamicShapeSupportFlag to true in dynamic shape scenarios.
             .ExtendCfgInfo("aclnnSupport.value", "support_aclnn");
this->AICore().AddConfig("ascendxxx", aicore_config);

// The following is an example of a static shape scenario.
OpAICoreConfig aicore_config;
aicore_config.DynamicCompileStaticFlag(true)  // Set DynamicCompileStaticFlag to true in static shape scenarios.
             .ExtendCfgInfo("aclnnSupport.value", "support_aclnn");
this->AICore().AddConfig("ascendxxx", aicore_config);
```

Example of using aclnn_only:

```cpp
// The following is an example of the dynamic shape scenario.
OpAICoreConfig aicore_config;
aicore_config.DynamicShapeSupportFlag(true) // In the dynamic shape scenario, set DynamicShapeSupportFlag to true.
    .ExtendCfgInfo("aclnnSupport.value", "aclnn_only");
this->AICore().AddConfig("ascendxxx", aicore_config);
// The following is an example of the static shape scenario.
OpAICoreConfig aicore_config;              // There is no need to configure DynamicCompileStaticFlag/DynamicShapeSupportFlag. Operators are delivered in fallback mode, which is the delivery mode of dynamic shape models.
aicore_config.ExtendCfgInfo("aclnnSupport.value", "aclnn_only");
this->AICore().AddConfig("ascendxxx", aicore_config);
```

## Return Value<a name="zh-cn_topic_0000001600884192_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section25791320141317"></a>

OpAICoreConfig class. For details, see [OpAICoreConfig](OpAICoreConfig.md).

## Constraints<a name="zh-cn_topic_0000001600884192_zh-cn_topic_0000001576875005_zh-cn_topic_0000001525424352_section19165124931511"></a>

None
