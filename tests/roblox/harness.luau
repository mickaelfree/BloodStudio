-- SPDX-License-Identifier: GPL-3.0-only
-- What every scenario needs: the studio command, folders, the fake Roblox, and a
-- runner that plays scenarios side by side and reports each failure.
local fs = require("@lune/fs")
local net = require("@lune/net")
local process = require("@lune/process")
local serde = require("@lune/serde")
local task = require("@lune/task")
local format = require("./format")
local compare = require("./compare")

local harness = {}
local STUDIO, GAMES, WORK, ROOT = process.args[1], process.args[2], process.args[3], process.args[4]
assert(ROOT, "usage: STUDIO GAMES WORK ROOT")
harness.PLACE = "123456"
harness.KEY = "cle-de-test-ne-jamais-montrer"

function harness.game(name: string): string return fs.readFile(GAMES .. "/" .. name .. ".rbxl") end

export type Answer = { code: number, ok: boolean, json: any, text: string }

-- A crash, a hang, an unreadable answer or a leaked key is an error everywhere.
local function once(args: { string }, env: { [string]: string }?): Answer
	local all = { "60", STUDIO }
	for _, word in args do table.insert(all, word) end
	local result = process.exec("timeout", all, { env = env or {} })
	local said = "studio " .. table.concat(args, " ") .. "\n" .. string.sub(result.stdout .. result.stderr, 1, 1500)
	assert(result.code == 0 or result.code == 1 or result.code == 2, `exit status {result.code}: {said}`)
	assert(not string.find(result.stdout .. result.stderr, harness.KEY, 1, true), "the key was shown: " .. args[1])
	local ok, json = pcall(serde.decode, "json", result.stdout)
	assert(ok and type(json) == "table" and string.match(result.stdout, "^[^\n]*\n?$"), "not one line of JSON: " .. said)
	assert(json.ok == (result.code == 0), "ok and the exit status disagree: " .. said)
	if result.code ~= 0 then
		local reason = type(json.error) == "string" and json.error ~= "" or type(json.issues) == "table" and #json.issues > 0
			or json.status == "approval_required" and json.message ~= "" and json.command ~= ""
		assert(reason, "no reason given: " .. said)
	end
	return { code = result.code, ok = json.ok, json = json, text = said }
end

-- Every fake Roblox by its address.
local clouds: { [string]: any } = {}

