# clip : des images et des sons en une vidéo

`bloodstudio-clip` écrit un MP4 (H.264 et AAC) que les navigateurs et ffmpeg ouvrent. Tout est en Blood : ffmpeg n'est pas utilisé.

```sh
bash tools/build-tools.sh clip

PROGRAMME | build/bloodstudio-clip --size 1280x720 --fps 24 --sound musique.wav+ --sound coup.wav@2.5*-3 --out film.mp4
build/bloodstudio-clip --read film.mp4 | PROGRAMME
```

## Écrire

| Entrée | |
| --- | --- |
| images | sur l'entrée, l'une après l'autre, sans en-tête : rouge, vert, bleu, première ligne en haut. Le film finit avec l'entrée. |
| `--size LxH` | deux nombres pairs, de 16 à 4096. `1920x1080`, `1080x1920`… |
| `--fps N` ou `N/D` | de 1 à 240 : `24`, `30000/1001` |
| `--out FICHIER` | mis à sa place quand il est entier. Une erreur laisse l'ancien film intact. |
| `--sound F.wav[@S][*DB][+]` | autant que voulu. À `S` secondes, `DB` décibels en plus ou en moins, `+` pour recommencer sans fin. WAV mono ou stéréo, 8 à 32 bits. |
| `--for roblox\|youtube\|phone\|draft` | qualité, débit le plus haut et images complètes d'un coup : voir plus bas |
| `--quality N` | de 10 (presque parfait) à 40 (léger). Sans rien dire : 24. |
| `--rate KBPS` | débit des images à ne pas dépasser, tenu en une passe. Ce qui tient dedans garde la qualité demandée. |
| `--weight MO` | poids du fichier entier, son compris, à ne pas dépasser : deux à cinq passes, et la meilleure qualité qui y tient |
| `--yuv` | les images arrivent en yuv420p (BT.709) |
| `--rgba` | quatre octets par point, le dernier ignoré |
| `--flip` | la dernière ligne d'abord, comme OpenGL |
| `--seen F` | pour une preuve : les images yuv420p qu'un lecteur doit montrer |

Dans un shell, mettre la valeur de `--sound` entre guillemets simples : `*` y a un sens.

Le son dure autant que les images : coupé s'il est plus long, silencieux s'il est plus court. La réponse est une ligne de JSON ; `sound_cut` compte les instants trop forts, qui ont été écrêtés. Code 2 et une phrase en cas d'erreur.

### Les réglages prêts

| | qualité | débit le plus haut | une image complète toutes les | pourquoi |
| --- | --- | --- | --- | --- |
| `roblox` | 22 | 12 Mb/s | 4 s | Roblox refait le film : le lui donner propre. Ses limites sont dans [`studio/media`](../media/README.md) |
| `youtube` | 19 | 24 Mb/s | ½ s | YouTube demande High, CABAC, deux images B, un groupe fermé d'une demi-cadence (support.google.com/youtube/answer/1722171) |
| `phone` | 25 | 8 Mb/s | 2 s | un film vu sur un téléphone, et envoyé par lui |
| `draft` | 29 | aucun | 4 s | l'aperçu : moitié moins de temps, moins beau |

`--for` ne change pas la taille de l'image ; `studio media fais … --pour` le fait.

## Relire

`--read FILM` rend les images d'un film, celui-ci ou un autre, par le lecteur de [`studio/media`](../media/README.md) : `--rgba`, `--flip`, ou `--planes` pour yuv420p.

Un montage peut donc garder ses prises en MP4 et les reprendre :

```
prise  : … --size LxH --fps N --rgba --flip --quality 12 --out PRISE.mp4
relire : --read PRISE.mp4
film   : --size LxH --fps N --quality 18 --sound SON.wav --out FILM.mp4
```

## Mesures

La bande-annonce de `games/CoinRush` : 15 s, 450 images en 1920×1080, 4 cœurs virtuels, sortie et entrée sur disque. PSNR de la lumière et SSIM par `studio media compare`.

