# C++17 Language Features

<!-- md-trans-meta sourceCommit=28f313dd7fdc0467bdf63fc7e300a8d9c9c9b8f4 translatedAt=2026-12-28T13:13:58.199Z pushedAt=2026-12-29T02:20:27.243Z nl=2 -->

The support for C++17 language features on the Ascend C device side is described in the following table:

| C++17 Feature | C++17 Proposal | Supported | Description |
| --- | --- | --- | --- |
| Remove trigraphs | [N4086](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4086.html) | Yes | Trigraphs are no longer translated. |
| u8 character literal | [N4267](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4267.html) | Yes | The `u8'x'` form is available. |
| Fold expression | [N4295](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4295.html) | Yes | Supports unary and binary folds, such as `(args + ... + 0)`. |
| Attributes for namespaces and enumerators | [N4266](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4266.html) | Yes | `namespace [[maybe_unused]] ns {...}` and attributes on enumerators are available. |
| Nested namespace definition | [N4230](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4230.html) | Yes | The `namespace a::b::c {...}` form is available. |
| Constant evaluation of non-type template arguments | [N4268](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4268.html) | Yes | Non-type template arguments allow constant expression evaluation, such as using `N/2` as the argument for `template <int N>`. |
| Extended static_assert | [N3928](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n3928.pdf) | Yes | static_assert can omit the message string. |
| New auto deduction rules for braced-init-list | [N3922](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n3922.html) | Yes | `auto x{1};` deduces to int instead of initializer_list. |
| Allow typename in a template template parameter | [N4051](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4051.html) | Yes | The `template <template <typename> typename TT>` form is available. |
| `[[fallthrough]]` attribute | [P0188R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0188r1.pdf) | Yes | After `[[fallthrough]]` is marked at the end of a switch branch, fallthrough does not generate a warning. |
| `[[nodiscard]]` attribute | [P0189R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0189r1.pdf) | Yes | Ignoring the return value generates a warning. |
| `[[maybe_unused]]` attribute | [P0212R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0212r1.pdf) | Yes | After being marked, unused variables and parameters do not generate warnings. |
| Aggregate initialization extension | [P0017R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/p0017r1.html) | Yes | Aggregates with base classes can be directly initialized with braces. |
| constexpr lambda | [P0170R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0170r1.pdf) | Yes | `constexpr auto f = [...] constexpr {...}` can be called at compile time. |
| Unary folds over empty parameter packs | [P0036R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/p0036r0.pdf) | Yes | Unary folds over an empty pack are well-formed only for `&&`, `\|\|`, and `,`, which have identity elements (true, false, void()); unary folds over an empty pack with other operators are ill-formed. When an empty pack must be allowed, use a binary fold, such as `(args + ... + 0)`, which yields 0 for an empty pack. |
| Generalized range-based for loop | [P0184R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0184r0.html) | Yes | begin and end can return different types. |
| Lambda capture of `*this` by value | [P0018R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0018r3.html) | Yes | `[*this]` captures a copy of the current object. For the usage in SIMD and SIMT mixed programming scenarios, see [Lambda Expressions](./lambda_expressions.md). |
| Construction rules for enum class | [P0138R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0138r2.pdf) | Yes | An integer can directly list-initialize an enum class. |
| Hexadecimal floating-point literal | [P0245R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0245r1.html) | Yes | The `0x1.8p3` form is available. |
| Dynamic memory allocation for over-aligned data | [P0035R4](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0035r4.html) | No | Dynamic memory allocation is not supported on the Device side. |
| Guaranteed copy elision | [P0135R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0135r1.html) | Yes | When a prvalue initializes an object, no copy is guaranteed to occur. |
| Refined expression evaluation order | [P0145R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0145r3.pdf) | Yes | Evaluation order rules such as postfix expressions being evaluated before arguments and the left operand of an operator before the right operand take effect. The "sequence point" feature in the C++11 standard means that the Device side does not provide sequence-point-related library facilities, which does not conflict with this item. |
| constexpr if | [P0292R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0292r2.html) | Yes | if constexpr prunes the instantiated branch based on the condition. |
| Selection statements with initializers | [P0305R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0305r1.html) | Yes | Supports `if (init; cond)` and `switch (init; cond)`. |
| Template argument deduction for class templates | [P0091R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0091r3.html) | Yes | Constructor arguments can deduce class template arguments, such as `Box b(7);`. |
| auto-declared non-type template parameters | [P0127R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0127r2.html) | Yes | Supports the `template <auto V>` form. |
| Attribute namespace without repetition | [P0028R4](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0028r4.html) | Yes | After a using attribute declaration, the namespace qualifier can be omitted. |
| Ignoring unsupported non-standard attributes | [P0283R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0283r2.html) | Yes | Unknown attributes only generate warnings, not errors. |
| Structured bindings | [P0217R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0217r3.html) | Yes | Supports `auto [a, b] = expr;` to bind structure members. |
| Removal of deprecated register keyword usage | [P0001R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/p0001r1.html) | Yes | register is no longer a valid storage class specifier. |
| Removal of deprecated operator++(bool) usage | [P0002R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/p0002r1.html) | Yes | bool no longer supports increment and decrement. |
| Exception specifications as part of the type system | [P0012R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/p0012r1.html) | Yes | noexcept participates in the function type; exception throwing is not supported on the Device side. |
| `__has_include` | [P0061R1](https://wg21.link/p0061) | Yes | `#if __has_include(<header>)` evaluates based on whether the header exists and can be used for conditional inclusion. |
| Rewording of inheriting constructors | [P0136R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/p0136r1.html) | Yes | Inheriting constructors are implemented equivalently to base class construction. |
| Inline variables | [P0386R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0386r2.pdf) | Yes | Supports `inline constexpr` variable definitions. |
| Template template argument matching DR150 | [P0522R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0522r0.html) | Conditional support | Not available under the default compilation options; available after adding the -frelaxed-template-template-args compilation option. |
| Removal of dynamic exception specifications | [P0003R5](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0003r5.html) | Yes | The dynamic exception specification syntax is removed. |
| Pack expansion in using declarations | [P0195R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0195r2.html) | Yes | Supports pack expansion such as `using Bs::operator()...;`. |
| Byte type definition | [P0298R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0298r0.pdf) | Yes | `std::byte` is available, and `<cstddef>` can be included on the Device side. |
| In-class explicit instantiation DR727 | [CWG727](https://cplusplus.github.io/CWG/issues/727.html) | Yes | In-class explicit instantiation is implemented according to the defect report resolution. |
