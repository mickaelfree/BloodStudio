# Un mot, un style

```sh
build/studio theme games/MonJeu            # la liste des mots, et celui du jeu
build/studio theme games/MonJeu pirate     # tout le jeu change : carte, lumière, écrans, effets, sons, images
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

## Selon le genre

| Genre | Ce qui change dans la carte |
| --- | --- |
| `simulateur` | la carte est redessinée : sol, chemin, bords, portes |
| `combat`, `tycoon`, `obby`, `course` | chaque bloc du jeu garde sa place et son nom ; ses couleurs, son décor, ce qui l'entoure et le grand objet au bout prennent le style |

Un décor n'est jamais plus large que celui qu'il remplace. Les ennemis trop proches de la couleur du sol sont éclaircis ou assombris.

## Ce qui est garanti

- Le style s'essaie d'abord sur une copie : toutes les parties, puis `studio ux`. Une partie perdue, un trou dans la carte ou un nouveau défaut grave d'écran, et rien n'est écrit ; `error` dit quoi. Ce qui était déjà cassé avant n'est pas reproché au style.
- Un jeu fait par `studio variant` est refusé, avec la commande à lancer.

- Un fichier changé ou effacé par le propriétaire n'est jamais écrit ; il est dans `kept`. Une carte est un tout : un seul fichier de `maps/` changé, et toute la carte reste.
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

Les deux premiers ensemble sont refusés : le script effacerait le choix de l'auteur. Un jeu importé garde son propre `Lighting`.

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

Lisible dans les huit : un joueur, un ennemi, une pièce et un bouton, sur les sols des quatre thèmes. L'écart de couleur CIE L\*a\*b\* se mesure de part et d'autre du contour ; il faut 20 en moyenne, 75 % du contour au-dessus de 10, et une clarté de 25. Le plus mauvais des 128 cas : écart 32,7 et clarté 31 (`grotte`), contour 92,5 % (`midi`).

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `styles.blood` | les valeurs de chaque mot |
| `style.blood` | ce qu'un style contient |
| `shapes.blood` | le décor, boîte par boîte |
| `ground.blood` `build.blood` `map.blood` | le sol, ce qui est posé dessus, la carte entière |
| `skin.blood` | la carte d'un combat, d'un tycoon, d'un obby ou d'une course, sans rien déplacer |
| `reach.blood` | la marche dans la carte, qui ne sait pas comment elle est faite |
| `mood.blood` | la lumière de la place : ambiances, lecture des quatre sources, `Lighting` écrit |
| `cli/boards.blood` | `--lumiere`, les planches et la mesure de lisibilité |
| `screens.blood` `light.blood` | les écrans des kits ; la lumière et les effets |
| `dress.blood` `main.blood` | tous les fichiers d'un jeu ; la commande |

Ajouter un mot : une fonction dans `styles.blood`, son décor dans `shapes.blood`, son nom dans `run_tests.blood`.

## Essais

`make game-tools`, `bash tools/build-tools.sh theme`, puis `cd studio && blood test theme`. Les essais lancent les programmes de `build/` : les reconstruire après un changement.

## Limites

- `skin.blood` recopie les couleurs de `studio/game/themes.blood`. Changer un thème là-bas demande de les changer ici ; un essai le voit.
- Essayé dans le simulateur et le dessin de Blood Studio, pas encore dans Roblox.
- La marche ne saute pas sur les objets : avec des bottes qui sautent très haut, un joueur peut passer une barrière. Le serveur refuse alors ses récoltes.
- La lumière d'une carte `studio world` ou d'un script gagne dès que le script tourne, même sur `maps/Lumiere.light`.
- Les ambiances sont mesurées avec nos dessins et des personnages faits de blocs, pas dans Roblox.
- Les sons restent muets tant que leurs fichiers ne sont pas envoyés à Roblox.
