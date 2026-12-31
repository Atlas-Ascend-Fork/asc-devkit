# Overview

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T05:50:10.263Z pushedAt=2026-12-28T11:34:27.411Z nl=2 -->

Comparison and selection supports the following APIs:

**Table 1**  Comparison and selection APIs

| API | Description |
| :--- | :--- |
| [Compare](Compare.md) | Compares two RegTensors element by element, and writes the comparison result to the corresponding bit of the destination operand MaskReg according to the comparison mode specified by the template parameter. If the comparison result is true, the corresponding bit of the output result is 1; otherwise, it is 0. |
| [Compares](Compares.md) | This API compares each element of the source operand with a scalar element by element, and determines whether the result is true according to the comparison mode specified by the template parameter. If true, the corresponding bit of the output MaskReg is set to 1; otherwise, it is set to 0.<br>The comparison modes include LT (less than), GT (greater than), GE (greater than or equal to), EQ (equal to), NE (not equal to), and LE (less than or equal to). |
| [Select](Select.md) | Given two source operands srcReg0 and srcReg1, selects elements based on the bit values of the mask to obtain the destination operand dstReg. When the mask bit is 1, the element at the corresponding position is selected from srcReg0; when the bit is 0, the element at the corresponding position is selected from srcReg1. |
| [Squeeze](Squeeze.md) | Copies the valid elements selected by the mask from the input srcReg to dstReg in sequence. The valid elements are arranged contiguously from low to high in dstReg. The remaining positions in dstReg are set to 0. |
| [SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md) | Compresses the valid elements selected by mask in srcReg into dstReg, and moves these elements out to the Unified Buffer (UB) consecutively. |
| [SqueezeAndStoreUnalignInit](SqueezeAndStoreUnalignInit.md) | Starts a group of consecutive unaligned move-out operations and clears the AR special registers. |
| [SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md) | Ends a group of consecutive unaligned move-out operations and writes the tail block temporarily stored in the unaligned registers to the Unified Buffer (UB). |
