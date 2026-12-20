# Índice de la API · 0.2.0

Incluye `<ste/ste.hpp>` o elige un módulo. Añade `ste::` a las funciones libres. En las tablas, `s` representa un `std::string_view` y `range` un rango de entrada. Una vista toma prestado el almacenamiento del origen. Mantén ese origen vivo y sin cambios mientras la lees.

`ste::str` deriva de `std::string` y ofrece métodos encadenables. Por ejemplo, `ste::str("hello world").ToSlug()` y `ste::ToSlug("hello world")` producen el mismo texto. Consulta la versión mediante `ste::kVersion` de `ste/version.hpp`.

## Texto y estilos {#text}

[ste/strings.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/strings.hpp) · [Ejemplo práctico](./text)

| Operación | Comportamiento |
| --- | --- |
| `ToCamelCase(s)`<br>`ToPascalCase(s)` | Capitalizan cada palabra y eliminan los espacios. Ambas producen `HelloWorld` a partir de `hello world` en 0.2.0. |
| `ToSnakeLowerCase(s)`<br>`ToSnakeUpperCase(s)` | Insertan `_` en los cambios de minúscula a mayúscula. Normaliza antes los nombres con espacios. |
| `ToKebabCase(s)`<br>`ToSlug(s)` | La primera separa palabras con guiones. La segunda filtra caracteres y conserva letras ASCII en minúsculas, dígitos y guiones. |
| `ToTitleCase(s)`<br>`CapitalizeWords(s)` | La primera reconoce espacios ASCII, tabulaciones y saltos. La segunda usa el espacio literal. Conservan los separadores. |
| `NormalizeSpaces(s)`<br>`StripTags(s)` | Compactan espacios o eliminan texto entre `<` y `>`. `StripTags` sirve para extraer texto simple y no garantiza que HTML sea seguro. |
| `RemoveCharacters(s, chars)`<br>`ReplaceAll(s, from, to)` | Eliminan bytes de un conjunto o sustituyen coincidencias sin solapamiento. Un patrón de reemplazo vacío conserva la entrada. |
| `Reverse(s)`<br>`Repeat(s, n)` | Invierten los bytes o repiten el texto. `Repeat` comprueba el tamaño de salida y puede lanzar `std::length_error`. |
| `PadLeft(s, width, pad)`<br>`PadRight(s, width, pad)` | Rellenan hasta el ancho mínimo en bytes. El carácter por defecto es un espacio. |
| `Truncate(s, n, suffix)`<br>`TruncateUtf8(s, n, suffix)` | Límite en bytes, sufijo predeterminado `...`. La variante UTF-8 conserva puntos de código y devuelve `expected<string, Utf8Error>`. |

## Pruebas y comparaciones {#checks}

[ste/strings.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/strings.hpp) · [Ejemplo práctico](./search)

| Operación | Comportamiento |
| --- | --- |
| `IsNullOrEmpty(s)`<br>`IsNullOrWhiteSpace(s)` | Detectan longitud cero o solo espacios ASCII. Usa una vista vacía para indicar ausencia. Evita punteros nulos. |
| `IsNumeric(s)`<br>`IsAlpha(s)`<br>`IsAlphanumeric(s)` | Exigen al menos un byte. Admiten dígitos, letras ASCII o ambos, respectivamente. |
| `EqualsIgnoreCase(a, b)`<br>`ContainsIgnoreCase(a, b)` | Comparación completa o búsqueda de subcadena sin distinguir mayúsculas ASCII. |
| `StartsWithIgnoreCase(s, prefix)`<br>`EndsWithIgnoreCase(s, suffix)` | Comprueban prefijos o sufijos con la misma regla ASCII. |
| `MatchesPattern(s, pattern)` | Usa `std::regex_search`. Una entrada o patrón vacío lanza `invalid_argument`. Un patrón incorrecto puede lanzar `regex_error`. Usa patrones de confianza y acota el tamaño de entrada. |
| `WordCount(s)`<br>`LineCount(s)` | Cuentan palabras delimitadas por espacios en blanco o líneas. Para texto no vacío, las líneas son uno más el número de `\n`. |
| `LevenshteinDistance(a, b)`<br>`LevenshteinAtMost(a, b, k)` | Calculan ediciones por byte. La variante acotada devuelve `nullopt` cuando supera `k`. |

## Campos y conversiones {#fields}

[ste/strings.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/strings.hpp) · [Ejemplo práctico](./records)

