# Tu primer programa

Tu catálogo recibe el título `"  Solar   Panel  42!  "`. La interfaz necesita un nombre legible y el enrutador necesita una ruta. Si cada pantalla trata los espacios y la puntuación de forma distinta, el mismo producto acaba con dos direcciones.

Vamos a generar ambos valores a partir de una sola cadena y a comprobar el resultado. Usaremos [Stellar 0.2.0](https://github.com/stescobedo92/stellar/releases/tag/v0.2.0).

## 1. Prepara el entorno {#requirements}

Necesitas CMake 3.25 o posterior, Ninja y un compilador con biblioteca estándar de C++23. En Windows abre **Developer PowerShell for VS** con las herramientas de C++. En Linux puedes usar GCC 13 o posterior con su versión de libstdc++. En macOS la configuración probada usa GCC 15 y G++ 15.

```sh
cmake --version
ninja --version
mkdir stellar-demo
cd stellar-demo
```

El primer paso de configuración requiere acceso a GitHub. Si ya tienes un gestor de paquetes, consulta [las otras formas de instalación](./install).

## 2. Conecta Stellar con CMake {#cmake}

Guarda este archivo como `CMakeLists.txt` dentro de `stellar-demo`.

<<< @/public/examples/CMakeLists.txt

<a href="/stellar/examples/CMakeLists.txt" download>Descargar CMakeLists.txt</a>

`FetchContent` descarga el archivo adjunto de la versión y verifica su SHA-512. `stellar::stellar` transmite al ejecutable la ruta de las cabeceras y el requisito de C++23. La biblioteca se compila con tu programa en cada unidad que la incluye. No tienes que distribuir una DLL de Stellar.

## 3. Escribe el programa {#main}

Crea `main.cpp` junto a `CMakeLists.txt`. La cabecera `ste/ste.hpp` expone los módulos de la biblioteca bajo el espacio de nombres `ste`.

<<< @/public/examples/hello.cpp

- `ste::str` extiende `std::string` con métodos que puedes encadenar.
- `NormalizeSpaces()` recorta espacios en los extremos y reduce cada secuencia interna a un espacio. Guarda el resultado en `clean`. El título original se conserva.
- `ToSlug()` transforma el texto en un segmento de URL. En este caso, pasa las letras ASCII a minúsculas, cambia los espacios por guiones y descarta el signo de admiración.

## 4. Compila y ejecuta {#build}

Desde `stellar-demo` elige la pestaña de tu sistema. Al cambiar de compilador usa una carpeta de compilación nueva.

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

La primera línea es el título visible. La segunda es la ruta. Cambia `42!` por `43?`, vuelve a ejecutar `cmake --build build` y abre el ejecutable. La ruta debe terminar en `solar-panel-43`.

## 5. Reutiliza el proyecto {#reuse}

En cada guía estable puedes descargar el archivo C++, guardarlo como `main.cpp` y repetir el paso 4. Las capturas muestran la salida de GCC 15.2 en Linux. También comprobamos los mismos bytes de salida con MSVC en Windows, tras normalizar los saltos de línea.

Continúa con el [ejemplo completo de procesamiento de eventos](./pipeline). Si la compilación falla, consulta [diagnóstico de errores](./troubleshooting).
