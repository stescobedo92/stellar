# Your first program

A product catalog receives the title `"  Solar   Panel  42!  "`. The interface needs a readable label and the router needs a path. When each screen handles spaces and punctuation differently, one product can end up with two addresses.

Generate both values from a single string and check the output using [Stellar 0.2.0](https://github.com/stescobedo92/stellar/releases/tag/v0.2.0).

## 1. Prepare your toolchain {#requirements}

Use CMake 3.25 or later, Ninja and a compiler with a C++23 standard library. On Windows open **Developer PowerShell for VS** with the C++ tools. On Linux you can use GCC 13 or later with its matching libstdc++. The tested macOS configuration uses GCC 15 and G++ 15.

```sh
cmake --version
ninja --version
mkdir stellar-demo
cd stellar-demo
```

The first configure step needs access to GitHub. If you already use a package manager, see [other installation options](./install).

## 2. Connect Stellar to CMake {#cmake}

Save this file as `CMakeLists.txt` inside `stellar-demo`.

<<< @/public/examples/CMakeLists.txt

<a href="/stellar/examples/CMakeLists.txt" download>Download CMakeLists.txt</a>

`FetchContent` downloads the release asset and checks its SHA-512 digest. The `stellar::stellar` target supplies your executable with the include path and the C++23 requirement. Each translation unit that includes a header compiles the relevant code. There is no Stellar DLL to ship.

## 3. Write the program {#main}

Create `main.cpp` next to `CMakeLists.txt`. The umbrella header `ste/ste.hpp` exposes the library modules under the `ste` namespace.

<<< @/public/examples/hello.cpp

- `ste::str` extends `std::string` with chainable methods.
- `NormalizeSpaces()` trims leading and trailing whitespace and reduces each internal run to a single space. Store the result in `clean`. The original title stays intact.
- `ToSlug()` builds a URL segment. Here it lowercases ASCII letters, replaces spaces with hyphens and drops the exclamation mark.

## 4. Build and run {#build}

From `stellar-demo` choose the tab for your system. Use a fresh build directory when switching compilers.

::: code-group
```powershell [Windows]
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\demo.exe
```
```sh [Linux]
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/demo
```
```sh [macOS]
CC=gcc-15 CXX=g++-15 cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/demo
```
:::

<RunOutput name="hello" />

The first line is the display label. The second is the path. Change `42!` to `43?`, run `cmake --build build` again and start the executable. The path should end in `solar-panel-43`.

## 5. Reuse the project {#reuse}

For each stable guide, download its C++ file, save it as `main.cpp` and repeat step 4. Screenshots show output from GCC 15.2 on Linux. We also compared the output bytes against MSVC on Windows after normalizing line endings.

Continue with the [end-to-end event processing example](./pipeline). See [troubleshooting](./troubleshooting) if your build fails.
