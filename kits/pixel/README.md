# Kit `pixel`

Joue les planches de `studio pixel`. Les fonctions sont en tête de `code/shared/Pixel.blood`.

```blood
let sea = Pixel.stage(frame, 190, 130)        // une scène de 190 x 130 pixels du dessin
Pixel.cover(sheet, "mer", sea, 190, 130)
let boat = Pixel.show(sheet, "coque", sea)
```

- **Lettres, cadres, jauges, sols.** `Pixel.write`, `Pixel.frame`, `Pixel.gauge` et `Pixel.tiles` : une planche faite par `police`, `etire` ou `carreaux` dans son `.pixel`. Poser ou retirer un carreau ne refait que ses huit voisins.
- **Net partout.** Un pixel du dessin prend un nombre entier de pixels, à une place entière : fenêtre au milieu de l'écran, `UIScale`, téléphone que l'on tourne. `Pixel.stage` prend le plus grand nombre entier qui tient : 2 sur un téléphone de 667 x 375, 5 sur une tablette, 8 sur une télé pour 190 x 130.
- **Aucune image sautée.** Une image à la fois, chacune avec sa durée quand elle vient d'Aseprite : quand le jeu ralentit, le mouvement ralentit aussi, et `done` est appelé une seule fois, à la fin. Ce qui fait mal se compte donc sur le serveur, jamais avec `done`.
- **Seul ce qui bouge est regardé.** Détruire la `Frame` suffit à tout rendre.

## Mesures

`kits/tests/pixel` : 1000 dessins, dont 100 animés à 6 images par seconde. Le kit regarde les 100 et écrit 600 changements par seconde. Un pas prend 0,06 ms dans le simulateur, sur la machine d'essai (0,19 ms avant) ; une image à 60 par seconde en a 16,7.

`studio cost` compte les tokens d'une session, pas le temps d'un jeu : il ne dit rien de ces dessins.

## Limites

- Le simulateur ne dessine pas les images. Il prouve les tailles, les places et la case montrée, pas ce que l'œil voit. Le temps que Roblox met à dessiner 1000 `ImageLabel` n'est pas mesuré : à essayer sur un vrai téléphone.
- Les tailles de Roblox sont des points. Un téléphone qui met 2 ou 3 pixels dans un point reste net ; avec 2,6, le bord d'un pixel peut varier d'un pixel d'écran.
- Les six tailles sont celles de `studio ux`, jouées dans six cadres : la barre de Roblox et l'encoche ne sont pas jouées.
- Une scène plus grande que l'écran reste à 1 et dépasse.
- Une `Frame` tournée (`Rotation`) ou une fenêtre qui glisse n'est pas nette pendant le mouvement.
- Sur un bloc (`Pixel.board`), la distance de la caméra décide : Roblox réduit l'image lui-même.
