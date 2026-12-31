--!strict
export type Id = number | string
type Maybe<T> = T?
type Pair<A, B = A> = { first: A, second: B }
type Callback<T, U...> = (value: T, U...) -> (boolean, string?)
type State = "ouvert" | "ferme" | 'cassé'
type Both = { x: number } & { y: number }
type Nested = { [string]: { { id: Id, on: ((n: number) -> ())? } } }
type Fn = <T>(list: { T }, f: (T) -> boolean) -> { T }
type Lib = typeof(math)
type Empty = {}
type Unit = () -> ()
type Ret = (...number) -> ...string
export type Tree = { value: number, left: Tree?, right: Tree? }

local Types = {}

function Types.filter<T>(list: { T }, f: (T) -> boolean): { T }
	local out: { T } = {}
	for _, v: T in list do
		if f(v) then table.insert(out, v) end
	end
	return out
end

function Types.swap(p: Pair<number, string>): Pair<string, number>
	return { first = p.second, second = p.first }
end

function Types.sum(tree: Tree?): number
	if not tree then return 0 end
	return tree.value + Types.sum(tree.left) + Types.sum(tree.right)
end

local state: State = "ouvert"
local maybe: Maybe<number>, list: { number }? = nil, nil
function Types.info(): (State, number, boolean) return state, maybe or -1, list == nil end
Types.any = (Types :: any) :: { [string]: any }
Types.call = function(cb: Callback<number, ...string>, ...: string): (boolean, string?) return cb(1, ...) end

return Types
