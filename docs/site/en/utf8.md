# Fit UTF-8 text into a byte limit

A label field accepts five bytes. Cutting `café noir` after byte four keeps only the first half of `é`. A receiver could reject the entire label.

## 1. Budget for the suffix {#step-1}

In UTF-8, `c`, `a` and `f` occupy one byte each. The precomposed `é` takes two. When truncation is needed, `TruncateUtf8` subtracts the suffix size before finding a valid boundary. It omits a suffix larger than the entire budget.

## 2. Validate the discarded bytes too {#step-2}

Use this program in the [starter project](./start). Hex escapes fix the example bytes regardless of editor encoding. The return type is `std::expected<std::string, ste::Utf8Error>`.

<<< @/public/examples/utf8.cpp

## 3. Check the result {#step-3}

<RunOutput name="utf8" />

A five-byte limit leaves four for the text. Only `caf` fits before `!`, leaving one byte unused. Six bytes fit `café!`. The last case returns `InvalidInput` for an isolated `80` byte even though it falls beyond the visible prefix. A malformed suffix produces `InvalidSuffix`.

## Try it yourself {#practice}

Pass `""` as the suffix with a five-byte limit. Now `café` fits. Use `Truncate` only if a raw byte cut is acceptable.

A code point is a unit of Unicode. Several code points can form one visible grapheme, such as a letter with a combining accent. See the [TruncateGraphemes preview](./preview).
