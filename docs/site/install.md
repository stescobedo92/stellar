# Instala Stellar 0.2.0

Usa un solo método por proyecto para que todas las unidades de compilación vean las mismas cabeceras. Necesitas C++23 y una biblioteca estándar con `std::format`, `std::expected`, `std::jthread` y `std::stop_token`.

## Proyecto nuevo con CMake {#fetchcontent}

Usa [FetchContent](./start) para empezar sin gestor de paquetes. La URL del ejemplo identifica el archivo adjunto a [la publicación](https://github.com/stescobedo92/stellar/releases/tag/v0.2.0). Su SHA-512 es específico de ese archivo. El comprimido que GitHub genera automáticamente para la etiqueta tiene otra suma.

## Proyecto con gestor de paquetes {#consumer}

Para vcpkg o Conan guarda el [primer programa](./start) como `main.cpp` y usa este `CMakeLists.txt`. `find_package` localiza la configuración instalada y `target_link_libraries` aplica las rutas de inclusión al ejecutable.

```cmake
cmake_minimum_required(VERSION 3.25)
project(stellar_demo LANGUAGES CXX)
find_package(stellar CONFIG REQUIRED)
add_executable(demo main.cpp)
target_compile_features(demo PRIVATE cxx_std_23)
target_link_libraries(demo PRIVATE stellar::stellar)
```

## vcpkg con registro de Stellar {#vcpkg}

1. Instala [vcpkg](https://learn.microsoft.com/vcpkg/get_started/get-started). Configura `VCPKG_ROOT` con la ruta del repositorio que contiene `scripts/buildsystems/vcpkg.cmake`.
2. Crea `vcpkg-configuration.json` junto a `main.cpp`. La primera revisión fija el catálogo base. La segunda selecciona el puerto de Stellar.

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

3. En la misma carpeta crea `vcpkg.json`.

```json
{
  "name": "my-app",
  "version": "0.0.1",
  "dependencies": ["stellar"]
}
```

4. Configura el proyecto con la herramienta de vcpkg. CMake instalará las dependencias del manifiesto al configurar.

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

::: tip Dos nombres de paquete
Este manifiesto usa `stellar` en el registro propio. El catálogo de Microsoft lo llama `stescobedo92-stellar`. Revisa [la actualización a 0.2.0](https://github.com/microsoft/vcpkg/pull/55892) y la versión disponible en tu catálogo. El objetivo de CMake en ambos casos es `stellar::stellar`.
:::

## Conan 2 con receta local {#conan}

Ejecuta `conan profile detect` si todavía no tienes perfil predeterminado. Desde la carpeta del consumidor, crea el paquete a partir de la etiqueta y genera la configuración para CMake. `--no-remote` utiliza la caché local de Conan.

```sh
git clone --branch v0.2.0 --depth 1 https://github.com/stescobedo92/stellar.git stellar-src
conan create stellar-src --no-remote -s compiler.cppstd=23 -c tools.cmake.cmaketoolchain:generator=Ninja
conan install --requires=stellar/0.2.0 --no-remote -s compiler.cppstd=23 -c tools.cmake.cmaketoolchain:generator=Ninja -g CMakeDeps -g CMakeToolchain -of conan
cmake -S . -B build-conan -G Ninja -DCMAKE_BUILD_TYPE=Release --toolchain conan/conan_toolchain.cmake
cmake --build build-conan
```

Ejecuta `./build-conan/demo` en Linux o macOS, o `.\build-conan\demo.exe` en Windows. Con ambos gestores la última línea debe ser `/products/solar-panel-42`.

## Compilación sin conexión {#offline}

Extrae el archivo verificado en `vendor/stellar` y conserva el árbol `include/ste/` completo. Usa este proyecto en lugar del que llama a `find_package`.

```cmake
cmake_minimum_required(VERSION 3.25)
project(stellar_demo LANGUAGES CXX)
add_executable(demo main.cpp)
target_compile_features(demo PRIVATE cxx_std_23)
target_include_directories(demo PRIVATE vendor/stellar/include)
```

En Linux con GCC también puedes usar `g++ -std=c++23 -pthread -Ivendor/stellar/include main.cpp -o demo`. Si falla la búsqueda de `ste/ste.hpp`, comprueba que la ruta apunta al directorio superior a `ste`.
