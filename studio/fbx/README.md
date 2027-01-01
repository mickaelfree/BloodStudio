# fbx : ce qui vient d'un autre logiciel

Une seule lecture pour tout le studio. Chaque format devient la même `Scene` : objets, formes, squelettes, mouvements, formes cibles, matières, images. En mètres, Y vers le haut. La commande est dans [rig](../rig/README.md).

```blood
let s = fbx.read(bytes, "perso.fbx", files)?   // files : ce que fbx.wants(bytes, nom) demande
let m = s.moment(0, 0.5)                       // le mouvement 0, à une demi-seconde
let points = s.seen(objet, m, s.worlds(m.stands))
let glb = fbx.write_glb(s)
```

Ce qui est laissé ou supposé est dans `s.notes`, en une phrase chacun. Après une lecture, tout est vérifié (`Scene.sound`) : aucun index dehors, aucun nombre infini, un objet vient après celui qui le tient.

| Fichier | Ce qu'il fait |
| --- | --- |
| `scene.blood`, `place.blood` | la scène, le temps, les points vus |
| `gltf.blood`, `gltf_write.blood` | glTF et GLB, dans les deux sens |
| `tree.blood`, `model.blood`, `curve.blood`, `moving.blood` | FBX : l'arbre, ce qu'il veut dire, ses courbes, ses mouvements |
| `dae.blood` | COLLADA 1.4 et 1.5 |
| `plain.blood` | OBJ et MTL, STL, PLY |

## Ce que chaque original sait faire

| Chez eux | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| **glTF / GLB** : places, formes, squelettes, mouvements (pas, droite, courbe), formes cibles, matières, images, données creuses, nombres serrés | oui | fait | Blender 5.3 à 0,00001 m ; sortie acceptée par `cgltf` et par le validateur de Khronos, sans erreur |
| Draco, meshopt (et ses quatre filtres) | oui, les boutiques en livrent | fait | mêmes points à 0,00005 m (16 bits) ; meshopt « high » à 0,002 m, l'arrondi de l'encodeur |
| KHR_texture_transform, couleur par point, second dépliage, tangentes | oui | fait | tests |
| KTX2, WebP, verre, tissu, vernis, variantes | non : Roblox n'a ni ces images ni ces matières | dit, ou refusé si le fichier l'exige | tests |
| **FBX** 7.x, binaire et texte : axes, unités, pivots, tours avant et après, ordre des tours, places de géométrie | oui | fait | 479 fichiers d'essai de `ufbx` (Maya, 3ds Max, MotionBuilder, ZBrush et des cas fabriqués) comparés à `ufbx` : 425 à un dix-millième de leur taille, 32 autres à moins de deux millièmes |
| FBX : courbes de Maya et de MotionBuilder, tangentes automatiques, TCB, poids, répétitions, couches | oui | fait | les mêmes fichiers |
| FBX : peaux, formes et leurs étapes, plusieurs matières, images dans le fichier | oui | fait | idem |
| FBX 6 et avant (2010) | rare ; Blender les refuse aussi | refusé, avec quoi faire | essai |
| FBX écrit octet fort d'abord | non vu hors des essais de `ufbx` | refusé | essai |
| FBX : peau par quaternions doubles | Roblox ne sait pas | lue comme une peau simple, et c'est dit | 5 fichiers : l'écart est celui des deux méthodes |
| FBX : os étiré dont la taille n'atteint pas ses enfants | un os de Roblox n'a pas de taille | approché, et c'est dit | 7 fichiers, jusqu'à 0,7 de la taille |
| NURBS, courbes, caméras, lumières, contraintes | non | laissé, et c'est dit | idem |
| **DAE** : places en matrice ou en pas, polygones, peaux, formes, mouvements, images | oui | fait | Blender 4.5 à 0,00001 m ; les fichiers d'essai d'ozz-animation |
| DAE : physique, caméras, courbes de Bézier d'un mouvement | non ; Blender écrit des droites | laissé ; une courbe est lue comme une droite, et c'est dit | |
| **OBJ** avec MTL, **STL** et **PLY** en octets ou en mots | oui | fait | Blender à 0,000001 m ; les OBJ d'essai de `ufbx` |

Les 22 fichiers qui restent au-dessus de deux millièmes : les 12 des deux lignes du tableau, trois fichiers fabriqués pour être faux, deux qui contiennent des nombres infinis et trois écrits octet fort d'abord (refusés), et deux dont `ufbx` lit autrement la pose au repos ; leurs mouvements sont justes.

63 000 fichiers abîmés au hasard, tous formats : une réponse à chaque fois, jamais un arrêt brutal.

## Les fichiers témoins

`temoins/` : un petit personnage fait par nous (21 os, 420 triangles, une forme `jawOpen`, une image de 8 points de côté, deux caisses l'une dans l'autre), qui marche 0,8 s. Écrit par Blender 5.3.1 (FBX, GLB) et 4.5.18 (DAE), serré par glTF Transform 4.5.1 (Draco, meshopt, creux). `temoin.attendu` donne, d'après Blender, chaque os et un point sur neuf à quatre instants. Les fichiers de `ufbx` et d'ozz-animation ne sont pas dans le dépôt.

## Sources

- [ufbx](https://github.com/ufbx/ufbx/tree/29903ab594e6c569e41ec1bf683aff23a5356116), Samuli Raivio, [MIT](LICENSE-ufbx.txt) : `curve.blood` en est adapté ; `model.blood` et `moving.blood` en suivent l'ordre des places, des étapes et des couches.
- glTF 2.0, ses extensions et COLLADA : les normes du groupe Khronos.
- Les aides de lecture du JSON viennent de `sculta/src/received.blood`, GPL-3.0-or-later.
- Blender est sous GPL-2.0 ou plus : ses fichiers ont été comparés, son code n'a pas été copié.
