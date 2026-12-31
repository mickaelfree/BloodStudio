-- SPDX-License-Identifier: GPL-3.0-only
-- Writes defaults.blood from the reflection database inside Lune:
--   lune run studio/rbxl/defaults.luau studio/rbxl/defaults.blood
-- Run it only to follow a newer Roblox. The same Lune gives the same bytes.
local roblox = require("@lune/roblox")
local fs = require("@lune/fs")
local process = require("@lune/process")
local db = roblox.getReflectionDatabase()

local digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
local function base64(text: string): string
	local out, bits, n = {}, 0, 0
	for c in text:gmatch("[%w%+/]") do
		bits = bits * 64 + (digits:find(c, 1, true) :: number) - 1
		n += 6
		if n >= 8 then
			n -= 8
			table.insert(out, string.char(bits // 2 ^ n))
			bits %= 2 ^ n
		end
	end
	return table.concat(out)
end

local function escape(text: string): string
	return (text:gsub("[%c\\\127-\255]", function(c)
		return string.format("\\x%02X", c:byte())
	end))
end

local function plain(text: string): string
	return (text:gsub("&lt;", "<"):gsub("&gt;", ">"):gsub("&quot;", '"'):gsub("&apos;", "'"):gsub("&amp;", "&"))
end

-- Every number of an element, in document order.
local function numbers(body: string): string
	local out = {}
	for word in body:gsub("<[^>]*>", " "):gmatch("%S+") do
		table.insert(out, (word:gsub("INF", "inf"):gsub("NAN", "nan")))
	end
	return table.concat(out, " ")
end

local kinds = {
	string = "string", ProtectedString = "string", BinaryString = "string", ContentId = "string", bool = "bool",
	int = "int32", int64 = "int64", float = "float32", double = "float64", token = "Enum", UDim = "UDim", UDim2 = "UDim2",
	Vector2 = "Vector2", Vector3 = "Vector3", Vector3int16 = "Vector3int16", CoordinateFrame = "CFrame", Color3 = "Color3",
	Color3uint8 = "Color3uint8", NumberRange = "NumberRange", NumberSequence = "NumberSequence", ColorSequence = "ColorSequence",
	Rect2D = "Rect", Faces = "Faces", Axes = "Axes", Ray = "Ray", Font = "Font", Content = "Content", SharedString = "SharedString",
}
local styles = { Normal = "0", Italic = "1" }

local function convert(tag: string, body: string, xml: string): string
	if tag == "string" or tag == "ProtectedString" then
		return escape(plain((body:gsub("^<!%[CDATA%[(.*)%]%]>$", "%1"))))
	elseif tag == "BinaryString" then
		return escape(base64((body:gsub("<!%[CDATA%[", ""):gsub("%]%]>", ""))))
	elseif tag == "bool" then
		return body
	elseif tag == "ContentId" or tag == "Content" then
		return escape(plain(body:match("<ur[li]>(.-)</ur[li]>") or ""))
	elseif tag == "Color3uint8" then
		return string.format("#%06X", (tonumber(body) :: number) % 0x1000000)
	elseif tag == "Font" then
		local family = body:match("<Family>%s*<url>(.-)</url>") or ""
		local cached = body:match("<CachedFaceId>%s*<url>(.-)</url>")
		local text = `{body:match("<Weight>(%d+)")} {styles[body:match("<Style>(%w+)") :: string]} {family}`
		return if cached then `{text} {cached}` else text
	elseif tag == "SharedString" then
		for key, value in xml:gmatch('<SharedString md5="([^"]*)">([^<]*)</SharedString>') do
			if key == body then return escape(base64(value)) end
		end
		error("missing shared string")
	end
	return numbers(body)
end

type Value = { class: string, name: string, kind: string, text: string }
local values: { [string]: Value } = {}
local aliases, parents, owner = {}, {}, {}
-- The class that declares a property holds its usual value.
local function record(class: string, name: string, value: any, shown: any)
	-- One property at a time shows the name it has in a file.
	local instance = roblox.Instance.new(class) :: any
	instance[name] = value
	local xml = roblox.serializeModel({ instance }, true)
	for tag, stored, body in xml:gmatch('\n      <(%w+) name="([^"]*)">(.-)</%1>') do
		if stored == "Name" then continue end
		local kind = kinds[tag] or error(`unknown type {tag}`)
		if typeof(value) == "BrickColor" then kind = "BrickColor" end
		local declares = class
		while not db:GetClass(declares).Properties[name] do
			declares = db:GetClass(declares).Superclass or error(name)
		end
		owner[`{class}.{stored}`] = declares
		if stored ~= name then aliases[`{declares}.{name}\t{stored}`] = true end
		values[`{class}.{stored}`] = { class = class, name = stored, kind = kind, text = shown or convert(tag, body, xml) }
	end
end

-- Lune hides many enum defaults. Its writer still gives them to an object that
-- does not set the property, when another object of its class does.
local function hidden(class: string, name: string, enum: string)
	local items = ((roblox.Enum :: any)[enum] :: any):GetEnumItems()
	local set = roblox.Instance.new(class) :: any
	set[name] = items[1]
	local back = roblox.deserializeModel(roblox.serializeModel({ set, roblox.Instance.new(class) }))
	record(class, name, items[1], tostring((back[2] :: any)[name].Value))
end

for _, class in db:GetClassNames() do
	local info = db:GetClass(class)
	if info.Superclass then table.insert(parents, `{class}\t{info.Superclass}`) end
	if class == "DataModel" then continue end
	for name, value in info.DefaultProperties do
		if name ~= "Name" then record(class, name, value) end
	end
	local at = class
	while at do
		local above = db:GetClass(at)
		for name, property in above.Properties do
			local enum = property.Datatype:match("^Enum%.(%w+)$") or property.Datatype:match("^Enum%((%w+)%)$")
			-- Properties that no file stores fail here.
			if enum and info.DefaultProperties[name] == nil then pcall(hidden, class, name, enum) end
		end
		at = above.Superclass
	end
end

local votes = {}
for key, v in values do
	local home = `{owner[key]}.{v.name}`
	local value = `{v.kind}\t{v.text}`
	votes[home] = votes[home] or {}
	votes[home][value] = (votes[home][value] or 0) + 1
end
local usual, lines = {}, {}
for home, found in votes do
	local best
	for value, count in found do
		if not best or count > found[best] or (count == found[best] and value < best) then best = value end
	end
	usual[home] = best
	table.insert(lines, `{home}\t{best}`)
end
for key, v in values do
	local value = `{v.kind}\t{v.text}`
	if usual[`{owner[key]}.{v.name}`] ~= value then table.insert(lines, `{key}\t{value}`) end
end

local fonts = {}
for _, item in (roblox.Enum :: any).Font:GetEnumItems() do
	local ok, font = pcall(roblox.Font.fromEnum, item)
	if ok then table.insert(fonts, `{item.Value}\t{font.Weight.Value} {font.Style.Value} {font.Family}`) end
end

local names = {}
for line in aliases do table.insert(names, line) end
local function table_text(list: { string }): string
	table.sort(list)
	return 'r#"' .. table.concat(list, "\n") .. '\n"#'
end
fs.writeFile(
	process.args[1],
	`// SPDX-License-Identifier: GPL-3.0-only\n// Generated by defaults.luau from the Lune reflection database, Roblox {db.Version}.\n`
		.. "// Do not edit. Lines are sorted: key, tab, value.\nnamespace rbxl\n\n"
		.. `// Class and the class it extends.\npriv const PARENTS: str = {table_text(parents)}\n\n`
		.. `// Property name in Roblox Studio and its name in files.\npriv const ALIASES: str = {table_text(names)}\n\n`
		.. `// Value of Font and its FontFace.\npriv const FONTS: str = {table_text(fonts)}\n\n`
		.. `// Type and value of a new object, beside the class that declares it.\npriv const DEFAULTS: str = {table_text(lines)}\n`
)
print(#parents, #names, #lines)
