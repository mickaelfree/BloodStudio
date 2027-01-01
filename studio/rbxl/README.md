# rbxl

Lit et réécrit un fichier Roblox binaire (`.rbxl`, `.rbxm`) sans rien perdre. Contrat commun : [`docs/ROBLOX.md`](../../docs/ROBLOX.md).

```blood
let place = rbxl.open(data)?
let id = place.find("Workspace/Map/Door[2]") ?? -1
place.set(id, "Transparency", "", "0.5")?
let out = place.save()?
```

## Ce qui est garanti

- Sans changement, `save` rend les octets d'origine. Remettre la même valeur n'est pas un changement.
- Après un changement, seuls les blocs concernés sont réécrits, en LZ4. Les autres gardent leurs octets compressés, même inconnus.
- Le fichier est entièrement vérifié à l'ouverture. Un fichier abîmé donne `Bad`, jamais un plantage. Limites : 1 Gio décodé, 4 millions d'objets.
- Même source, même résultat.

## Types et forme texte

`kind` donne le nom, `get` et `set` le texte. Le nombre est toujours le plus court qui redonne la même valeur ; `nan`, `inf` et `-inf` existent.

| Type | Texte |
| --- | --- |
| `string` | texte avec `\n \r \t \\` et `\xNN` ; si le texte n'est pas de l'UTF-8, chaque octet au-dessus de 127 est écrit `\xNN` |
| `bool` | `true` ou `false` |
| `int32` `int64` `float32` `float64` `Enum` `BrickColor` | nombre |
| `UDim` / `UDim2` | échelle et décalage / X puis Y |
| `Vector2` `Vector3` `Vector3int16` `Color3` `NumberRange` `Rect` | nombres séparés par une espace |
| `Color3uint8` | `#RRGGBB` |
| `CFrame` | 12 nombres : position, puis rotation par lignes |
| `OptionalCFrame` | comme `CFrame`, ou `nil` |
| `Ref` | chemin, ou `nil` |
| `Ray` | origine puis direction |
| `Faces` `Axes` | nombre, un bit par face ou axe |
| `NumberSequence` | `temps valeur marge` pour chaque point |
| `ColorSequence` | `temps r v b marge` pour chaque point |
| `PhysicalProperties` | `default`, ou densité, friction, élasticité et leurs deux poids, puis l'absorption acoustique si elle existe |
| `Font` | `graisse style famille`, puis le fichier de police s'il est connu |
| `Content` | adresse, vide si absent ; `?` pour un objet |
| `Bytecode` | texte, modifiable seulement par `set_bytes` |
| `UniqueId` | 32 chiffres hexadécimaux, comme en XML |
| `SecurityCapabilities` | nombre sans signe |
| `SharedString` `AssetContentMap` | `?` ; `bytes` et `set_data` donnent et changent le contenu |
| `opaque` | `?`, non modifiable |

`Ray`, `Faces`, `Axes`, `Vector3int16`, les séquences, `PhysicalProperties`, `OptionalCFrame`, `Font` et `Content` ont ici un texte, alors que `docs/ROBLOX.md` les range avec `?`.

`set_data` écrit les octets d'un `string`, d'un `SharedString` ou d'un `AssetContentMap` (le relief d'un `Terrain`). `meta` et `set_meta` lisent et changent le bloc `META`, par exemple `ExplicitAutoJoints`.

## Noms des propriétés

`properties` donne les noms du fichier. `get`, `set`, `kind`, `bytes` acceptent aussi le nom affiché dans Roblox Studio : `Size` pour `size`, `Color` pour `Color3uint8`, `Image` pour `ImageContent`. Si le fichier ne les contient pas, `Font` devient `FontFace` et `IgnoreGuiInset` devient `ScreenInsets`, comme dans Roblox. `CornerRadius` règle les quatre coins d'un fichier récent. `Color3` est accepté pour une couleur `Color3uint8`, arrondi à 1/255.

Le type donné à `set` peut être vide si la propriété existe déjà dans le fichier ou dans la table des valeurs par défaut.

## Valeurs par défaut

Un fichier range chaque propriété par classe : tous les objets d'une classe l'ont, ou aucun.

- **Nouvel objet** : il reçoit la valeur par défaut de Roblox. Si elle est inconnue, la valeur que tous les autres objets de la classe partagent, sinon zéro.
- **Nouvelle propriété** : les autres objets reçoivent la valeur par défaut de Roblox. Si elle est inconnue, `set` refuse.

`defaults.blood` est produit par `defaults.luau` depuis la base de Lune :

```sh
lune run studio/rbxl/defaults.luau studio/rbxl/defaults.blood
```

## Limites

- Ajouter ou supprimer un objet est refusé si sa classe a une propriété d'un type inconnu, sauf si toute la classe disparaît. Dans les fichiers d'essai, seul `Terrain` est concerné.
- `add` rend un nouveau numéro. Après une suppression, `save` renumérote les derniers objets pour ne pas laisser de trou : reprendre les numéros avec `find` après avoir rouvert le fichier.
- `move_to` et `add` placent l'objet après ses nouveaux frères.
- Un bloc de signature (`SIGN`) disparaît après un changement, car il ne serait plus juste.
