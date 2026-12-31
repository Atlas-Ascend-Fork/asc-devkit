# SetInferSymbol

<!-- md-trans-meta sourceCommit=f0e647a45ae881d1c4dae5824a00287aae61cfb7 translatedAt=2026-12-09T04:07:14.433Z pushedAt=2026-12-28T11:35:01.198Z nl=2 -->

## Description

In graph mode, this API can be called to register a symbol derivation function, which is used to derive the symbol Shape of the operator output, or to represent tensor element content with symbol expressions in Shape computation and value dependency scenarios.

## Prototype

```cpp
OpDef &SetInferSymbol(gert::OpImplRegisterV2::InferSymbolKernelFunc func)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| func | Input | Symbol derivation function. The `InferSymbolKernelFunc` type is defined as follows:<br>`using InferSymbolKernelFunc = UINT32 (*)(InferSymbolContext *);`<br>The callback function receives a `gert::InferSymbolContext*` context: it returns `ge::GRAPH_SUCCESS` on successful derivation; if the input does not provide symbol information or the current scenario cannot complete symbol derivation, it can return `ge::GRAPH_NOT_CHANGED`, in which case the framework skips the custom symbol derivation of this node and continues the regular compilation process without interrupting compilation; returning any other status code is treated as a derivation failure. |

## Return Value

OpDef operator definition. For details about OpDef, see [OpDef](OpDef.md).

## Constraints

It can be registered together with [SetInferShape](SetInferShape.md) to register the symbol derivation function and the shape derivation function respectively.
