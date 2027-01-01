# rbxlx

Met le travail fait en Blood (le RBXLX de `studio build`) dans un jeu Roblox binaire. Contrat commun : `docs/ROBLOX.md`.

- `open(texte)` : un `Document`, pour changer un fichier XML sans rien perdre. `place()` donne le jeu, `render(jeu)` rend le texte : ce qui n'a pas changé garde ses octets, commentaires et propriétés inconnues compris. `kept()` nomme les propriétés dont le type est inconnu : elles n'ont de place que dans le XML.
- `write(jeu)` : un jeu entier en XML.
- `parse(texte)` : tout le RBXLX devient un `rbxl.Place`.
- `graft(mut jeu, texte)` : chaque enfant d'un service du XML entre dans le même service du jeu. S'il existe déjà un enfant direct de même nom et de même classe, il est remplacé, avec tout ce qu'il contient. Rend les chemins touchés. Après une erreur, ne pas enregistrer `jeu`.

## Règles

- Un service se retrouve par sa classe, même si le jeu l'a renommé. `StarterPlayerScripts` et `StarterCharacterScripts` sont traités comme des services : leurs scripts restent.
- Un élément ou un attribut XML inconnu est une erreur avec sa ligne. Un type de propriété inconnu est gardé par `open` et refusé par `parse` et `graft`, car un RBXL n'a pas de place pour lui. Rien n'est oublié en silence.
- Une police vide (`<Font name="FontFace"></Font>`, écrite par d'anciens Roblox Studio) laisse à l'objet sa police habituelle.
- Une adresse vide (`<null></null>`) ne dit pas si la propriété est ancienne ou récente : la même propriété ailleurs dans le fichier, puis son nom et la table de Roblox, le disent.
- Une propriété que le XML ne donne pas prend la valeur habituelle de Roblox, pas zéro : un bloc reste solide et en plastique. Le paquet `rbxl` fournit ces valeurs et traduit les anciens noms (`Font` devient `FontFace`).
- Une référence du jeu vers un objet remplacé devient vide.

## Types XML

`string` `ProtectedString` `BinaryString` et une adresse `<url>` → `string` ; une adresse `<uri>` → `Content` ; `int` → `int32` (ou `BrickColor`) ; `float` → `float32` ; `double` → `float64` ; `token` → `Enum` ; `CoordinateFrame` → `CFrame` ; `OptionalCoordinateFrame` → `OptionalCFrame` ; `Rect2D` → `Rect` ; `NetAssetRef` → `SharedString`. Gardent leur nom : `bool` `int64` `Vector2` `Vector3` `Vector3int16` `UDim` `UDim2` `Color3` `Color3uint8` `ColorSequence` `NumberSequence` `NumberRange` `Ref` `Ray` `Faces` `Axes` `PhysicalProperties` `Font` `UniqueId` `SecurityCapabilities` `SharedString` `AssetContentMap`.

`<Meta>` va dans le bloc `META` du binaire, `<SharedStrings>` dans son bloc `SSTR`.

Une adresse qui désigne un objet du fichier plutôt qu'un numéro n'a pas été vue dans les fichiers publics : elle est refusée.

## Vérifier

```sh
cd studio && blood test rbxlx
bash studio/rbxlx/verify.sh      # avec Lune, sur All.ui et tous les jeux de games/
```
