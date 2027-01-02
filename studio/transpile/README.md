# Blood to Luau

BloodStudio translates Blood in two modes. Neither mode runs the source or writes files by itself.

## Gameplay integers (`--transpile`)

`transpile.translate(source)` still accepts the original restricted subset: `namespace gameplay` and one to eight `pub fn` declarations with `i32` parameters and results. The CLI limit stays 8 KiB. See the tests in `translate_tests.blood`.

```sh
build/bloodstudio --transpile examples/naval.blood
```

## Game scripts (`--transpile-script`)

`transpile.translate_script(source)` accepts a larger Blood 0.0.29 subset for Roblox game code, up to 256 KiB:

- functions, `let`, assignment, `if` / `else`, `while`, `for` ranges, `for` over lists, `loop`, `break`, `continue`, `return`
- `struct` and `enum` values mapped to Luau tables, with default fields and `fn Round.start(mut r: Round)`
- `const`, `+=` `-=` `*=` `/=` `%=`, `;`, function types such as `(Part) -> bool`
- `match`, `try` / `catch`, `fail`, also as values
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

## `.` or `:`

Blood writes `object.method()` for everything. The sign of the Luau comes from the type of the object (`script_types.blood`), never from the name of the method:

| The object is | Luau |
| --- | --- |
| a module (`extern`), a library (`math`, `task`), a constructor (`Instance`, `CFrame`) | `.` |
| a struct of the file with a field that holds a function | `.` |
| a struct or an enum with `fn Round.start(r: Round)` | `Round_start(r)` |
| anything that Roblox gives: instance, event, `CFrame`, `Random`, page of a store | `:` |
| unknown: a value of another module, the parameter of a closure of the game | `__bs.call`, which looks at the value while the game runs |

`__bs.call` uses `.` on a table without metatable and a method call on anything else. So a module that returns a plain table whose functions take `self` must be called with an annotation or given a metatable. Write the type (`{ (hit: BasePart) => ... }`, `let door: Part = ...`) to get the plain sign.

Roblox lists (`GetTagged`, `GetWaypoints`...) become Blood lists, which start at zero.

## Lines

`translate_lines(source)` gives the Luau and, for each of its lines, the line of Blood (0 for the helpers at the top). `blood_error(program, chunk, scripts, error)` rewrites `Main:637: ...` as `code/server/Main.blood:5: ...`. Every refusal starts with `Ligne N, ` of the Blood.

## A refusal in simple words

`script_help.blood` rewrites a refusal: the habits of Luau and of other languages, a name one letter away, a bracket or a block left open on an earlier line. `Écrire : …` gives the whole line, and only after the translator itself read it. Without that proof the answer gives a form (`Forme : …`), never a line. It costs nothing to a script that is right.

## Still refused, always with the line

| The smallest program | Write instead |
| --- | --- |
| `if a is .Some(x) { }`, `let .Some(x) = a else { }` | `if a != () { }` |
| `let (a, b) = f()`, `(1, 2)`, `for (i, x) in list` | a struct, `for i in 0..list.len()` |
| `Map.new()`, `Set.new()`, `Map<str, i32>` | nothing yet |
| `fn id<T>(x: T)`, `trait`, `impl`, `use`, `test` | nothing yet |
| `defer f()`, `a as Part` | call at the end, `let b: Part = a` |
| `match x { n if n > 2 => }` | an `if` inside the branch |
| `return`, `break` or `continue` inside a `try` or a value | keep the result, then leave |
| `let x = loop { break 3 }` | a variable set before `break` |
| `text[0..2]`, `text.find(x)`, `(0..3).rev()` | `string.sub`, `string.find` (they count from one) |
| `mut n: i32` as a parameter | return the new value |
| `1.0e3`, `r"raw"`, `&` `\|` `^` on numbers, `"${x:>3}"` | `1000.0`, `bit32`, `string.format` |

## Accepted, but not as Blood means it

- `/` between two values of Roblox still cuts the decimals, as before: `h.Health / h.MaxHealth` is 0. A decimal on one side keeps them: `let now: f64 = h.Health`, or `/ 2.0`, which also divides a `Vector3`.
- A Blood list given to Roblox (`params.FilterDescendantsInstances = [a]`, `FireClient(p, list)`) is sent as it is kept, from zero.
- `T?` is `nil` or the value; `.Some(x)` and `.None` are ordinary variants.

The names of Roblox are not checked here: `studio api check` does it, and `studio check` calls it.
