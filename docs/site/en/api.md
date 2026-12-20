# API index · 0.2.0

Include `<ste/ste.hpp>` or select a module below. Prefix free functions with `ste::`. In the tables, `s` is a `std::string_view` and `range` is an input range. A view borrows its underlying storage. Keep the source alive and unchanged while reading it.

`ste::str` derives from `std::string` and offers chainable methods. For instance, `ste::str("hello world").ToSlug()` and `ste::ToSlug("hello world")` produce the same text. Use `ste::kVersion` from `ste/version.hpp` to inspect the version.

## Text and case conversion {#text}

[ste/strings.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/strings.hpp) · [Worked example](./text)

| Operation | Behavior |
| --- | --- |
| `ToCamelCase(s)`<br>`ToPascalCase(s)` | Capitalize every word and remove whitespace. Both turn `hello world` into `HelloWorld` in 0.2.0. |
| `ToSnakeLowerCase(s)`<br>`ToSnakeUpperCase(s)` | Insert `_` at lowercase-to-uppercase boundaries. Normalize names containing spaces first. |
| `ToKebabCase(s)`<br>`ToSlug(s)` | The first separates words with hyphens. The second filters characters to lowercase ASCII letters, digits and hyphens. |
| `ToTitleCase(s)`<br>`CapitalizeWords(s)` | The former recognizes ASCII whitespace including tabs and line breaks. The latter uses literal spaces. Both preserve separators. |
| `NormalizeSpaces(s)`<br>`StripTags(s)` | Collapse whitespace or remove text between `<` and `>`. Use `StripTags` for simple text extraction. It cannot guarantee safe HTML. |
| `RemoveCharacters(s, chars)`<br>`ReplaceAll(s, from, to)` | Remove bytes in a set or replace non-overlapping matches. An empty search string leaves the input unchanged. |
| `Reverse(s)`<br>`Repeat(s, n)` | Reverse bytes or repeat the text. `Repeat` checks output size and may throw `std::length_error`. |
| `PadLeft(s, width, pad)`<br>`PadRight(s, width, pad)` | Pad to a minimum width in bytes. The default fill character is a space. |
| `Truncate(s, n, suffix)`<br>`TruncateUtf8(s, n, suffix)` | Byte limit with default suffix `...`. The UTF-8 variant preserves code points and returns `expected<string, Utf8Error>`. |

## Predicates and comparisons {#checks}

[ste/strings.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/strings.hpp) · [Worked example](./search)

| Operation | Behavior |
| --- | --- |
| `IsNullOrEmpty(s)`<br>`IsNullOrWhiteSpace(s)` | Detect zero length or only ASCII whitespace. Represent missing text with an empty view. Avoid null pointers. |
| `IsNumeric(s)`<br>`IsAlpha(s)`<br>`IsAlphanumeric(s)` | Require nonempty input. Accept digits, ASCII letters or both, respectively. |
| `EqualsIgnoreCase(a, b)`<br>`ContainsIgnoreCase(a, b)` | Compare entire strings or search for a substring ignoring ASCII case. |
| `StartsWithIgnoreCase(s, prefix)`<br>`EndsWithIgnoreCase(s, suffix)` | Check prefixes and suffixes with the same ASCII rule. |
| `MatchesPattern(s, pattern)` | Uses `std::regex_search`. Empty input or pattern throws `invalid_argument`. Invalid patterns can throw `regex_error`. Use trusted patterns and bound input size. |
| `WordCount(s)`<br>`LineCount(s)` | Count whitespace-delimited words or lines. For nonempty text the line count is one plus the number of `\n` bytes. |
| `LevenshteinDistance(a, b)`<br>`LevenshteinAtMost(a, b, k)` | Compute edit distance in bytes. The bounded version returns `nullopt` above `k`. |

## Fields and conversions {#fields}

[ste/strings.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/strings.hpp) · [Worked example](./records)

