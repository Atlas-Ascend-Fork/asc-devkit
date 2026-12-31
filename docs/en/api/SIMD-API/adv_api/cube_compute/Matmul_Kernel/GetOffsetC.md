# GetOffsetC

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:05:53.089Z pushedAt=2026-12-28T11:34:27.022Z nl=2 -->

## Description

Reserved API for future functionality.

Obtains the position of the current tile in the entire C cube for this computation.

## Prototype

```cpp
__aicore__ inline MatrixOffset GetOffsetC()
```

## Parameters

None

## Return Value

The **MatrixOffset** structure is as follows:

```cpp
struct MatrixOffset {
    int32_t offset;
    int32_t row, col;
    int32_t height, width;
};
```

## Constraints

None
