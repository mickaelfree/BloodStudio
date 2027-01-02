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
| `--quality N` | de 10 (presque parfait) à 40 (léger). Sans rien dire : 24. |
| `--rate KBPS` | débit des images à ne pas dépasser. Ce qui tient dedans garde la qualité demandée ; sinon elle baisse, image par image. |
| `--rgba` | quatre octets par point, le dernier ignoré |
| `--flip` | la dernière ligne d'abord, comme OpenGL |
| `--seen F` | pour une preuve : les images yuv420p qu'un lecteur doit montrer |

Dans un shell, mettre la valeur de `--sound` entre guillemets simples : `*` y a un sens.

Le son dure autant que les images : coupé s'il est plus long, silencieux s'il est plus court. La réponse est une ligne de JSON ; `sound_cut` compte les instants trop forts, qui ont été écrêtés. Code 2 et une phrase en cas d'erreur.

## Relire

`--read FILM` rend les images d'un film **de ce programme** : `--rgba`, `--flip`, ou `--planes` pour yuv420p. Un autre film, ou un film abîmé, est refusé quand cela se voit. Le son ne se relit pas. Le programme voisin connaît déjà la taille.

Pour lire les films des autres, H.264 et HEVC : `studio media`. Le lecteur HEVC est le paquet voisin, [`hevc`](hevc/README.md).

Un montage peut donc garder ses prises en MP4 et les reprendre :

```
prise  : … --size LxH --fps N --rgba --flip --quality 12 --out PRISE.mp4
relire : --read PRISE.mp4
film   : --size LxH --fps N --quality 18 --sound SON.wav --out FILM.mp4
```

## Mesures

La bande-annonce de `games/CoinRush` : 324 images en 1280×720, 13,5 s, sur 4 cœurs. Écart mesuré sur la lumière, une image sur quatre. Plus de dB, c'est mieux.

| | taille de l'image | PSNR |
| --- | --- | --- |
| clip, qualité 20 | 3,08 Mo | 52,4 dB |
| clip, qualité 24 | 1,99 Mo | 49,2 dB |
| x264 « veryfast » crf 20, l'ancien réglage de `studio make` | 1,60 Mo | 49,3 dB |
| x264, profil de base, trois images de référence | 2,97 Mo | 52,7 dB |

Ces nombres datent d'avant CABAC. Depuis, mêmes images au bit près et moins d'octets ; mesuré sur la bande-annonce de SkyJump, 450 images neuves en 960×540 :

| | taille de l'image et du son | PSNR de la lumière |
| --- | --- | --- |
| avant, qualité 24 | 4,19 Mo | 45,85 dB |
| maintenant, qualité 24 | 3,59 Mo | 45,85 dB |
| x264 « veryfast » crf 18, sans son | 3,37 Mo | 45,95 dB |

Temps : 6,5 s avec quatre fils, 14,5 s avec un seul. Mémoire : 36 Mo, quelle que soit la durée, plus les sons. Relire : 400 images par seconde.

Son : environ 120 kb/s pour de la musique en stéréo.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `picture.blood` | RGB vers BT.709, images passées, demi-points |
| `h264.blood`, `motion.blood`, `smooth.blood` | blocs faits de l'image, blocs venus du passé, bords |
| `bits.blood`, `cabac.blood` | bits simples, et bits arithmétiques dans les deux sens |
| `said.blood` | ce qui est dit d'un bloc : les mêmes lignes écrivent et relisent |
| `aac.blood`, `aac_tables.blood` | le son |
| `sound.blood` | lire et mélanger les WAV |
| `mp4.blood`, `film.blood` | la boîte, et le film du début à la fin |
| `read.blood` | relire |

H.264 « main » : intra 16×16 et 4×4, mouvement au quart de point sur trois images, blocs 16×16 à 8×8, blocs sautés, filtre de bord, CABAC. Une image complète toutes les 4 s. L'image est coupée en bandes faites en même temps ; leur nombre ne dépend que de la hauteur, donc les octets ne dépendent pas de la machine.

## Preuves

`cd studio && blood test clip` (qui lance aussi les épreuves de `hevc`) relit chaque image sans outil étranger, compare deux écritures (un fil, aucun programme à appeler), cherche une date, abîme un film. Si ffmpeg est là, il sert de témoin : mêmes images au bit près, et le clic à moins de 0,2 ms de l'image blanche. Sinon l'épreuve le dit.

## Limites

- Encore 8 % plus lourd que x264 « veryfast » à qualité égale : pas d'images B, pas de blocs de 8×8 points, pas d'analyse en avance.
- Le même réglage partout dans une image. `--rate` décide en une passe : un film très court peut dépasser de quelques centièmes.
- Les prises gardées par une version d'avant CABAC ne se relisent plus ; `studio film` les refait seul.
- Le son a été mesuré, pas écouté par une personne.
- Essayé avec ffmpeg 6.1 et Chromium 159. Pas avec Safari, QuickTime ni l'envoi vers un site.
