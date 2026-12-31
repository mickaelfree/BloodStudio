local lib = { twice = function(x) return x * 2 end }
local other = lib
print(lib.twice(1), lib:me(), other:me(), other.twice(1))
print(math.max(1, 2), Vector3.new(1, 2, 3):Dot(Vector3.zAxis), Enum.KeyCode.E)
print(("x"):upper(), ("x"):rep(3), ({ 1, 2 }).n, string.format("%d", 1))
game.Workspace.Part.Touched:Connect(print)
do
	local math = other
	math:twice(1);
	math.twice(1)
end
local function f(lib) return lib:me() end
function lib:sub(a) return a end
function lib.free(a) return a end
