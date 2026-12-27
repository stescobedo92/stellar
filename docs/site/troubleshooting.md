# Diagnóstico de errores

Primero identifica en qué paso falló el programa. Un error al configurar CMake, uno del compilador y una salida inesperada requieren comprobaciones distintas.

## CMake no reconoce el generador {#generator}

Si aparece `Could not create named generator Visual Studio 18 2026`, tu CMake no admite el generador seleccionado. Abre Developer PowerShell con el entorno C++ activo y elige Ninja. Para Conan usa `-c tools.cmake.cmaketoolchain:generator=Ninja` tanto en `create` como en `install`.

Utiliza una carpeta nueva para evitar los valores del generador anterior.

```sh
cmake -S . -B build-ninja -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-ninja
```

Si utilizas vcpkg o Conan, incluye también la opción de herramienta correspondiente de la [guía de instalación](./install).

## Falta stellarConfig.cmake {#config}

`find_package(stellar CONFIG REQUIRED)` necesita el prefijo instalado o una herramienta de gestión de dependencias. Verifica que hayas pasado `--toolchain` o `CMAKE_TOOLCHAIN_FILE` durante la **primera configuración**. En un proyecto con `FetchContent_MakeAvailable(stellar)` ya dispones del objetivo y puedes eliminar la llamada a `find_package`.

## El compilador no encuentra las cabeceras {#headers}

- **`ste/ste.hpp`**. Comprueba que el objetivo consumidor usa `target_link_libraries(demo PRIVATE stellar::stellar)` o que la ruta de inclusión contiene la carpeta `ste`.
- **`format` o `expected`**. Inspecciona la compilación con `cmake --build build --verbose`. Comprueba el modo C++23 y la biblioteca estándar seleccionada. Clang puede usar una versión de libstdc++ diferente de la que esperabas.

## Falta una función de la guía {#version}

Compila este programa con la misma configuración que tu aplicación para identificar qué cabeceras está usando.

```cpp
#include <ste/version.hpp>
#include <iostream>

int main() {
    std::cout << ste::kVersion << '\n';
}
```

Si aparece 0.1.0, revisa la revisión fijada en tu gestor de paquetes. El [avance de 0.3.0](./preview) mantiene los metadatos de 0.2.0 durante el desarrollo. Para verificar ese ejemplo, comprueba además el commit con `git -C stellar-preview rev-parse HEAD`.

## Una vista contiene texto inesperado {#views}

Una vista almacena una dirección y una longitud. Al destruir la cadena o al reasignar su búfer, la vista puede quedar colgante. Incluso sin reasignación, sobrescribir el texto cambia lo que se lee. Usa `SplitOwned` para conservar campos o copia la vista en un `std::string` antes de modificar el origen.

## La tarea termina con un error {#tasks}

| Síntoma | Comprobación |
| --- | --- |
| `no_state` | Comprueba si ya se consumió o movió el futuro o la tarea. |
| `operation_canceled` | Inspecciona el token y el momento de la solicitud de parada. |
| `Get()` no termina | Evita bloquear el hilo que debe reanudar al productor. Usa `co_await` en una corrutina. |
| Excepción al llamar a `get()` | Comprueba el callback. `TransformAsync` propaga su excepción después de reunir a los trabajadores. |

Consulta [trabajo en paralelo](./async) y [corrutinas](./tasks) para reproducir estos casos.
