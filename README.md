# Stellar

[Documentación en español](https://stescobedo92.github.io/stellar/) ·
[English documentation](https://stescobedo92.github.io/stellar/en/)

**Stellar** is a header-only C++23 library that provides a curated set of
professional string, collection, async, and text-building utilities under the
`ste::` namespace, designed for modern, high-performance applications.

The library uses byte-oriented string operations, owning and borrowed results,
and C++23 error types. The benchmark suite compares selected implementations
against regex and multi-pass alternatives.

```cpp
#include <ste/ste.hpp>

ste::str s{"  my AWESOME variable name  "};
auto name = s.NormalizeSpaces().ToPascalCase();   // → "MyAwesomeVariableName"
auto slug = ste::ToSlug("Hello, World! 100%");    // → "hello-world-100"
```

## Highlights

- **Namespace `ste::`** — every public symbol lives here.
- **Two calling styles** — free functions over `std::string_view` for peak
  performance, or fluent `ste::str` (a thin `std::string` subclass) for
  `.Method()` chaining.
- **Header-only**, C++23, no third-party runtime deps.
- **Zero regex** in hot paths — state machines for `NormalizeSpaces`, `ToSlug`,
  `StripTags`, `ReplaceAll`, etc.
- **Async tier** — both `std::future<T>` (Task-like) and a C++20 coroutine
  `ste::Task<T>` suitable for `co_await`.
- **GoogleTest** coverage for algorithms, ownership, concurrency, and error paths.
- **Google Benchmark** comparing naive C++ (regex / multi-pass) vs. the
  optimized `ste::` version.

## Planned for 0.3.0

These six functions are available in this development branch. The install
examples below still target the published 0.2.0 release.

```cpp
#include <array>
#include <ste/ste.hpp>

auto rows = ste::ParseCsv("north,1.5\nsouth,2\nnorth,3");
auto price = ste::TryParseFloat<double>(rows.value().front()[1]); // 1.5
auto totals = ste::AggregateBy(rows.value(),
    [](const auto& row) { return std::string_view(row[0]); }, 0.0,
    [](double sum, const auto& row) { return sum + ste::TryParseFloat(row[1]).value(); });
// totals.at("north") == 4.5

auto labels = ste::WhenAll(std::array{ste::ToSlugAsync("North Shop"),
                                     ste::ToSlugAsync("South Shop")}).get();
auto log = ste::Redact("user=Ada key=abc", {"Ada", "abc"}, "***");
auto initial = ste::TruncateGraphemes("e\xCC\x81lan", 1); // e with its combining accent
```

The example uses known input. Check the returned `std::expected` and field
counts before accessing data from external sources.

| API | Contract |
| --- | --- |
| `TryParseFloat<T>(text)` | Parses a complete, finite decimal with an optional exponent. The default type is `double`. Rejects whitespace, leading plus, trailing data, range errors, NaN and infinity. Returns `std::expected<T, ParseFloatError>`. |
| `ParseCsv(text, delimiter)` | Returns `std::expected<CsvRows, CsvError>` with owning strings. Handles doubled quotes, quoted line breaks, empty fields and CRLF, CR or LF records. The default delimiter is a comma. Empty input produces zero rows. Rows may differ in length. Errors include a zero-based byte offset. |
| `AggregateBy(range, key, seed, reduce)` | Returns an unordered map with one accumulator per key. A fresh copy of the seed starts each group. The reducer receives the accumulator and the item. It may return the next value or update the accumulator in place and return `void`. String-view keys are copied. |
| `WhenAll(futures)` | Move in a range of futures or pass shared futures. A single coordinator waits for all results in input order, including deferred work. Returns a future of a vector, or `std::future<void>` for void inputs. The first exception in input order propagates after all handles are processed. An invalid handle reports `std::future_error`. |
| `Redact(text, secrets, mask)` | Replaces exact, case-sensitive byte sequences. Accepts a single literal, a list or a span of string views. Overlapping matches share one mask. Empty patterns are ignored. The default mask is `[REDACTED]`. Only the supplied values are covered, so include any encoded variants that can appear in the log. |
| `TruncateGraphemes(text, limit)` | Returns up to `limit` extended grapheme clusters, preserving the original UTF-8 bytes. Invalid UTF-8 anywhere in the input returns `Utf8Error::InvalidInput`. Uses [Unicode 18.0 segmentation rules](https://www.unicode.org/reports/tr29/tr29-49.html#Grapheme_Cluster_Boundaries). |

`ste::str` also provides `TryParseFloat`, `ParseCsv`, `Redact` and `TruncateGraphemes`.
The [Unicode property table](include/ste/detail/grapheme_data.hpp) includes its
license and can be regenerated offline with [the generator](scripts/generate_graphemes.py).

## New in 0.2.0

```cpp
#include <ste/ste.hpp>

auto fields = ste::SplitOwned("42:one:two", ':', 2);   // {"42", "one:two"}
auto id = ste::TryParseInt<unsigned>(fields.front()); // expected<unsigned, ParseIntError>
auto title = ste::TruncateUtf8(fields.back(), 5, "!"); // "one:!"
auto distance = ste::LevenshteinAtMost("cat", "cut", 1); // optional containing 1
auto counts = ste::CountBy(fields, [](const auto& s) { return s.size(); });
auto sizes = ste::TransformAsync(fields, [](const auto& s) { return s.size(); }, 2).get();
```

| API | Contract |
| --- | --- |
| `SplitOwned(text, sep, max_parts)` | Copies fields, preserving empty ones. The last field holds the unsplit tail. The default is unlimited and zero returns no fields. |
| `TryParseInt<T>(text, base)` | Defaults to base 10. Requires full consumption, with no implicit whitespace, plus sign or base prefix. Distinguishes invalid base, invalid format, overflow and trailing characters. |
| `TruncateUtf8(text, max_bytes, suffix)` | Validates both strings, even discarded bytes. Returns `std::expected<std::string, Utf8Error>`. Keeps complete code points within the byte limit. Omits a suffix larger than the budget. Defaults to `"..."`. Grapheme clusters can span multiple code points. |
| `LevenshteinAtMost(a, b, k)` | Returns the exact byte edit distance through `k` and `std::nullopt` above it. Uses a diagonal band and early termination. |
| `CountBy(range, projection)` | Returns a frequency map with one counter per key. String-view keys are copied. |
| `TransformAsync(range, fn, limit, token)` | Returns a future of ordered results. Requires a positive worker limit and a copyable function accepting an item, optionally followed by a stop token. The external token defaults to an unstopped token. |

### Ownership, cancellation and validation

- `Left`, `Right`, `Split` and `SplitView` borrow storage. Keep it alive and unchanged.
  Temporary owning strings are rejected for these operations. Use `SplitOwned` when storing results.
  `Split` keeps one empty field for empty input by default. `SplitView` yields none.
- `StringBuilder::View()` and lvalue `ToString()` borrow the builder's buffer.
  Mutations may invalidate views. Use `MoveToString()` or rvalue `ToString()` to transfer ownership.
- `JoinAsync` and `TransformAsync` materialize input before launch, including copying
  `std::string_view` elements. Callers own the lifetime of pointers, custom views
  and references captured by callbacks. Async transforms copy string-view outputs.
  Each worker gets its own callable. Synchronize access to shared state.
- Stop requests prevent new work once observed. In-flight callbacks must cooperate.
  A worker exception requests cancellation and is rethrown by `get()` after joining.
  External cancellation reports `std::errc::operation_canceled` via `std::system_error`.
- `Task<T>` is eager, move-only and single-consumer. `Get()` and `co_await` consume
  the task. Empty or consumed tasks throw `std::future_error` on use. Do not
  share a task wrapper between consumers. `Get()` blocks, so use `co_await`
  on the thread responsible for resuming a suspended producer. Dropping a task
  detaches a pending producer. Its scheduler must still resume it to completion.
- `FromBase64` requires canonical RFC 4648 padding and zero unused bits.
  ASCII case conversions leave non-ASCII bytes intact. `Reverse` and `Truncate`
  operate on bytes. `MatchesPattern` searches for a substring. Use trusted
  patterns and bound input sizes. `StripTags` extracts text and offers no HTML
  sanitization guarantee.

## API

| Functions                                   |
|---------------------------------------------|
| `ste::ToCamelCase(sv)`                      |
| `ste::ToPascalCase(sv)`                     |
| `ste::ToSnakeLowerCase(sv)`                 |
| `ste::ToSnakeUpperCase(sv)`                 |
| `ste::ToKebabCase(sv)`                      |
| `ste::ToTitleCase(sv)`                      |
| `ste::MatchesPattern(sv, pattern)`          |
| `ste::RemoveCharacters(sv, chars...)`       |
| `ste::Reverse(sv)`                          |
| `ste::ToSlug(sv)`                           |
| `ste::CapitalizeWords(sv)`                  |
| `ste::NormalizeSpaces(sv)`                  |
| `ste::StripTags(sv)`                        |
| `ste::IsNullOrEmpty(sv)`                    |
| `ste::IsNullOrWhiteSpace(sv)`               |
| `ste::IsNumeric(sv)`                        |
| `ste::IsAlpha(sv)`                          |
| `ste::IsAlphanumeric(sv)`                   |
| `ste::EqualsIgnoreCase(a, b)`               |
| `ste::StartsWithIgnoreCase(s, prefix)`      |
| `ste::EndsWithIgnoreCase(s, suffix)`        |
| `ste::ContainsIgnoreCase(haystack, needle)` |
| `ste::TryParseInt<T>(sv, base)`             |
| `ste::TryParseFloat<T>(sv)`                 |
| `ste::ParseCsv(sv, delimiter)`              |
| `ste::Redact(sv, secrets, mask)`            |
| `ste::Truncate(sv, max_len, ellipsis)`      |
| `ste::TruncateUtf8(sv, max_bytes, suffix)`  |
| `ste::TruncateGraphemes(sv, limit)`         |
| `ste::PadLeft(sv, width, pad)`              |
| `ste::PadRight(sv, width, pad)`             |
| `ste::Repeat(sv, n)`                        |
| `ste::Left(sv, n)`                          |
| `ste::Right(sv, n)`                         |
| `ste::WordCount(sv)`                        |
| `ste::LineCount(sv)`                        |
| `ste::Split(sv, separator, keep_empty)`     |
| `ste::SplitView(sv, separator)`             |
| `ste::SplitOwned(sv, separator, max_parts)` |
| `ste::ReplaceAll(sv, from, to)`             |
| `ste::LevenshteinDistance(a, b)`            |
| `ste::LevenshteinAtMost(a, b, k)`           |
| `ste::ToBase64(sv)`                         |
| `ste::FromBase64(sv)`                       |
| `ste::Join(range, separator)`               |
| `ste::Join(range, formatter, separator)`    |
| `ste::AddNested(map, key, value)`           |
| `ste::Chunk(range, size)`                   |
| `ste::Partition(range, predicate)`          |
| `ste::DistinctBy(range, keyFn)`             |
| `ste::GroupBy(range, keyFn)`                |
| `ste::CountBy(range, keyFn)`                |
| `ste::AggregateBy(range, keyFn, seed, reduce)` |
| `ste::MinBy(range, projection)`             |
| `ste::MaxBy(range, projection)`             |
| `ste::ToDictionary(range, keyFn, valueFn)`  |
| `ste::ForEach(range, fn)`                   |
| `ste::Any(range, predicate)`                |
| `ste::All(range, predicate)`                |
| `ste::None(range, predicate)`               |
| `ste::StringBuilder::Append(s)`             |
| `ste::StringBuilder::AppendLine(s)`         |
| `ste::StringBuilder::AppendFormat(fmt, …)`  |
| `ste::StringBuilder::AppendRepeated(v, n)`  |
| `ste::StringBuilder::AppendFormatIf(cond, ifFn, elseFn)` |
| `ste::StringBuilder::AppendLineIf(cond, getter)`         |
| `ste::StringBuilder::AppendIf(cond, s)`     |
| `ste::StringBuilder::Insert(index, s)`      |
| `ste::StringBuilder::InsertJoin(index, range, formatter, sep)` |
| `ste::StringBuilder::Replace(from, to)`     |
| `ste::StringBuilder::Remove(start, count)`  |
| `ste::StringBuilder::Clear()`               |
| `ste::StringBuilder::MoveToString()`        |
| `ste::ToCamelCaseAsync(s)`                  |
| `ste::ToPascalCaseAsync(s)`                 |
| `ste::ToTitleCaseAsync(s)`                  |
| `ste::ToSlugAsync(s)`                       |
| `ste::JoinAsync(range, formatter, sep)`     |
| `ste::TransformAsync(range, fn, limit, token)` |
| `ste::WhenAll(futures)`                     |
| `ste::ToCamelCaseTask(s)`                   |
| `ste::ToPascalCaseTask(s)`                  |
| `ste::ToTitleCaseTask(s)`                   |
| `ste::Task<T>` (coroutine return type, awaitable) |

## Install

### vcpkg

Follow the [Git registry guide](registry/README.md) to pin the Stellar port
and install it in manifest mode. The package is available from this repository.

### Conan 2.x

From a checkout of this revision, build the package locally and run the bundled consumer.

```bash
conan profile detect   # only when there is no default profile
conan create . --no-remote -s compiler.cppstd=23
conan install --requires=stellar/0.2.0 --no-remote -s compiler.cppstd=23
```

### CMake FetchContent (no package manager)

```cmake
include(FetchContent)
FetchContent_Declare(stellar
    GIT_REPOSITORY https://github.com/stescobedo92/stellar.git
    GIT_TAG 7eb3dc479a7dcb81638cc5a76f77331dcfea2d60
)
FetchContent_MakeAvailable(stellar)
target_link_libraries(my_app PRIVATE stellar::stellar)
```

## Building

```bash
# From the stellar/ directory:
cmake --preset default
cmake --build --preset default -j

# Run tests
ctest --preset default

# Run benchmarks
./build/default/benchmarks/stellar_bench
```

Use CMake 3.25 or newer, Ninja, and a C++23 toolchain with `std::format`,
`std::expected`, `std::jthread`, and `std::stop_token` support. For Clang,
check the selected standard library as well as the compiler version.
Development targets are off by default when Stellar is included as a subproject.

### Maintainer checks

Run `python -B -m unittest discover -s scripts` and `python scripts/packages.py check`
in a full clone. Run `python -B scripts/test_registry.py /path/to/vcpkg` with a
bootstrapped vcpkg checkout for a clean registry install and consumer build.

Prepare the version in `CMakeLists.txt`, `conanfile.py` and `include/ste/version.hpp`
in a reviewed commit on `master`. Use the Release workflow with that version,
or push its corresponding new tag. The workflow validates the exact commit
and its source archive before publishing. Version tags are immutable.
Optional upstream submissions use narrowly scoped fork credentials. Refresh
the pinned Conan requirements with `uv pip compile --python-version 3.12
--universal --generate-hashes --no-header --no-annotate` against a file
containing the reviewed Conan version.

## Performance snapshot

The baseline implementations use `std::regex_replace`, multiple passes
or unreserved output buffers.

| Operation (≈200 B corpus)   | Naive C++   | ste::        | Speed-up |
|-----------------------------|-------------|--------------|----------|
| `NormalizeSpaces`           | ~11 µs      | ~0.25 µs     | ~40×     |
| `StripTags`                 | ~9 µs       | ~0.20 µs     | ~45×     |
| `ToSlug`                    | ~18 µs      | ~0.35 µs     | ~50×     |
| `ToPascalCase`              | ~0.6 µs     | ~0.15 µs     | ~4×      |
| `ReplaceAll("ipsum")`       | ~7 µs       | ~0.30 µs     | ~23×     |

These figures are illustrative. Run `stellar_bench` on your machine to measure performance.

## License

MIT — see [LICENSE](LICENSE).
