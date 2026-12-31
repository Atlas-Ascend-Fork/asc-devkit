# Kernel Compilation Error "error: out of jump/jumpc imm range"<a name="ZH-CN_TOPIC_0000002033872222"></a>

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:51:45.709Z pushedAt=2026-12-29T02:20:27.212Z nl=2 -->

## Symptoms<a name="section151611254194612"></a>

When developing operators using the engineering-based operator development method based on a custom operator project, the operator compilation fails with the following error:

```text
[ERROR] [ascendxxxx] PowerCustom_88a695f03edfbc0af76b9eaae9e4556c error: out of jump/jumpc imm range
```

## Root Cause<a name="section417961104715"></a>

This compilation error occurs because the operator kernel code is too large, causing the offset value of the jump instruction to exceed the limited range \(int16\_t the data range \) during compilation. You can add the compilation option "-mllvm -cce-aicore-jump-expand=true" to use indirect jumps to avoid this issue and allow the compiler to compile normally.

## Handling Procedure<a name="section166318242419"></a>

1. In the **CMakeLists** on the kernel side, use **add\_ops\_compile\_options** to add the compilation option "-mllvm -cce-aicore-jump-expand=true" for the operator that reports the error. The following is an example:

    ```cmake
    add_ops_compile_options(PowerCustom OPTIONS -mllvm -cce-aicore-jump-expand=true)
    ```

    For details about how to use **add\_ops\_compile\_options**, see [custom compile options](../../advanced_programming/aclnn_operator_development/compilation_and_deployment/basic_process.md#custom-compile-options).

2. Recompile the operator. The compilation succeeds without errors.
