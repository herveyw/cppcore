# cppcore

Small, header-only C++ helpers for desktop and embedded (ESP-IDF) projects:

| Header | Provides |
| --- | --- |
| `cppcore/disposable.h` | `is_disposable`, the `Disposable` concept and `dispose_if_disposable()`, for types that release resources through an explicit `dispose()` instead of a destructor |
| `cppcore/scopeguard.h` | `scope_guard`, which runs a function when it goes out of scope |
| `cppcore/vector.h` | Helpers for `std::vector`: constant-time comparison (`sequence_equal`), slicing (`take`), `to_vector`, `to_hex_string` and `SecureZeroMemory` |

Everything is in the `cppcore` namespace.

## Requirements

- C++17 or later. The `Disposable` concept is available only in C++20 and later.
- Works with C++ exceptions disabled, as they are by default in ESP-IDF. `take()` throws
  `std::invalid_argument` for an out-of-range request when exceptions are enabled, and calls
  `std::abort()` when they are not.
- `SecureZeroMemory` uses GCC/clang inline assembly.

## Examples

### scope_guard

```cpp
#include <cppcore/scopeguard.h>

FILE* file = fopen( path, "rb" );
cppcore::scope_guard close_file( [&] { fclose( file ); } );
// file is closed however the scope is left, including by an exception
```

### Disposable types

```cpp
#include <cppcore/disposable.h>

struct Message
{
    uint8_t* payload; // malloc'd

    void dispose()
    {
        free( payload );
    }
};

template <typename T>
void discard( T& value )
{
    cppcore::dispose_if_disposable( value ); // calls dispose() only if T has one
}
```

### vector helpers

```cpp
#include <cppcore/vector.h>

// Zero means equal. The time taken depends on the sizes, not the contents.
if ( cppcore::sequence_equal( expected_mac, received_mac ) == 0 )
{
    // ...
}

std::vector<uint8_t> header = cppcore::take( packet, 0, 4 ); // elements [0, 4)

std::string text = cppcore::to_hex_string( header ); // "0a1b2c3d": two lower-case digits per byte

cppcore::SecureZeroMemory( key ); // clears the key in a way the compiler can't remove
```

## Using cppcore

### CMake

Add the repository as a subdirectory, for example as a git submodule, and link the `cppcore`
target:

```cmake
add_subdirectory(cppcore)
target_link_libraries(my_target PRIVATE cppcore)
```

### ESP-IDF

The repository is also an ESP-IDF component (ESP-IDF 6.1 or later). Add it under your project's
`components/` directory, for example as a git submodule, and list it in your component's
requirements:

```cmake
idf_component_register(SRCS "main.cpp" REQUIRES cppcore)
```

## Building the tests

The tests use GoogleTest and run on the host. They build by default when cppcore is the
top-level project:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build
```

Debug builds enable AddressSanitizer. The build needs CMake 4.4.5 or later and uses shared CMake
scripts (`ConfigureCompiler`, `ConfigureDependencies` and others) from a `cmake_scripts`
directory next to this repository. If that directory doesn't exist, the build fetches them from
`${GIT_URL_SHARED}/cmake_scripts`. To fetch from a different server, pass
`-DGIT_URL_SHARED=<base-url>` or set the `GIT_URL_SHARED` environment variable; to use a copy you
already have, pass `-DCMAKE_SCRIPTS_DIR=<dir>`.

## License

Versions up to v1.0.0 were released under the BSD-3-Clause licence. From v1.1.0 onward this project is licensed under GPL-3.0-or-later. Commercial licensing is available on request. See [LICENSE.md](LICENSE.md).
