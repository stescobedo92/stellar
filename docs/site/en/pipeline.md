# From records to a report

A warehouse service sends lines in the form `id|state`. An ID may be corrupt, and two devices may spell the same state with different capitalization. The report must count valid orders and record discarded lines so errors stay visible in the total.

## 1. Define the input contract {#step-1}

Each line must have two fields. The decimal ID must fit in an `unsigned`. After normalizing whitespace, the state must match `ready` or `hold` using an ASCII case-insensitive comparison.

| Line | Decision | Reason |
| --- | --- | --- |
| `41\|Ready` | Accept | Valid ID and known state |
| `xx\|Ready` | Reject | Non-numeric ID |
| `42\|HOLD` | Accept | The comparison accepts capitals |
| `43\| ready ` | Accept | Extra spaces are trimmed |
| `44\|` | Reject | Empty second field |

## 2. Validate before grouping {#step-2}

Replace `main.cpp` in the [starter project](./start) with this program. The views from `Split` live only as long as the line remains available. Each `Event` owns its text. Once the input passes validation, `CountBy` counts states, `Join` formats the IDs and `StringBuilder` assembles both lines.

<<< @/public/examples/pipeline.cpp

## 3. Check the result {#step-3}

<RunOutput name="pipeline" />

Accepted IDs stay in input order. The sum `2 + 1 + 2 = 5` matches the number of input lines. Read the keys in an explicit order because an `unordered_map` has no guaranteed iteration order. Using `counts["hold"]` creates a zero counter if that state is missing.

## Try it yourself {#practice}

Add `"45|hold"` and `"46|ready|extra"`. Expect `ready=2 hold=2 rejected=3`. The last two counters change for different reasons. The second record has three columns.

If a delimiter can occur inside a quoted field, see the [ParseCsv preview](./preview). To diagnose rejected IDs, read [fields and integers](./records).
