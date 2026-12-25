# Limitations

Without standard reflection, magic_enum reads compiler signatures to discover enum names.

Reflect values only after the enum definition is visible. Every translation unit and the module build must use the same enum definitions and the same configuration. Otherwise the program violates the one definition rule, and names, counts and indices can depend on link order and optimization level. Put options in one header and pass `MAGIC_ENUM_CONFIG_FILE` to the whole build as a compile definition.

With both backends, customization can rename or hide declared values, but cannot add new ones. A custom name for an undeclared zero fails to compile. A custom name for another undeclared value is ignored, and `enum_name<V>()` for such a value fails to compile.

## C++26 Standard Reflection

Standard reflection is selected automatically when available, for example on GCC 16 with `-std=c++26 -freflection`. Otherwise magic_enum uses compiler-specific reflection.

* Standard reflection finds declared values without a scan range. Customization and flags filtering still apply. Counts, indices and names can differ from compiler-specific reflection.

* Define `MAGIC_ENUM_FORCE_COMPILER_SPECIFIC_REFLECTION` to keep compiler-specific reflection, or `MAGIC_ENUM_REQUIRE_STD_REFLECTION` to fail compilation when standard reflection is unavailable. Do not define both.

## Enum Flags

* Flags are selected automatically when ADL finds both `E | E` and `E & E` for rvalues returning exactly `E`. Operator macros placed next to the enum satisfy this rule. `using namespace`, built-in integer operators and operators returning a wrapper do not.

* Detection checks operators, not values. Existing operators can switch an enum to flags, changing its names, counts and indices. Enums containing codes or multibit fields may need `is_flags = false`.

