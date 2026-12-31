# System Initialization

<!-- md-trans-meta sourceCommit=a5710bf3f79bd344e7d43939c591ad06eba17605 translatedAt=2026-12-28T15:34:19.601Z pushedAt=2026-12-29T08:12:46.186Z nl=2 -->

System initialization is used to initialize the control state that may be retained across tasks in the NPU to the default values defined by the C API when an operator starts execution. This prevents atomic operations, masks, or move loop configurations left over from preceding tasks from affecting the current task.

For versions earlier than CANN 9.3.0, it is recommended that `asc_init` be called at the kernel entry before data movement and computation. For CANN 9.3.0 and later, the compiler manages initialization at the kernel entry, so you do not need to call `asc_init` manually. `asc_init` should be called only at the kernel entry, not in the middle of kernel code. When the control state needs to be restored in the middle of kernel code, the corresponding disable or configuration API should be used. For example, [asc_disable_dma_atomic](../../atomic/datamove_atomic/asc_disable_dma_atomic.md) is used for atomic operations.

`asc_init` initializes the hardware control state and does not clear user data in GM, L1, L0, UB, or Reg. For Ascend 950PR&950DT products, the API initializes atomic operations, vector masks, CTRL state, and the loop configuration for transfers between GM and UB, among other states. For specific behavior, see the API documentation.

## API List

- **[asc_init](asc_init.md)**
