# Le paquet `armes`

Des armes 3D originales, une par une ou par centaines, depuis une fiche ou depuis une image. Tout est fait par des règles, sans modèle appris : la même demande redonne les mêmes octets.

```sh
bloodstudio-armes                                 l'aide et deux fiches d'exemple
bloodstudio-armes mots                            tous les mots de chaque famille
bloodstudio-armes FICHE.armes DOSSIER             une arme, plusieurs, ou des centaines
bloodstudio-armes FICHE.armes --jeu games/NOM      chaque arme entière dans models/ du jeu, à poser par un .place
bloodstudio-armes DESSIN.png DOSSIER              une arme depuis une image à fond uni ou transparent
bloodstudio-armes DOSSIER_D_IMAGES DOSSIER        une arme par image
```

Exemples : [`exemples/arsenal.armes`](exemples/arsenal.armes) (240 armes), [`exemples/sabre_braise.pixel`](exemples/sabre_braise.pixel) (un dessin à passer par `studio pixel`, puis ici).

## Une fiche

```
arme Serment des Tisons          une arme choisie mot par mot
  famille epee
  rang 9 sur 10                  plus le rang est haut, plus l'arme est riche
  element feu
  lame flamme
  ornement runes
  graine 12                      une autre graine, une autre arme

serie Arsenal                    familles x éléments x rangs
  familles epee sabre dague hache marteau lance baton arc double masse
  rangs 6
  elements feu glace nature ombre
  graine 7
```

Ce qui n'est pas dit est choisi par la graine. `couleurs #… #… #…` et `brille #…` remplacent celles de l'élément. Un mot inconnu est refusé, avec les mots possibles.

Dans une série, chaque silhouette est comparée à toutes les autres (et à leur miroir), entière puis sans le manche. À 90 % de ressemblance, l'arme est refaite avec une autre graine ; `serie.json` donne pour chacune la plus proche et le chiffre. Cela compare les armes entre elles, pas à celles d'autres jeux.

## Depuis une image

Le nom du fichier donne la famille : `hache-rouge.png`. Sinon `--famille hache`. Le programme enlève le fond, redresse l'arme, cherche la pointe, garde au plus huit couleurs, puis gonfle la forme : large biseau au bord, plus épaisse au centre, bosses sur les pièces rapportées.

Il dit l'écart mesuré entre la silhouette du modèle et celle de l'image, et le pire écart du bord, en centièmes de la longueur.

- `--longueur 5.5` en studs ; `--retourne` si la pointe est du mauvais côté.
- `--plein` : ce qui a la couleur du fond, à l'intérieur, n'est pas un trou.
- Une photo ou un fond à motifs sont refusés ou mal lus ; deux armes sur la même image sont signalées, pas séparées. Le dos est le miroir de la face : l'image ne le montre pas.

## Ce qui sort

| Fichier | Pour quoi |
| --- | --- |
| `planche.png` | à regarder d'abord : chaque arme, son numéro, la couleur de son rang |
| `vues/` | avec `--vues` : face, trois quarts, côté, dos, et dans la main d'un personnage |
| `mesh/`, `glb/` | un modèle par arme, pour Roblox et pour les autres logiciels ; `serie.glb` les a tous |
| `couleur-N.png`, `dur-N.png`, `metal-N.png`, `feu-N.png` | les images partagées par toutes les armes (`SurfaceAppearance`) |
| `icones/`, `icones-N.png` | 256 pixels sur fond transparent ; les mêmes en 128, soixante-quatre par planche |
| `serie.json` | faces, poids, volume, prise, longueur, traînée, arme la plus proche |
| `numeros.txt`, `armes.rbxm` | noter ici les numéros donnés par Roblox, relancer : le dossier `Armes` est prêt pour `ReplicatedStorage` |
| `ArmesCatalogue.blood` | à copier dans `code/shared` du jeu qui a le kit [`armes`](../../kits/armes/kit.txt) |

Rien n'est envoyé sur Roblox. Sans numéro, le kit dessine chaque arme avec seize blocs au plus : le jeu marche déjà.

## Dans la main

L'origine du modèle est la prise de la main droite. +Y va vers la pointe, +X est le tranchant, +Z la face. Les longueurs sont en studs. Le kit tourne l'arme pour que le tranchant regarde devant. `Trainee0` et `Trainee1` bordent la partie qui frappe, `MainGauche` est la deuxième main des armes longues.

## Dans le code

`lire` lit la fiche, `familles` `lames` `gardes` `elements` font la forme, `coque` les volumes, `peau` les ombres, `dessin` les images, `ombre` la ressemblance, `serie` la série. Pour une image : `silhouette` puis `zones`, `maille` et `image3d`. Ajouter une lame : une ligne dans `lames_de` et sa forme dans `lames.blood`. Le programme est dans `cli/` : `studio perso` se sert aussi du paquet.
