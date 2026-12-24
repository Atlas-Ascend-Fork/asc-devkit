# NonContiguousBehavior

## 功能说明

配置算子的输入或输出参数在单算子API（aclnnxxx）场景下处理非连续tensor时的策略，该配置仅适用于单个输入或输出。

未显式配置处理策略时，输入默认拦截非连续tensor，输出默认跳过非连续tensor的处理。

**该接口仅在如下场景支持：**

- 通过单算子API执行的方式开发单算子调用应用。
- 间接调用单算子API（aclnnxxx）接口：PyTorch框架单算子直调的场景。

## 函数原型

```cpp
OpParamDef &NonContiguousBehavior(NonContiguousBehaviorType type)
```

## 参数说明

<a name="zh-cn_topic_non_contiguous_behavior_table"></a>

| 参数 | 输入/输出 | 说明 |
| --- | --- | --- |
| `type` | 输入 | 非连续tensor处理策略，类型为`ops::NonContiguousBehaviorType`枚举类，定义如下。 |

`ops::NonContiguousBehaviorType`的定义如下：

```cpp
namespace ops {
enum class NonContiguousBehaviorType : uint32_t {
    REJECT = 0,           // 拦截非连续tensor
    AUTO_CONTIGUOUS = 1,  // 自动将非连续tensor转换为连续tensor
    PASSTHROUGH = 2       // 保留非连续tensor，由算子直接处理
};
}
```

## 返回值说明

OpParamDef算子定义，详细定义请参考[OpParamDef](OpParamDef.md)。

## 约束说明

- 同一个`OpAICoreConfig`内，本接口不能与[AutoContiguous](AutoContiguous.md)或
  [IgnoreContiguous](IgnoreContiguous.md)混用，二者只能选择其中一组接口。
- 本接口按参数粒度配置，可覆盖上述两个旧接口的能力：`AUTO_CONTIGUOUS`对应[AutoContiguous](AutoContiguous.md)，
  `PASSTHROUGH`对应[IgnoreContiguous](IgnoreContiguous.md)。
- 输出暂不支持单独配置`NonContiguousBehaviorType::AUTO_CONTIGUOUS`；仅当与同名输入构成Ref关系、且输入也配置为`AUTO_CONTIGUOUS`时允许。
- 迁移时注意：[AutoContiguous](AutoContiguous.md)会让同算子内其他未配置[IgnoreContiguous](IgnoreContiguous.md)的输入
  也自动进行非连续转连续处理；本接口无此副作用，如需多个输入都转换，应逐个配置`AUTO_CONTIGUOUS`。
- 同一个参数多次调用本接口时，以最后一次配置为准。
- 输入与输出同名并构成Ref关系时，两侧配置的`NonContiguousBehaviorType`必须一致，否则将会报错。
- 配置`NonContiguousBehaviorType::PASSTHROUGH`前，应确认算子实现支持该参数为非连续tensor，否则可能会引起算子精度问题。

## 调用示例

配置算子的输入和输出：

```cpp
// 单算子Api执行时，将输入x的非连续tensor转化为连续tensor传入算子kernel
this->Input("x")
    .ParamType(REQUIRED)
    .DataType({ge::DT_FLOAT16})
    .Format({ge::FORMAT_ND})
    .NonContiguousBehavior(NonContiguousBehaviorType::AUTO_CONTIGUOUS);
// 单算子Api执行时，拦截输入y为非连续tensor的场景
this->Input("y")
    .ParamType(REQUIRED)
    .DataType({ge::DT_FLOAT16})
    .Format({ge::FORMAT_ND})
    .NonContiguousBehavior(NonContiguousBehaviorType::REJECT);
// 保留输出z的非连续tensor，由算子kernel直接写入；使用前需确认算子支持非连续输出
this->Output("z")
    .ParamType(REQUIRED)
    .DataType({ge::DT_FLOAT16})
    .Format({ge::FORMAT_ND})
    .NonContiguousBehavior(NonContiguousBehaviorType::PASSTHROUGH);
```

配置Ref类算子的输入和输出时，两侧应采用相同策略：

```cpp
// 算子输入输出同名时，必须显式配置PASSTHROUGH或REJECT或AUTO_CONTIGUOUS
this->Input("self")
    .ParamType(REQUIRED)
    .DataType({ge::DT_FLOAT16})
    .Format({ge::FORMAT_ND})
    .NonContiguousBehavior(NonContiguousBehaviorType::AUTO_CONTIGUOUS);
this->Output("self")
    .ParamType(REQUIRED)
    .DataType({ge::DT_FLOAT16})
    .Format({ge::FORMAT_ND})
    .NonContiguousBehavior(NonContiguousBehaviorType::AUTO_CONTIGUOUS);
```