| Operation | Behavior |
| --- | --- |
| `Left(s, n)`<br>`Right(s, n)` | Borrow up to `n` bytes from the beginning or end. |
| `Split(s, sep, keep_empty)`<br>`SplitView(s, sep)` | Return borrowed views as a vector or lazy range. `Split` keeps empty fields by default. |
| `SplitOwned(s, sep, max_parts)` | Each field owns its text. The last holds the unsplit tail. There is no limit by default. |
| `TryParseInt<T>(s, base)` | Returns `expected<T, ParseIntError>`. The default base is 10. Distinguishes base, format, range and trailing character errors. |
| `ToBase64(s)`<br>`FromBase64(s)` | Encode bytes or return an optional decoded string after canonical validation. |
| `Join(range, sep)`<br>`Join(range, formatter, sep)` | Join strings or numbers in order. For other types provide a formatter returning text. The default separator is empty. |

## Collections {#collections}

[ste/collections.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/collections.hpp) · [Worked example](./collections)

| Operation | Behavior |
| --- | --- |
| `AddNested(map, key, value)` | Creates the nested collection if missing and adds an element. Mutates the map. |
| `Chunk(range, size)`<br>`Partition(range, pred)` | Create batches of at most `size` elements or two vectors split by predicate. A zero size yields no batches. |
| `DistinctBy(range, key)`<br>`ToDictionary(range, key, value)` | Keep the first occurrence per key. The former returns a vector and the latter an unordered map. |
| `GroupBy(range, key)`<br>`CountBy(range, key)` | Map each key to a vector of elements or a count. Keys of type `string_view` are copied into strings. |
| `MinBy(range, projection)`<br>`MaxBy(range, projection)` | Return the first element at the extreme value. Empty input yields `nullopt`. |
| `ForEach(range, fn)` | Applies the function to each item. It can modify elements if the range permits it. |
| `Any(range, pred)`<br>`All(range, pred)`<br>`None(range, pred)` | Short-circuit when the answer is known. For empty input they return `false`, `true` and `true` respectively. |

## StringBuilder {#builder}

[ste/string_builder.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/string_builder.hpp) · [Worked example](./builder)

| Operation | Behavior |
| --- | --- |
| `Append(value)`<br>`AppendLine(text)`<br>`AppendRepeated(value, n)` | Append text, a line or repeated data. `AppendLine()` adds just a newline. |
| `AppendFormat(fmt, args...)`<br>`AppendFormatIf(cond, yes, no)` | Format values or call the selected function with the builder as argument. The second function is optional. |
| `AppendIf(cond, text)`<br>`AppendLineIf(cond, getter)` | Append only when the condition holds. The line getter is evaluated lazily. |
| `Insert(index, text)`<br>`InsertJoin(index, range, sep)` | Insert at a byte index. `InsertJoin` accepts an optional formatter before the separator. |
| `Replace(from, to)`<br>`Remove(start, count)` | Replace matches or erase bytes. A starting index beyond the end throws `out_of_range`. |
| `View()`<br>`ToString()`<br>`MoveToString()` | Borrowed view, const reference on lvalues and ownership transfer, respectively. On temporaries `ToString()` returns an owning string. |
| `Length()`<br>`Empty()`<br>`Reserve(n)`<br>`Clear()` | Read byte length or emptiness, reserve capacity or clear the contents. |

## Futures and coroutines {#async}

[ste/async.hpp](https://github.com/stescobedo92/stellar/blob/v0.2.0/include/ste/async.hpp) · [Worked example](./async)

| Operation | Behavior |
| --- | --- |
| `ToCamelCaseAsync`<br>`ToPascalCaseAsync`<br>`ToTitleCaseAsync`<br>`ToSlugAsync` | Take a string and return a `std::future<std::string>`. Retrieve the value with `get()`. |
| `JoinAsync(range, formatter, sep)` | Materializes values or futures and joins text in order. Transfer exclusive futures with `std::move`. |
| `TransformAsync(range, fn, limit, token)` | Returns a future of ordered results. The limit must be positive. The stop token is optional. |
| `ToCamelCaseTask`<br>`ToPascalCaseTask`<br>`ToTitleCaseTask` | Return `Task<std::string>`. Coroutines start eagerly and may finish on the current thread. |
| `Task<T>`<br>`Ready()`<br>`Get()`<br>`co_await` | Check readiness with `Ready()`. Both blocking `Get()` and suspension-aware `co_await` consume the task. A second read throws `future_error`. |
