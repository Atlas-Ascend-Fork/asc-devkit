# SetInferSymbol

## 功能说明

使用图模式时，可调用该接口注册符号推导函数，用于推导算子输出的符号Shape，或在Shape计算、值依赖场景下用符号表达式表示张量元素内容。

## 函数原型

```cpp
OpDef &SetInferSymbol(gert::OpImplRegisterV2::InferSymbolKernelFunc func)
```

## 参数说明

| 参数 | 输入/输出 | 说明 |
| --- | --- | --- |
| func | 输入 | 符号推导函数。`InferSymbolKernelFunc`类型定义如下：<br>`using InferSymbolKernelFunc = UINT32 (*)(InferSymbolContext *);`<br>回调函数接收`gert::InferSymbolContext*`上下文：推导成功返回`ge::GRAPH_SUCCESS`；若输入未提供符号信息或当前场景无法完成符号推导，可返回`ge::GRAPH_NOT_CHANGED`，框架会跳过该节点的自定义符号推导并继续常规编译流程，不会中断编译；返回其他状态码视为推导失败。 |

## 返回值说明

OpDef算子定义，OpDef请参考[OpDef](OpDef.md)。

## 约束说明

可与[SetInferShape](SetInferShape.md)同时注册，分别用于注册符号推导函数和Shape推导函数。