| Operación | Comportamiento |
| --- | --- |
| `Left(s, n)`<br>`Right(s, n)` | Prestan hasta `n` bytes del comienzo o final de la cadena. |
| `Split(s, sep, keep_empty)`<br>`SplitView(s, sep)` | Devuelven vistas prestadas mediante vector o rango perezoso. `Split` conserva campos vacíos por defecto. |
| `SplitOwned(s, sep, max_parts)` | Cada campo posee su texto. El último contiene el resto sin dividir. Por defecto no hay límite. |
| `TryParseInt<T>(s, base)` | Devuelve `expected<T, ParseIntError>`. La base por defecto es 10. Distingue base, formato, rango y caracteres sobrantes. |
| `ToBase64(s)`<br>`FromBase64(s)` | Codifican bytes o devuelven una cadena opcional al validar el formato canónico. |
| `Join(range, sep)`<br>`Join(range, formatter, sep)` | Unen cadenas o números en orden. Para otros tipos usa un formateador que produzca texto. El separador predeterminado es vacío. |

## Colecciones {#collections}

[ste/collections.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/collections.hpp) · [Ejemplo práctico](./collections)

| Operación | Comportamiento |
| --- | --- |
| `AddNested(map, key, value)` | Crea la colección anidada cuando falta y añade un elemento. Modifica el mapa. |
| `Chunk(range, size)`<br>`Partition(range, pred)` | Crean lotes de hasta `size` elementos o dos vectores según el predicado. El tamaño cero devuelve cero lotes. |
| `DistinctBy(range, key)`<br>`ToDictionary(range, key, value)` | Conservan la primera aparición de cada clave. La primera devuelve un vector y la segunda un mapa sin orden. |
| `GroupBy(range, key)`<br>`CountBy(range, key)` | Cada clave se asocia a un vector de elementos o a un contador. Las claves `string_view` se copian a cadenas. |
| `MinBy(range, projection)`<br>`MaxBy(range, projection)` | Devuelven el primer elemento con el valor extremo. La entrada vacía produce `nullopt`. |
| `ForEach(range, fn)` | Aplica la función a cada elemento. Puede modificar elementos si el rango lo permite. |
| `Any(range, pred)`<br>`All(range, pred)`<br>`None(range, pred)` | Se detienen al conocer la respuesta. Para un rango vacío devuelven `false`, `true` y `true`, respectivamente. |

## StringBuilder {#builder}

[ste/string_builder.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/string_builder.hpp) · [Ejemplo práctico](./builder)

| Operación | Comportamiento |
| --- | --- |
| `Append(value)`<br>`AppendLine(text)`<br>`AppendRepeated(value, n)` | Agregan texto, una línea o repeticiones. `AppendLine()` añade únicamente un salto. |
| `AppendFormat(fmt, args...)`<br>`AppendFormatIf(cond, yes, no)` | Aplica formato o ejecuta la función elegida con el constructor como argumento. La segunda función es opcional. |
| `AppendIf(cond, text)`<br>`AppendLineIf(cond, getter)` | Añaden contenido si se cumple la condición. El productor de línea se evalúa de forma diferida. |
| `Insert(index, text)`<br>`InsertJoin(index, range, sep)` | Insertan por índice de byte. `InsertJoin` permite un formateador antes del separador. |
| `Replace(from, to)`<br>`Remove(start, count)` | Reemplazan coincidencias o eliminan bytes. Un índice de inicio mayor que la longitud lanza `out_of_range`. |
| `View()`<br>`ToString()`<br>`MoveToString()` | Vista prestada, referencia constante en objetos persistentes y transferencia de propiedad, respectivamente. `ToString()` sobre temporales devuelve una cadena. |
| `Length()`<br>`Empty()`<br>`Reserve(n)`<br>`Clear()` | Consulta longitud en bytes o vacío, reserva capacidad o elimina el contenido. |

## Futuros y corrutinas {#async}

[ste/async.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/async.hpp) · [Ejemplo práctico](./async)

| Operación | Comportamiento |
| --- | --- |
| `ToCamelCaseAsync`<br>`ToPascalCaseAsync`<br>`ToTitleCaseAsync`<br>`ToSlugAsync` | Reciben una cadena y devuelven `std::future<std::string>`. Recupera el valor con `get()`. |
| `JoinAsync(range, formatter, sep)` | Materializa valores o futuros y une el texto en orden. Transfiere los futuros exclusivos con `std::move`. |
| `TransformAsync(range, fn, limit, token)` | Devuelve un futuro con resultados ordenados. El límite debe ser positivo. Token de parada opcional. |
| `ToCamelCaseTask`<br>`ToPascalCaseTask`<br>`ToTitleCaseTask` | Devuelven `Task<std::string>`. Las corrutinas comienzan inmediatamente y pueden completarse en el hilo actual. |
| `Task<T>`<br>`Ready()`<br>`Get()`<br>`co_await` | `Ready()` permite consultar el estado. `Get()` bloquea y consume. `co_await` permite suspender y también consume. Un segundo consumo lanza `future_error`. |
