# BoundedInteger

A header-only C++23 integer type that carries its valid range in the type system. The range is part of the type, so a value that is in range can be trusted without a runtime check — and a value that would leave the range saturates instead of wrapping around.

Part of the [bounded_types](../README.md) library. Each type in the library ships as its own header and is declared without a namespace, so `BoundedInteger` is used unqualified.

---

## Table of Contents

1. [Overview](#overview)
2. [Architecture](#architecture)
3. [Header](#header)
4. [CBoundedIntegerRepresentation](#cboundedintegerrepresentation)
5. [BoundedInteger](#boundedinteger-1)
6. [Examples](#examples)
7. [How to build](#how-to-build)
8. [Running the tests](#running-the-tests)

---

## Overview

The type solves two problems:

- **Ranges that cannot be violated** — the lower and upper limit are template parameters. Every value of the type is inside the range by construction; no caller can produce an out-of-range instance.
- **No silent wrap-around** — arithmetic saturates at the limits instead of overflowing the underlying integer. `uint8_t{250} + 10` wraps to `4`; `BoundedInteger<uint8_t, 0, 255>{250} + 10` gives `255`.

| Building block | Role |
| --- | --- |
| `CBoundedIntegerRepresentation<T>` | Concept constraining the underlying integer type |
| `BoundedInteger<T, Lower, Upper>` | The bounded value type itself |

---

## Architecture

### Header dependency graph

```mermaid
graph TD
    H[bounded_integer.hpp] -->|declares| C(CBoundedIntegerRepresentation)
    H -->|declares| B(BoundedInteger)
    B -->|constrained by| C
    B -->|clamps via| S(std::clamp)
```

### Clamping and saturation flow

```mermaid
flowchart TD
    I["input value"] --> CT{"constructor"}
    CT -->|below Lower| L["Lower"]
    CT -->|inside range| V["value"]
    CT -->|above Upper| U["Upper"]

    V --> OP{"+= / -= / ++ / --"}
    OP -->|would exceed Upper| U2["Upper"]
    OP -->|would fall below Lower| L2["Lower"]
    OP -->|stays inside range| V2["result"]
```

### Type relationships

```mermaid
classDiagram
    class BoundedInteger~T, lowerLimit, upperLimit~ {
        +RepresentationType
        -T m_value
        +BoundedInteger(T value)
        +get() T
        +getLowerLimit() T
        +getUpperLimit() T
        +operator=(T) BoundedInteger&
        +operator+=(T) BoundedInteger&
        +operator-=(T) BoundedInteger&
        +operator+(T) BoundedInteger
        +operator-(T) BoundedInteger
        +operator++() BoundedInteger&
        +operator--() BoundedInteger&
        +operator T() T
        +operator<=>(BoundedInteger) strong_ordering
    }

    class CBoundedIntegerRepresentation~T~ {
        <<concept>>
        std::integral and not bool
    }

    BoundedInteger --> CBoundedIntegerRepresentation : constrains T
```

---

## Header

| Header | Declared names |
| --- | --- |
| `bounded_integer.hpp` | `CBoundedIntegerRepresentation`, `BoundedInteger` |

The type is header-only. There is nothing to compile and nothing to link — include the header and use it.

```cpp
#include "bounded_integer.hpp"
```

---

## CBoundedIntegerRepresentation

**`CBoundedIntegerRepresentation<T>` — Header:** `bounded_integer.hpp`

```cpp
template<typename T>
concept CBoundedIntegerRepresentation = std::integral<T> && (!std::same_as<T, bool>);
```

Constrains the underlying representation of a `BoundedInteger` to a real integer type. `bool` is excluded deliberately: a two-state type has no meaningful range to bound, and its arithmetic promotions make saturation semantics nonsensical.

| Type | Satisfies |
| --- | --- |
| `int`, `unsigned int`, `std::int8_t`, `std::size_t`, … | yes |
| `bool` | no |
| `double`, `char*`, enums, class types | no |

---

## BoundedInteger

**`BoundedInteger<T, lowerLimit, upperLimit>` — Header:** `bounded_integer.hpp`

A value-semantic integer whose valid range is fixed at compile time.

### Template parameters

| Parameter | Constraint | Description |
| --- | --- | --- |
| `T` | `CBoundedIntegerRepresentation` | The underlying integer type. |
| `lowerLimit` | `lowerLimit <= upperLimit` | Smallest representable value. Enforced by `static_assert`. |
| `upperLimit` | — | Largest representable value. |

An inverted range is a compile-time error, not a runtime surprise:

```cpp
BoundedInteger<int, 100, 0> broken(50);
// error: static assertion failed: lowerLimit must not be greater than upperLimit
```

### Member types

| Name | Description |
| --- | --- |
| `RepresentationType` | Alias for `T`. Useful in generic code that needs the underlying type. |

### Construction

```cpp
constexpr BoundedInteger(T value);
```

The constructor is *not* `explicit` — a raw integer converts implicitly into a bounded type and is clamped on the way in, so construction always succeeds:

```cpp
Percent low(-20);       // 0
Percent mid(42);        // 42
Percent high = 150;     // 100 — implicit conversion, clamped
```

There is no default constructor. A bounded value has no natural "empty" state, and forcing the caller to name a starting value keeps the range meaningful.

### Reading the value

| Member | Return type | Description |
| --- | --- | --- |
| `get()` | `T` | The current value. Always inside `[lowerLimit, upperLimit]`. |
| `operator T()` | `T` | Same value. Not `explicit`, so a bounded value converts implicitly wherever a `T` is expected. |

```cpp
const auto value = Percent(42);

const auto viaGetter = value.get();                 // 42
const auto viaCast   = static_cast<int>(value);     // 42
const int  viaImplicitConversion = value;           // 42
```

### Reading the limits

| Member | Return type | Description |
| --- | --- | --- |
| `getLowerLimit()` | `T` | The lower limit, taken from the template parameter. |
| `getUpperLimit()` | `T` | The upper limit, taken from the template parameter. |

Both are `const` member functions and `constexpr`, so callers never have to repeat the literals they instantiated the type with:

```cpp
const auto value = Percent(42);

value.getLowerLimit();      // 0
value.getUpperLimit();      // 100
```

They are ordinary member functions, not static constants, so asking for a limit needs an instance. In a constant expression that costs nothing — construct a throwaway value and the whole call folds away:

```cpp
static constexpr auto s_percentUpperLimit = Percent(0).getUpperLimit();
static_assert(s_percentUpperLimit == 100);
```

The result does not depend on the stored value; any instance of the type answers the same.

### Assignment

```cpp
constexpr auto operator=(T value) -> BoundedInteger&;
```

Assignment clamps, exactly like construction:

```cpp
auto brightness = Percent(50);

brightness = 80;        // 80
brightness = 150;       // 100
brightness = -20;       // 0
```

Both entry points into the type therefore behave the same way, and the invariant holds after every operation without the caller having to range-check first. Copy assignment from another `BoundedInteger` of the same type is the compiler-generated one — the source is already in range, so there is nothing to clamp.

### Arithmetic

All arithmetic saturates. The operand is a raw `T`, not another `BoundedInteger` — adding two bounded values would raise the question of which range the result belongs to.

| Operator | Effect |
| --- | --- |
| `operator+=(T)` | Adds, saturating at either limit. |
| `operator-=(T)` | Subtracts, saturating at either limit. |
| `operator+(T)` | Returns the saturated sum. Leaves the operand untouched. |
| `operator-(T)` | Returns the saturated difference. Leaves the operand untouched. |
| `operator++()` / `operator++(int)` | Pre- and post-increment, saturating at `upperLimit`. |
| `operator--()` / `operator--(int)` | Pre- and post-decrement, saturating at `lowerLimit`. |

Only the bounded value may stand on the left. Because `operator T()` is implicit, a reversed expression still compiles — but it resolves to plain integer arithmetic and loses the range:

```cpp
const auto value = Percent(42);

auto bounded = value + 5;   // Percent, saturating
auto plain   = 5 + value;   // int, no saturation
```

The saturation check is performed *before* the addition, and both operands are widened to `std::intmax_t` (or `std::uintmax_t` for unsigned representations) first. The underlying integer therefore never overflows — which matters, because signed overflow is undefined behaviour:

```cpp
using Level = BoundedInteger<std::int8_t, -100, 100>;

auto level = Level(90);
level += 50;                    // 100, not -116
```

The widening also keeps the check itself safe: computing `upperLimit - value` in a narrow type could overflow before the comparison ever happens. Because everything below `std::intmax_t` has headroom after widening, saturation is exact for every representation up to 32 bits, and the full range of a type can be used as its own bounds:

```cpp
using FullInt8 = BoundedInteger<std::int8_t, std::numeric_limits<std::int8_t>::min(), std::numeric_limits<std::int8_t>::max()>;

auto value = FullInt8(120);
value += 100;                   // 127
```

Negative operands saturate at the opposite limit, as expected:

```cpp
using SignedRange = BoundedInteger<int, -10, 10>;

auto value = SignedRange(5);
value -= -20;                   // 10  — subtracting a negative saturates upwards
value += -50;                   // -10
```

Unsigned representations are handled by a separate `if constexpr` branch, because widening to a signed type would not help and `lowerLimit - value` wraps for unsigned types:

```cpp
using UnsignedRange = BoundedInteger<unsigned int, 10U, 20U>;

auto value = UnsignedRange(12);
value -= 5;                     // 10, not 4294967295
```

### Comparison

```cpp
[[nodiscard]] constexpr auto operator<=>(const BoundedInteger&) const = default;
```

A single defaulted three-way comparison provides all six relational operators. Declaring `<=>` as defaulted also implicitly declares a defaulted `operator==`, so `==` and `!=` come along without being written out. Since `T` is integral, the comparison category is `std::strong_ordering`.

```cpp
static_assert(std::is_same_v<decltype(Percent(1) <=> Percent(2)), std::strong_ordering>);

static_assert(Percent(10) < Percent(20));
static_assert(Percent(150) == Percent(100));   // both clamped to the upper limit
static_assert((Percent(10) <=> Percent(20)) == std::strong_ordering::less);
```

Both operands must be the *same* `BoundedInteger` type — comparing a `Percent` to a `SignedRange` does not compile, which prevents comparing values that live in different ranges.

Comparing against a raw integer is **ambiguous** and does not compile:

```cpp
const auto value = Percent(42);

if(value == 42) { }   // error: ambiguous overload for 'operator=='
if(value < 42)  { }   // error: ambiguous overload for 'operator<'
```

Two candidates need exactly one user-defined conversion each — the member operator (converting `42` to `Percent`) and the built-in integer comparison (converting `value` to `int`). Neither is better, so overload resolution fails. Say which one you mean:

```cpp
if(value == Percent(42)) { }      // compare as bounded values
if(value.get() == 42) { }         // compare as raw integers
```

### Compile-time use

Every member is `constexpr`, so bounded values can be computed and asserted at compile time — including the mutating ones, which makes loops inside `constexpr` functions work:

```cpp
static constexpr auto s_clamped = Percent(150);
static_assert(s_clamped.get() == s_percentUpperLimit);

static constexpr auto s_saturated = Percent(95) + 20;
static_assert(s_saturated.get() == 100);

static constexpr auto s_assigned = [] {
    auto value = Percent(0);
    value = 150;

    return value;
}();
static_assert(s_assigned.get() == s_percentUpperLimit);
```

Constant evaluation is also the strongest available check that the saturation arithmetic is free of undefined behaviour: signed overflow is a hard compile error inside a constant expression, so a `static_assert` that passes proves the computation never overflowed.

---

## Examples

### A percentage that cannot be invalid

The classic case: a value that the rest of the code should never have to range-check again.

```cpp
#include "bounded_integer.hpp"

class FanController {
public:
    using DutyCycle = BoundedInteger<int, 0, 100>;

    explicit FanController(const DutyCycle dutyCycle) :
        m_dutyCycle(dutyCycle) {
        // Nothing to do here
    }

    void increase(const int step) {
        m_dutyCycle += step;
    }

    [[nodiscard]] DutyCycle getDutyCycle() const {
        return m_dutyCycle;
    }

private:
    DutyCycle m_dutyCycle;
};
```

`increase` needs no guard clause. Whatever the caller passes, `m_dutyCycle` stays in `[0, 100]` — and because `DutyCycle` is the parameter type of the constructor, the caller cannot hand over an invalid starting point either.

### A hardware register field

Ranges that come from a datasheet belong in the type, not in a comment:

```cpp
using RegisterAddress = BoundedInteger<std::uint8_t, 0x00U, 0x7FU>;

void writeRegister(const RegisterAddress address, const std::uint8_t value);
```

The signature documents the constraint and the compiler enforces that it was applied.

### A saturating accumulator

Saturation is often the behaviour you actually want — a sensor reading that pegs at its maximum rather than wrapping to zero:

```cpp
using Reading = BoundedInteger<std::uint16_t, 0U, 4095U>;

Reading accumulate(const std::span<const std::uint16_t> samples) {
    auto total = Reading(0);
    for(const auto sample : samples) {
        total += sample;
    }

    return total;
}
```

### Generic code over the representation

`RepresentationType` and the limit getters make it possible to write helpers that work for any bounded type without naming its parameters:

```cpp
template<typename BoundedType>
[[nodiscard]] constexpr auto isAtUpperLimit(const BoundedType value) -> bool {
    return value.get() == value.getUpperLimit();
}

template<typename BoundedType>
[[nodiscard]] constexpr auto getRangeSize(const BoundedType value) -> typename BoundedType::RepresentationType {
    return static_cast<typename BoundedType::RepresentationType>(value.getUpperLimit() - value.getLowerLimit());
}
```

Because the getters are non-static, a helper that has no instance to work with has to make one. Constructing from any value is safe — it clamps — and folds away entirely in a constant expression:

```cpp
template<typename BoundedType>
[[nodiscard]] constexpr auto getRangeSizeOf() -> typename BoundedType::RepresentationType {
    const auto probe = BoundedType(0);

    return static_cast<typename BoundedType::RepresentationType>(probe.getUpperLimit() - probe.getLowerLimit());
}
```

Where the limits are needed as template parameters rather than as values — to build a related type, for instance — deduce them from the specialisation:

```cpp
template<typename T, T lowerLimit, T upperLimit>
[[nodiscard]] constexpr auto getMidpoint(const BoundedInteger<T, lowerLimit, upperLimit>) -> BoundedInteger<T, lowerLimit, upperLimit> {
    return BoundedInteger<T, lowerLimit, upperLimit>(static_cast<T>(lowerLimit + ((upperLimit - lowerLimit) / 2)));
}
```

---

## How to build

### Prerequisites

| Tool | Requirement | Notes |
| --- | --- | --- |
| CMake | 3.28+ | Only needed to consume the package or build the tests |
| C++ compiler | C++23 support | `std::integral` / `std::same_as` require `<concepts>` |

#### Tested compilers

| Compiler | Minimum version |
| --- | --- |
| Clang | 17 |
| GCC | 14 |
| MSVC | VS 2022 17.5 |

### Configure and build

The library itself has nothing to compile — configuring is only needed for the tests and the install rules. Any generator works; Ninja is not required because there are no named modules.

```sh
cmake -B build -DCMAKE_CXX_COMPILER=clang++
cmake --build build
```

### Own preset

The repository ships an empty `CMakePresets.json` skeleton. Create a `CMakeUserPresets.json` (already in `.gitignore`) to store your local configuration:

```json
{
    "version": 6,
    "configurePresets": [{
        "name": "my-preset",
        "generator": "Ninja",
        "binaryDir": "${sourceDir}/build",
        "cacheVariables": {
            "CMAKE_CXX_COMPILER": "/path/to/clang++",
            "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
        }
    }]
}
```

### Build with tests

Pass `-DBOUNDED_TYPES_BUILD_TESTS=ON` at configure time:

```sh
cmake -B build -DCMAKE_CXX_COMPILER=clang++ -DBOUNDED_TYPES_BUILD_TESTS=ON
cmake --build build
```

### Output

The library is exported as the INTERFACE target `bounded_types`. Consume it in another CMake project with:

```cmake
find_package(bounded_types REQUIRED)
target_link_libraries(my_target PRIVATE bounded_types::bounded_types)
```

Linking the target adds the include directory and requests C++23 — there is no library file to link against.

### Adding another type to the library

1. Add `src/<type_name>.hpp`.
2. List it in `BOUNDED_TYPES_HEADERS` in the top-level `CMakeLists.txt` so it gets installed.
3. Add `tests/<type_name>_test.cpp` and list it in the `add_executable(bounded_types_test ...)` sources.
4. Add `doc/<type_name>.md` and link it from the type table in `README.md`.

---

## Running the tests

Tests are written with [GoogleTest](https://github.com/google/googletest) v1.14.0 (fetched automatically by CMake via `FetchContent`).

### Run via CTest

```sh
ctest --test-dir build --output-on-failure
```

### Run the test executable directly

```sh
./build/tests/bounded_types_test
```

### Test coverage areas

| Test suite | What it verifies |
| --- | --- |
| `CBoundedIntegerRepresentationTest` | The concept accepts integral types and rejects `bool`, floating-point, and pointer types |
| `BoundedIntegerLimitsTest` | `getLowerLimit()` / `getUpperLimit()` return the template arguments, are independent of the stored value, work in a constant expression, and return `T`; `RepresentationType` is exposed |
| `BoundedIntegerConstructionTest` | Clamping below, inside, and above the range; implicit construction from `T`; usability in a constant expression |
| `BoundedIntegerGetTest` | `get()` is callable on a `const` object |
| `BoundedIntegerAssignmentTest` | Assignment clamps at both limits; copy assignment; usability in a constant expression |
| `BoundedIntegerAddAssignTest` | `+=` saturation at both limits, for signed and unsigned representations |
| `BoundedIntegerSubtractAssignTest` | `-=` saturation at both limits, for signed and unsigned representations |
| `BoundedIntegerFullRangeTest` | Saturation when the bounds span the representation's entire range — `int8_t`, `uint8_t`, and `uint64_t` (as wide as the widening type); the signed cases are also asserted in a constant expression, which proves no overflow occurred |
| `BoundedIntegerArithmeticTest` | `+` and `-` return a saturated result and leave the operand unchanged |
| `BoundedIntegerIncrementTest` | Pre- and post-increment semantics; saturation at the upper limit |
| `BoundedIntegerDecrementTest` | Pre- and post-decrement semantics; saturation at the lower limit |
| `BoundedIntegerConversionTest` | `static_cast<T>` and implicit conversion both yield the value |
| `BoundedIntegerComparisonTest` | `<=>` yields `std::strong_ordering`; all six relational operators; clamped values compare equal to their limit |
