# Contrôle des écrans d'un jeu

Contrat : `docs/UX.md`. Il joue la partie sur six appareils, ouvre chaque menu par ses boutons, mesure et explique.

```
bash tests/ux/build.sh                                        construit build/bloodstudio-ux
build/bloodstudio-ux games/CoinRush --images build/ux         rapport, images SVG, page build/ux/index.html
build/bloodstudio-ux DOSSIER --json                           le rapport court, pour un agent
build/bloodstudio-ux DOSSIER --appareil encoche               un seul appareil : petit encoche tablette pc tele texte
build/bloodstudio-ux DOSSIER --etats                          la partie dans six états ; --etat NOM pour un seul
build/bloodstudio-ux DOSSIER --fix ECRAN [--write]            propose la correction d'un ScreenGui ; l'écrit avec --write
build/bloodstudio-ux DOSSIER --touches [--json] [--kit NOM,NOM]   les touches et les boutons posés au même endroit, lus sans jouer
bash tests/studio_ux.sh [DOSSIER]                             les épreuves ; images dans DOSSIER
```

Code de sortie 0 : le contrôle a eu lieu, même s'il a trouvé des défauts. `"ok":false` dans le JSON : au moins un défaut grave.

| Fichier | Rôle |
| --- | --- |
| `probe.blood` | ajoute au programme de la partie le chemin, la classe et les réglages de chaque élément |
| `play.blood` | la partie ouverte et le joueur qui essaie les boutons |
| `pad.blood` | le parcours à la manette, du premier bouton au dernier |
| `touches.blood` | qui écoute quelle touche, et quand ; les touches prises deux fois |
| `places.blood` | les boutons de deux écrans au même endroit, et une place libre |
| `measure.blood` `checks.blood` | texte, contraste, règles |
| `source.blood` `fix.blood` | où un élément est écrit, et les corrections |
| `seen.blood` | les écrans qui existent, ceux jamais vus et ce qui les ouvre |
| `draw.blood` `report.blood` | images, texte, JSON, page |
| `touches_tests.blood` | tous les kits ensemble, chaque correction essayée, aucune alerte sur les jeux de `tests/game` |
| `visit_tests.blood` `ways_tests.blood` | le vrai programme sur les petits jeux de `tests/ux`, puis sur un jeu écrit dans l'essai |

## Tailles que les écrans doivent suivre

- Cible : 44 x 44 points au moins, 8 points entre deux cibles.
- Appareils, sans l'encoche : 667 x 375, 750 x 369, 1024 x 768, 1920 x 1080. La barre de Roblox prend les 58 premiers points.
- Libre pendant le jeu : le coin bas droit (95 x 90 sur téléphone, 170 x 210 sur tablette) et le coin bas gauche (170 x 160). Plus largement, un bouton dans les 40 % de gauche sous le tiers du haut bloque la marche.
- Un menu tient dans 340 x 300 points, ou se réduit. Fermer en haut à droite.
- Texte : 12 points au moins, 20 sur télé ; il tient encore s'il grandit de 30 %. Contraste 4,5, ou 3 à partir de 24 points (18,5 en gras).

## Le parcours

- Un écran est nouveau s'il montre ce que personne n'a encore vu : trois textes ou boutons, une fenêtre, ou une liste dont toutes les lignes ont changé. Revenir, rouvrir ou passer par un autre menu ne compte pas.
- Chaque bouton est essayé une fois par écran. Une ligne de liste est essayée une fois : les autres font la même chose. Un onglet ou une croix déjà connus dans la fenêtre ne sont pas essayés de nouveau.
- Le parcours garde les chemins entre écrans et s'en sert pour revenir. Il ne recommence la partie que si aucun chemin ne marche.
- Une fenêtre ouverte à l'arrivée cache le jeu : « Jeu » est l'écran trouvé derrière elle.
- Un écran a une sortie si une suite d'appuis connus ramène au jeu. Sinon le bouton qui l'ouvre est essayé, puis cinq secondes d'attente.
- Après un appui, un texte plus long ou un message fait un écran « … · après BOUTON » seulement s'il a un défaut à lui.
- À la fin, le rapport dit combien d'écrans et de panneaux existent, combien ont été vus, et pour chaque autre ce que les scripts attendent pour l'ouvrir. Compte : ce qui a un bouton écouté par un script, et les écrans sans panneau caché. Un modèle qui n'est que copié ne compte pas.
- Une longue liste est tournée page par page jusqu'à sa fin, 40 pages au plus : au-delà, le rapport la nomme. Une ligne coupée par le bord est jugée sur la page où elle est entière. Un défaut trouvé plus bas est dit dans l'écran « … · plus bas ».
- S'il reste un écran que personne n'a vu, le joueur essaie les touches nommées dans les scripts (`Enum.KeyCode`, sauf marcher et sauter), puis chaque `ProximityPrompt`, `ClickDetector` et bloc qui écoute `Touched`, une fois par nom. Le chemin dit alors `touche:M`, `près de:Vendeur/…`, `clic sur:…` ou `contact avec:…`. Le joueur y est mis d'un coup : le chemin à pied n'est pas vérifié.
- Un écran qui ne s'ouvre qu'avec une touche est un défaut grave là où cette touche n'existe pas (`tous.touche`).
- Garde-fou : 600 appuis par appareil. S'il sert, ou si un écran ne se rouvre pas, le rapport nomme les boutons pas essayés ; `complet` est alors faux, sauf si ce sont des lignes de liste.
- Un bouton couvert par un menu, ou sous un voile sombre, ne compte pas, sauf s'il prend tout l'écran (« Touche pour continuer »). Un élément coupé par le bord d'une liste non plus.

