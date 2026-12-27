# Avance de Stellar 0.3.0

::: warning Funciones en revisión
Esta página describe el [PR de desarrollo](https://github.com/stescobedo92/stellar/pull/1) en la [revisión 9f4dbfb](https://github.com/stescobedo92/stellar/tree/9f4dbfb8816db56fd59285a476ecdcb8051f7a04). Las seis funciones siguientes quedan fuera de la versión estable 0.2.0. Sus contratos pueden cambiar.
:::

## 1. Prepara una prueba aislada {#setup}

Un archivo de ventas incluye regiones con comas y pesos con decimales. Hay que sumar los kilogramos por región sin separar por accidente el nombre `"north, west"`. También queremos generar dos rutas y ocultar valores conocidos en el registro de actividad.

Usa una copia del [proyecto inicial](./start) con su `CMakeLists.txt` original. Guarda el programa del paso 2 como `main.cpp`. Estos comandos seleccionan la revisión de prueba en otra carpeta y hacen que `FetchContent` utilice esa copia local. La ruta de la copia debe ser absoluta.

```sh
git clone https://github.com/stescobedo92/stellar.git stellar-preview
git -C stellar-preview switch --detach 9f4dbfb8816db56fd59285a476ecdcb8051f7a04
cmake -S . -B build-preview -G Ninja -DCMAKE_BUILD_TYPE=Release "-DFETCHCONTENT_SOURCE_DIR_STELLAR=$PWD/stellar-preview"
cmake --build build-preview
```

## 2. Procesa las ventas {#sales}

<<< @/public/examples/preview.cpp

- **`ParseCsv`** conserva campos entre comillas, comillas dobles escapadas y saltos dentro de un campo. Devuelve filas con cadenas propias o `CsvError` con posición en bytes desde cero. Verifica la cantidad de columnas de cada fila.
- **`TryParseFloat<T>`** lee decimales y exponentes completos. El tipo predeterminado es `double`. Distingue errores de formato, texto sobrante, valores fuera de rango y valores no finitos.
- **`AggregateBy`** crea un acumulador por clave copiando la semilla `0.0`. El reductor puede devolver un valor nuevo o modificar el anterior y devolver `void`. Aquí suma pesos sin retener vectores por región.

## 3. Revisa la terminal {#output}

Ejecuta `./build-preview/demo` en Linux o macOS, o `.\build-preview\demo.exe` en Windows.

<RunOutput name="preview" />

- **`WhenAll`** recoge los resultados de los futuros en su orden de entrada. Espera a todos antes de propagar el primer error en ese orden. Transfiere futuros exclusivos con `std::move` si están en una variable.
- **`Redact`** sustituye coincidencias literales que distinguen mayúsculas. Los patrones vacíos se ignoran y las coincidencias superpuestas comparten máscara. El llamador debe indicar cada valor sensible. Una variante codificada necesita su propio patrón.
- **`TruncateGraphemes`** devuelve el primer grafema en este ejemplo. La letra `e` y su acento combinado ocupan tres bytes en UTF-8. El algoritmo sigue las [reglas de Unicode 18](https://www.unicode.org/reports/tr29/tr29-49.html#Grapheme_Cluster_Boundaries) y valida también los bytes descartados.

## 4. Comprueba los errores {#errors}

Cambia `4.5` por `4.5kg`. El programa termina con código 3 antes de sumar la fila. Quita las comillas de la primera región y terminará con código 2 porque habrá tres columnas. Para volver al ejemplo estable usa el directorio de compilación original.
