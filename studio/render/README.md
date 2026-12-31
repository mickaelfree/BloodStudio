# render : dessiner un jeu comme Roblox Studio

```sh
render JEU.rbxl --camera X,Y,Z,YAW,PITCH --size LxH -o image.png
```

- Même caméra et mêmes angles que `rustudio --camera`.
- Les formes et les images viennent de `$BLOODSTUDIO_ASSETS`, sinon de `~/.cache/blood-studio/assets/ID`. Rien n'est téléchargé. Ce qui manque est compté (`missing=`), et une forme absente reste une boîte.
- `--time S` laisse vivre les particules et les traînées S secondes avant l'image (2 par défaut).
- `--moves FICHIER` applique ensuite les lignes `part` et `gone` d'une partie (`docs/PLAY.md`).
- `--late` fait arriver les fichiers après l'ouverture, comme dans une fenêtre. L'image finale est la même.
- `--speed N` dessine N fois et donne les temps.
- Même jeu, même caméra, même machine : même image, octet pour octet. Le hasard des particules vient du numéro de l'objet.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `read.blood` | Du jeu ouvert à la liste d'objets. |
| `world.blood` | La liste. `World.put`, `World.drop` et `World.follow` changent un objet pendant Play. |
| `frame.blood` | Ce que la caméra voit, trié et regroupé par forme et par images. |
| `light.blood`, `voxels.blood`, `sky.blood` | Soleil, ombres, lumière des lampes en cubes, ciel. |
| `effects.blood` | Particules, faisceaux, traînées. |
| `stage.blood`, `shader.blood` | L'ordre des dessins et les calculs de la carte graphique. |
| `gl.c` | Passe les tableaux à OpenGL 3.3 ou OpenGL ES 3.0. Aucune décision. OpenGL ES et la fenêtre GTK n'ont pas encore été essayés. |

Dans une fenêtre (`GtkGLArea`), le contexte OpenGL doit être actif :

```
let stage = render.Stage.new()?
stage.load(world)                    // au début, ou après une nouvelle forme ou image
world.follow(line)                   // une ligne `part` ou `gone` ; ou put et drop
stage.changed(world)                 // après ces lignes
world.duplicate(from, id)            // un objet cloné : forme, images, lampes, effets
world.supply(place, move shelf)      // formes et images arrivées après ; puis stage.load
stage.advance(world, seconds)        // particules et traînées
stage.draw(world, lens, w, h, framebuffer)?
stage.close()                        // rend tout à OpenGL
```

## Écart avec Rustudio 0.11.5

Dix jeux inventés, même caméra, 960 x 540, sans carte graphique. L'écart moyen est sur 255. Les deux colonnes suivantes donnent la part des points qui diffèrent de plus de 8 et de plus de 32.

| Sujet | Écart moyen | > 8 | > 32 | Ce qui reste différent |
| --- | --- | --- | --- | --- |
| Formes | 0,30 | 0,20 % | 0,03 % | Lissage des bords. |
| Textures | 0,57 | 1,44 % | 0,25 % | Netteté des images vues de loin. |
| Matières | 0,81 | 3,99 % | 0,05 % | Bords des carreaux des matières du jeu. |
| Lumière | 0,56 | 0,17 % | 0,03 % | Rien de visible. |
| Ciel | 1,07 | 4,83 % | 0,04 % | Reflet du ciel plus fort sur le sol vu de biais. |
| Ombres | 0,35 | 0,46 % | 0,12 % | Bord des ombres. |
| Brouillard | 0,24 | 0,10 % | 0,01 % | Rien de visible. |
| Atmosphère | 0,24 | 0,13 % | 0,02 % | Rien de visible. |
| Couleurs et halo | 0,32 | 0,39 % | 0,06 % | Rien de visible. |
| Effets | 0,60 | 1,95 % | 0,47 % | La place des particules : le hasard n'est pas le même. Le faisceau est pareil. |

Le reflet du ciel diffère parce que Rustudio, sans les fichiers de Studio, n'a pas sa table de reflets. L'image de Studio lui-même n'a pas été comparée.

`tests/studio_render.sh` refait ces comparaisons en 480 x 270 avec les images de `tests/render/rustudio/`, et refuse un écart qui grandit.

## Vitesse

7 001 objets, 40 formes, un seul groupe par forme et par image, 1280 x 720. Machine de test : 4 cœurs, **sans carte graphique** (llvmpipe). Ces temps ne disent rien d'un vrai PC.

| Jeu | Triangles dessinés | Rien ne bouge | Un objet bouge (ombres refaites) |
| --- | --- | --- | --- |
| Sans niveaux de détail | 2,8 millions | 532 ms | 876 ms |
| Avec niveaux de détail dans les fichiers | 0,7 million | 239 ms | 407 ms |

Blood prépare la liste en moins de 1 ms. Le reste est le dessin en logiciel.

## Ce qui manque

- `Terrain`.
- Unions : dessinées comme leur boîte. `TrussPart` : une boîte aussi.
- Les images des matières de Roblox (herbe, bois, brique...) : seule leur couleur moyenne est là. Les `MaterialVariant` du jeu sont dessinés avec leurs images.
- Les images de Studio pour `Fire`, `Smoke`, `Sparkles` : un nuage rond les remplace.
- `BlurEffect`, `SunRaysEffect`, `DepthOfFieldEffect`, `Highlight`, `SurfaceGui`, `BillboardGui`, `Explosion`, `ForceField` autour d'un personnage.
- Ombres des lampes dans le style Realistic, personnages animés.

Les formules viennent de Rustudio 0.11.5 (GPL-3.0), <https://github.com/rustudio-org/rustudio>.
