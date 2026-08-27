# bounded_types

A header-only C++23 collection of types that carry their valid range in the type system. Each type lives in its own header and is used without a namespace prefix.

| Type | Header | Purpose |
| --- | --- | --- |
| `BoundedInteger<T, lowerLimit, upperLimit>` | `bounded_integer.hpp` | Integer that clamps on construction and assignment, and saturates on arithmetic |

```cpp
#include "bounded_integer.hpp"

using Percent = BoundedInteger<int, 0, 100>;

Percent brightness = 150;  // clamped to 100
brightness -= 200;         // saturates at 0
++brightness;              // 1
brightness = 250;          // clamped to 100

std::cout << brightness.get() << "\n";
```

## Build

Header-only — no compilation needed. Add the library to your CMake project and include the header of the type you need:

```cmake
find_package(bounded_types REQUIRED)
target_link_libraries(my_target PRIVATE bounded_types::bounded_types)
```

Requires CMake 3.28+ and any C++23-capable compiler.

## Documentation

See [doc/bounded_integer.md](doc/bounded_integer.md) for the full API reference, architecture overview, and examples.
