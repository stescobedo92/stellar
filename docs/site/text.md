# Nombres y rutas

Un mismo campo puede tener tres nombres. Una clase necesita `ClientOrderId`, una columna SQL utiliza `client_order_id` y una ruta web requiere `client-order-id`. Conviene generar los tres desde la misma entrada.

## 1. Separa las palabras antes de convertir {#step-1}

`NormalizeSpaces` convierte las secuencias de espacios en un solo espacio. `ToPascalCase` utiliza esos límites para formar palabras con mayúscula inicial. Aplica `ToSnakeLowerCase` a ese identificador, pues inserta guiones bajos en las transiciones de minúscula a mayúscula.

## 2. Conserva el texto para la URL {#step-2}

Copia este archivo al [proyecto inicial](./start). Para el segmento de URL llama a `ToSlug` sobre las palabras, antes de perder sus espacios. Puedes obtener el mismo resultado con la función libre `ste::ToSlug(words)`.

<<< @/public/examples/text.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="text" />

La segunda línea termina en `Id`. En 0.2.0, tanto `ToCamelCase` como `ToPascalCase` ponen en mayúscula la primera letra y pasan el resto de cada palabra a minúsculas. `ToSnakeLowerCase("MyXMLReader")` produce `my_xmlreader`. El algoritmo mantiene los acrónimos consecutivos en un mismo bloque.

## Prueba una variación {#practice}

Prueba `"Café 42"`. `ToSlug` conserva letras ASCII, dígitos y guiones, por lo que el resultado es `caf-42`. Dos títulos diferentes pueden dar el mismo resultado. Incluye un ID estable si la ruta debe ser única.

Para conservar acentos al recortar etiquetas, sigue con [límites de UTF-8](./utf8).
