# render : dessiner un jeu comme Roblox Studio

```sh
render JEU.rbxl --camera X,Y,Z,YAW,PITCH --size LxH -o image.png
```

- Même caméra et mêmes angles que `rustudio --camera`.
- Les formes et les images viennent de `$BLOODSTUDIO_ASSETS`, sinon de `~/.cache/blood-studio/assets/ID`. Rien n'est téléchargé. Ce qui manque est compté (`missing=`), et une forme absente reste une boîte.
- `--time S` laisse vivre les particules et les traînées S secondes avant l'image (2 par défaut).
- `--moves FICHIER` applique ensuite les lignes `part` et `gone` d'une partie (`docs/PLAY.md`).
- `--screens DOSSIER` : l'image de chaque `SurfaceGui` et `BillboardGui`, dans `ID.png` (numéro de l'objet dans le jeu ouvert, ou de la ligne `screen` de `--moves`).
- `--store` lit aussi les objets rangés hors de `Workspace`, cachés : une ligne `copy` les fait apparaître.
- `--late` fait arriver les fichiers après l'ouverture, comme dans une fenêtre. L'image finale est la même.
- `--quick yes|no|auto` : dessin rapide. `auto` le choisit quand il n'y a pas de carte graphique. `no` par défaut.
- `--once`, avec `--moves` : ne dessine que la dernière image, pas celle d'avant les lignes. Même image.
- `--told`, avec `--moves` : les lignes disent tous les effets, lampes, `Highlight` et écrans, ceux du fichier aussi, qui sont donc oubliés : sinon ils compteraient deux fois.
- Les nuages (`Clouds` d'un `Terrain`) : une couche plate et immobile, selon `Cover`, `Density` et `Color`. Dans Roblox ils ont un volume et suivent le vent ; ils ne se reflètent pas encore dans l'eau.
- `--flat` : une couleur par matière, au sol aussi, une boîte pour `TrussPart`, un nuage rond pour le feu. C'est ainsi que les images de Rustudio ont été faites ; `Shelf.flat` fait de même dans un programme.
- `--share S` : dessine à une part de la taille (0.25 à 1), puis agrandit. Plus rapide, plus flou.
- `--speed N` dessine N fois et donne les temps.
- Même jeu, même caméra, même machine : même image, octet pour octet. Le hasard des particules vient du numéro de l'objet.

## Deux moteurs, les mêmes commandes

Le même dessin sort du processeur (`soft.blood`) ou d'une carte graphique (`card.blood`), en Blood seul dans les deux cas. Le processeur est le chemin normal. La carte est une aide : libEGL est cherché pendant la marche, et seulement quand on la demande. Aucun programme ne la lie, et aucun n'en a besoin pour démarrer.

- `BLOODSTUDIO_ENGINE=gpu` demande la carte à `studio vfx`, `anim`, `film`, `texture` et au programme des modèles ; sans carte, une phrase le dit et rien n'est dessiné à sa place. Sans ce mot, le processeur dessine.
- Le programme `render` sert à comparer les deux : `--engine cpu` ou `gpu` force le choix, et `auto` prend la carte quand elle est là. La réponse dit toujours qui a dessiné.
- Une carte simulée par Mesa (llvmpipe) compte comme une carte : elle est prise si elle est installée.
- Le processeur dessine tout ce que dessine la carte : ombres douces, brouillard, ciel, eau, verre, particules, écrans du monde, flou, halo. Même entrée, mêmes octets, avec un cœur ou plusieurs.
- Un programme donne `provide { std.sys.Host, std.Unsafe, render.Asked }` : tous les cœurs, et la carte quand on la demande. Son paquet a `.Scheduler` dans ses `caps`, `allow_ffi: true` sur `render`, et `ffi: Ffi { symbols: ["dlopen", "dlsym", "@indirect"] }`. Avec `render.Cores`, le processeur seul, rien de tout cela. Les fonctions demandent `needs { render.Board }`.
- `Gl.open(3)` : une carte ou rien, pour une fenêtre qui lit elle-même OpenGL.

**Tolérance entre les deux, écrite avant la mesure** (1er janvier 2027 ; seule la scène « formes » avait été vue) : pour chacune des 23 scènes de `tests/studio_render.sh`, en 480 x 270, écart moyen d'au plus 0,60 sur 255, au plus 1,00 % des points à plus de 8, au plus 0,20 % à plus de 32.

**Mesuré** : le pire écart moyen est 0,36 (profondeur de champ faible), le pire à plus de 8 est 0,95 % (matières), le pire à plus de 32 est 0,01 %. Le témoin est llvmpipe ; aucune vraie carte n'a été essayée. Face à Rustudio, le processeur tient les mêmes limites que la carte. `tests/studio_render.sh` refait tout avec les deux, et `cli/engine_tests.blood` lance les vrais programmes sans OpenGL.

### Quel objet à ce point

`render.maps_of(world, lens, w, h)` donne, pour chaque point, le numéro de l'objet vu et sa distance, toujours par le processeur. `at(x, y)` répond pour un point (depuis le haut à gauche), `box(id)` donne le rectangle d'un objet, `seen()` ce qui est visible, du plus grand au plus petit. Le verre et l'eau comptent ; les particules, les écrans du monde et les décalcomanies non.

```sh
render JEU.rbxl --camera 0,20,40,0,-20 --who 640,360       at=640,360 id=264 studs=123.88 class=Part name=Bloc_1
render JEU.rbxl --camera 0,20,40,0,-20 --maps vue          vue-ids.png et vue-depth.png
```

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `read.blood` | Du jeu ouvert à la liste d'objets. |
| `world.blood` | La liste. `World.put`, `World.drop` et `World.follow` changent un objet pendant Play. |
| `frame.blood` | Ce que la caméra voit, trié et regroupé par forme et par images. |
| `light.blood`, `voxels.blood`, `sky.blood` | Soleil, ombres, lumière des lampes en cubes, ciel. |
| `effects.blood` | Particules, faisceaux, traînées. |
| `day.blood` | Le ciel et les effets d'image, objet par objet. |
| `after.blood` | Flou, rayons du soleil et profondeur de champ, sur l'image entière. |
| `blast.blood` | `Explosion` : ses cinq gerbes, et des images inventées. |
| `changes.blood` | Effets et lumières qu'un script crée, change ou appelle pendant Play. |
| `soil.blood` | Les images du sol : un seul tableau par jeu, posé selon les trois axes du monde. |
| `lampshade.blood` | Ce qui arrête une lampe dans le style Realistic. |
| `terrain.blood`, `terrain_table.blood` | Le terrain : cubes de `SmoothGrid`, surface, eau, couleurs des matières. |
| `marks.blood` | `Highlight` : couleur et contour par-dessus l'image. |
| `union.blood` | La forme d'une union, lue dans le jeu (`CSGMDL` 2 à 6, `SolidMesh`). |
| `screens.blood` | Où va l'image d'un `SurfaceGui` ou d'un `BillboardGui`. |
| `stuff.blood` | Les images des 38 matières de Roblox qui ne sont pas lisses, calculées ici. |
| `easel.blood`, `emoji.blood` | L'image d'un écran : cadres, textes, images. Lit le paquet de `panels.Sheet.picture`. Un changement dans `studio/panels/paint.h` vient ici. |
| `stage.blood`, `shader.blood` | L'ordre des dessins et les calculs de la carte graphique. |
| `cli/` | Le programme `render`, dans son propre paquet : `render` seul est une bibliothèque. |
| `gl.blood` | Les appels de dessin, et qui y répond : la carte ou le processeur. |
| `soft.blood` | Le processeur : images, triangles, profondeur, mélange des couleurs, bandes partagées entre les cœurs. |
| `soft_shade.blood`, `soft_cover.blood` | Les calculs de `shader.blood` et `after.blood`, en Blood. Un changement dans l'un va dans l'autre. |
| `soft_eight.blood` | Les mêmes calculs pour huit points à la fois, en normal comme en rapide : pièces avec ou sans images, verre, ciel, ombres, lumière en cubes. Même règle : un changement dans l'un va dans l'autre. Le reste (pièces trouées ou d'un seul côté, points seuls de leur triangle) va point par point. |
| `soft_land.blood` | Le sol et son eau, huit points à la fois : les lignes de `soil.blood` et de `water`, même règle. |
| `font.blood` | Les lettres : contours TrueType, surface couverte, distances. `studio/paint` et `studio/film` s'en servent. |
| `maps.blood` | Pour chaque point, quel objet et à quelle distance. |
| `card.blood` | La carte, sans C : les fonctions d'OpenGL 3.3 appelées par leur adresse. |
| `gl.c` | Le même travail pour une fenêtre (`studio/view`, `render.Gl`), qui a déjà son contexte OpenGL, aussi en OpenGL ES 3.0. OpenGL ES et la fenêtre GTK n'ont pas encore été essayés. |

Appeler d'abord `Gl.open(render.way_of(mot))`, ou avoir le contexte OpenGL d'une fenêtre. Un changement dans `gl.c` va dans `card.blood`.

```
let stage = render.Stage.new()?
stage.hurry(render.software())       // dessin rapide sans carte graphique ; change à tout moment
stage.shrink(0.6)                    // facultatif : dessine plus petit, puis agrandit
stage.load(world)                    // au début, ou après une nouvelle forme ou image
world.follow(line)                   // une ligne `part` ou `gone` ; ou put et drop
stage.changed(world)                 // après ces lignes
world.duplicate(from, id)            // un objet cloné : forme, images, lampes, effets
world.store(place, move shelf)       // pour Play : les modèles rangés (ReplicatedStorage...), cachés ; puis stage.load
world.supply(place, move shelf)      // formes et images arrivées après ; puis stage.load
stage.advance(world, seconds)        // particules et traînées
stage.draw(world, lens, w, h, framebuffer)?
stage.close()                        // rend tout à OpenGL
```

### Interfaces dans le monde

`render` place les `SurfaceGui` et les `BillboardGui`, mais ne dessine pas leurs textes ni leurs cadres : un autre programme donne une image par écran. Ceux du jeu ouvert sont déjà dans `world.screens`, sans image, donc invisibles.

```
world.canvas(id, lens, w, h)         // taille de l'image à faire, ou None si on ne la voit pas
world.paint(id, move picture, true)  // l'image, quand elle change ; true : bleu en premier, comme cairo
```

Les couleurs sont multipliées par l'opacité, comme dans cairo. Le nombre d'octets par ligne est 4 x la largeur. Pas besoin de `stage.changed` ni de `stage.load`.

Pendant Play, `world.follow` ajoute ou déplace un écran et garde son image. Les champs sont séparés par des tabulations :

```
screen ID PORTEUR FACE DESSUS LUMIERE ECLAT LOIN LARGEUR HAUTEUR [POINTS [ORDRE]]
screen ID PORTEUR -1 DESSUS LUMIERE ECLAT LOIN XS XO YS YO [X Y Z [CX CY CZ [EX EY EZ GX GY PRES LIMITE]]]
unscreen ID
```

- `PORTEUR` : le numéro de la pièce. `FACE` : 0 droite, 1 dessus, 2 arrière, 3 gauche, 4 dessous, 5 avant ; -1 pour un `BillboardGui`.
- `DESSUS` : `AlwaysOnTop`, 0 ou 1. `LUMIERE` : `LightInfluence`. `ECLAT` : `Brightness`. `LOIN` : `MaxDistance`, 0 sans limite.
- `LARGEUR HAUTEUR` : `CanvasSize`. `XS XO YS YO` : `Size`. `X Y Z` : décalage dans les axes de la pièce (`StudsOffsetWorldSpace`). `CX CY CZ` : dans ceux de la caméra (`StudsOffset`).
- `POINTS` : points par stud, 0 pour `CanvasSize`. `ORDRE` : `ZOffset`, le plus grand est devant sur une même face. `EX EY EZ` : `ExtentsOffset`. `GX GY` : `SizeOffset`. `PRES LIMITE` : `DistanceLowerLimit` et `DistanceUpperLimit`, -1 sans limite.
- `World.screen(Screen)` donne les mêmes réglages sans passer par une ligne.

Un écran `AlwaysOnTop` est dessiné à la taille réelle même avec `shrink` : son texte reste net. Quand l'image a la taille de `canvas`, ses points tombent sur ceux de la fenêtre.

### Terrain

- `SmoothGrid`, `MaterialColors` et les réglages de l'eau sont lus dans le jeu. Les données abîmées sont refusées et comptées dans `missing=`.
- Un objet par bloc de 32 x 32 x 32 cubes : le sol d'un côté, l'eau de l'autre. Loin, un bloc a deux copies plus légères, sans trou avec le bloc voisin.
- Chaque matière montre son image, calculée par `stuff.blood`, avec son relief ; la couleur moyenne reste celle de la table. Les images suivent le monde, pas les blocs : rien ne se voit où deux blocs, deux pentes ou deux triangles se touchent. Entre deux matières, la plus haute couvre l'autre.
- Le tableau est fait à la première image : environ 25 ms par matière présente (0,54 s pour les 21).
- L'eau bouge avec `stage.advance`. Le dessin rapide garde l'eau, sans le reflet des objets.
- **Un bloc reçoit ses triangles quand une image le montre** (`Shelf.later`, `World.lay_later`), et pas plus fins qu'il ne faut ; la caméra qui s'approche les refait. Le programme d'essai, `replay`, `film` et la vitrine s'en servent. Sur 4 096 studs, tout mailler pèse 9,6 millions de points et 46 millions d'indices, 650 Mo, gardés deux fois. Une image de `replay` passe de 3,4 à 1,5 s et de 1,9 à 0,7 Go ; `studio film`, quinze secondes en 1920 x 1080, de 225 à 207 s et de 6 à 1,6 Go. Mêmes octets. Une fenêtre garde `World.lay` : elle s'arrêterait à chaque tour de caméra. Ranger ce maillage sur le disque a été écarté : 270 Mo par vue pour épargner moins du tiers d'une image ; `replay` garde les images finies.
- Le sol arrête la lumière des lampes et du ciel. Il ne change pas pendant Play.

### Highlight

Ceux du jeu ouvert sont dessinés sans rien appeler, 31 à la fois comme dans Roblox. Un `Highlight` rangé dans un modèle suit ses copies. Pendant Play, `world.follow` en ajoute, en change ou en retire, avec des tabulations :

```
mark ID DESSUS R V B PART R V B PART PIECE...
unmark ID
```

- `DESSUS` : 1 pour `AlwaysOnTop`, 0 pour `Occluded`. Première couleur : l'intérieur ; deuxième : le contour. De 0 à 255.
- `PART` : 1 moins la transparence. `PIECE` : les numéros de toutes les pièces du modèle.
- `world.mark(Halo.new(id, parts))` fait la même chose, par exemple pour montrer la sélection dans un éditeur.

### Effets et lumières pendant Play

Les effets du jeu ouvert vivent avec `stage.advance`. Ce qu'un script crée ou change arrive par `world.follow`, avec des tabulations :

```
fx ID CLASSE PIECE NOM=VALEUR NOM=VALEUR...
emit ID N
clear ID
forward ID IMAGES
offset ID X
gone ID
```

- `CLASSE` : `ParticleEmitter`, `Fire`, `Smoke`, `Sparkles`, `Explosion`, `Beam`, `Trail`, `PointLight`, `SpotLight` ou `SurfaceLight`.
- `fx` dit l'état complet : une propriété absente a sa valeur habituelle. La même ligne avec d'autres valeurs change l'effet, et les grains déjà partis restent.
- Les valeurs s'écrivent comme `rbxl` les donne : `Size=0 1 0 1 0 0`, `Color=0 1 0 0 0 1 0 0 1 0`, `EmissionDirection=5`, `Texture=rbxassetid://12`.
- `Explosion` : `PIECE` vaut -1, et `Position=X Y Z` dit où. Elle éclate une fois. Après `gone`, ce qu'elle a lancé finit de voler.
- En plus : `At=` la place d'un `Attachment` sur la pièce (`CFrame`) ; `Anchored=true` si la pièce est ancrée ; `From=ID` si la pièce est un clone, pour remplacer la copie de cet effet ; `Part0= At0= Part1= At1=` les deux bouts d'un `Beam` ou d'un `Trail`.
- `emit`, `clear` et `offset` sont `Emit`, `Clear` et `SetTextureOffset`. Ils agissent à l'image suivante, dans l'ordre. `forward` est `FastForward`, que Roblox réserve aux plugins.
- Avec -1 comme `PIECE`, `CLASSE` est aussi `Lighting`, `Sky`, `Atmosphere`, `BloomEffect`, `ColorCorrectionEffect`, `BlurEffect`, `SunRaysEffect` ou `DepthOfFieldEffect`. La première ligne `Lighting` remplace tout le ciel du fichier ; les autres suivent une par une. `gone` enlève l'objet.
- `form PIECE N` : la forme d'une pièce (numéro de `PartType`), avant ou après sa ligne `part`. Une boule et un cylindre restent ronds quelles que soient les trois tailles. Une pièce dont la forme vient d'un fichier, d'un `SpecialMesh` ou d'une union la garde. `world.reform(id, n)` fait la même chose.
- `look PIECE MATIERE REFLET [R V B]` change la matière (son numéro dans Roblox) et `Reflectance` ; les trois cases de plus teignent l'image de la pièce, comme `SurfaceAppearance.Color`. Une pièce qui montre sa propre image la garde.
- `world.duplicate_form(de, id)` copie une pièce sans ses lampes ni ses effets ; `copy` les copie.
- Après `fx` ou `look`, appeler `stage.changed`. `stage.load` n'est utile que si des fichiers arrivent. Une image pas encore lue est ajoutée à `world.missing` et vient avec `world.supply`.
- Une lumière créée, changée ou éteinte se voit à l'image suivante : seuls les cubes qu'elle touche sont refaits. Un objet qui bouge garde l'ancienne ombre des lampes au plus 30 images.
- Une ligne `fx` coûte moins de 0,1 ms. Un effet à plus de 1 024 studs de la caméra est arrêté.

Dans le programme d'essai, `--steps S` fait passer S secondes à chaque ligne vide de `--moves`, et `--ranked` donne à chaque effet les tirages de Rustudio lancé avec `--fixed-dt 1/60`.

### Ombres des lampes

- Styles doux : les cubes de quatre studs arrêtent la lumière, comme avant.
- Style Realistic (`LightingStyle`, ou `Technology` Future) : une lampe dont `Shadows` est vrai n'éclaire plus à travers les murs. **Huit lampes au plus en même temps**, les plus proches de la caméra dont la lumière se voit. Les autres traversent encore les murs, et c'est dit : `stage.unshaded`, et `unshaded=N` dans la réponse de `render`.
- Chaque lampe regarde le lieu dans six carrés de 256 points, refaits seulement si elle change ou si quelque chose bouge près d'elle.
- La pièce qui porte la lampe ne la cache pas : seules les faces tournées vers la lampe arrêtent la lumière.
- Le dessin rapide, dans ce style, n'avait aucune lampe ; il a maintenant celles des cubes.
- Coût, 960 x 540, 4 cœurs, une petite pièce : 29,4 ms sans ombres, 30,6 ms avec deux lampes, 36,1 ms avec dix lampes dont huit à ombres.

## Écart avec Rustudio 0.11.5

Vingt-trois jeux inventés, même caméra, 960 x 540, sans carte graphique. L'écart moyen est sur 255. Les deux colonnes suivantes donnent la part des points qui diffèrent de plus de 8 et de plus de 32.

| Sujet | Écart moyen | > 8 | > 32 | Ce qui reste différent |
| --- | --- | --- | --- | --- |
| Formes | 0,30 | 0,20 % | 0,03 % | Lissage des bords. |
| Formes au loin | 0,28 | 0,19 % | 0,05 % | Rien de visible. |
| Textures | 0,57 | 1,44 % | 0,25 % | Netteté des images vues de loin. |
| Matières | 0,81 | 3,99 % | 0,05 % | Bords des carreaux des matières du jeu. |
| Lumière | 0,56 | 0,17 % | 0,03 % | Rien de visible. |
| Ciel | 1,07 | 4,83 % | 0,04 % | Reflet du ciel plus fort sur le sol vu de biais. |
| Ombres | 0,35 | 0,46 % | 0,12 % | Bord des ombres. |
| Brouillard | 0,24 | 0,10 % | 0,01 % | Rien de visible. |
| Flou et halo | 0,31 | 0,35 % | 0,00 % | Rien de visible. |
| Rayons du soleil | 0,18 | 0,10 % | 0,00 % | Rien de visible. |
| Profondeur de champ | 0,35 | 0,47 % | 0,07 % | Rien de visible. |
| Particules | 0,48 | 0,53 % | 0,01 % | Rien de visible : quinze réglages, comparés grain par grain. |
| Explosion | 0,24 | 0,42 % | 0,03 % | Rien de visible, avec les mêmes images inventées des deux côtés (480 x 270). |
| Effets joués par un script | 0,42 | 0,25 % | 0,00 % | Rien de visible : traînées, faisceau, `Emit`, lumière créée. |
| Atmosphère | 0,24 | 0,13 % | 0,02 % | Rien de visible. |
| Couleurs et halo | 0,32 | 0,39 % | 0,06 % | Rien de visible. |
| Eau et reflets | 1,47 | 8,15 % | 0,08 % | Reflet du ciel plus fort, vu de biais. |
| Unions | 0,51 | 1,34 % | 0,33 % | Une pièce négative non utilisée : ses faces cachées. |
| Interfaces dans le monde | 0,40 | 0,75 % | 0,21 % | Bords, lisses ici. |
| Terrain et lac | 1,25 | 0,86 % | 0,11 % | Ombres douces au pied des pentes. |
| Highlight | 0,44 | 0,31 % | 0,09 % | Lissage des bords. |
| Effets | 0,60 | 1,95 % | 0,47 % | La place des particules : le hasard n'est pas le même. Le faisceau est pareil. |

Le reflet du ciel diffère parce que Rustudio, sans les fichiers de Studio, n'a pas sa table de reflets. L'image de Studio lui-même n'a pas été comparée.

`tests/studio_render.sh` refait ces comparaisons en 480 x 270 avec les images de `tests/render/rustudio/`, et refuse un écart qui grandit.

Rustudio choisit seul sa qualité. Sans carte graphique, il descend : ombres du soleil, reflets et bords lisses sont coupés, et une pile de vitres paraît bleu sombre. Les écarts ci-dessus sont mesurés avec sa qualité haute (`RUSTUDIO_PERF_QUALITY=manual RUSTUDIO_PERF_DETAIL=high RUSTUDIO_PERF_SHADOWS=full`). Comparer avec sa qualité automatique donne des différences qui ne viennent pas d'ici.

## Vitesse

1280 x 720, 4 cœurs, **sans carte graphique** (llvmpipe). Ces temps ne disent rien d'un vrai PC.

| Jeu inventé | Dessin | Triangles | Appels | Rien ne bouge | Un objet bouge |
| --- | --- | --- | --- | --- | --- |
| 9 401 objets, 700 formes, 4 544 visibles | normal | 418 044 | 2 612 | 213 ms | 210 ms |
| le même | rapide | 327 108 | 701 | 59 ms | 55 ms |
| le même | rapide, `--share 0.5` | 327 108 | 701 | 42 ms | 40 ms |

Terrain seul, 2 048 x 2 048 studs à moitié sous l'eau (512 blocs lus) : 166 ms en normal, 41 ms en rapide, 20 ms en rapide avec `--share 0.5`. Ouvrir ce jeu et dessiner une image prend 0,7 s.

Un `Highlight` ajoute environ 0,7 ms en rapide avec `--share 0.5`, 3 ms en normal.

Le dessin rapide enlève les ombres précises, les reflets, le verre qui déforme, le halo, les rayons du soleil, la profondeur de champ, les coins sombres et les bords lisses. La lumière en cubes garde des ombres douces. Quand un objet bouge, seule la partie des ombres qu'il touche est refaite. La caméra qui marche et tourne coûte autant qu'une image immobile. Dessiner d'abord la profondeur a été essayé : plus lent ici (192 contre 224 ms), donc pas gardé.

Les appels comptent peu ici : le même jeu avec 40 formes au lieu de 700 passe de 701 à 41 appels et gagne environ 5 ms.

Un appel sert à toutes les pièces qui ont la même forme et les mêmes images ; dans le dessin normal, les ombres en ajoutent.

Au-delà de 24 points de rayon à l'écran, un objet garde sa forme la plus fine (96 en dessin rapide).

### Par le processeur

La couleur d'un point n'est calculée qu'une fois, pour l'objet qu'on y voit : d'abord la distance de tous les objets pleins, ensuite leurs couleurs. Le flou des ombres, le halo, les coins sombres et les dernières couleurs vont par quatre ou huit nombres à la fois (`std.simd`). Les sommes se font dans le même ordre : 46 images (les 23 scènes, en normal et en rapide) sont les mêmes, octet pour octet, qu'avant ce changement.

4 cœurs, 1er janvier 2027, les deux programmes lancés l'un après l'autre. « Avant » est le commit 851c22e.

| | avant | maintenant |
| --- | --- | --- |
| `studio film`, CoinRush 1920 x 1080, deux prises, moyenne de trois essais | 227 ms | 168 ms |
| le même, `--rapide` | 38,6 ms | 33,3 ms |
| CoinRush 960 x 540, la caméra marche | 50 ms | 33 ms |
| le même, rapide | 20 ms | 15 ms |
| `big`, 1 001 objets, 960 x 540 | 105 ms | 88 ms |
| le même, rapide | 38 ms | 29 ms |

Ensuite, le même jour (commit 52fb4de, comparé à la base a382dd0) : 4 cœurs, les deux programmes lancés tour à tour.

| | avant | maintenant |
| --- | --- | --- |
| `studio film --rapide`, deux prises de CoinRush, médiane de cinq essais | 32,0 ms | 26,1 ms (18 % de moins) |
| les 23 scènes, rapide, 960 x 540, somme | 481 ms | 318 ms (34 % de moins) |
| les 23 scènes, normal, somme | 1 360 ms | 1 358 ms |

Le film est le même fichier, octet pour octet. Les 23 scènes aussi, en normal et en rapide, avec `--flat`. Le gain vient de `soft_eight.blood`, et de la lumière en cubes qui saute les rangées vides. Un test dessine des scènes des deux façons et compare les octets (`Gl.open(5)` : un point à la fois).

Depuis le 2 janvier 2027, le dessin normal va lui aussi par huit points : surfaces avec leurs images, verre, ciel avec étoiles ou images, ombres du soleil, coins sombres, halo. Comparé au commit 77a6e3db, les deux programmes lancés tour à tour, `--speed 12`, la caméra marche, 4 cœurs :

| jeu, vu de 0,20,40,0,-20 | normal 1920 x 1080, avant | maintenant | rapide 1280 x 800, avant | maintenant |
| --- | --- | --- | --- | --- |
| CoinRush | 142 ms | 64 ms | 11 ms | 7 ms |
| DernierPhare | 250 ms | 106 ms | 23 ms | 16 ms |
| ForgeDesAbysses | 500 ms | 241 ms | 95 ms | 60 ms |
| RucheDesVents | 347 ms | 138 ms | 41 ms | 30 ms |
| HorlogeFolle | 368 ms | 128 ms | 78 ms | 46 ms |

Mêmes octets qu'avant : 84 images au hasard de six jeux et les 23 scènes, en normal et en rapide ; et avec 1, 3 et 4 fils. La fenêtre, `replay` et `vitrine` se servent du même moteur.

Le sol et l'eau ensuite, comparés au commit ae5e1cb0 sur l'île de `crique.terrain` (1 024 studs, 343 000 triangles) :

| vue | normal 1920 x 1080, avant | maintenant | rapide 1280 x 800, avant | maintenant |
| --- | --- | --- | --- | --- |
| au large, 0,40,620 | 493 ms | 312 ms | 129 ms | 78 ms |
| sur la plage, 0,14,420 | 465 ms | 256 ms | 121 ms | 69 ms |
| d'en haut, 0,120,520 | 603 ms | 390 ms | 164 ms | 97 ms |
| au ras de l'eau, 60,8,330 | 453 ms | 245 ms | | |

Mêmes octets : 120 vues de cette île, 60 des six jeux et les 23 scènes, en normal et en rapide. Ce qui coûte encore : lire les images du sol, jusqu'à trois matières et trois sens par point.

Le sol avec ses images coûte plus que sa couleur moyenne : la scène du terrain, 960 x 540, en normal, passe de 92 à 142 ms. Un jeu sans terrain ne paie rien.

Les temps du film comptent les matières neuves et la vidéo. Le dessin en C par Mesa était 24 % plus rapide que l'ancien en normal et 27 % en rapide : ce temps est regagné en normal, à moitié en rapide. `--lto full` a été essayé : plus lent.

## Ce qui manque

- Processeur : les bords des images très inclinées sont lus par le calcul exact, pas par groupes de quatre points comme une carte ; c'est sans doute l'essentiel de l'écart sur les matières (pas prouvé). Pas d'instructions vectorielles écrites à la main.

- Terrain : les matières du jeu posées au sol (`MaterialVariant` qui remplace une matière, `TerrainDetail`), l'herbe qui dépasse (`Decoration`), la lave qui brille, les petites rides de l'eau. Le sol modifié pendant Play.
- Union sans forme dans le jeu ni dans les fichiers : une boîte. `SmoothingAngle` et les anciens dictionnaires `CSGK` ne sont pas lus.
- `Explosion` : images inventées ; mouvement, taille et couleurs suivent Rustudio, pas le détail du feu.
- `ForceField` autour d'un personnage.
- Ombres des lampes dans le style Realistic : au-delà de huit lampes ; sur les particules ; et le bord d'une `SurfaceLight`, dont l'ombre part du milieu de la face.
- Personnages animés. Un `Tool` enregistré dans un personnage est dessiné à sa place ; en jeu, sa place vient du programme qui joue.

## Écarts fermés

![Avant à gauche, après à droite](avant-apres.png)

Avant à gauche (`--flat`), après à droite. `LOOKS_TO=DOSSIER blood test render_cli -k looks` refait ces images. Aucune n'a été comparée à Roblox Studio : la source dit ce que Roblox fait, pas que le résultat est le même.

![Avant à gauche, après à droite](avant-apres-2.png)

De haut en bas : formes dites par un script, sol, lampe dans une pièce, lampe au-dessus d'une table.

| Écart | Ce que dit la source | Ici | Pas prouvé |
| --- | --- | --- | --- |
| Images du sol | Chaque matière du terrain a son apparence, montrée par une photo (`parts/terrain.md`) ; répétition, netteté et couleur de chaque bord : table de Rustudio, inchangée | 21 images calculées, relief, trois côtés | Le dessin exact ; les huit matières récentes prennent l'image d'une ancienne, comme leur couleur |
| Ombres des lampes, Realistic | `Shadows` « will project shadows if light is blocked by an obstacle » (`classes/Light.yaml`) | Huit lampes, six carrés chacune | Le nombre de lampes de Roblox, la douceur du bord, et qu'une lampe ne soit pas cachée par sa propre pièce : la page ne le dit pas |
| `form` pendant Play | `docs/PLAY.md` | Boule, cylindre, coin, angle, ronds quelles que soient leurs trois tailles | |
| Images des matières | Chaque matière de base a ses images de couleur, de relief et de rugosité, et de métal pour certaines ; leur calcul n'est pas celui d'une `MaterialVariant` (`parts/materials.md`) | 38 images originales calculées, sans couture, avec relief ; la couleur moyenne reste celle de la table. Elles sont posées comme une `MaterialVariant` | Le dessin exact, le sens du bois, la rugosité et le métal (gardés comme avant) |
| `TrussPart` | 2 x 2 x n studs, trois `Style`, ni `Decal` ni `Texture` (`classes/TrussPart.yaml`, `enums/Style.yaml`) ; les appuis changent de sens à chaque section de 2 studs, ou sur deux côtés et à la moitié ([wiki](https://breezewiki.discard.no/roblox/wiki/Part), lu par un moteur de recherche) | Les trois styles, creux, avec leur ombre | L'épaisseur des barres ; l'allure des styles ne vient que du wiki |
| `Fire`, `Smoke`, `Sparkles` | `Fire` a deux émetteurs ; l'image de `Smoke` est en partie transparente (`classes/Fire.yaml`, `classes/Smoke.yaml`). Mouvement, taille et couleurs : Rustudio, inchangés | Une flamme, une étincelle, une fumée et une étoile dessinées ici | Le dessin des images de Studio |
| Écran porté par un `Model` | Il est montré ([forum](https://devforum.roblox.com/t/billboardguis-adorned-to-models-dont-update-their-position-properly/2745851)), alors que `classes/BillboardGui.yaml` ne promet que `BasePart` et `Attachment` | Au milieu de la boîte du modèle | Le point exact : milieu ou pivot |
| Ordre entre écrans | `ZOffset` range les `SurfaceGui` d'une même face, sans les éloigner de la surface (`classes/SurfaceGui.yaml`) | Le plus grand est devant, à la même place | Que le plus grand soit devant : la page ne le dit pas |
| `SurfaceGui` courbé | Ni `Shape` ni `HorizontalCurvature` dans `classes/SurfaceGui.yaml` ; réservés aux scripts de Roblox ([forum](https://devforum.roblox.com/t/surfaceguiwrapable/17853)) | Rien à dessiner : un jeu ne peut pas s'en servir | |

Les fichiers cités sont sous `content/en-us/` (`parts/`) et `content/en-us/reference/engine/` (`classes/`, `enums/`) de [Roblox/creator-docs](https://github.com/Roblox/creator-docs), CC BY 4.0, révision `5ed90bf4`, lus le 1er janvier 2027.

Les formules viennent de Rustudio 0.11.5 (GPL-3.0), <https://github.com/rustudio-org/rustudio>.