Dans le JSON : `existent`, `vus`, `jamais_vus` (`ecran`, `ouvert_par`, `appareils`), `pas_essayes` (`ecran`, `boutons`, `pourquoi`).

## La manette

Sur la télé, chaque écran est parcouru depuis son bouton choisi, ou le plus en haut à gauche, dans les quatre directions.

| Code | Ce qu'il dit |
| --- | --- |
| `tous.parcours` | un bouton qu'aucune direction n'atteint |
| `tous.sortie` | la manette sort de la fenêtre et choisit un bouton du jeu derrière |
| `tous.premier` | rien n'est choisi à l'ouverture, à regarder |

`NextSelection…`, `SelectionGroup` et `SelectionBehavior…` sont suivis. Roblox ne publie pas son choix exact entre deux voisins : le calcul d'ici en est proche, pas identique.

## Les touches

`--touches` lit les réglages et les scripts en un dixième de seconde, sans jouer. Chaque touche est suivie de son réglage à ce qu'elle fait : `InputBegan` de `UserInputService`, `BindAction`, `IsKeyDown`, `ProximityPrompt`, en Blood ou en Luau. Le rapport complet et `studio note` disent la même chose, sous le code `touches.F`.

| Quand | Ce que cela veut dire |
| --- | --- |
| toujours | la touche agit pendant le jeu : deux « toujours » sur une touche sont un défaut moyen |
| parfois | seulement fenêtre ouverte, dans un mode, pendant une manche : ne gêne personne |
| près d'un objet | un `ProximityPrompt` : avec un « toujours », à regarder |

- « Parfois » se lit dans la condition : une fenêtre `.Visible`, un attribut, un nom qui commence à `false` ou `()` et change ensuite, une action que le script défait avec `UnbindAction`. Un bouton (`.Activated`) compte comme visible.
- Un partage voulu s'écrit dans les réglages de l'un des deux, avec le nom de l'autre, kit ou script : `Shared: Table { F: ["mouvements"] }`. Un troisième serait encore dit.
- Un script qui lit les réglages d'un autre kit connaît ses touches : les deux ne sont pas accusés.
- `player.GetAttribute("Key") || Settings.Key` : la touche de départ est contrôlée et dite « au choix du joueur ». Ce qu'il choisit ensuite n'est pas vu : le jeu doit refuser une touche prise.
- La touche donnée n'est écoutée par personne dans ce jeu. I et O, la marche, le saut et A de la manette n'y sont jamais. En changer une peut en réveiller une autre : relancer.
- Une touche connue seulement pendant la partie n'est pas devinée. `InputAction` et `InputBinding` de Roblox ne sont pas lus, ni les `ProximityPrompt` posés dans une carte.
- Deux boutons de kits au même endroit : la place donnée est essayée sur les six appareils, sans ce que les scripts déplacent. La visite donne la sienne d'après ce que la partie a montré.

## Les états

`--etats` joue six parties par appareil et ne redit que ce que le jeu chargé n'a pas.

| État | Ce que la partie fait |
| --- | --- |
| chargé | rien de plus |
| `vide` | scores à 0, et à 0 aussi les attributs d'au moins 20 |
| `plein` | les mêmes à 987 654 321 987 |
| `erreur` | `DataStoreService` échoue à chaque appel |
| `coupe` | après l'arrivée, plus aucun message ne passe entre le joueur et le serveur |
| `double` | chaque texte d'au moins deux lettres est écrit deux fois |

Deux règles leur sont propres : `état.coupé`, une demande sans réponse que rien n'explique dix secondes après, et `état.erreur`, une sauvegarde en panne que nul écran ne dit. `état.vide`, une liste vide sans un mot, vaut partout. « Doublé » est une épreuve dure : une traduction allonge rarement de plus de la moitié.

## Ce qui n'est pas un défaut

