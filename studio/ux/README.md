# Contrôle des écrans d'un jeu

Contrat : `docs/UX.md`. Il joue la partie sur six appareils, ouvre chaque menu par ses boutons, mesure et explique.

```
bash tests/ux/build.sh                                        construit build/bloodstudio-ux
build/bloodstudio-ux games/CoinRush --images build/ux         rapport, images SVG, page build/ux/index.html
build/bloodstudio-ux DOSSIER --json                           le rapport court, pour un agent
build/bloodstudio-ux DOSSIER --appareil encoche               un seul appareil : petit encoche tablette pc tele texte
build/bloodstudio-ux DOSSIER --fix ECRAN [--write]            propose la correction d'un ScreenGui ; l'écrit avec --write
bash tests/studio_ux.sh [DOSSIER]                             les épreuves ; images dans DOSSIER
```

Code de sortie 0 : le contrôle a eu lieu, même s'il a trouvé des défauts. `"ok":false` dans le JSON : au moins un défaut grave.

| Fichier | Rôle |
| --- | --- |
| `probe.blood` | ajoute au programme de la partie le chemin, la classe et les réglages de chaque élément |
| `play.blood` | la partie ouverte et le joueur qui essaie les boutons |
| `measure.blood` `checks.blood` | texte, contraste, règles |
| `source.blood` `fix.blood` | où un élément est écrit, et les corrections |
| `draw.blood` `report.blood` | images, texte, JSON, page |

## Tailles que les écrans doivent suivre

- Cible : 44 x 44 points au moins, 8 points entre deux cibles.
- Appareils, sans l'encoche : 667 x 375, 750 x 369, 1024 x 768, 1920 x 1080. La barre de Roblox prend les 58 premiers points.
- Libre pendant le jeu : le coin bas droit (95 x 90 sur téléphone, 170 x 210 sur tablette) et le coin bas gauche (170 x 160). Plus largement, un bouton dans les 40 % de gauche sous le tiers du haut bloque la marche.
- Un menu tient dans 340 x 300 points, ou se réduit. Fermer en haut à droite.
- Texte : 12 points au moins, 20 sur télé ; il tient encore s'il grandit de 30 %. Contraste 4,5, ou 3 à partir de 24 points (18,5 en gras).

## Le parcours

- Une ligne de liste est essayée une fois : les autres font la même chose. Aucun bouton n'est pressé deux fois dans un même écran.
- Après chaque détour, la partie recommence si le menu attendu n'est plus là. Au plus 90 boutons et 5 menus l'un derrière l'autre ; au-delà, le rapport le dit.
- Un bouton couvert par un menu, ou sous un voile sombre, ne compte pas. Un élément coupé par le bord d'une liste non plus.

## Les corrections

- Seulement taille, place, écart, couleur et TextSize. Jamais un texte, un script ou un élément en plus.
- Écrites dans `ui/NOM.ui`, ou dans `changes/ux-ECRAN.edit` pour un écran d'un jeu existant. Un écran fait par un script est refusé : le rapport donne les mesures.
- Chaque correction est jouée sur une copie du jeu, sur les six appareils. Elle reste si son défaut a disparu et si aucun autre n'est apparu ni devenu plus grave ; sinon elle est dite « pas gardée ».
- Une ligne de liste n'est jamais agrandie : un script peut compter sur sa hauteur.
- Un bouton déplacé va à une place libre partout. Elle évite les défauts, mais peut ne pas être la plus jolie : regarder l'image.

## Limites

- Valeurs de départ à confirmer sur de vrais appareils : place du saut et du joystick (scripts de Roblox), texte agrandi de 30 %, 20 points sur télé.
- Un écran à `ScreenInsets` None est placé dans la zone sans encoche. Son défaut est trouvé, sa place sur l'image est approchée.
- Un menu ouvert par une touche, un bloc ou un personnage n'est pas ouvert.
- Les images du jeu sont montrées par un cadre ; un texte posé dessus est « à regarder ».

## Branchement dans `studio`

`studio/workspace.blood` : membre `"ux"`. `studio/forge/package.blood` : `Dep { name: "ux", caps: [.Env, .Stdio, .Fs, .Process, .Scheduler] }`, et `.Scheduler` dans les `caps` de forge. `studio/forge/main.blood`, dans `dispatch` : `if args[0] == "ux" && args.len() >= 2 { return ux.run(args[1..args.len()].to_vec())? }`, avec `ux.BadPlay { reason }` changé en `BadTask { reason }`, sous `provide { std.tasks.PoolTasks }` dans `main`.
