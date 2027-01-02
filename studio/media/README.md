# media : images, sons et vidéos, sans FFmpeg

`studio media` dit ce qu'est un fichier, le coupe, le colle, le change, et le met dans les limites de Roblox. Tout est en Blood.

```sh
bash tools/build-tools.sh media clip      # et make game-tools, pour OGG et MP3
build/studio media dit FICHIER… [--json]
build/studio media fais film.mp4@2.5-7 court.mp4 --taille 1280x720 --titre "La mine"
build/studio media fais intro.mp4 photo.jpg fin.mov tout.mp4 --son musique.wav@1*-6
build/studio media fais film.mp4@2-5 bande.gif --ips 12
build/studio media fais film.mp4@3.2 image.png
build/studio media fais film.mp4 images/          # toutes les images
build/studio media fais film.mov son.ogg          # le son seul
build/studio media fais capture.mkv pub.mp4 --pour roblox     # ou youtube, telephone, apercu
build/studio media fais film.mp4 leger.mp4 --poids 8          # 8 Mo au plus, tout compris
build/studio media compare film.mp4 modele.mp4    # PSNR et SSIM, image par image
build/studio media roblox miniature photo.jpg miniature.jpg
build/studio media planche film.mp4 planche.png --images 12
build/studio media plans film.mp4                 # quand la scène change
```

Un fichier est reconnu à ses octets, jamais à son nom. `studio media aide` donne tous les réglages. Code 2 et une phrase quand c'est impossible ; aucun fichier n'est alors écrit.

### `--pour`

| | taille | images complètes | débit le plus haut |
| --- | --- | --- | --- |
| `roblox` | celle du film | toutes les 4 s | 12 Mb/s |
| `youtube` | celle du film | toutes les ½ s | 24 Mb/s |
| `telephone` | 1080x1920 | toutes les 2 s | 8 Mb/s |
| `apercu` | 640 points de large, écrit vite | toutes les 4 s | aucun |

`--qualite`, `--taille`, `--poids` s'ajoutent et passent devant. Une bande-annonce sur la page d'un jeu : la documentation de Roblox (production/publishing/thumbnails) ne donne pas de durée ; son aide et son forum parlent de 30 s environ. Le studio ne coupe pas et ne refuse pas pour cela.

## Ce que FFmpeg et ImageMagick font, et nous

| Ce que l'original sait faire | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| lire H.264 baseline, main, high, 4:2:0, 8 bits | oui : téléphones, captures, web | fait : CAVLC, CABAC, images B, blocs de 8, poids, listes, groupes de blocs | 43 des 51 flux d'openh264, dont la suite JVT, ont l'empreinte attendue ; 7 autres égalent ffmpeg au bit près ; le dernier est du SVC sans image de base. 18 réglages de x264 égaux au bit près |
| lire H.264 entrelacé, 4:2:2, 4:4:4, 10 bits | non : télévision et montage | refusé avec une phrase | |
| lire MP4 et MOV, en morceaux, tournés, avec liste de coupe | oui | fait ; de plusieurs coupes, la première seule | épreuves |
| lire AAC « LC », de 8 à 96 kHz, mono à 5.1 | oui | fait, et `.aac` seul | 138 dB d'écart avec ffmpeg sur dix cadences et en 5.1 |
| lire HE-AAC | peu | lu sans ses aigus, et `dit` le signale | pas essayé |
| lire HEVC (téléphones et enregistreurs récents) | oui | fait : Main et Main 10, par le paquet [`hevc`](../clip/hevc/README.md) ; le HDR (PQ, HLG) est ramené aux couleurs d'un écran ordinaire | un film pour chaque outil du format, MD5 de x265 ; en 10 bits, 17 réglages de x265 égaux à ffmpeg |
| lire MKV et WebM, la boîte | oui : captures d'OBS | fait : blocs groupés, tailles inconnues (enregistrement coupé), H.264 et HEVC, AAC et PCM | images égales à ffmpeg sur quatre films ; 60 fichiers abîmés à part |
| lire VP9 et Opus (WebM) | un peu | **manque** : deux décodeurs entiers, une tâche à eux. `dit` lit la boîte, `fais` refuse avec une phrase | |
| lire AV1, ProRes, MPEG-2, AVI… | non | refusé avec une phrase | |
| lire PNG, JPEG progressif, WebP, GIF animé, BMP, TGA, TIFF | oui | fait, par le paquet `image` de Blood ; WebP animé : première image seule | épreuves |
| redresser une photo | oui | fait | les huit sens égaux à ImageMagick, point par point |
| lire et écrire FLAC, WAV | oui | fait, par les paquets `flac` et `audio` de Blood | épreuves |
| lire et écrire OGG, MP3 | oui | fait, par `bloodstudio-audio` | épreuves de `studio/audio` |
| comparer deux vidéos (PSNR, SSIM) | oui | fait : `compare`, contre un film ou des images yuv420p | les deux égaux à ceux de ffmpeg sur la lumière |
| écrire MP4 (H.264, AAC) | oui | fait, par `bloodstudio-clip` | épreuves de `studio/clip` |
| écrire GIF, PNG, JPEG, WebP, BMP, TGA | oui | fait ; GIF : 255 couleurs par image, seul ce qui change est écrit | relu |
| couper, coller, redimensionner, recadrer, tourner, ralentir, titrer, mélanger | oui | fait ; `--vite` change aussi la hauteur du son | épreuves |
| changements de scène, planche d'images | oui | fait | vu à l'œil, et sur un collage de trois sources |
| centaines de filtres, diffusion en direct, sous-titres, cartes d'acquisition | non | non fait | |

