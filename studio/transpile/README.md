# Blood to Luau

BloodStudio translates Blood in two modes. Neither mode runs the source or writes files by itself.

## Gameplay integers (`--transpile`)

`transpile.translate(source)` still accepts the original restricted subset: `namespace gameplay` and one to eight `pub fn` declarations with `i32` parameters and results. The CLI limit stays 8 KiB. See the tests in `translate_tests.blood`.

```sh
build/bloodstudio --transpile examples/naval.blood
```

## Game scripts (`--transpile-script`)

`transpile.translate_script(source)` accepts a larger Blood 0.0.26 subset for Roblox game code, up to 256 KiB:

- functions, `let`, assignment, `if` / `else`, `while`, `for` ranges, `for` over lists, `loop`, `break`, `continue`, `return`
- `struct` and `enum` values mapped to Luau tables
- `match`, `try` / `catch`, `fail`
- closures `{ x => ... }`
- strings, interpolation, integer `/` and `%`, `&&` / `||`
- `extern Name from ReplicatedStorage` compiled to `require`
- core Roblox bindings: `game`, `workspace`, `roblox.Players()`, `RunService`, `ReplicatedStorage`, `TweenService`, `Instance`, `Vector3`, `CFrame`, `Color3`, events and `RemoteEvent` methods

A file with `pub fn main` becomes a Script and calls `main()` at the end. Any other file becomes a ModuleScript that returns a table of its functions.

```sh
build/bloodstudio --transpile-script examples/CoinRush/blood/Rules.blood
build/bloodstudio --transpile-script examples/CoinRush/blood/Main.server.blood
```

Generated Luau starts with `--!strict` for pure modules and `--!nonstrict` when the script talks to Roblox, because the stock `luau-analyze` binary has no Roblox definition loader. The vendored analyzer lives in `studio/vendor/luau-analyze`.

The [Coin Rush](../../examples/CoinRush) sample is a complete small game: Blood sources, generated Luau, and a Rojo project.

Still missing: generics, traits, ownership moves, the full Blood standard library, the full Roblox API, and client/server authority checks.
