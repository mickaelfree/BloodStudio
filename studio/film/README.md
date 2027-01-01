# film : la bande-annonce d'un jeu

```sh
studio film JEU --modele simulateur       # écrit films/Bande.film à partir des parties du jeu (ou combat, course)
studio film JEU Bande --still 4.5         # une image, à 4,5 s : 1,5 s d'attente
studio film JEU Bande --rapide            # tout le film en petit : environ 15 s d'attente
studio film JEU Bande                     # build/films/Bande.mp4, 1920 x 1080
studio film JEU Bande --vertical          # build/films/Bande-vertical.mp4, 1080 x 1920
studio film JEU --partie Win              # à quelle seconde chaque action arrive, pour choisir « debut »
```

- Chaque prise joue une partie de `play/` avec les vrais scripts. Le joueur marche, saute et frappe à la vitesse du jeu ; `studio/render` dessine. Rien n'est montré que le jeu ne fait pas. Le personnage seul est à nous : Roblox met celui du joueur.
- Le même plan donne le même fichier, octet pour octet, sur une même machine.
- Une prise déjà faite est gardée dans `build/films/.prises`. Seules celles qui changent sont refaites. Changer un texte ne refait aucune prise. `--refaire` refait tout, par exemple après l'arrivée de nouvelles images Roblox.
- La réponse JSON donne le temps de chaque prise (`ms`, `ms_par_image`).

## Un plan

Un réglage par ligne. D'abord le film, puis ses prises. Exemple complet : [`exemples/CoinRush.film`](exemples/CoinRush.film).

| Film | |
| --- | --- |
| `titre COIN RUSH` | pour la dernière prise |
| `style or` | `or feu glace bonbon nature nuit` : couleurs des textes et des bandes |
| `police dessin` | `dessin bd forte technique legende` |
| `musique aventure` | `aventure combat boucle aucune` |
| `rythme 120` | temps par minute. À 120, couper toutes les 0,5 s tombe sur la musique. |
| `images 30` | `24 30 60` par seconde |
| `graine 1` | change la main qui tient la caméra et les variantes des sons |

| Prise | |
| --- | --- |
| `prise Nom 3` | nom et secondes, de 0,5 à 20. 60 s au plus pour le film. |
| `partie Win` | `play/Win.play` |
| `debut 2.5` | où commencer dans la partie : voir `--partie` |
| `vitesse 0.5` | ralenti, ou accéléré jusqu'à 4 |
| `camera suit` | `suit cote face orbite survol haut basse portrait`, ou `fixe X Y Z` |
| `angle 30`, `distance 1.5` | sans `angle`, le programme choisit le côté d'où l'on voit le mieux |
| `vise Coin2`, `suivre Leo` | regarder un objet, ou un autre joueur |
| `texte RAMASSE TOUT`, `place bas` | `bas milieu haut`. Peu de mots, en capitales. |
| `interface oui` | montre l'écran du joueur : boutique, score |
| `effet glisse` | l'arrivée de la prise : `coupe eclair zoom glisse fondu volet` |
| `geste danse` | quand le joueur ne fait rien : `saute salue danse` |
| `logo oui`, `appel JOUE` | le titre et le bouton de la fin |
| `son pieces_tas 1.2` | un son de `bloodstudio-audio list`, à 1,2 s. Les pas, coups et pièces viennent seuls. |

## Avec Bloodshot

```sh
bash studio/film/bloodshot/construire.sh --paquets    # une fois : une à trois minutes
```

Le script prend [Bloodshot](https://github.com/anomalyco/bloodshot) à la révision de `bloodshot/REVISION` et fabrique `build/bloodstudio-montage`. Ensuite `studio film` lui confie le montage : flou de mouvement, passages, titres, couleurs, encodage. Le son, mélangé par `pkg/audio.sfx` de Blood, est le même dans les deux cas. Sans ce programme, ou s'il s'arrête, le montage est fait ici et la réponse le dit (`"montage":"studio"`). `--sans-bloodshot` le demande. `--rapide` et `--still` ne l'utilisent jamais.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `plan.blood`, `models.blood` | lire un plan ; en écrire un |
| `story.blood`, `boxes.blood` | la partie jouée, la marche, les obstacles |
| `camera.blood`, `body.blood`, `world.blood`, `shoot.blood` | cadrer, habiller, dessiner une prise |
| `letters.blood`, `edit.blood`, `score.blood` | textes, montage, son |
| `encode.blood` | écrire et relire les vidéos : le seul fichier qui connaît ffmpeg |
| `shot.blood`, `bloodshot/` | le montage par Bloodshot |

## Brancher un autre encodeur

Le montage ne connaît que trois fonctions de `encode.blood`. La première suffit pour le film :

```
let out = film_out(taille, images_par_seconde, "son.wav", "film.mp4")?
out.write_all(image)          // pour chaque image, dans l'ordre
finish(move out, ENCODER)?    // termine le fichier, ou dit l'erreur
```

- `image` : largeur x hauteur x 3 octets, rouge vert bleu, première ligne en haut, sans espace entre les lignes.
- `son.wav` : 16 bits, 48 kHz, stéréo, déjà mélangé et aussi long que le film.
- Mêmes images et même son : mêmes octets.
- `out` est un programme qui lit les images sur son entrée. `studio/clip` prendra cette place.

`take_out` et `take_in` gardent puis relisent les prises. Elles utilisent aussi ffmpeg : **sans ffmpeg, le film ne se fait pas encore**. `--still`, `--partie` et `--modele` s'en passent. Bloodshot lit les prises en MP4 H.264 et encode avec son propre ffmpeg.

## Limites

- Le personnage ne porte pas d'outil et les animations du jeu ne le bougent pas.
- Deux joueurs ne bougent pas en même temps : une partie est une suite d'actions.
- Les images 3D plus riches de Bloodshot, annoncées comme telles, ne sont pas faites.
- Bloodshot montre 30 lettres à la fois au plus ; au-delà, le montage est fait ici.
- Sans carte graphique, Bloodshot est lent, et `studio` arrête un outil au bout de 10 minutes. Relancer reprend les prises déjà faites.

Essai : `bash tests/studio_film.sh`.
