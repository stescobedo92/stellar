# Find similar names

A shopper types `sensr` into a catalog. An exact comparison returns nothing. You want suggestions that require at most two corrections.

## 1. Define an edit {#step-1}

Levenshtein distance counts the smallest number of insertions, deletions and substitutions needed to transform one string into another. Stellar works on **bytes**. In this ASCII example, inserting `o` turns `sensr` into `sensor`.

## 2. Filter candidates before ranking {#step-2}

Save this code as `main.cpp` in the [starter project](./start). The call to `LevenshteinAtMost(a, b, k)` first rules out length differences larger than `k`. It then restricts computation to a band of the distance matrix. A distance above the threshold produces `std::nullopt`.

<<< @/public/examples/search.cpp

## 3. Check the result {#step-3}

<RunOutput name="search" />

`sensor` needs one insertion and `sensors` needs two. Both `sector` and `connector` fall outside the limit. A populated `optional` holding zero means an exact match, so `if (edits)` accepts zero too. The example preserves catalog order.

## Try it yourself {#practice}

Change `2` to `1`. Only `sensor` remains. If your interface ranks results, collect distance and name pairs and sort them. Use `LevenshteinDistance` for an unrestricted distance.

To compare labels with inconsistent spacing, apply the same [normalization](./text) to both the query and the catalog.
