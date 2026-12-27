# Campos y enteros

Un lector de registros reutiliza su búfer en cada vuelta. Si guardas los campos como vistas y sobrescribes la línea, esas vistas pueden apuntar a datos distintos o dejar de ser válidas. Además, aceptar solo la parte numérica de `42kg` introduciría una cantidad con unidades en una columna de identificadores.

## 1. Elige quién conserva los bytes {#step-1}

| Función | Qué devuelve | Cuándo usarla |
| --- | --- | --- |
| `Split(s, sep)` | Vector de vistas | Necesitas acceder por índice mientras conservas `s`. |
| `SplitView(s, sep)` | Rango perezoso | Recorres los campos una vez y puedes detenerte pronto. |
| `SplitOwned(s, sep, n)` | Vector de cadenas independientes | Vas a reutilizar el búfer o enviar los campos a otra tarea. |

Con una entrada vacía, `Split` conserva un campo por defecto y `SplitView` produce cero. `SplitOwned` con un límite de cero siempre devuelve un vector vacío.

## 2. Comprueba el resultado de la conversión {#step-2}

En el [proyecto inicial](./start), usa `SplitOwned` con límite de tres. El último campo debe conservar `box|blue`. `TryParseInt<T>` devuelve `std::expected<T, ParseIntError>`. Comprueba el resultado antes de usar `*id` o `error()`.

<<< @/public/examples/records.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="records" />

Borrar `row` deja intactas las copias. `42kg` contiene un sufijo inesperado, `-1` no es válido para un entero sin signo y `256` supera el máximo de un `unsigned char` de 8 bits. Son tres errores diferentes y puedes informar de cada uno sin recurrir a excepciones.

## Prueba una variación {#practice}

Usa `ste::TryParseInt<unsigned>("ff", 16)` para obtener `255`. Si cambias la base a `1` recibirás `InvalidBase`. Se admiten bases de 2 a 36. No se descartan espacios ni se consume automáticamente el prefijo `0x`.

Para contar registros después de validarlos, consulta [agrupar y contar](./collections).
