# Des personnages habillés, depuis une fiche

```sh
studio perso kits/heros                      les tenues et les créatures, leur poids, ce qui ne va pas
studio perso kits/heros --images             toutes, en marche, en noir, les visages : kits/heros/build/perso/
studio perso kits/heros vigie                une seule, de face, de côté, de dos, puis en mouvement (15 pièces, 6 blocs)
studio perso dessin IMAGE [FICHE]            une première fiche, lue dans un dessin de face sur fond uni
studio perso kits/heros --code kits/heros/code/shared/HerosTenues.blood     après un changement
```

Code 0 : rien à redire, 2 : la fiche est à corriger. Une tenue refusée ne change pas le module.

## La fiche d'une tenue, `tenues/NOM.tenue`

```
nom Vigie du phare
visage calme
peau E2A982
palette F2B632 2F5D73 B5482F 7A4A2C
cheveux court 4
coiffe suroit 1 2
haut manteau 1 2 blanc
bas pantalon 2
pieds bottes 3 4
accessoire lanterne 4 1*
```

Après chaque mot, ses couleurs : 1 à 4 dans la palette, `1*` qui brille, `peau`, `noir`, `blanc`. Un mot inconnu donne la liste des mots possibles. Plusieurs lignes `accessoire`.

| Ligne | Choix |
| --- | --- |
| `visage` | calme joie rire surprise colere douleur tristesse fatigue |
| `cheveux` | court meches carre chignon boucles crete queue aucun |
| `coiffe` | aucune suroit lunettes capuche casque dome voile fourrure aviateur toque champignon anneau |
| `haut` | tunique manteau tablier plastron robe combinaison parka blouse |
| `bas` | pantalon jupe short bouffant plates |
| `pieds` | bottes sabots palmes fourrees sandales greves |
| `mains` | nues gants gantelets manchettes bandes |
| `accessoire` | ceinture lanterne marteau carquois cape carapace bouteilles rubans ruche raquettes ailes echarpe louche canne epaulettes sac collerette corne |

Un nouveau vêtement se coupe dans `wardrobe.blood`, une fois pour toutes les couleurs. Un morceau tient à une seule partie du corps et ne passe jamais un coude ni un genou.

## La fiche d'une créature, `creatures/NOM.creature`

```
palette 6F9A4C 8C93A1 6B4A34 F2E6C8           quatre à six couleurs
pas 2.2                                        studs faits par un tour de marche
os corps - 0 0.7 0                             une articulation : ce qui la tient, sa place debout
bloc patte_d 0.36 0.32 -0.06 0.5 0.64 0.66 3   os, place, tailles, couleur, puis trois angles si elle penche
oeil corps 0.26 1.34 -0.64 0.18 0.3 0.1 noir   se ferme pour cligner ; aussi coin, boule (une taille), rond (large, haut)
marche patte_d hoche 36 0                      une vague : quoi, ampleur, départ de 0 à 1, [fois par tour], [valeur de base]
attente corps haut 0.03 0                      hoche tourne penche en degrés, cote haut arriere en studs
coup corps hoche -26                           ajouté au milieu d'un coup
```

## Ce qui est refusé

- Un morceau qui entre de plus de 0,45 stud dans un autre, au-delà de ce que font les corps nus, pendant repos, course, saut, poings, pied ou épée (12 moments chacun, 15 pièces et 6 blocs). Les mouvements viennent de `kits/mouvements/anims`. Un croisement plus petit peut se voir.
- Deux tenues dont les ombres noires de 120 points diffèrent de moins de 14 %, de face et de côté.
- Plus de 44 morceaux pour une tenue, 40 pour une créature ; une créature sans œil, ou qui s'enfonce de plus de 0,12 stud.

## Lire un dessin

Il cherche les épaules et le visage, pose le dessin sur notre corps, garde les quatre plus grandes couleurs, puis essaie chaque vêtement et garde celui qui ressemble le plus. Ce qu'il ne comprend pas est dit, avec l'endroit et la couleur, en lignes `# ?` dans la fiche.

Mesuré sur les douze tenues dessinées à plat : 24 mots justes sur 48 (haut, bas, mains, coiffe), 39 couleurs sur 48, 11 peaux sur 12 au moins. Les erreurs sont surtout des voisins : parka pour combinaison, suroît pour voile. C'est un départ, pas une copie.

