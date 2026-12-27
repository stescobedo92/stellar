# Transporta bytes con Base64

Un campo de texto debe transportar tres bytes. El segundo es cero y una función que infiera el tamaño buscando un terminador podría descartar el resto. Base64 expresa la secuencia completa con caracteres ASCII.

## 1. Conserva el tamaño explícito {#step-1}

Construye el `std::string` con el puntero y la longitud. `"A\0B"` contiene una A, un byte nulo y una B. El constructor sin longitud se detendría en el cero.

## 2. Codifica y verifica el recorrido completo {#step-2}

En el [proyecto inicial](./start), codifica con `ToBase64`. `FromBase64` entrega un `std::optional<std::string>`. Comprueba que contiene un valor y que los bytes recuperados coinciden con la entrada.

<<< @/public/examples/encoding.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="encoding" />

`QQBC` se convierte de nuevo en tres bytes. `TQ=A` se rechaza porque el relleno aparece en una posición inválida. La versión 0.2.0 exige bloques completos, relleno final correcto y bits sobrantes en cero.

## Prueba una variación {#practice}

Prueba `TQ==` para recuperar `M`. Si el texto de entrada usa el alfabeto Base64URL, define la conversión adecuada en la frontera del protocolo.

Base64 es una codificación reversible. Cualquiera que reciba el texto puede leer los datos. El [RFC 4648](https://www.rfc-editor.org/rfc/rfc4648.html#section-4) describe el formato.