## Pour Roblox

Lu dans github.com/Roblox/creator-docs, révision `5ed90bf4acbcb49909df8471e15f7bb12870fe37`. Chaque réponse donne la page.

| | Limites | Page |
| --- | --- | --- |
| image | PNG, JPEG, BMP, TGA, moins de 8000x8000. `roblox image` ne dépasse pas 4096, le plus grand qu'une matière montre | cloud/guides/usage-assets |
| miniature | 1920x1080, moins de 3 Mo | production/publishing/thumbnails |
| icône | 512x512 | production/publishing/experience-icons |
| son | MP3, OGG, WAV, FLAC, moins de 7 minutes et de 20 Mo, 48 kHz au plus | audio/assets |
| vidéo | MP4 ou MOV, 5 minutes et 4096x2160 au plus, moins de 3,75 Go | ui/video-frames |

Rien n'a été envoyé à Roblox : ces limites sont celles de sa documentation.

## Fichiers abîmés

Une épreuve abîme dix mille fois quatorze fichiers justes : tous sont lus ou refusés. 1 800 flux d'openh264 abîmés à part : pareil. Au plus 16 millions de points par image de film, 64 millions pour une image seule, 2 Go par fichier. Le fichier entier est en mémoire.

## Mesures

4 cœurs, le meilleur de trois essais, sortie jetée.

| | nous | ffmpeg 6.1 |
| --- | --- | --- |
| 3 s de film en GIF de 480 points | 1,8 s, 2,4 Mo écrits | 0,3 s, 1,4 Mo écrits |
| 300 images de 720p en MP4 de 360p, qualité 20 | 11,9 s, 38 Mo | 2,1 s, 155 Mo |

Ces deux lignes datent d'avant la lecture à plusieurs cœurs et le nouvel encodeur. Refait depuis, sans témoin : 15 s de 1080p (450 images) avec un titre, en 1080p, 38 s avant et 20,6 s maintenant ; `--pour apercu`, 9,3 s.

Lire un écran en 1080p (H.264, 600 images, 20 s), avant et après, même machine de 4 cœurs virtuels, le meilleur de deux ou trois essais. La machine est partagée : d'un moment à l'autre, le même programme a pris de 4,1 à 6,5 s.

| | avant | maintenant | ffmpeg 6.1, 4 fils |
| --- | --- | --- | --- |
| les images telles quelles | 148 images/s, 53 Mo | 349 images/s, 263 Mo | 670, 145 Mo |
| en couleurs, comme `plans` et `fais` les demandent | 41 images/s, 61 Mo | 174 images/s, 274 Mo | |
| une image à un instant donné | 0,56 s | 0,22 s | |

Une minute d'écran à 30 images par seconde est donc lue en 5 s, et rendue en couleurs en 10 s. Quatre images sont lues pendant que les quatre d'avant sont dessinées : d'où la mémoire, qui ne dépend pas de la durée.

Ce changement du lecteur H.264 a été comparé à l'ancien : 17 réglages de x264 et 1 371 films de base inventés (groupes de blocs, tranches mélangées, blocs bruts) donnent les mêmes octets. Les 51 flux d'openh264 n'ont pas été relancés depuis.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `inputs.blood` | ce qu'est un fichier, ses images, son son |
| `boxes.blood`, `watch.blood` | la boîte MP4, et les images d'un film à tout moment |
| `avc_film`, `avc_head`, `avc_block`, `avc_pen` | H.264, lire : ordre des images, en-têtes, blocs, nombres |
| `avc_draw`, `avc_moved`, `avc_inside`, `avc_smooth` | H.264, dessiner ce qui a été lu, pendant que la suite se lit |
| `aac_in.blood`, `turn.blood`, `aac_tables.blood` | AAC |
| `mkv.blood` | la boîte MKV et WebM |
| `compare.blood` | PSNR et SSIM |
| `gif_out.blood` | écrire un GIF |
| `edit.blood`, `main.blood`, `tell.blood` | la commande, et les limites de Roblox |
| `epreuves/` | quinze petits fichiers faits par nous avec ffmpeg et ImageMagick |

`media brut images|images10|son FICHIER` rend les images en yuv420p (`images10` : les 10 bits, sur deux octets) et le son en nombres de 32 bits, pour comparer.
