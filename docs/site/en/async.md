# Process a batch in parallel

Launching a thread per label can exhaust resources on a large catalog. `TransformAsync` applies a function to each element with a limit on concurrent workers and keeps results in input order.

## 1. Set a limit and prepare the data {#step-1}

The example allows two simultaneous calls. The limit applies per invocation. Stellar materializes the input before launching, copies `std::string_view` elements and allocates result slots. The limit controls concurrency, not total memory use. For large inputs, break the work into [batches](./collections).

## 2. Retrieve results and cancel {#step-2}

Build this in the [starter project](./start). The first operation completes normally. The second requests a stop before starting work to demonstrate cancellation deterministically. Calling `get()` waits and either returns the vector or propagates the error.

<<< @/public/examples/async.cpp

## 3. Check the result {#step-3}

<RunOutput name="async" />

The first line preserves input order even if workers finish in a different order. The second shows the cancellation code. A callback exception requests a stop and propagates when you retrieve the result after all workers finish. A limit of zero throws `std::invalid_argument` at the call site.

## Try it yourself {#practice}

Remove `source.request_stop()`. The second operation completes normally and the cancellation message disappears. For long operations, accept a `std::stop_token` as the second callback parameter and check `stop_requested()` between steps.

Each worker gets its own copy of the function. The caller remains responsible for captured references. Synchronize shared writes and keep referenced objects alive until work finishes. For composition with `co_await`, see [coroutines](./tasks).
