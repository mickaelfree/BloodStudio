# Une place XML qui commence par `<?xml …?>` ou un commentaire est refusée

Attendu : `prologue.rbxlx` et `commentaire.rbxlx` lus comme `sain.rbxlx` (même contenu, une ligne avant), ou un refus qui dit la vraie raison.
Obtenu : `{"ok":false,"error":"not a binary Roblox file"}`, code 2.
Commande (ICI = ce dossier, T = un dossier vide) :
`for x in sain prologue commentaire; do build/studio import $ICI/$x.rbxlx $T/$x; done`
Témoin sain : `sain.rbxlx` répond `"ok":true`.
Cause : `studio/project/project.blood:41`, `is_xml` ne saute que la marque UTF-8 et les blancs.
Roblox Studio n'écrit pas ces lignes : seuls des fichiers passés par un autre outil sont touchés (supposé).
La conclusion change si les trois fichiers sont importés.

Fermé le 1er janvier 2027 : les trois fichiers sont importés, et la place refaite garde la ligne ou le commentaire, aux mêmes octets (`studio/project/forms_tests.blood`).
