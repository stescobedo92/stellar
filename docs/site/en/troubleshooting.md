# Troubleshooting

Start by identifying where the program failed. CMake configuration errors, compiler errors and unexpected output require different checks.

## CMake cannot create the generator {#generator}

If you see `Could not create named generator Visual Studio 18 2026`, your CMake version does not support the selected generator. Open Developer PowerShell with the C++ toolchain active and choose Ninja. With Conan pass `-c tools.cmake.cmaketoolchain:generator=Ninja` to both `create` and `install`.

Choose a fresh directory to avoid cached generator settings.

```sh
cmake -S . -B build-ninja -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-ninja
```

For vcpkg or Conan, include the toolchain option from the [installation guide](./install) too.

## Missing stellarConfig.cmake {#config}

The call to `find_package(stellar CONFIG REQUIRED)` needs an installed prefix or a package manager toolchain. Make sure you supplied `--toolchain` or `CMAKE_TOOLCHAIN_FILE` during the **initial configuration**. A project that calls `FetchContent_MakeAvailable(stellar)` already has the target and can remove the `find_package` call.

## The compiler cannot find the headers {#headers}

- **`ste/ste.hpp`**. Check that the consumer uses `target_link_libraries(demo PRIVATE stellar::stellar)` or that its include directory contains the `ste` folder.
- **`format` or `expected`**. Inspect the compiler command with `cmake --build build --verbose`. Check C++23 mode and the selected standard library. Clang may be using a different libstdc++ version than you expected.

## A documented function is missing {#version}

Build this program with your application's configuration to identify the version of the headers being used.

```cpp
#include <ste/version.hpp>
#include <iostream>

int main() {
    std::cout << ste::kVersion << '\n';
}
```

If it prints 0.1.0, check the revision pinned by your package manager. The [0.3.0 preview](./preview) keeps the 0.2.0 metadata during development. To verify that example, check the commit as well with `git -C stellar-preview rev-parse HEAD`.

## A view contains unexpected text {#views}

A view stores an address and a length. Destroying the underlying string or reallocating its buffer can leave the view dangling. Even without reallocation, overwriting the text changes what you read. Use `SplitOwned` to keep fields or copy the view into a `std::string` before modifying the source.

## A task fails {#tasks}

| Symptom | What to check |
| --- | --- |
| `no_state` | Check whether the future or task was already consumed or moved. |
| `operation_canceled` | Inspect the token and when cancellation was requested. |
| `Get()` never returns | Avoid blocking the thread responsible for resuming the producer. Use `co_await` in a coroutine. |
| Exception from `get()` | Inspect the callback. `TransformAsync` propagates its exception after joining the workers. |

See [parallel work](./async) and [coroutines](./tasks) for reproducible examples.
