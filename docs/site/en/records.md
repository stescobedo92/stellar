# Fields and integers

A log reader reuses its buffer on every iteration. If you keep views of the fields and overwrite the line, those views may point to different data or become invalid. Accepting the numeric prefix of `42kg` would also put a quantity with units into an ID column.

## 1. Choose who owns the bytes {#step-1}

| Function | Result | When to use it |
| --- | --- | --- |
| `Split(s, sep)` | Vector of views | You need indexed access while keeping `s` alive. |
| `SplitView(s, sep)` | Lazy range | You scan fields once and may stop early. |
| `SplitOwned(s, sep, n)` | Vector of independent strings | You will reuse the buffer or hand fields to another task. |

On empty input, `Split` keeps one field by default and `SplitView` produces none. `SplitOwned` with a zero limit always returns an empty vector.

## 2. Check the conversion result {#step-2}

In the [starter project](./start), limit `SplitOwned` to three fields. The last field should preserve `box|blue`. The return type of `TryParseInt<T>` is `std::expected<T, ParseIntError>`. Check the result before using `*id` or `error()`.

<<< @/public/examples/records.cpp

## 3. Check the result {#step-3}

<RunOutput name="records" />

Clearing `row` leaves the copies intact. The value `42kg` has trailing text, `-1` has an invalid sign for an unsigned integer and `256` exceeds the maximum of an 8-bit `unsigned char`. You can report each error separately without exceptions.

## Try it yourself {#practice}

Use `ste::TryParseInt<unsigned>("ff", 16)` to obtain `255`. Change the base to `1` to receive `InvalidBase`. Valid bases range from 2 to 36. The parser does not discard whitespace or consume a `0x` prefix automatically.

To count records after validation, see [grouping and counting](./collections).
