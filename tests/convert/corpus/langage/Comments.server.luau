--!strict
--!nolint LocalShadow
--------------------------------------------------
-- Titre 🎮
--------------------------------------------------

--[[ une ligne ]]
--[[
	Plusieurs lignes,
		avec un retrait
	et un "guillemet" // et /* étoile */
]]
--[==[ contient ]] et --[[ ]==]
--
local a = 1 -- fin de ligne
local b --[[ milieu ]] = --[[ encore ]] 2 -- fin

-- juste avant un else
if a == b then
	-- dans un bloc vide
elseif a > b then
	print("non") -- après print
	-- dernier du bloc
else
	-- un autre
	print("oui")
end -- fin du if

local t = { -- ouverture
	1, -- un
	-- entre deux
	2, --[[ deux ]]
	x = 3, -- trois
	-- dernier
}
print(t, --[[ argument ]] a, -- premier
	b)
-- ]] piège
--]]
-- $dollar "x" \n
return -- rien
-- tout à la fin
