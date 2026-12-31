local Types = require(script.Parent.Types)
type Tree = Types.Tree
local tree: Tree = { value = 1, left = { value = 2 }, right = { value = 3, left = { value = 4 } } }
print(Types.sum(tree), Types.info())
print(Types.filter({ 1, 2, 3, 4 }, function(n: number): boolean return n % 2 == 0 end))
print(Types.swap({ first = 1, second = "deux" }))
print(Types.call(function(n, ...) return n == 1, table.concat({ ... }, "+") end, "a", "b"))
print((Types.any :: any).info == Types.info, #(tree :: any), (5 :: number) + 1)
