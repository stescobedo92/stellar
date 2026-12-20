# Busca nombres parecidos

Alguien teclea `sensr` en el catálogo. Una comparación exacta no devuelve nada. Te interesa proponer artículos que requieran como máximo dos correcciones.

## 1. Decide qué cuenta como edición {#step-1}

La distancia de Levenshtein mide el mínimo de inserciones, eliminaciones y sustituciones para transformar un texto en otro. Stellar opera sobre **bytes**. En este ejemplo ASCII, insertar una `o` convierte `sensr` en `sensor`.

## 2. Descarta candidatos antes de ordenar {#step-2}

Guarda el código como `main.cpp` del [proyecto inicial](./start). `LevenshteinAtMost(a, b, k)` descarta primero las diferencias de longitud mayores que `k`. Después limita el cálculo a una banda de la matriz de distancias. Si supera el umbral devuelve `std::nullopt`.

<<< @/public/examples/search.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="search" />

`sensor` necesita una inserción y `sensors` dos. `sector` y `connector` quedan fuera. Un `optional` con distancia cero representa una coincidencia exacta, por lo que `if (edits)` también acepta el cero. El ejemplo conserva el orden del catálogo.

## Prueba una variación {#practice}

Cambia `2` por `1`. Solo quedará `sensor`. Si tu interfaz necesita ordenar todas las opciones, almacena los pares de distancia y nombre y ordénalos. Usa `LevenshteinDistance` para conocer la distancia sin límite.

Para comparar etiquetas con espacios irregulares, aplica la misma [normalización](./text) a la consulta y al catálogo.
