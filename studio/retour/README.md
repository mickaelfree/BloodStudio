# retour : ce qu'on change dans Roblox Studio revient dans le jeu

On ouvre `build/MonJeu.rbxlx` dans Roblox Studio, on déplace vingt rochers, on ajoute une lampe, on règle un écran, on enregistre. Les textes du jeu reçoivent ce travail.

```sh
build/studio retour games/MonJeu games/MonJeu/build/MonJeu.rbxlx           # montre, n'écrit rien
build/studio retour games/MonJeu games/MonJeu/build/MonJeu.rbxlx --write   # écrit
build/studio undo games/MonJeu                                             # rend tout, en une fois
```

`--by NOM` et `--why MOTS` signent, comme partout. Le fichier peut être un `.rbxlx` ou un `.rbxl`, n'importe où.

## Où va chaque chose

| Changé dans Roblox Studio | Écrit dans |
| --- | --- |
| un bloc d'une carte : place, angle, taille, couleur, matière, forme, transparence, nom, retiré, ajouté | sa ligne de `maps/*.scene` |
| un modèle posé : déplacé, tourné, retiré, copié | sa ligne de `maps/*.place` |
| un bloc de `ReplicatedStorage/Models` | `models/*.scene` ; toutes les poses suivent |
| une pose, un objet d'une pièce | `maps/*.pieces` |
| un élément d'écran | `ui/*.ui` |
| un script changé, ajouté dans un dossier de scripts, retiré | `code/` ; un nombre ou un texte changé garde le Blood d'origine, le reste devient du Blood exact (`//! luau`), et c'est dit |
| tout le reste : lumière, propriété sans mot, objet ailleurs, script dans un bloc, autre parent | `changes/retour.edit` |

`changes/retour.edit` est un petit texte à versionner avec le jeu, dans la langue des `.edit` ([`studio/project`](../project/README.md)). `studio build`, `make`, `game` et `push` le remettent dans la place. Une ligne qui ne trouve plus son objet **attend** : la réponse de `build` la nomme dans `attend`, et `push` refuse. Devant un objet qui a des jumeaux, `# ici CHEMIN | X Y Z | NOMBRE` dit lequel c'est ; s'il reste un doute, la ligne attend.

## Trois états

La place livrée, la place rendue, les textes d'aujourd'hui. `studio build` garde la place livrée dans `build/livre/` (les douze dernières), sans rien mettre dans la place elle-même. Changer les textes pendant que Roblox Studio est ouvert ne gêne donc pas.

- **Changé des deux côtés** : rien n'est écrit, `conflits` montre les deux intentions. `--roblox 3,5` ou `--texte 4` choisit ; `tout` aussi.
- **Une vieille place** : si le fichier ressemble plus à une livraison d'avant, la réponse le dit, et `--write` demande `--livree N`.
- **Aucune place gardée** (dossier `build/` effacé, autre machine) : la comparaison se fait avec les textes d'aujourd'hui, et `--write` demande `--livree aujourdhui` ou la place ouverte, `--livree FICHIER`.

Tout est essayé sur une copie, refait, puis comparé à la place rendue. Ce qui manquerait encore est dans `perdu`, avec sa raison. `studio build` n'écrit jamais sur une place enregistrée par quelqu'un : elle est gardée à côté (`rendu`).

## En ligne

`studio push` lit la version en ligne quand elle ne vient pas d'ici. Il refuse, donne dans `perdu` ce que l'envoi enlèverait, garde cette version dans `build/en-ligne-N.rbxl`, et donne la commande qui la reprend. `retour --write` de ce fichier écrit aussi `version N` dans `studio.game`. Écrire ce numéro à la main remplace la version : ce qui part est nommé quand même.

`studio.versions` note chaque envoi : version, brouillon ou publique, place, commit (`+` : des fichiers n'étaient pas dans Git) et empreinte. `studio versions JEU` les montre.

## Dans le code

- `sources_of(place, rows, files)` : la source de chaque objet, d'après son rang ; le nom d'un objet est l'`id` de `studio query`.
- `read`, `diff`, `seen` : deux places comparées, sans ce que Roblox Studio écrit seul.
- `facts` : les trois états ; `steps` : les lignes de `studio change`.
- `amend`, `lines_for` : lire et écrire `changes/retour.edit`.
- `keep`, `save_aside`, `would_lose` : pour `studio/forge`.

La bibliothèque ne lance rien ; le programme est dans `cli/`.

## Limites

- **Personne n'a essayé depuis le vrai Roblox Studio.** Les épreuves fabriquent la place rendue : services ajoutés, caméra, `UniqueId`, valeurs que lui seul connaît, rotations aux derniers chiffres changés.
- Une propriété dont le studio ne connaît pas la valeur habituelle, et que seul un des deux fichiers contient, est nommée dans `notes`, pas reprise.
- Ce qui n'a pas de forme en texte est dans `perdu` : relief peint d'un `Terrain`, forme d'une union.
- Un `WorldPivotData` ou un `PivotOffset` changé seul n'est pas vu : Roblox Studio les récrit de lui-même.
- Ce qui est dans `changes/retour.edit` est dans la place, pas dans les images ni dans les parties d'un jeu en Blood pur. `studio check` ne dit pas encore ce qui attend.
- Un jeu reçu de Roblox (`base/Place.rbxl`) se met à jour par `studio pull`.
- 20 000 objets : 5 s.

## Et en direct ?

Pas ici. Il faudrait un plugin ouvert dans Roblox Studio qui dise chaque changement, et un nom qui reste le même des deux côtés. `studio/lien` s'en charge avec le plugin de Rojo.

## Preuves

`blood test --timeout 120 retour`, avec `build/studio` et ses programmes à jour. Une mine faite d'une fiche, puis jetée :

- vingt gestes (déplacer, tourner, retirer, copier, repeindre, régler un écran, un script, une pose…) reviennent tous, la place refaite est celle rendue objet par objet, un seul `undo` rend les mêmes octets ;
- une place rendue sans changement ne change pas un octet ;
- scripts, écrans, lumière, liens, modèle de la bibliothèque, autre parent ;
- changé des deux côtés : trois conflits montrés, puis chaque choix ;
- un faux Roblox local : la version d'une collègue est nommée, reprise, puis envoyée ;
- une place enregistrée n'est jamais écrasée, une ligne sans son objet attend.
