# PostLiteral<a name="ZH-CN_TOPIC_0000001956862301"></a>

<!-- md-trans-meta sourceCommit=aff19f76633e6edc0b718e456c0601a03d2f7983 translatedAt=2026-12-09T05:40:32.872Z pushedAt=2026-12-28T11:34:27.393Z nl=2 -->

| Parameter | Description |
| :-- | :-- |
| PostLiteral | Used to control whether to enable the Unified Buffer (UB) address auto-update feature (post update).<br>enum class PostLiteral { <br>    POST_MODE_NORMAL, <br>    POST_MODE_UPDATE <br>};<br>&bull;&nbsp;&nbsp;POST_MODE_NORMAL: Used in the POST_MODE_NORMAL scenario, where the UB operand address is not updated. Continuous unaligned load (LoadUnalign) does not support the POST_MODE_NORMAL mode;<br>&bull;&nbsp;&nbsp;POST_MODE_UPDATE: Used in the POST_MODE_UPDATE scenario, where the UB address serves as both input and output and is updated on each call. |

```cpp
enum class PostLiteral {
    POST_MODE_NORMAL,
    POST_MODE_UPDATE
};
```
