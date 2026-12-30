# Blood gameplay functions in Luau

`transpile.translate(source)` parses and type-checks a deliberately small subset of Blood 0.0.26 without running the source or using the filesystem. It returns Luau on success and fails with `transpile.Invalid { reason }` on the first invalid construct. It has no fallback to shell commands or dynamic compilation.

```blood
namespace gameplay

pub fn damage(power: i32, armor: i32) -> i32 {
    let raw = power - armor
    if raw < 0 { return 0 } else { return raw }
}
```

The generated local function can be called from the following lines of the same script, for instance `print(damage(120, 45))`. The output contains no module return. Place it before the first call, in a scope with the standard Luau `type` and `error` functions. Keep the original Blood source separately. Converting the Luau back to Blood is unsupported.

- One to eight public functions in `namespace gameplay`, each with 0–16 `i32` arguments and an `i32` result. Identifiers start with an ASCII letter. Keywords and guard dependencies are reserved.
- Each block permits new, immutable `let` bindings followed by a line break. A block ends with an explicit integer `return` or `if` and `else` blocks that return on every path.
- Expressions accept decimal i32 literals, parameters, preceding locals, parentheses, unary minus and the operators `+`, `-`, `*`. Conditions compare two expressions using `==`, `!=`, `<`, `<=`, `>` or `>=`. Line comments begin with `//`.
- Guards check all arguments and arithmetic intermediates using signed 32-bit bounds. Luau uses double precision. Every in-range integer result is exactly representable. Any product outside that interval is rejected before use, even when the exact oversized product cannot be represented. Division, wrapping arithmetic, functions with side effects, Roblox API calls, loops, imports and arbitrary Luau expressions are outside the subset.
- Source is limited to 8 KiB and 768 tokens of at most 64 bytes each. The parser bounds expression nesting, branch depth, local names and arithmetic operations (64 per module). It rejects any function exceeding a conservative score of 4,096, charging for the definition, parameters, statements, arithmetic and the full cost of each called function, including both branches. Exceeding a limit returns an error before any Luau is emitted.

A function can call any previously defined function in the same source with the declared number of arguments. Forward calls, recursion and reusing a function name as a local are rejected. The complete input must pass before any output is returned. See [naval.blood](../../examples/naval.blood) for the three-function calculation. After applying it, add `print(hull_after_volley(400, 120, 45, 3))` in Main to print `175`. Replacing a generated module leaves handwritten calls intact, so check that they still refer to the current function names.
