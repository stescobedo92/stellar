# Install Stellar 0.2.0

Choose one method per project so every translation unit sees the same headers. You need C++23 and a standard library implementing `std::format`, `std::expected`, `std::jthread` and `std::stop_token`.

## A new CMake project {#fetchcontent}

Use [FetchContent](./start) to get started without a package manager. The example URL identifies the asset attached to [the release](https://github.com/stescobedo92/stellar/releases/tag/v0.2.0). Its SHA-512 digest applies to that specific file. The archive GitHub automatically generates for the tag has a different digest.

## A project with a package manager {#consumer}

For vcpkg or Conan, save the [first program](./start) as `main.cpp` and use this `CMakeLists.txt`. The `find_package` call locates the installed configuration. The `target_link_libraries` call applies the include paths to the executable.

```cmake
cmake_minimum_required(VERSION 3.25)
project(stellar_demo LANGUAGES CXX)
find_package(stellar CONFIG REQUIRED)
add_executable(demo main.cpp)
target_compile_features(demo PRIVATE cxx_std_23)
target_link_libraries(demo PRIVATE stellar::stellar)
```

## vcpkg with the Stellar registry {#vcpkg}

1. Install [vcpkg](https://learn.microsoft.com/vcpkg/get_started/get-started). Set `VCPKG_ROOT` to the checkout containing `scripts/buildsystems/vcpkg.cmake`.
2. Create `vcpkg-configuration.json` next to `main.cpp`. The first revision pins the base catalog. The second selects the Stellar port.

```json
{
  "default-registry": {
    "kind": "builtin",
    "baseline": "62159a45e18f3a9ac0548628dcaf74fcb60c6ff9"
  },
  "registries": [
    {
      "kind": "git",
      "repository": "https://github.com/stescobedo92/stellar",
      "baseline": "21f8188d77000e1e882cdc6133da177b2e405c5c",
      "reference": "master",
      "packages": ["stellar"]
    }
  ]
}
```

3. Create `vcpkg.json` in the same directory.

```json
{
  "name": "my-app",
  "version": "0.0.1",
  "dependencies": ["stellar"]
}
```

4. Configure the project with the vcpkg toolchain. CMake installs the manifest dependencies at configure time.

::: code-group
```powershell [Windows]
cmake -S . -B build-vcpkg -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build-vcpkg
.\build-vcpkg\demo.exe
```
```sh [Linux / macOS]
cmake -S . -B build-vcpkg -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build-vcpkg
./build-vcpkg/demo
```
:::

::: tip Two package names
This manifest uses `stellar` from the project's registry. The Microsoft catalog calls the port `stescobedo92-stellar`. Check the [0.2.0 update](https://github.com/microsoft/vcpkg/pull/55892) and the version available in your catalog. The CMake target is `stellar::stellar` in both cases.
:::

## Conan 2 with a local recipe {#conan}

Run `conan profile detect` if you do not have a default profile yet. From the consumer directory, create the package from the release tag and generate the CMake files. The `--no-remote` flag uses the local Conan cache.

```sh
git clone --branch v0.2.0 --depth 1 https://github.com/stescobedo92/stellar.git stellar-src
conan create stellar-src --no-remote -s compiler.cppstd=23 -c tools.cmake.cmaketoolchain:generator=Ninja
conan install --requires=stellar/0.2.0 --no-remote -s compiler.cppstd=23 -c tools.cmake.cmaketoolchain:generator=Ninja -g CMakeDeps -g CMakeToolchain -of conan
cmake -S . -B build-conan -G Ninja -DCMAKE_BUILD_TYPE=Release --toolchain conan/conan_toolchain.cmake
cmake --build build-conan
```

Run `./build-conan/demo` on Linux or macOS, or `.\build-conan\demo.exe` on Windows. With either package manager, the last line should read `/products/solar-panel-42`.

## Offline builds {#offline}

Extract the verified archive into `vendor/stellar` and keep the entire `include/ste/` tree. Use this project in place of the one that calls `find_package`.

```cmake
cmake_minimum_required(VERSION 3.25)
project(stellar_demo LANGUAGES CXX)
add_executable(demo main.cpp)
target_compile_features(demo PRIVATE cxx_std_23)
target_include_directories(demo PRIVATE vendor/stellar/include)
```

On Linux with GCC you can also use `g++ -std=c++23 -pthread -Ivendor/stellar/include main.cpp -o demo`. If the compiler cannot find `ste/ste.hpp`, make sure the include path points to the directory immediately above `ste`.
