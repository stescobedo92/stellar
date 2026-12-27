# Group and count orders

A client retries a submission and one order appears twice. Another order has zero units. Your regional count must handle both cases and keep the first occurrence of each ID.

## 1. Choose the operation order {#step-1}

`DistinctBy` keeps the first element for each key. `Partition` produces two vectors in original order. The first contains matching elements. If the first row for an ID may be invalid and a later one valid, filter before deduplicating to prefer the first valid record.

## 2. Choose what to retain {#step-2}

Compile this program in the [starter project](./start). `CountBy` keeps one counter per region. The member pointer `&Order::region` selects the key. If you also need each region's orders, `GroupBy` stores a vector per group. `MaxBy` returns the whole order inside an `optional`.

<<< @/public/examples/collections.cpp

## 3. Check the result {#step-3}

<RunOutput name="collections" />

Five rows yield four distinct IDs. The zero-unit row is rejected. There are two valid orders in `north` and one in `south`. Order 11 has seven units. `Chunk(valid, 2)` produces one batch of two and another of one.

## Try it yourself {#practice}

Change the predicate to `o.units > 10`. Before running, replace `counts.at("north")` and `counts.at("south")` with lookups using `find` or `contains`. A missing key makes `at` throw `std::out_of_range`. An empty range makes `MaxBy` return `std::nullopt`.

For a readable report based on these metrics, see [StringBuilder](./builder).