Limites : un seul personnage, debout, de face, entier, sur un fond uni ; un vêtement de la couleur du fond est perdu ; le dos et l'humeur ne sont pas lus. Essayé seulement sur nos propres images, à plat et ombrées, pas sur un dessin à la main.

## Poids

La plus lourde : 53 blocs avec son corps. Vingt des plus lourdes : 1060 blocs et 49 720 faces, comptées avec les formes de notre rendu. Roblox a les siennes, et aucun téléphone n'a été mesuré.

## Des créatures par centaines

```sh
studio perso creatures                                         l'aide et un exemple de fiche
studio perso creatures mots                                    tous les mots
studio perso creatures exemples/menagerie.creatures DOSSIER    200 créatures, une douzaine de secondes
studio perso creatures DESSIN.png DOSSIER [--profil]           une créature depuis un dessin à soi
studio perso creatures --gestes kits/pets/code/shared/CreaturesGestes.blood   après un changement de gestes.blood
```

```
serie Ménagerie                          creature Veilleur des Braises
  familles pattes oiseau dragon slime      famille dragon
  elements feu glace nature ombre          element feu
  rangs 5                                  rang 5 sur 5
  formes 2      la bête et sa grande       forme 2
  graine 7                                 corps cou    cornes belier    queue massue
```

Une ligne par mot. Onze familles : pattes oiseau poisson dragon slime insecte golem plante serpent esprit boule. Ce qui n'est pas dit est choisi par la graine. Deux silhouettes noires, de côté et de face, qui partagent plus de 90 % (`ressemblance`) : la créature est refaite. Un commun est nu et terne ; un légendaire a quatre ailes, des cornes, une parure sur le dos et autour de la tête, et ce qui flotte autour.

| Fichier | Pour quoi |
| --- | --- |
| `planche.png`, `planche-blocs.png` | à regarder d'abord : les modèles, puis ce que le jeu montre sans modèle envoyé |
| `vues/` | avec `--vues` : quatre côtés, coup, deux pas, vol, repas, sommeil |
| `glb/` | un modèle par créature : douze os et six mouvements |
| `couleur-1.png`, `dur-1.png`, `metal-1.png`, `feu-1.png` | les images partagées, jusqu'à 256 créatures chacune |
| `CreaturesCatalogue*.blood` | à copier dans `code/shared` d'un jeu qui a le kit `pets` |
| `heros/creatures/` | les mêmes pour le kit `heros`, qui dessine les ennemis |
| `numeros.txt`, `creatures.rbxm` | noter les numéros de Roblox, relancer : le dossier `Creatures3D` est prêt pour `ReplicatedStorage` |
| `icones/`, `icones-N.png`, `serie.json` | images de 256 et planches ; faces, points, voisine la plus proche |

Dans `PetsSettings` : `Creature: "fox"` pour un pet ; `Creatures: Table { Element: "feu" }` à la place de `Pets` pour un œuf entier, chances et gains selon le rang. Trois pareilles deviennent la grande forme.

Le kit `ennemis` les dessine par `Creature: "slime_ombre_2"` dans une ligne de `Kinds`, une fois `exemples/ennemis.patch` appliqué à `EnnemisScreen.blood`. Sans lui, passer par `heros/creatures/`.

Un dessin : fond uni, une seule bête entière. Il est gonflé comme une peluche, avec ses couleurs ; le dos est celui de la face, sans les yeux. Deux pattes vues séparées bougent ; le reste va d'un bloc et ses yeux ne se ferment pas.

Limites : `studio anim` ne connaît que le corps humain ; les bêtes prennent ses calculs et les vagues des fiches `.creature`, dans `gestes.blood`. Le `.glb` et `creatures.rbxm` n'ont jamais été ouverts dans Roblox. Les silhouettes sont comparées entre elles, pas à celles d'autres jeux.

## Des tenues par dizaines

`studio perso tenues exemples/garderobe.garderobe DOSSIER` : quarante tenues, chacune passée par les contrôles ci-dessus, en deux secondes. Copier `HerosTenues.blood` dans `code/shared`, coller `HerosSettings.txt` dans `Tenues`. Pour garder les créatures du kit, mettre d'abord `kits/heros/creatures` dans DOSSIER. Une cinquantaine au plus : un script de Roblox tient 200 000 lettres.