| | temps | taille | PSNR | SSIM |
| --- | --- | --- | --- | --- |
| clip, avant, qualité 18 | 28,5 s | 11,3 Mo | 50,76 dB | 0,99564 |
| **clip, maintenant, qualité 25** | 9,8 s | 5,61 Mo | 49,83 dB | 0,99628 |
| **clip, maintenant, `--for draft`** | 6,1 s | 4,38 Mo | 47,14 dB | 0,99414 |
| x264 « medium », crf 20 | 7,9 à 9,5 s | 5,27 Mo | 49,15 dB | |
| x264 « veryfast », crf 20 | 3,8 à 4,2 s | 4,83 Mo | 47,73 dB | |

La machine est partagée : d'un essai à l'autre, 20 % d'écart.

Le poids de plus ou de moins pour la même qualité, sur quatre qualités (méthode de Bjøntegaard) ; moins, c'est mieux pour nous :

| | face à « veryfast », PSNR | SSIM | face à « medium », PSNR | SSIM |
| --- | --- | --- | --- | --- |
| CoinRush, 1920×1080 | −17,5 % | −7,0 % | −9,7 % | −1,4 % |
| DernierPhare, 1080×1920 | −22,8 % | −1,0 % | −14,6 % | **+2,4 %** |
| CoinRush, `--for draft` | +0,1 % | **+18 %** | | |

Ce que chaque outil rapporte, en l'ôtant : quantification au coût, 5 % ; deuxième essai de transformée, 0,3 à 0,7 % ; demi-blocs, 0,7 à 0,9 % ; troisième référence, 0,2 %. Les bandes, qui permettent d'écrire à plusieurs cœurs, coûtent 2,3 %.

Débit demandé, débit obtenu : 1000, 2000, 4000 kb/s donnent 987, 1968, 3918. Poids demandé : 1,2, 0,6, 0,3 Mo donnent 1,196, 0,588, 0,296.

Son : environ 120 kb/s pour de la musique en stéréo.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `picture.blood`, `sums.blood` | RGB vers BT.709, images passées, demi-points ; transformées et différences à plusieurs points par instruction |
| `scout.blood` | regarde 24 images en avance, en petit : où couper, où mettre les images B, quels blocs serviront à la suite |
| `pace.blood` | la qualité de chaque image : débit, poids |
| `h264.blood`, `block.blood` | en-têtes et image ; choix de chaque bloc selon ce qu'il coûte et ce qu'il abîme |
| `motion.blood`, `guess.blood` | blocs venus d'autres images, blocs faits de leurs voisins |
| `coded.blood`, `thrift.blood` | nombres à écrire ; chacun est gardé ou baissé selon son coût |
| `said.blood`, `pen.blood` | ce qui est dit d'un bloc ; la plume qui écrit, et celle qui compte seulement |
| `smooth.blood` | les bords entre les blocs |
| `aac.blood`, `aac_tables.blood`, `sound.blood` | le son |
| `mp4.blood`, `film.blood`, `read.blood` | la boîte, le film du début à la fin, relire |

H.264 « High » : intra 4, 8 et 16, transformée de 8, mouvement au quart de point sur trois images passées, images B jamais gardées, à deux sources et poids selon la distance, CABAC, filtre de bord. Chaque image est coupée en bandes d'environ seize rangées de blocs ; leur nombre ne dépend que de la hauteur, donc les octets ne dépendent pas de la machine.

## Preuves

`cd studio && blood test clip media hevc` :

- **200 films au hasard**, graine fixe : taille, cadence, qualité, débit, images. Chacun est relu par notre lecteur, qui doit donner les points mêmes que l'encodeur a vus.
- **Les bords** : une image, 16×16, noir complet, bruit complet, 4096×2160. Une taille impaire est refusée avec une phrase : le 4:2:0 n'en a pas, et `studio media fais` arrondit seul.
- Mêmes octets avec 1, 3, 4 et 9 fils.
- Si ffmpeg est là, il lit aussi et doit voir les mêmes points ; sinon l'épreuve le dit.
- Les calculs par paquets sont comparés aux calculs simples.

## Limites

- Un peu derrière x264 « medium » en SSIM sur un film vertical, et l'aperçu loin derrière « veryfast » en SSIM.
- Les images B ne servent jamais de référence ; pas de blocs plus petits que 8×8 en mouvement.
- Le grain (image bruitée) n'a pas été réglé à part.
- Les prises gardées par une version d'avant sont refaites par `studio film`.
- Le son a été mesuré, pas écouté par une personne.
- Essayé avec ffmpeg 6.1. Pas avec Safari, QuickTime ni l'envoi vers un site.
