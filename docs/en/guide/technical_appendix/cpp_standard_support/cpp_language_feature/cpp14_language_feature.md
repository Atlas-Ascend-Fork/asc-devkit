# C++14 Language Features

<!-- md-trans-meta sourceCommit=2e63b5b8fe424ac9aaafcf06a08f3bd549ad3d0b translatedAt=2026-12-07T05:42:05.522Z pushedAt=2026-12-28T11:32:46.907Z nl=2 -->

The support for C++14 language features on the Ascend C device side is described in the following table:

| C++14 Feature | C++14 Proposal | Supported | Description |
| --- | --- | --- | --- |
| Contextual conversion adjustments | [N3323](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2012/n3323.pdf) | Yes | Explicit bool conversion can be used directly in contexts such as if. |
| Binary literals | [N3472](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2012/n3472.pdf) | Yes | Both the 0b and 0B prefixes are supported. |
| Return type deduction for functions | [N3638](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3638.html) | Yes | Functions without a trailing return type can use auto to deduce the return type. |
| Generalized lambda capture, init capture | [N3648](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3648.html) | Yes | The `[sum = expr]` form is available. For the syntax in SIMD and SIMT hybrid programming scenarios, see [Lambda expressions](./lambda_expressions.md). |
| Generic lambda expressions | [N3649](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3649.html) | Yes | For the syntax in SIMD and SIMT hybrid programming scenarios, see [Lambda expressions](./lambda_expressions.md). |
| Variable templates | [N3651](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3651.pdf) | Yes | Supports variable templates such as `template <typename T> constexpr T var = ...;`. |
| constexpr function enhancements | [N3652](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3652.html) | Yes | Local variables, loops, and multiple return paths are allowed in constexpr functions. |
| Member initializers and aggregates | [N3653](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3653.html) | Yes | A class with default member initializers can be initialized with braces as an aggregate. |
| Memory allocation clarification | [N3664](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3664.html) | No | Dynamic memory allocation is not supported on the Device side. |
| Sized deallocation | [N3778](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3778.html) | No | Dynamic memory deallocation is not supported on the Device side. |
| `[[deprecated]]` attribute | [N3760](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3760.html) | Yes | After an entity is marked as deprecated, using it generates a compilation warning. |
| Single-quote digit separators | [N3781](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3781.pdf) | Yes | The `1'000'000` form is available. |
