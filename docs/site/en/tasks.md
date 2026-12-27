# Compose coroutines with Task

A function needs to obtain a title, transform it and return the result without blocking the thread that may resume the work. `ste::Task<T>` expresses that dependency with `co_await`.

## 1. Distinguish execution from waiting {#step-1}

A task starts when called. It can finish immediately or suspend when it reaches an await point. Using `co_await` lets the waiting coroutine suspend. Calling `Get()` blocks the thread until a result is available, so use it at the synchronous boundary of the program.

## 2. Consume the result once {#step-2}

In the [starter project](./start), the `title` coroutine takes a name by value and consumes the converted title with `co_await`. Back in `main`, the first `Get()` retrieves the result. The second deliberately causes an error.

<<< @/public/examples/tasks.cpp

## 3. Check the result {#step-3}

<RunOutput name="tasks" />

`ToTitleCaseTask` may finish on the calling thread. The `no_state` output confirms that the first read consumed the task state. An empty or moved-from task also throws `std::future_error` when consumed.

## Try it yourself {#practice}

Store the first result in a variable and print it twice. To give another object ownership before reading, transfer the task with `std::move`. Avoid sharing one wrapper between consumers.

Dropping a pending task leaves the producer running. Its scheduler must resume it to completion. To distribute work across threads, see [TransformAsync](./async).
