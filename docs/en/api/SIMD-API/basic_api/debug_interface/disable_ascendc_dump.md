# Disabling ASCENDC_DUMP

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T13:32:49.269Z pushedAt=2026-12-29T08:12:45.971Z nl=2 -->

## Description

When debugging APIs (such as the on-board print and anomaly detection APIs described in this chapter) are enabled, they affect operator performance to a certain extent. They are typically used during the debugging phase and are recommended to be disabled in production environments. The ASCENDC_DUMP macro definition is the switch that controls the printing of debugging APIs.

## Examples

- CMake compilation option control method
  - Kernel function direct call project
      Modify the ascendc_compile_definitions command in the CMakeLists.txt file to add the ASCENDC_DUMP=0 macro definition, thereby disabling the ASCENDC_DUMP switch. The following is an example:

      ```plain
      // Disable the print function of all operators.
      ascendc_compile_definitions({kernel_target_name} PRIVATE
          ASCENDC_DUMP=0
      )
      ```

  - Custom Operator Project
      Modify the add_ops_compile_options or npu_op_kernel_options command in the CMakeLists.txt file under the op_kernel directory of the operator project, and add the compilation option -DASCENDC_DUMP=0 on the first line to disable the ASCENDC_DUMP switch. The following is an example:

      ```plain
      // Use add_ops_compile_options to disable the print function of all operators.
      ascendc_compile_definitions(ALL OPTIONS -DASCENDC_DUMP=0)
      // Use npu_op_kernel_options to disable the print function of all operators.
      ascendc_compile_definitions(ascendc_kernels ALL OPTIONS -DASCENDC_DUMP=0)
      ```
