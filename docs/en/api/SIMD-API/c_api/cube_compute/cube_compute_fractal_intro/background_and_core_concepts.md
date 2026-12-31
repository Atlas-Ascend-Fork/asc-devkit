# Background and Core Concepts

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:52:25.899Z pushedAt=2026-12-28T11:33:30.528Z nl=2 -->

The Cube Unit adopts blocking-based computation logic. For example, it can process a 16×16 cube fragment in parallel. In a traditional linear storage layout, such as row-major order or column-major order, data is stored contiguously by row or by column. When a 16×16 rectangular data block needs to be read, obtaining it directly from memory requires accessing multiple non-contiguous memory addresses to "gather" the data row by row. Such non-contiguous access significantly degrades memory efficiency.

To address this issue, the cube fractal storage format is introduced. This format rearranges data at the software layer so that each 16×16 computation block is stored contiguously in physical memory. The hardware only needs to issue a single contiguous read to load the entire data block into on-chip registers, avoiding the overhead of multi-address addressing and thereby greatly improving the data throughput rate of the Cube Unit.

To pursue extremely high data throughput rate and computation density, the Cube Unit of the Ascend AI Processor adopts a proprietary hardware architecture design. Unlike the contiguous linear storage commonly used by general-purpose CPUs, this unit requires that input and output data conform to a specific fractal storage format. When developing operators using the asc_mmad APIs of Ascend C, a thorough understanding of these data formats is essential for implementing correct data movement, blocking, and performance optimization.

For ease of understanding and memorization, this document adopts the intuitive "Big Y, Small x" naming convention:

- Big Y (Z/N): represents the arrangement order among fractal cubes (Z is row-major order, and N is column-major order).
- Small x (z/n): represents the arrangement order of elements within a fractal cube (z is row-major order, and n is column-major order).

For the specific layout of cubes A, B, and C at each storage level, see [Key Fractal Format Details](key_fractal_format_details.md). For auxiliary data such as Bias, Scale, and sparse indices, see [Auxiliary Cube Fractal Format Details](aux_cube_fractal_format_details.md).
