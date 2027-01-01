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
build/studio media roblox miniature photo.jpg miniature.jpg
build/studio media planche film.mp4 planche.png --images 12
build/studio media plans film.mp4                 # quand la scène change
```

Un fichier est reconnu à ses octets, jamais à son nom. `studio media aide` donne tous les réglages. Code 2 et une phrase quand c'est impossible ; aucun fichier n'est alors écrit.

## Ce que FFmpeg et ImageMagick font, et nous

| Ce que l'original sait faire | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| lire H.264 baseline, main, high, 4:2:0, 8 bits | oui : téléphones, captures, web | fait : CAVLC, CABAC, images B, blocs de 8, poids, listes, groupes de blocs | 43 des 51 flux d'openh264, dont la suite JVT, ont l'empreinte attendue ; 7 autres égalent ffmpeg au bit près ; le dernier est du SVC sans image de base. 18 réglages de x264 égaux au bit près |
| lire H.264 entrelacé, 4:2:2, 4:4:4, 10 bits | non : télévision et montage | refusé avec une phrase | |
| lire MP4 et MOV, en morceaux, tournés, avec liste de coupe | oui | fait ; de plusieurs coupes, la première seule | épreuves |
| lire AAC « LC », de 8 à 96 kHz, mono à 5.1 | oui | fait, et `.aac` seul | 138 dB d'écart avec ffmpeg sur dix cadences et en 5.1 |
| lire HE-AAC | peu | lu sans ses aigus, et `dit` le signale | pas essayé |
| lire HEVC (iPhone récents) | oui | **manque** : la phrase dit quel réglage changer sur le téléphone | |
| lire WebM : VP9 et Opus | un peu | **manque** : deux décodeurs entiers, une tâche à eux | |
| lire AV1, ProRes, MPEG-2, AVI, MKV… | non | refusé avec une phrase | |
| lire PNG, JPEG progressif, WebP, GIF animé, BMP, TGA, TIFF | oui | fait, par le paquet `image` de Blood ; WebP animé : première image seule | épreuves |
| redresser une photo | oui | fait | les huit sens égaux à ImageMagick, point par point |
| lire et écrire FLAC, WAV | oui | fait, par les paquets `flac` et `audio` de Blood | épreuves |
| lire et écrire OGG, MP3 | oui | fait, par `bloodstudio-audio` | épreuves de `studio/audio` |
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

Une épreuve abîme dix mille fois onze fichiers justes : tous sont lus ou refusés. 1 800 flux d'openh264 abîmés à part : pareil. Au plus 16 millions de points par image de film, 64 millions pour une image seule, 2 Go par fichier. Le fichier entier est en mémoire.

## Mesures

4 cœurs, le meilleur de trois essais, sortie jetée.

| | nous | ffmpeg 6.1 |
| --- | --- | --- |
| lire 54 images en 1920x1080 (3 Mo) | 1,7 s, 51 Mo | 1,0 s avec un fil, 93 Mo |
| lire 300 images en 1280x720 | 3,0 s, 25 Mo | 1,4 s avec un fil, 70 Mo |
| 3 s de film en GIF de 480 points | 1,8 s, 2,4 Mo écrits | 0,3 s, 1,4 Mo écrits |
| 300 images de 720p en MP4 de 360p, qualité 20 | 11,9 s, 38 Mo | 2,1 s, 155 Mo |

La dernière ligne attend surtout l'encodeur de `studio/clip` : lire et préparer prend moins de 5 s.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `inputs.blood` | ce qu'est un fichier, ses images, son son |
| `boxes.blood`, `watch.blood` | la boîte MP4, et les images d'un film à tout moment |
| `avc_*.blood` | H.264 : en-têtes, nombres, blocs, mouvement, bords, ordre des images |
| `aac_in.blood`, `turn.blood`, `aac_tables.blood` | AAC |
| `gif_out.blood` | écrire un GIF |
| `edit.blood`, `main.blood`, `tell.blood` | la commande, et les limites de Roblox |
| `epreuves/` | onze petits fichiers faits par nous avec ffmpeg et ImageMagick |

`media brut images|son FICHIER` rend les images en yuv420p et le son en nombres de 32 bits, pour comparer.
