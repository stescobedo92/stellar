# Build a report with StringBuilder

At the end of a batch you need a heading, a zero-padded total and a diagnostic line only when some rows were rejected. Building the output in pieces lets you decide when to compute each section.

## 1. Reserve capacity and append lines {#step-1}

`StringBuilder(80)` reserves capacity for at least 80 bytes. The initial length remains zero. `AppendLine` adds a newline and `AppendRepeated` repeats the separator. `AppendFormat` accepts `std::format` syntax. The field `{:03}` pads an integer with zeros to a minimum width of three.

## 2. Compute only what you print {#step-2}

Copy the program into the [starter project](./start). `AppendLineIf` takes a function that produces text. It only calls that function when there are rejections. `MoveToString` transfers the text to `saved` before clearing the buffer.

<<< @/public/examples/builder.cpp

## 3. Check the result {#step-3}

<RunOutput name="builder" />

The separator has 12 dashes and the value 23 appears as `023`. The final line appears because `rejected` is one. The report in `saved` survives clearing the builder.

## Try it yourself {#practice}

Set `rejected` to zero. The entire line disappears and the code skips computing `std::to_string(rejected)`. For text you already have, use `AppendIf`.

`View()` returns a borrowed view and `ToString()` on a persistent object returns a reference. To preserve the output across mutations, copy or transfer the string. See the [reference](./api#builder).
