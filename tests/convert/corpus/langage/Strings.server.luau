print("simple", 'l\'autre', "un \"mot\"", '"double"')
print([[long]], [==[ avec ]] dedans ]==], [[
première ligne vide enlevée]])
print("\65\066\x43\u{44}\u{1F600}", "a\z
	   b", "tab\tfin", "plusieurs\
lignes")
print(#"\0abc", ("\0abc"):byte(1), #"\r\n", "\\n")
print("dollar $x ${y} $$", "accolades {x}", "%d %s %%")
print(`a{1 + 1}b{"c"}`, `\{pas ici\} {`dans {"un"} autre`}`, `sans rien`, ``)
print(`{ ({ 1, 2, 3 })[2] } et {if true then "oui" else "non"}`)
print("é" < "f", #"é", utf8.len("héé🔥"), ("héé"):upper())
for p, c in utf8.codes("aé🔥") do print(p, c) end
print(("%s=%s;"):rep(2):format("a", 1, "b", 2))
print(("a,b,,c"):split(","), (("x y z"):gsub("%s", "_")))
for k, v in string.gmatch("a=1, b=2", "(%w+)=(%w+)") do print(k, v) end