- Japonais, chinois, coréen, thaï, lao, birman, khmer : une ligne finit entre deux signes. Un mot de notre alphabet au milieu reste entier.
- « Sous un autre élément » (`lecture.caché`) : seulement un texte qui n'a jamais été vu libre, dans le jeu ou dans sa propre fenêtre. Un message qui passe sous une fenêtre ouverte n'est pas accusé.
- Un bouton muet est pressé de nouveau après son voisin : l'onglet déjà ouvert n'a rien à montrer. Seul dans sa liste, il est « à regarder ».

## Les corrections

- Seulement taille, place, écart, couleur et TextSize. Jamais un texte, un script ou un élément en plus.
- Écrites dans `ui/NOM.ui`, ou dans `changes/ux-ECRAN.edit` pour un écran d'un jeu existant. Un écran fait par un script est refusé : le rapport donne les mesures.
- Chaque correction est jouée sur une copie du jeu, sur les six appareils. Elle reste si son défaut a disparu et si aucun autre n'est apparu ni devenu plus grave ; sinon elle est dite « pas gardée ».
- Une ligne de liste n'est jamais agrandie : un script peut compter sur sa hauteur.
- Un bouton déplacé va à une place libre partout. Elle évite les défauts, mais peut ne pas être la plus jolie : regarder l'image.

## Mesures

Avant → après le parcours par chemins connus, six appareils, 4 cœurs, temps de calcul additionné. Un « état » est un écran du rapport, compté sur le petit téléphone.

| Jeux | États | Visite arrêtée | Écrans vus | Graves | Moyens et légers | Calcul |
| --- | --- | --- | --- | --- | --- | --- |
| Un écran par jeu, quatre styles (44) | 504 → 112 | 24 → 0 | 104 sur 112 | 0 → 1 | 64 → 57 | 75.3 → 27.5 s |
| Fiches (7) | 39 → 39 | 0 → 0 | 46 sur 59 | 0 → 0 | 3 → 3 | 29.6 → 4.9 s |
| CoinRush (1) | 1 → 1 | 0 → 0 | 1 sur 1 | 0 → 0 | 1 → 1 | 0.2 → 0.2 s |
| Kits, un par jeu (33) | 47 → 46 | 0 → 0 | 67 sur 100 | 0 → 0 | 33 → 33 | 9.8 → 7.0 s |
| Les onze écrans ensemble, quatre styles (4) | 16 → 78 | 0 → 0 | 68 sur 76 | 0 → 3 | 0 → 14 | 24.7 → 46.1 s |
| Total (89) | 607 → 276 | 24 → 0 | 286 sur 348 | 0 → 4 | 101 → 108 | 139.6 → 85.6 s |

- Ce qui a disparu était faux : « 4 appuis » pour un écran déjà vu, et « rien ne le ferme » sur une fenêtre qui a sa croix.
- Un jeu qui a les onze écrans prend deux fois plus de calcul (5 s d'attente au plus) : il en montrait 4 états, il en montre 19 ou 20.
- Les quatre graves : le nom d’un héros sombre sur son buste (`Sac`, deux styles), et le « ? » des cartes de `Invocation`, que le simulateur lit « Label » (deux jeux, fausse alerte).

## Les commandes du jeu

- `GuiService.TouchControlsEnabled = false` : le joystick et le saut de Roblox ne sont plus là, ni sur l'image, ni dans `pouces.saut` et `pouces.joystick`. C'est lu à chaque écran.
- `PreferredInput` et `GetLastInputType` suivent l'appareil : `Touch`, `Gamepad` ou `KeyboardAndMouse`. Les boutons qu'un jeu ne montre qu'aux doigts sont donc vus et jugés.
- Un bouton qui ne répond que tant qu'il est tenu est tenu un dixième de seconde avant d'être dit muet.
- `Rotation` est dessinée, celle des boîtes qui le portent comprise. Les mesures, elles, prennent la boîte non tournée, comme `AbsoluteSize`.

## Limites

- Valeurs de départ à confirmer sur de vrais appareils : place du saut et du joystick (scripts de Roblox), texte agrandi de 30 %, 20 points sur télé.
- Un écran à `ScreenInsets` None est placé dans la zone sans encoche. Son défaut est trouvé, sa place sur l'image est approchée.
- Un menu ouvert par un autre joueur, par un message du serveur ou par une valeur qui change n'est pas ouvert : il est nommé, avec ce que disent les scripts.
- `vide` et `plein` ne connaissent que les scores et les attributs : un sac gardé ailleurs reste tel quel.
- Une liste sans fond que Roblox ne dessine pas n'est pas vue : `état.vide` peut la manquer.
- Une ligne en thaï est coupée entre deux signes, pas entre deux mots ; la largeur de ses lettres est une moyenne. Le simulateur, lui, ne coupe pas encore ces langues ainsi : un `TextScaled` y est plus petit que dans Roblox.
- Les images du jeu sont montrées par un cadre ; un texte posé dessus est « à regarder ».

## Branchement dans `studio`

`build/studio ux JEU …` passe la main à `build/bloodstudio-ux`, avec les mêmes options, `--fix` compris.
