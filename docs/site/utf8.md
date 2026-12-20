# Recorta texto UTF-8 por bytes

El campo de una etiqueta acepta cinco bytes. Cortar `café noir` después del cuarto byte conserva solo la primera mitad de la `é`. El receptor podría rechazar la etiqueta completa.

## 1. Calcula el espacio del sufijo {#step-1}

En UTF-8, `c`, `a` y `f` ocupan un byte cada una. La `é` precompuesta ocupa dos. Si el texto requiere recorte, `TruncateUtf8` descuenta el tamaño del sufijo del presupuesto antes de buscar un límite válido. Un sufijo mayor que todo el presupuesto se omite.

## 2. Verifica también los datos descartados {#step-2}

Usa este programa en el [proyecto inicial](./start). Los escapes hexadecimales fijan los bytes del ejemplo independientemente de la codificación del editor. El tipo de retorno es `std::expected<std::string, ste::Utf8Error>`.

<<< @/public/examples/utf8.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="utf8" />

Con cinco bytes quedan cuatro para el texto. Solo caben `caf` y el sufijo `!`, así que sobra un byte. Con seis caben `café!`. El último caso devuelve `InvalidInput` por el byte aislado `80`, incluso cuando está fuera del prefijo visible. Un sufijo mal codificado devuelve `InvalidSuffix`.

## Prueba una variación {#practice}

Pasa `""` como sufijo y un máximo de cinco. Ahora cabe `café`. Usa `Truncate` solo si un corte por bytes es aceptable.

Un punto de código es una unidad de Unicode. Varios puntos de código pueden formar un único grafema visible, como una letra con acento combinado. Consulta el [avance de TruncateGraphemes](./preview).
