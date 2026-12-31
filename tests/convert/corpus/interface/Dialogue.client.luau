local LINES = {
	["début"] = { text = [[Bonjour, voyageur !
Tu cherches "le château" ?]], choices = { { "Oui", "oui" }, { "Non", "fin" } } },
	oui = { text = 'C\'est au nord,\n\tà 3 km.', choices = { { "Merci", "fin" } } },
	fin = { text = "Bonne route… 👋", choices = {} },
}
local function play(start, answers)
	local at = start
	local step = 0
	repeat
		local line = LINES[at]
		for i = 1, utf8.len(line.text) or 0, 10 do step += 1 end
		print(at, line.text)
		local pick = table.remove(answers, 1) or 1
		local choice = line.choices[pick]
		at = choice and choice[2]
	until not choice
	return step
end
print(play("début", { 1, 1 }), play("début", { 2 }))
