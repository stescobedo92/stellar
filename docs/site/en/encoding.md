# Carry binary data with Base64

A text field must carry three bytes. The second is zero, so code that finds the length by looking for a terminator could drop the rest. Base64 represents the entire sequence as ASCII text.

## 1. Preserve the explicit length {#step-1}

Construct the `std::string` with a pointer and a length. The literal `"A\0B"` contains A, a zero byte and B. A constructor that infers the length from the terminator would stop at the zero.

## 2. Encode and check the round trip {#step-2}

In the [starter project](./start), encode with `ToBase64`. Decoding with `FromBase64` returns a `std::optional<std::string>`. Check for a value and verify that the recovered bytes equal the input.

<<< @/public/examples/encoding.cpp

## 3. Check the result {#step-3}

<RunOutput name="encoding" />

`QQBC` decodes back to three bytes. The decoder rejects `TQ=A` because its padding is misplaced. Version 0.2.0 requires complete blocks, correct final padding and zero unused bits.

## Try it yourself {#practice}

Try `TQ==` to recover `M`. If your input uses the Base64URL alphabet, handle that conversion at the protocol boundary.

Base64 is a reversible encoding. Anyone who receives the text can read the data. [RFC 4648](https://www.rfc-editor.org/rfc/rfc4648.html#section-4) describes the format.
