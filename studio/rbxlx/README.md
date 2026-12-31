# rbxlx

Met le travail fait en Blood (le RBXLX de `studio build`) dans un jeu Roblox binaire. Contrat commun : `docs/ROBLOX.md`.

- `parse(texte)` : tout le RBXLX devient un `rbxl.Place`.
- `graft(mut jeu, texte)` : chaque enfant d'un service du XML entre dans le même service du jeu. S'il existe déjà un enfant direct de même nom et de même classe, il est remplacé, avec tout ce qu'il contient. Rend les chemins touchés. Après une erreur, ne pas enregistrer `jeu`.

## Règles

- Un service se retrouve par sa classe, même si le jeu l'a renommé. `StarterPlayerScripts` et `StarterCharacterScripts` sont traités comme des services : leurs scripts restent.
- Un élément, un type ou un attribut XML inconnu est une erreur avec sa ligne. Rien n'est oublié en silence.
- Une propriété que le XML ne donne pas prend la valeur habituelle de sa classe, pas zéro : un bloc reste solide et en plastique. Si Roblox a ajouté une propriété que la table ne connaît pas, la valeur commune à tous les objets de cette classe dans le jeu est reprise ; sans valeur commune, c'est une erreur.
- Si le jeu utilise les noms récents (`FontFace`, `ImageContent`, `AudioContent`, `ScreenInsets`, quatre coins pour `UICorner`), la valeur y est convertie.
- Une référence du jeu vers un objet remplacé devient vide.

## Types XML

`string` `ProtectedString` `Content` → `string` ; `int` → `int32` ; `float` → `float32` ; `token` → `Enum` ; `CoordinateFrame` → `CFrame` ; `bool` `Vector2` `Vector3` `UDim` `UDim2` `Color3` `Color3uint8` `ColorSequence` `NumberSequence` `Ref` gardent leur nom.

## Vérifier

```sh
cd studio && blood test rbxlx
bash studio/rbxlx/verify.sh      # avec Lune, sur All.ui et tous les jeux de games/
```

`defaults.blood` est généré : `lune run studio/rbxlx/defaults.luau > studio/rbxlx/defaults.blood`. À refaire quand Lune change ou quand un exporteur écrit une nouvelle classe (la liste est en haut du script).
