# Agrupa y cuenta pedidos

Un cliente reintenta el envío y un pedido aparece dos veces. Además recibes un pedido sin unidades. El conteo regional debe excluir ambos casos y conservar la primera aparición de cada ID.

## 1. Fija el orden de las operaciones {#step-1}

`DistinctBy` conserva el primer elemento por clave. `Partition` produce dos vectores en el orden original. El primero contiene los que cumplen el predicado. Si el primer registro de un ID pudiera ser inválido y el segundo correcto, filtra antes de eliminar duplicados para dar prioridad al primer registro válido.

## 2. Elige el resultado que necesitas {#step-2}

En el [proyecto inicial](./start), compila este programa. `CountBy` mantiene un contador por región. `&Order::region` selecciona el miembro que sirve de clave. Si también necesitas los pedidos de cada región, `GroupBy` guarda un vector por grupo. `MaxBy` devuelve el pedido completo dentro de un `optional`.

<<< @/public/examples/collections.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="collections" />

De cinco filas quedan cuatro ID distintos. Se rechaza una fila con cero unidades. Hay dos pedidos válidos en `north` y uno en `south`. El ID 11 tiene siete unidades. `Chunk(valid, 2)` forma dos lotes de dos y un pedido respectivamente.

## Prueba una variación {#practice}

Cambia el predicado a `o.units > 10`. Antes de ejecutar, sustituye `counts.at("north")` y `counts.at("south")` por consultas con `find` o `contains`. Si una clave no existe, `at` lanza `std::out_of_range`. Un rango vacío hace que `MaxBy` devuelva `std::nullopt`.

Para generar una salida legible con esas métricas, consulta [StringBuilder](./builder).
