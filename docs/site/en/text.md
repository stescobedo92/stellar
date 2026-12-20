# Names and paths

One field can have three names. A class needs `ClientOrderId`, a SQL column uses `client_order_id` and a URL needs `client-order-id`. Derive all three from the same input.

## 1. Separate words before converting {#step-1}

`NormalizeSpaces` reduces whitespace runs to one space. `ToPascalCase` uses those boundaries to capitalize the start of each word. Apply `ToSnakeLowerCase` to that identifier because it inserts underscores at lowercase-to-uppercase transitions.

## 2. Keep the words for the URL {#step-2}

Copy this file into the [starter project](./start). For the URL segment, call `ToSlug` on the words while the spaces are still present. The free function `ste::ToSlug(words)` produces the same result.

<<< @/public/examples/text.cpp

## 3. Check the result {#step-3}

<RunOutput name="text" />

The second line ends with `Id`. In 0.2.0, both `ToCamelCase` and `ToPascalCase` capitalize the first letter and lowercase the rest of each word. `ToSnakeLowerCase("MyXMLReader")` produces `my_xmlreader`. Consecutive capitals remain in one block.

## Try it yourself {#practice}

Try `"Café 42"`. `ToSlug` keeps ASCII letters, digits and hyphens, so the result is `caf-42`. Two titles can produce the same result. Include a stable ID when the route must be unique.

To preserve accents when shortening labels, see [UTF-8 limits](./utf8).
