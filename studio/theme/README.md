# Un mot, un style

```sh
build/studio theme games/MonJeu            # la liste des mots, et celui du jeu
build/studio theme games/MonJeu pirate     # tout le jeu change : carte, lumière, écrans, effets, sons, images
build/studio theme games/MonJeu pirate --vite   # écrit les mêmes fichiers sans jouer, pour hésiter entre des mots
build/studio map games/MonJeu              # la carte seule, dans le style du jeu ou le thème de sa fiche
```

| Mot | Carte | Autour |
| --- | --- | --- |
| `mine` | galeries de roche qui tournent, rails | montagne, volcan au bout |
| `foret` | clairières rondes, sentier | prairie, arbre géant |
| `bonbon` | gâteaux ronds, glaçage | mer rose, château |
| `espace` | plateformes à huit côtés, rambardes de lumière | vide, rochers, fusée |
| `pirate` | îles de sable, pontons, cordes | mer, récifs, navire |
| `arene` | pistes larges, néons | gradins, trophée |
| `grimoire` | salles, tapis, murs de livres | tours, livre ouvert |

## La palette du jeu

Huit couleurs, chacune avec un sens, sur tous les écrans et les scripts des kits. Les formes, les lettres et la carte restent.

```sh
build/studio theme games/MonJeu abysse                       # une palette prête
build/studio theme games/MonJeu abysse accent=#C04A7A        # la même, une couleur changée
build/studio theme games/MonJeu "fond=#132B36 panneau=#24464F texte=#E8F6F2 accent=#C58A35 accent2=#2A7F96 bon=#1F8F78 mauvais=#C24A42 rare=#F0B64A"
build/studio theme games/MonJeu --image capture.png          # tirée d'une image du jeu
build/studio theme games/MonJeu origine                      # comme avant, octet pour octet
```

Prêtes : `abysse encre laiton givre corail neon sousbois braise`. Une couleur est `#RRGGBB` ou un mot de la fiche (`rouge`, `doré`…).

| Couleur | Ce qu'elle peint |
| --- | --- |
| `fond` `panneau` `texte` | la fenêtre, ses lignes, ses mots |
| `accent` `accent2` | bord et tête des fenêtres ; les boutons qui ouvrent |
| `bon` `mauvais` `rare` | acheter, gagner ; fermer, perdre ; monnaie et trésors |

- Chaque couleur d'un fichier est rapprochée de celle que le kit écrit au même endroit : son rôle est connu, même si l'auteur l'a déjà repeinte. Dans un écran de l'auteur, seules suivent les couleurs reprises des kits ; `left` compte les autres et `loose` dit où.
- `studio.palette` garde les couleurs d'avant. Une couleur changée à la main par-dessus une palette reste.
- `texte` a un contraste de 4,5 sur `fond` et `panneau`, sinon la palette est refusée, avec une couleur qui irait. Les mots verts, rouges ou dorés sont éclaircis ou assombris jusqu'à 4,5. Un mot blanc sur un bouton se lit par son contour.
- Essayée sur une copie : une partie perdue ou un écran illisible de plus, et rien n'est écrit.
- Les écrans de `studio ui` (les huit styles) ne changent pas ; ils sont dans `styled`.
- Une palette se pose sur un style. Un style demandé ensuite remplace tout, palette comprise. `studio game` garde la palette.
- Les scripts du jeu lisent les huit couleurs avec le kit `palette`.

## Selon le genre

| Genre | Ce qui change dans la carte |
| --- | --- |
| `simulateur` | la carte est redessinée : sol, chemin, bords, portes |
| `combat`, `tycoon`, `obby`, `course` | chaque bloc du jeu garde sa place et son nom ; ses couleurs, son décor, ce qui l'entoure et le grand objet au bout prennent le style |

Un jeu avec `sac`, `nuit`, `classement` ou `cinematique` garde aussi sa carte. L'étal du marchand, le camp et le pied des panneaux prennent le style ; l'or, l'argent et le bronze du podium restent.

Un décor n'est jamais plus large que celui qu'il remplace. Les ennemis trop proches de la couleur du sol sont éclaircis ou assombris.

## Styles et jeux

Essayé le 1er janvier 2027 : les sept mots et la palette `abysse` sur 21 jeux, chacun construit, joué et regardé par `studio ux`.

