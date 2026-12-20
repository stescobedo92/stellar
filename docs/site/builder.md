# Crea un informe con StringBuilder

Al terminar un lote necesitas un encabezado, una cifra con ceros a la izquierda y una línea de incidencias solo cuando hubo rechazos. Construir el texto por partes permite decidir cuándo calcular cada sección.

## 1. Reserva espacio y añade líneas {#step-1}

`StringBuilder(80)` reserva capacidad para al menos 80 bytes. La longitud inicial sigue siendo cero. `AppendLine` añade un salto de línea y `AppendRepeated` repite el separador. `AppendFormat` acepta formatos de `std::format`. El campo `{:03}` rellena un entero con ceros hasta un ancho mínimo de tres.

## 2. Calcula solo lo que vas a imprimir {#step-2}

Copia el programa al [proyecto inicial](./start). `AppendLineIf` recibe una función que produce texto. Solo la ejecuta si hay rechazos. `MoveToString` transfiere el texto a `saved` antes de limpiar el búfer.

<<< @/public/examples/builder.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="builder" />

Aparecen 12 guiones y el valor 23 se muestra como `023`. La última línea existe porque `rejected` vale uno. `saved` conserva el informe aunque se limpie el constructor.

## Prueba una variación {#practice}

Cambia `rejected` a cero. Desaparece la línea completa y se evita calcular `std::to_string(rejected)`. Para un literal ya disponible puedes usar `AppendIf`.

`View()` devuelve una vista prestada y `ToString()` sobre un objeto persistente devuelve una referencia. Si necesitas que el resultado sobreviva a los cambios, crea una copia o transfiere la cadena. Consulta la [referencia](./api#builder).