-- What a person does before sending: look, see that nothing left, then say yes to exactly that.
-- A refusal for another reason is given as it is. Without the question, nothing may be sent.
function harness.studio(args: { string }, env: { [string]: string }?): Answer
	if args[1] ~= "push" and args[1] ~= "rollback" then return once(args, env) end
	local cloud = clouds[env and env.STUDIO_ROBLOX_URL or ""]
	local uploads, versions = cloud and cloud.uploads(), cloud and #cloud.versions()
	local shown = once(args, env)
	assert(not shown.ok, "sent without an agreement: " .. shown.text)
	if cloud then assert(cloud.uploads() == uploads and #cloud.versions() == versions, "something left before the agreement: " .. shown.text) end
	if shown.json.status ~= "approval_required" then return shown end
	assert(type(shown.json.revision) == "string" and #shown.json.revision > 0, "no revision to agree to: " .. shown.text)
	local yes = table.clone(args)
	table.insert(yes, "--yes")
	table.insert(yes, shown.json.revision)
	local answer = once(yes, env)
	assert(answer.json.status ~= "approval_required", "the agreement is asked twice: " .. answer.text)
	return answer
end

function harness.good(args: { string }, env: any): Answer
	local answer = harness.studio(args, env)
	assert(answer.ok, "refused: " .. answer.text)
	return answer
end

-- Expected refusal; the answer must contain every given text.
function harness.refused(args: { string }, code: number?, words: { string }?, env: any): Answer
	local answer = harness.studio(args, env)
	assert(not answer.ok, "should be refused: " .. answer.text)
	if code then assert(answer.code == code, `exit status {answer.code} instead of {code}: {answer.text}`) end
	for _, word in words or {} do assert(string.find(answer.text, word, 1, true), `'{word}' missing in: {answer.text}`) end
	return answer
end

---------------------------------------------------------------- folders

local used = 0
function harness.folder(name: string): string
	used += 1
	local parent = `{WORK}/{used}`
	fs.writeDir(parent)
	return parent .. "/" .. name
end

function harness.write(root: string, path: string, data: string)
	fs.writeDir(root .. "/" .. (string.match(path, "^(.*)/[^/]*$") or ""))
	fs.writeFile(root .. "/" .. path, data)
end

function harness.read(root: string, path: string): string return fs.readFile(root .. "/" .. path) end

-- Every file below `root/below`: path -> bytes.
function harness.files(root: string, below: string): { [string]: string }
	local out = {}
	local function walk(path: string)
		for _, name in fs.readDir(root .. "/" .. path) do
			local inner = path .. "/" .. name
			if fs.isDir(root .. "/" .. inner) then walk(inner) else out[inner] = fs.readFile(root .. "/" .. inner) end
		end
	end
	if fs.isDir(root .. "/" .. below) then walk(below) end
	return out
end

function harness.sameFiles(a: { [string]: string }, b: { [string]: string }, what: string)
	for path, data in a do
		assert(b[path], `{what}: {path} disappeared`)
		assert(b[path] == data, `{what}: {path} changed`)
	end
	for path in b do assert(a[path], `{what}: {path} appeared`) end
end

-- A project made from a game of the generator, or from these bytes.
function harness.import(name: string, data: string?): string
	local root = harness.folder(name)
	local file = root .. ".source.rbxl"
	fs.writeFile(file, data or harness.game(name))
	harness.good({ "import", file, root })
	return root
end

function harness.build(root: string): (string, Answer)
	local answer = harness.good({ "build", root })
	local name = assert(string.match(harness.read(root, "studio.game"), "name ([^\r\n]+)"), "no name in studio.game")
	return harness.read(root, `build/{name}.rbxl`), answer
end

-- `after` is `before` plus exactly these changes.
function harness.expect(before: string, after: string, changes: any)
	local list = compare.files(before, after, changes)
	assert(#list == 0, "differences:\n    " .. table.concat(list, "\n    "))
end

---------------------------------------------------------------- fake Roblox

local children = {}
-- One private fake Roblox per scenario, with this game online as version 1.
function harness.cloud(data: string): any
	local folder = harness.folder("cloud")
	local file = folder .. ".rbxl"
	fs.writeFile(file, data)
	local child = process.create("lune", { "run", ROOT .. "/tests/cloud/server.luau", file, "0", harness.PLACE }, { env = { FAKE_ROBLOX_KEY = harness.KEY } })
	table.insert(children, child)
	local said = ""
	while not string.find(said, "\n", 1, true) do
		local more = child.stdout:read()
		assert(more, "the fake Roblox did not start: " .. said)
		said ..= more
	end
	local url = assert(string.match(said, "^(http://127%.0%.0%.1:%d+)"), "the fake Roblox gave no address")
	local cloud: any = { url = url, env = { STUDIO_ROBLOX_URL = url, ROBLOX_API_KEY = harness.KEY } }
	local function ask(method: string, path: string, body: string?): any
		local reply = net.request({ url = url .. path, method = method :: any, body = body })
		assert(reply.ok, `fake Roblox: {method} {path}: {reply.statusCode}`)
		return reply.body
	end
	function cloud.online(): string return fs.readFile(file) end
	function cloud.versions(): any return serde.decode("json", ask("GET", "/_test/state")).places[harness.PLACE].versions end
	function cloud.edit(bytes: string) ask("POST", "/_test/edit?published=true", bytes) end
	function cloud.fault(what: any) ask("POST", "/_test/fault", serde.encode("json", what)) end
	-- Number of uploads received since the start.
	function cloud.uploads(): number
		local count = 0
		for _, entry in serde.decode("json", ask("GET", "/_test/log")) do
			if entry.method == "PATCH" then count += 1 end
		end
		return count
	end
	clouds[url] = cloud
	return cloud
end

function harness.version(root: string): number
	return tonumber(string.match(harness.read(root, "studio.game"), "version (%d+)")) or 0
end

---------------------------------------------------------------- runner

function harness.share(): (number, number)
	local share, shares = string.match(process.env.SHARE or "1/1", "^(%d+)/(%d+)$")
	assert(share, "SHARE is not like 2/4")
	return tonumber(share) :: number, tonumber(shares) :: number
end

local scenarios: { { name: string, play: () -> () } } = {}
function harness.scenario(name: string, play: () -> ()) table.insert(scenarios, { name = name, play = play }) end

function harness.run(expected: number)
	assert(#scenarios == expected, `{#scenarios} scenarios written, {expected} expected`)
	-- SHARE=2/4 plays the second quarter of them, one in four.
	local share, shares = harness.share()
	local mine = {}
	for i, one in scenarios do if i % shares == share % shares then table.insert(mine, one) end end
	scenarios = mine
	local next_, done, failed = 1, 0, {}
	for _ = 1, 4 do
		task.spawn(function()
			while next_ <= #scenarios do
				local one = scenarios[next_]
				next_ += 1
				local start = os.clock()
				local ok, message = pcall(one.play)
				done += 1
				print(string.format("%s %5.1fs  %s", if ok then "ok  " else "FAIL", os.clock() - start, one.name))
				if not ok then
					-- Keep the reason, drop Lune's stack.
					local reason = string.gsub(tostring(message), "\n%[Stack Begin%].*", "")
					table.insert(failed, one.name .. "\n    " .. reason)
				end
			end
		end)
	end
	while done < #scenarios do task.wait(0.02) end
	for _, child in children do pcall(function() child:kill() end) end
	-- Leaving at once would forget to stop them.
	task.wait(0.3)
	for _, text in failed do print("\nFAIL " .. text) end
	print(`{#scenarios - #failed} of {#scenarios} scenarios passed`)
	process.exit(if #failed == 0 then 0 else 1)
end

return harness