| Jeux | Sept styles | `abysse` |
| --- | --- | --- |
| les douze fiches de `tests/game` | tous | oui |
| CoinRush, HorlogeFolle ; les kits `donjon`, `boss`, `tours` | tous | oui |
| ForgeDesAbysses | tous | oui |
| GlisseAurore | tous, mais l'auteur a repeint presque tous ses écrans et sa carte : seuls deux sons changent en `mine` | oui |
| RucheDesVents | refusés : sa fiche a changé depuis le dernier `studio game`. Après `studio game` sur une copie, `mine` et `foret` passent ; ce `studio game` casse lui-même des parties du jeu | refusée : « Open first: Lavender Isle », une couleur de son auteur, n'a plus que 1,8 de contraste |
| DernierPhare | refusés : même raison | oui |

Aucun style n'ajoute de défaut grave ou moyen à un écran de ces jeux de `tests/game`, ni au kit `tours`.

## Ce qui est garanti

- Le style s'essaie d'abord sur une copie : toutes les parties, puis `studio ux`. Une partie perdue, un trou dans la carte ou un nouveau défaut grave d'écran, et rien n'est écrit ; `error` dit quoi. Ce qui était déjà cassé avant n'est pas reproché au style.
- Un jeu fait par `studio variant` est refusé, avec la commande à lancer.

- Un style n'écrit que ce qu'il change. Un jeu dont les kits sont plus vieux que ceux du studio les garde : ses couleurs changent, pas ses scripts. Un vieux fichier déjà dans un autre style reste, dans `kept` ; `build/studio add JEU --update --write` le met à jour.
- `studio.made` garde les textes des kits après un style : `studio game` mêle toujours le travail du propriétaire au neuf.
- Un fichier changé ou effacé par le propriétaire n'est jamais écrit ; il est dans `kept`. Une carte est un tout : un seul fichier de `maps/` changé, et toute la carte reste ; `carte` le dit et nomme le fichier. Si rien d'autre ne change, la réponse est `ok:false`.
- Avant d'écrire, le programme marche dans la carte redessinée, relue depuis son texte. `map.zones` donne, pour chaque zone, les objets, ceux qu'on touche à pied, l'arrivée, et si la barrière tient. `falls` compte les trous.
- 1800 blocs au plus. Une fiche pleine a moins de décor.
- Même fiche, même mot, mêmes octets.
- Un jeu sans fiche garde sa carte, ses images et ses sons ; les écrans de ses kits, la lumière et les effets changent.
- Si la fiche a changé, lancer d'abord `studio game`.

`studio.theme` garde le mot. La lumière se règle dans `code/shared/AmbianceSettings.blood`.

## La lumière du jeu livré

Chaque place construite contient un `Lighting` avec toutes ses valeurs, un `Sky` et une `Atmosphere` : Roblox, le simulateur, `render`, `replay`, `desk` et `film` lisent les mêmes. Le premier qui parle gagne :

1. `maps/Lumiere.light`, le fichier de l'auteur ;
2. `code/shared/AmbianceSettings.blood`, écrit par `studio theme` : la place contient dès le départ ce que son script remet ensuite ;
3. la ligne `# lumiere …` que `studio world` met en tête d'une carte ;
4. la ligne `theme` de la fiche ;
5. `jour`, un bel après-midi clair.

Les deux premiers ensemble sont refusés : le script effacerait le choix de l'auteur. Un jeu reçu (`studio import`) garde son propre `Lighting` :

- `--lumiere` le refuse avant d'écrire, et donne la commande `studio change` qui le règle.
- Un style n'y touche pas ; la réponse le dit dans `light`. `build/studio theme JEU pirate --avec-lumiere` prend aussi la lumière, les matières et les effets du style, et le dit. Les styles suivants les suivent alors, tant que `code/shared/AmbianceSettings.blood` est là.

```sh
build/studio theme games/MonJeu --lumiere nuit    # écrit maps/Lumiere.light ; les valeurs ajoutées dessous restent
build/studio theme --ambiances DOSSIER            # une planche par ambiance, et les mesures en JSON
```

```
ambiance soir
TimeOfDay=17:40:00 Haze=3
Ambient=#8C6C70
```

Ambiances : `jour matin midi soir nuit orage grotte fete neige`, et les sept styles. Clés : `TimeOfDay Brightness ExposureCompensation Ambient OutdoorAmbient ColorShift_Top EnvironmentDiffuseScale EnvironmentSpecularScale ShadowSoftness GlobalShadows`, `Density Offset Haze Glare Color Decay`, `StarCount SunAngularSize MoonAngularSize`, `TintColor Contrast Saturation Bloom SunRays`. Une valeur fausse arrête la construction et donne sa ligne.

