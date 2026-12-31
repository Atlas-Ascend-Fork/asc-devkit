# C++11 Language Features

<!-- md-trans-meta sourceCommit=8d169e297ff740050f1389b43cdf25bdeb5c6419 translatedAt=2026-12-07T05:47:11.477Z pushedAt=2026-12-28T11:32:46.911Z nl=2 -->

This document describes the support status of C++11 language features on the Ascend C device side.

The following table summarizes the support status of C++11 core language features on the device side:

| C++11 Feature | C++11 Proposal | Supported | Description |
| --- | --- | --- | --- |
| Rvalue references | [N2118](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n2118.html) | Yes | Supports rvalue reference parameters, move construction, and move assignment. |
| Rvalue references for `*this` | [N2439](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2439.htm)| Yes | Supports ref-qualified member function overloading with `func() &`, `func() &&`, and `func() const &`. |
| Initialization of class objects by rvalues | [N1610](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2004/n1610.html) | Yes | When a factory function returns an rvalue, either move construction or return value optimization takes effect. |
| Non-static data member initializers | [N2756](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2756.htm) | Yes | In-class default member initializers are available. Members that are not explicitly initialized take their default values when an object is constructed. |
| Variadic templates | [N2242](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2242.pdf) | Yes | Supports parameter packs, `sizeof...`, pack expansion into array initialization, function arguments, and base class lists, and recursive inheritance expansion. |
| Extending variadic template template parameters | [N2555](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2555.pdf) | Yes | Template template parameters can accept variadic template arguments. |
| Initializer lists | [N2672](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2672.htm) | Partially | Brace initialization of aggregates, arrays, and class objects is available on the Device side. The `begin` and `size` of `std::initializer_list` are Host functions, so construction and traversal based on it report `reference to __host__ function` during Device-side compilation. When variable-length initialization is required, use arrays or variadic templates as an alternative. |
| Static assertions | [N1720](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2004/n1720.html) | Yes | Supports `static_assert` at namespace scope and in-function, and can be used in templates. |
| `auto`-typed variables | [N1984](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1984.pdf) | Yes | Supports type deduction from initialization expressions and lambda expressions. Note that a device pointer declared on the Host side as `auto dev = nullptr;` does not take effect on the Device address when passed into a kernel function through `aclrtMalloc`. Device pointers should be declared with an explicit pointer type. |
| Multi-declarator `auto` | [N1737](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2004/n1737.pdf) | Yes | When multiple `auto` variables are declared in one statement, the deduced types of all declarators must be consistent; otherwise, a compilation error is reported. |
| Removal of `auto` as a storage-class specifier | [N2546](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2546.htm) | Yes | `auto` is no longer a storage-class specifier and retains only type deduction semantics. |
| New function declarator syntax | [N2541](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2541.htm) | Yes | Supports trailing return types `auto f(...) -> T`, used with `decltype` to deduce the return type. |
| Lambda Expressions | [N2927](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2009/n2927.pdf) | Yes | In SIMD and SIMT mixed programming scenarios, function attributes must be explicitly marked. For details, see [Lambda expressions](./lambda_expressions.md). |
| Declared type of an expression (`decltype`) | [N2343](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2343.pdf) | Yes | Value category semantics are consistent with the standard: named entities deduce the declared type, and expressions deduce references according to lvalue or rvalue. |
| Incomplete return types | [N3276](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2011/n3276.pdf) | Yes | Allows a function declaration to return an incomplete type; the type must be complete at the point of definition. |
| Right angle brackets | [N1757](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2005/n1757.html) | Yes | The nested template closing delimiter `>>` does not require a space separator. |
| Default template arguments for function templates | [DR226](https://www.open-std.org/jtc1/sc22/wg21/docs/cwg_defects.html#226) | Yes | Function template parameters can have default template arguments. |
| Expression SFINAE | [DR339](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2634.html) | Yes | When substitution failure occurs in expressions and type deduction, it is handled as SFINAE rather than a hard error. |
| Alias templates | [N2258](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2258.pdf) | Yes | Supports `template <typename T> using Alias = ...` and metafunction cascading.|
| Extern templates | [N1987](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1987.htm) | Yes | Supports `extern template` explicit instantiation declarations to suppress implicit instantiation. |
| Null pointer constant (`nullptr`) | [N2431](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2431.pdf) | Yes | Supports `nullptr` initialization, comparison, and function overloading resolution. |
| Strongly typed enums | [N2347](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2347.pdf) | Yes | Supports `enum class` and underlying type specification. |
| Forward declarations for enums | [N2764](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2764.pdf), [DR1206](https://cplusplus.github.io/CWG/issues/1206.html) | Yes | `enum class E : underlying type;` can be declared first and defined later; the underlying type must be explicitly specified. |
| Standardized attribute syntax | [N2761](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2761.pdf) | Yes | Supports the `[[...]]` standard attribute syntax, such as `[[noreturn]]`. |
| Generalized constant expressions | [N2235](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2235.pdf) | Yes | `constexpr` variables can be used as array sizes and template arguments, and `constexpr` functions can be evaluated at compile time. |
| Alignment support | [N2341](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2341.pdf) | Yes | Supports `alignas` and `alignof`, applicable to classes, global variables, and local variables. |
| Conditionally-supported behavior | [N1627](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2004/n1627.pdf) | Yes | The `__int128` extended integer type is available on the Device side. |
| Undefined behavior converted to diagnosable errors | [N1727](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2004/n1727.pdf) | Yes | Undefined behavior that the standard requires to be diagnosable is handled as a compilation error or warning. |
| Delegating constructors | [N1986](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1986.pdf) | Yes | Supports constructor delegation chains. |
| Inheriting constructors | [N2540](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2540.htm) | Yes | A derived class can inherit base class constructors through `using Base::Base;`. |
| Explicit conversion operators | [N2437](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2437.pdf) | Yes | Supports `explicit operator T`. |
| New character types | [N2249](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2249.html) | Yes | Supports `char16_t` and `char32_t` as arithmetic types participating in operations. |
| Unicode string literals | [N2442](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2442.htm) | Yes | String literals with the `u8`, `u`, and `U` prefixes can be compiled. |
| Raw string literals | [N2442](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2442.htm) | Yes | Escape sequences inside `R"(...)"` do not take effect and are handled as literal characters. |
| Universal character names in literals | [N2170](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2170.html) | Yes | Supports the UTF-8 landing form of UCNs. |
| User-defined literals | [N2765](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2765.pdf) | Yes | Supports `operator""` suffix literal operators, which can be defined and called on the Device side. |
| Standard-layout types | [N2342](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2342.htm) | Yes | The `std::is_standard_layout` determination is consistent with the standard, and `<type_traits>` can be used on the Device side. |
| Defaulted functions | [N2346](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2346.htm) | Yes | Construction, copy, move, assignment, and destructor all support `= default`. |
| Deleted functions | [N2346](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2346.htm) | Yes | Supports `= delete`, enabling the construction of move-only types. |
| Extended friend declarations | [N1791](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2005/n1791.pdf) | Yes | Supports the extended form of template friends without writing `<>`. |
| Extending `sizeof` | [N2253](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2253.html), [DR850](https://www.open-std.org/jtc1/sc22/wg21/docs/cwg_defects.html#850) | Yes | Supports `sizeof` on class members without instantiation, and the `sizeof...` parameter pack. |
| Inline namespaces | [N2535](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2535.htm) | Yes | Members of an inline namespace are directly visible externally and can be used for version management. |
| Unrestricted unions | [N2544](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2544.pdf) | Yes | Union members can contain non-trivial members and non-static data member initializers. |
| Local and unnamed types as template arguments | [N2657](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2657.htm) | Yes | Types defined within a block scope can be used as template arguments. |
| Range-based `for` loops | [N2930](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2009/n2930.html) | Yes | Arrays and types that define `begin` and `end` can be traversed with range-based `for`; array traversal is available on the Device side. |
| Explicit virtual function overrides | [N2928](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2009/n2928.htm), [N3206](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2010/n3206.htm), [N3272](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2011/n3272.htm) | No | The Device side does not support virtual functions. |
| Minimal GC and leak detection support | [N2670](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2670.htm) | No | Not applicable. |
| Allowing move constructors to throw (`noexcept`) | [N3050](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2010/n3050.html) | Yes | Supports the `noexcept` specifier and the `noexcept` operator; `static_assert(noexcept(f))` is available. |
| Defining move special member functions | [N3053](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2010/n3053.html) | Yes | Supports the definition and use of move construction and move assignment. |

The following table summarizes the support status of C++11 concurrency-related features on the device side:

| C++11 Feature | C++11 Proposal | Supported | Description |
| --- | --- | --- | --- |
| Sequence points | [N2239](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2239.html) | No | Since C++11, the "sequenced before" relation replaces sequence points to describe the evaluation order within a single thread (a language definition, not a library facility). The Device-side compiler implements instruction stream ordering according to the same rules and does not provide library facilities related to sequence points. |
| Atomic Operations | [N2427](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2427.html) | No | `std::atomic` is unavailable; atomic capabilities are provided through SIMT atomic APIs, such as `asc_atomic_add` and `asc_atomic_cas`. |
| Strong compare and exchange | [N2748](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2748.html) | No | CAS capability is provided through `asc_atomic_cas`, not the `std::atomic` interface. |
| Bidirectional fences | [N2752](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2752.htm) | No | Memory fences are provided through SIMT synchronization APIs, such as `asc_threadfence`. |
| Memory Model | [N2429](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2429.htm) | No | The Device side does not implement the C++ standard memory model. |
| Data dependency ordering: atomics and memory model | [N2664](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2664.htm) | No | The Device side does not implement the C++ standard memory model. |
| Exception propagation | [N2179](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2179.html) | No | The Device side does not support exceptions. |
| Atomics in signal handlers | [N2547](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2547.htm) | No | The Device side has no signal handling model. |
| Thread-local storage | [N2659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2659.htm) | No | The `thread_local` keyword is unavailable. |
| Concurrent dynamic initialization and destruction | [N2660](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2008/n2660.htm) | No | The Device side does not support the concurrency semantics of dynamic initialization and destruction. |

The following table summarizes the support status of C99 features incorporated into C++11 on the Device side:

| C99 Feature | C++11 Proposal | Supported | Description |
| --- | --- | --- | --- |
| `__func__` predefined identifier | [N2340](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2340.htm) | Yes | The in-function implicit static string array is available. |
| C99 preprocessor | [N1653](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2004/n1653.htm) | Yes | Supports variadic macros `__VA_ARGS__`, token pasting `##`, and stringification `#`. The GNU extension `##__VA_ARGS__` empty-argument swallowing is unavailable when the variadic arguments are empty and must be replaced with alternatives such as function overloading. |
| long long | [N1811](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2005/n1811.pdf) | Yes | 64-bit, supports LL and ULL suffixes and wide-bit arithmetic. |
| extended integer type | [N1988](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1988.pdf) | Yes | `<stdint.h>` and `<cinttypes>` can be included. Fixed-width types such as `intmax_t`, `uintmax_t`, `INT64_C`, and `int32_t`/`uint32_t` are available on the Device side. |
