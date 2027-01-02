# hevc : lire H.265, sans bibliothèque

Le paquet `hevc` change les unités d'un film HEVC en images yuv420p. `studio media` s'en sert pour tous ses ordres (`dit`, `fais`, `planche`, `plans`) : il n'y a pas de commande à part. Écrit d'après la norme UIT-T H.265 ; aucun code d'une autre bibliothèque n'y est.

```blood
let h = hevc.Hevc.new()
h.unit(unité, numéro)?        // une unité, sans sa taille ni son code de début
h.end()?
for s in h.ready { … }        // s.planes, s.w, s.h, et le numéro de l'unité d'où vient l'image
```

## Lu, refusé

| | |
| --- | --- |
| profil **Main** : 4:2:0, 8 bits, jusqu'à 8192x4320 | lu |
| blocs de 16, 32, 64 ; intra, inter, B, AMP, fusion, mouvement du passé, poids, références longues | lu |
| CABAC, tuiles, rangées en vague (WPP), tranches, tranches dépendantes | lu |
| PCM, sans perte, sans transformée, tables d'échelle, signes cachés, force par groupe | lu |
| lissage des bords et corrections SAO, à travers les tranches et les tuiles ou non | lu |
| Main 10 (10 bits) | lu au point près ; rendu en 8 bits, et le HDR (PQ, HLG) ramené aux couleurs d'un écran ordinaire par `tone.blood` ; 12 bits : refusé avec une phrase |
| Dolby Vision | sa couche ordinaire (HLG ou PQ) est lue, ses réglages par scène ne le sont pas ; pas essayé sur un vrai fichier de téléphone |
| 4:0:0, 4:2:2, 4:4:4, extensions RExt et SCC | refusé avec une phrase |
| une deuxième couche (3D, qualité échelonnée) | la première seule est lue |

Un film coupé, faux ou immense est refusé avec une phrase. Au plus 8192x4320 points, et pas plus d'images gardées que la norme ne permet.

## Vite

1. **Lire** les bits de plusieurs images en même temps : en H.265, cela ne demande aucune autre image (`read.blood` remplit un `Plan`).
2. **Suivre** les mouvements, image après image (`moves.blood`).
3. **Faire** les points par rangées de blocs, chacune sur un cœur (`make.blood`). Les carrés qui viennent de leurs voisins avancent en décalé (`weave.blood`, dont `studio/media` se sert aussi pour H.264).

Aller à un instant : `dry` lit seulement les en-têtes, `needs` dit qui regarde qui, et `useless` reçoit les images dont personne n'a besoin. Elles ne sont pas faites.

Même film, mêmes octets, quel que soit le nombre de cœurs.

1080p, 4 cœurs virtuels, sortie jetée, le meilleur de trois essais ; la machine est partagée, compter 20 % d'écart d'un essai à l'autre.

| | nous, 4 cœurs | nous, 1 cœur | ffmpeg 6.1, 4 fils |
| --- | --- | --- | --- |
| un écran, 300 images, 1,7 Mo | 330 images/s, 67 Mo | 160 | 405, 156 Mo |
| une image bruitée, 150 images, 11,6 Mo | 103 images/s, 75 Mo | 37 | 150, 138 Mo |

## Preuves

`cd studio && blood test clip` :

- **Un film pour chaque outil du format.** `invent.blood` donne au lecteur de blocs une main qui invente chaque réponse et l'écrit : il en sort des films justes avec les outils que les encodeurs ordinaires n'écrivent pas. 48 recettes, dont 10 en 10 bits, trois films chacune ; leurs sommes sont dans `hevc_tests.blood`.
- 4 000 films abîmés : lus ou refusés. Un film coupé à 39 endroits. Trop grand, 12 bits : refusés avec la bonne phrase.
- Les rangées décalées donnent ce que donne une seule main.

Ce qui a servi de témoin une fois, et n'est pas nécessaire :

- **41 réglages de x265.** 12 portent le MD5 que l'encodeur met dans le film : nos 218 images l'ont toutes. Les 29 autres ont été comparés à ffmpeg : 27 égaux, et 2 où quelques points diffèrent. Ces deux-là, refaits avec les MD5, nous donnent raison ; sur l'un, ffmpeg dit lui-même que ses images ne les ont pas.
- **17 réglages de x265 en 10 bits** (qualité, sans perte, blocs de 16 à 64, tranches, matrices, poids) : nos images égales à celles de ffmpeg, point par point.
- **30 films inventés en 10 bits**, lus par ffmpeg et libde265 : sur 3 millions de points, 15 n'ont l'accord d'aucun des deux, dans des films à tuiles.
- **126 films inventés**, lus par ffmpeg 6.1 et libde265 1.0.15. Là où l'un diffère de nous, l'autre est d'accord, sauf 267 points sur 12 millions, dans des films à plusieurs tranches ou tuiles. Chacun des deux s'y trompe aussi tout seul, à des endroits différents : nous croyons que leurs défauts s'y croisent, sans l'avoir prouvé. Ces points n'ont pas de témoin, seulement notre lecture de la norme.

Pas essayé : les flux de conformité du JCT-VC (le réseau de la machine ne les donnait pas), ni un vrai fichier de téléphone.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `head.blood` | ce que disent le film, ses images, ses tranches |
| `pen.blood`, `bits.blood` | les bits arithmétiques, et les bits simples |
| `read.blood`, `plan.blood` | les blocs d'une tranche, rangés pour plus tard |
| `moves.blood`, `past.blood` | d'où viennent les morceaux, et leurs points |
| `inside.blood`, `numbers.blood` | ce qui vient des voisins, et ce qu'on y ajoute |
| `edges.blood` | bords et corrections |
| `make.blood`, `weave.blood` | une image entière, à plusieurs |
| `film.blood` | quelles images sont gardées, et dans quel ordre elles sont montrées |
| `invent.blood` | les films inventés, pour les épreuves |

## HDR

Un téléphone récent filme en HLG ou en PQ, en couleurs BT.2020. `tone.blood` refait de chaque couleur ce qu'un écran ordinaire montrerait : blanc de papier à 203 candelas (rapport UIT-R BT.2408), lumières fortes pliées jusqu'à 1000 (BT.2390), puis BT.709. Un cube de 33 couleurs de côté est calculé une fois, et lu entre ses points. Un film ordinaire mis en HDR et ramené reste à 29 dB de l'original, en PQ comme en HLG : les couleurs très vives pâlissent un peu, comme le veut la courbe.
