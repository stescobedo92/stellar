# Stellar 0.3.0 preview

::: warning Under review
This page covers the [development PR](https://github.com/stescobedo92/stellar/pull/1) at [revision 9f4dbfb](https://github.com/stescobedo92/stellar/tree/9f4dbfb8816db56fd59285a476ecdcb8051f7a04). The six functions below are unavailable in stable 0.2.0. Their contracts may change.
:::

## 1. Set up an isolated trial {#setup}

A sales file contains regions with commas and fractional weights. You need to sum kilograms by region without accidentally splitting the name `"north, west"`. You also want to generate two paths and mask known values in a log.

Use a copy of the [starter project](./start) with its original `CMakeLists.txt`. Save the program from step 2 as `main.cpp`. These commands check out the preview in its own directory and tell `FetchContent` to use that local copy. The path to the checkout must be absolute.

```sh
git clone https://github.com/stescobedo92/stellar.git stellar-preview
git -C stellar-preview switch --detach 9f4dbfb8816db56fd59285a476ecdcb8051f7a04
cmake -S . -B build-preview -G Ninja -DCMAKE_BUILD_TYPE=Release "-DFETCHCONTENT_SOURCE_DIR_STELLAR=$PWD/stellar-preview"
cmake --build build-preview
```

## 2. Process sales {#sales}

<<< @/public/examples/preview.cpp

- **`ParseCsv`** preserves quoted fields, escaped double quotes and embedded newlines. It returns rows of owning strings or a `CsvError` with a zero-based byte offset. Check the column count of each row.
- **`TryParseFloat<T>`** reads complete decimals and exponents. The default type is `double`. It distinguishes invalid format, trailing text, range errors and non-finite values.
- **`AggregateBy`** copies the `0.0` seed for each key. The reducer can return a new value or update the existing one and return `void`. Here it sums weights without retaining vectors for each region.

## 3. Inspect the terminal {#output}

Run `./build-preview/demo` on Linux or macOS, or `.\build-preview\demo.exe` on Windows.

<RunOutput name="preview" />

- **`WhenAll`** collects future results in input order. It waits for all of them before propagating the first error in that order. Transfer named containers of exclusive futures with `std::move`.
- **`Redact`** replaces case-sensitive literal matches. Empty patterns are ignored and overlapping matches share a mask. The caller supplies each sensitive value. Encoded variants need separate patterns.
- **`TruncateGraphemes`** returns the first grapheme in this example. The letter `e` and its combining accent occupy three UTF-8 bytes. The algorithm follows [Unicode 18 segmentation rules](https://www.unicode.org/reports/tr29/tr29-49.html#Grapheme_Cluster_Boundaries) and validates the discarded bytes too.

## 4. Check the failures {#errors}

Replace `4.5` with `4.5kg`. The program exits with code 3 before adding the row. Remove the quotes around the first region and it exits with code 2 because the row now contains three columns. To return to the stable example, use the original build directory.