* Automatic detection fails to compile if a named value has more than one bit set, such as `ReadWrite = 3` or `All = ~0`, because flags would drop it. This includes standard enums such as `std::filesystem::perms` and `std::chars_format`. Set `is_flags = false` to keep the value, `is_flags = true` to reflect single bits only, or return `invalid_tag` from `customize::enum_name` to hide the value. Standard reflection checks every value. Compiler-specific reflection checks only common masks and drops other multibit values without an error, so check the count as for the [scan range](#enum-range). Define `MAGIC_ENUM_NO_CHECK_MULTIBIT_FLAGS` for the whole build to disable the check.

* Set `enum_range<E>::is_flags` explicitly to override detection. Use `true` for flags without matching operators, or `false` for common reflection. `enum_flags_*` APIs always use flags.
  ```cpp
  enum class Directions { Up = 1 << 0, Down = 1 << 1, Right = 1 << 2, Left = 1 << 3 };
  template <>
  struct magic_enum::customize::enum_range<Directions> {
    static constexpr bool is_flags = true;
  };
  ```

* Define `MAGIC_ENUM_NO_AUTO_IS_FLAGS` for the whole build to disable automatic detection. Explicit `is_flags = true`, `.flag<true>()` and `as_flags<>` still work.

* Declare operators and customization before the first reflection use, consistently across translation units.

* Operator templates can select flags for unrelated enums or fail during return-type deduction. Constrain them with your own trait or `enum_range<E>::is_flags`, or set an explicit mode. Constraints that use reflection, such as `is_flags_enum_v<E>`, need an explicit mode.

* Only a named zero and named single bits are reflected. Use name customization to hide unwanted values.

* Define `MAGIC_ENUM_NO_NAMED_ZERO_IN_FLAGS` for the whole build to leave a named zero out of flags. Zero still represents an empty mask, but `enum_flags_contains` and `enum_flags_cast` reject it. `as_common<>` still reflects its name.

* Combinations such as `Both = A | B` are not flag values. See [`enum_flags`](reference.md#enum_flags).

## Containers

* For flags, a named zero is a key in `array` and `set`, but has no position in `bitset`. Combinations are neither. See [`containers::bitset`](reference.md#containersbitset) and [`containers::set`](reference.md#containersset).

* Checked operations throw on invalid input, or call `std::abort()` when exceptions are disabled. `operator[]` requires a valid key or position. See [container errors](reference.md#container-helpers).

## Operators

* Put operator macros in the enum's namespace, or the `MAGIC_ENUM_DEFINE_FRIEND_*` variants inside the class that declares the enum. For function-local enums, use the operator namespace inside the function.

* For enums without a fixed underlying type, `~` is undefined behavior if the result is outside the enum's value range. Use `enum class` or an explicit underlying type, for example `enum Permission : unsigned { Read = 1, Write = 2 }`.

* The module exports the operator namespaces, but not the macros. Do not include `magic_enum_bitwise.hpp` or `magic_enum_iostream.hpp` after `import magic_enum`.

* A `using` of an operator namespace affects every enum in scope. Keep it inside a function. See [namespace risks](reference.md#risks-of-operator-namespaces).

## Enum Range

* The scan range applies only to common reflection with the compiler-specific backend. Flags, standard reflection and `enum_name<V>()` ignore it.

* The default range is `MAGIC_ENUM_RANGE_MIN = -128` to `MAGIC_ENUM_RANGE_MAX = 127`. After clamping to the underlying type, bounds must fit `int`, with `min <= max` and `max - min < 65535`.

* Plain `char` is signed on x86 and unsigned on most Linux ARM and PPC targets, so a `char` enum value above `0x7F`, such as `'\xE9'`, is reflected only where `char` is signed. Use `signed char` or `unsigned char`, or set the range to `min = -128` and `max = 255`.

* Named values at a few points just outside the range cause a compile-time error. Extend the range to fix it. Values further out are skipped silently, so check the count, for example `static_assert(magic_enum::enum_count<E>() == 5)`. The check is skipped for `as_common<>` with a flags enum. Define `MAGIC_ENUM_NO_CHECK_OUT_OF_RANGE` for the whole build to disable it.

* To exclude sentinels such as `Count`, return `invalid_tag` from [name customization](reference.md#synopsis). Narrowing the scan range can trigger the range check and has no effect with standard reflection.

* To change the default range for all enums, set these macros for the whole build, as compile definitions or in the [config header](reference.md#synopsis):

  ```cpp
  #define MAGIC_ENUM_RANGE_MIN 0
  #define MAGIC_ENUM_RANGE_MAX 256
  ```

* To change one enum's range, specialize `magic_enum::customize::enum_range`:

  ```cpp
  #include <magic_enum/magic_enum.hpp>

  enum class number { one = 100, two = 200, three = 300 };

  template <>
  struct magic_enum::customize::enum_range<number> {
    static constexpr int min = 100;
    static constexpr int max = 300;
  };
  ```

* Alternatively, define `magic_enum_define_range_adl(E)` in the enum's namespace or as a friend in its class. See [ADL customization](reference.md#customizeenum_range).

## Empty Enums

* APIs that read reflected values, such as `enum_values`, `enum_name(value)` and `enum_cast`, fail to compile if no values are reflected.

  With compiler-specific reflection, no values can mean an empty enum, a missing definition, values outside the range or values hidden by customization.

  Standard reflection requires the full enum definition, even for `enum_count`. An opaque declaration is a compile-time error.

* Formatting and stream output write values of such enums as integers, and stream input sets `failbit`.

* `enum_count` returns 0 when no values are reflected. This does not prove that the enum is empty. Use it as a guard:

  ```cpp
  template <typename E>
  std::size_t count_name_chars() {
    std::size_t n = 0;
    if constexpr (magic_enum::enum_count<E>() != 0) {
      for (auto name : magic_enum::enum_names<E>()) {
        n += name.size();
      }
    }
    return n;
  }
  ```

* `MAGIC_ENUM_NO_CHECK_REFLECTED_ENUM` allows enums with no reflected values. Arrays are empty, names are empty, casts and `enum_index` return empty optionals, and membership checks return `false`. `enum_for_each` and `enum_switch` call nothing, and `enum_switch` returns its fallback or a default value. `enum_value(index)` and circular navigation have no valid input.

* `enum_min`, `enum_max`, `enum_fuse` and containers still require reflected values.

* Prefer the `enum_count` guard. Neither the guard nor disabling the check makes reflecting a forward declaration safe across translation units.

## Aliasing

Enumerators with the same value share one reflected name. By default, standard reflection uses the first declaration, while compiler-specific reflection [depends on the compiler](https://github.com/Neargye/magic_enum/issues/68). Use [name customization](reference.md#synopsis) for a stable name across compilers and backends.

```cpp
enum ShapeKind { Box = 0, ConvexBegin = Box, Sphere = 1 };

static_assert(magic_enum::enum_name(ShapeKind::Box) == magic_enum::enum_name(ShapeKind::ConvexBegin));
// If the reflected name is "Box", enum_cast<ShapeKind>("ConvexBegin") returns nullopt.
```

## Unnamed Enums

* Unnamed enum values are reflected, but `enum_type_name` fails without a typedef name or customization. See [type names](reference.md#enum_type_name).

## Modules

* If a dependency includes `magic_enum.hpp` in a public header, use the header-only target throughout the program. Mixing magic_enum headers and `import magic_enum` is unsupported, even when the include is indirect.

* Include third-party headers such as `<fmt/format.h>` before `import magic_enum` and `import std`. Some compilers reject standard library declarations pulled in by headers after an import.

## NVCC & NVC++

* Enums declared inside functions, including lambdas and local classes, are not supported.

* String views returned by `magic_enum` refer to host storage and are not generally usable in CUDA device code, even with `--expt-relaxed-constexpr`.

## Other Compiler Issues

* With MSVC 19.44 and later in conformance mode (`/permissive-`, the default in C++20), reflecting multiple unnamed enums declared without variables in the same namespace can fail to link with `LNK1179`. Give them typedef names or put them in different namespaces.

* If compilation hits the constexpr evaluation limit, increase it with:

  * MSVC: `/constexpr:depthN`, `/constexpr:stepsN` <https://learn.microsoft.com/en-us/cpp/build/reference/constexpr-control-constexpr-evaluation>
  * Clang: `-fconstexpr-depth=N`, `-fconstexpr-steps=N` <https://clang.llvm.org/docs/UsersManual.html#controlling-implementation-limits>
  * GCC: `-fconstexpr-depth=N`, `-fconstexpr-loop-limit=N`, `-fconstexpr-ops-limit=N` <https://gcc.gnu.org/onlinedocs/gcc/C_002b_002b-Dialect-Options.html>

* On Clang 18, `enum_for_each` with more than 256 reflected values can exceed the expression nesting limit. Increase it with `-fbracket-depth=N`, for example `-fbracket-depth=1024`.

* Non-ASCII enumerator names need GCC 10 or newer. On MSVC, compile UTF-8 sources with `/utf-8`.

* ReSharper C++ and CLion Nova are supported from version 2025.3.

* On MSVC and GCC, use the module with Visual Studio 2026 or GCC 16 and newer. Older versions have compiler bugs:

  * MSVC 19.44 (Visual Studio 2022) crashes with `C1001` in code that uses `enum_constant`, `enum_switch` or `enum_for_each`.
  * GCC 15 does not export `containers::get`, `make_array` and `to_array`, can report unused parameters in magic_enum code and fails with `import std`.
  * GCC 14 and older cannot read the compiled module.

* GCC 16 with `-freflection` rejects importers without `import std`, for example with conflicting `__mbstate_t` declarations ([GCC bug 125787](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=125787)). Use `MAGIC_ENUM_MODULE_IMPORT_STD=ON` and `import std` in importers, or build without `-freflection`.

* With `MAGIC_ENUM_MODULE_IMPORT_STD=ON` on MSVC, use CMake 4.5 or newer. CMake 4.4 does not link the `import std` objects into executables, which can fail with `LNK2019`.

* With `MAGIC_ENUM_MODULE_WITH_FMT=ON`:

  * Build `{fmt}` with the same compiler and standard library as the module. Otherwise linking fails with undefined `fmt::vformat`.
  * On GCC 16, use `fmt::fmt`. `fmt::fmt-header-only` fails to link with a multiple definition of `format_facet<std::locale>::id`.
  * On MSVC, build other imported modules with `/utf-8`, which `{fmt}` adds to importers. Otherwise MSVC warns with `C5050`.

* Clang 18 module consumers need `-Wno-enum-constexpr-conversion` for enums without a fixed underlying type. The CMake module target sets this option automatically.