Le même fichier dit aussi le sol, même quand les scripts de `studio theme` tiennent le ciel :

```
GeographicLatitude=10
WaterColor=#1E7FA8 WaterTransparency=0.25 WaterReflectance=0.6 WaterWaveSize=0.1 WaterWaveSpeed=8
Cover=0.55 CloudDensity=0.6 CloudColor=#FFF4E8
Grass=#5FA83C Sand=#F0D8A0
```

- `Cover`, `CloudDensity`, `CloudColor` : l'objet `Clouds` de Roblox, rangé dans `Terrain`. Sans ces mots, pas de nuages.
- Une matière et sa couleur : `MaterialColors`. Les 21 matières de `Grass` à `Pavement` ; Roblox n'en a pas pour les plus récentes. La teinte est tournée, pas remplacée : une couleur loin de celle de Roblox peut surprendre, comme un beige qui rend la roche violette. Regarder l'image.

Lisible dans les huit : un joueur, un ennemi, une pièce et un bouton, sur les sols des quatre thèmes. L'écart de couleur CIE L\*a\*b\* se mesure de part et d'autre du contour ; il faut 20 en moyenne, 75 % du contour au-dessus de 10, et une clarté de 25. Le plus mauvais des 128 cas : écart 32,7 et clarté 31 (`grotte`), contour 92,5 % (`midi`).

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `styles.blood` | les valeurs de chaque mot |
| `style.blood` | ce qu'un style contient |
| `shapes.blood` | le décor, boîte par boîte |
| `ground.blood` `build.blood` `map.blood` | le sol, ce qui est posé dessus, la carte entière |
| `skin.blood` | la carte d'un combat, d'un tycoon, d'un obby ou d'une course, sans rien déplacer |
| `solid.blood` | les blocs d'un texte, lus par `scene.Scene.command` : angles, formes et arcs comme dans le jeu |
| `reach.blood` | la marche dans la carte, qui ne sait pas comment elle est faite ; dans une carte à blocs penchés, elle monte et descend |
| `mood.blood` | la lumière de la place : ambiances, lecture des quatre sources, `Lighting` écrit |
| `cli/boards.blood` | `--lumiere`, les planches et la mesure de lisibilité |
| `screens.blood` `light.blood` | les écrans des kits ; la lumière et les effets |
| `palette.blood` `picked.blood` | les palettes, leurs refus, le rôle de chaque couleur ; la palette d'une image |
| `tint.blood` `cover.blood` | contraste, couleurs trouvées dans un texte ; les fichiers repeints et rendus |
| `cli/palette.blood` | la commande : essai sur une copie, puis écriture |
| `dress.blood` `main.blood` | tous les fichiers d'un jeu ; la commande |

Ajouter un mot : une fonction dans `styles.blood`, son décor dans `shapes.blood`, son nom dans `run_tests.blood`.

## Essais

`make game-tools`, `bash tools/build-tools.sh theme`, puis `cd studio && blood test theme`. Les essais lancent les programmes de `build/` : les reconstruire après un changement.

## Limites

- Palette : dans `code/shared` et `code/server`, seules les couleurs des boutons des kits changent ; un ennemi, un animal, une équipe ou une rareté garde la sienne. Une couleur qu'un script nomme une fois et emploie à la fois pour des mots et pour un fond ne peut pas suivre les deux.
- Une palette est refusée sur une variante : `studio variant` refait ses écrans et la perdrait.
- `skin.blood` recopie les couleurs de `studio/game/themes.blood`. Changer un thème là-bas demande de les changer ici ; un essai le voit.
- Essayé dans le simulateur et le dessin de Blood Studio, pas encore dans Roblox.
- Dans une carte à blocs penchés, sauter par-dessus compte depuis le sol ou la pente où l'on est, pas depuis un objet.
- La marche ne saute pas sur les objets : avec des bottes qui sautent très haut, un joueur peut passer une barrière. Le serveur refuse alors ses récoltes.
- La lumière d'une carte `studio world` ou d'un script gagne dès que le script tourne, même sur `maps/Lumiere.light`.
- Les ambiances sont mesurées avec nos dessins et des personnages faits de blocs, pas dans Roblox.
- Les sons restent muets tant que leurs fichiers ne sont pas envoyés à Roblox.
