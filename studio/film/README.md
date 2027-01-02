# film : la bande-annonce d'un jeu

```sh
studio film JEU --modele simulateur       # écrit films/Bande.film à partir des parties du jeu (ou combat, course)
studio film JEU Bande --still 4.5         # une image, à 4,5 s : 1,5 s d'attente
studio film JEU Bande --rapide            # tout le film en petit : environ 25 s d'attente
studio film JEU Bande                     # build/films/Bande.mp4, 1920 x 1080
studio film JEU Bande --vertical          # build/films/Bande-vertical.mp4, 1080 x 1920
studio film JEU --partie Win              # à quelle seconde chaque action arrive, où, ce que les scripts écrivent (`sorties`) et ce que valent les contrôles
studio film JEU --recette videos/Trailer.video --vers Trailer.mp4    # le film d'une recette de studio make, 15 s
```

- Chaque prise joue une partie de `play/` avec les vrais scripts. Le joueur marche, saute et frappe à la vitesse du jeu ; `studio/render` dessine. Rien n'est montré que le jeu ne fait pas. Le personnage seul est à nous : Roblox met celui du joueur.
- **Il tient son outil** dès que la partie le prend (`use Ana Epee`), et **les mouvements du jeu le font bouger** : tout ce qui écrit dans `Motor6D.Transform`, comme le kit `mouvements`. Sans eux, il a notre marche.
- **Il porte ce que le jeu lui met** : un morceau soudé à un membre (kit `heros`, chapeau) suit ce membre, et un membre que le jeu peint ou cache perd notre dessin. Un simple sac ne change rien d'autre.

  ![La même partie de DernierPhare, avant et après](tenue-avant-apres.png)
- **Tous les joueurs bougent à la fois** : chacun va vers sa prochaine action. Seul le contact garde l'ordre de la partie. Un `wait` retient chacun sur place.
- **Les ordres de `studio play` passent tous** : `go`, `use` ou `click` avec le nom d'un ProximityPrompt. Ce que le jeu refuse arrête le film, et la réponse nomme l'action.
- **Il évite ce qui tue** : les blocs nommés lave, piège, kill, spike… (mot entier : `Lavande` est une fleur), et ceux qui lui ôtent de la vie, essayés une fois avant le film. Il saute les trous et la lave étroite, et attend une dalle qui revient. S'il est quand même renvoyé ou tué, la réponse le dit (`"accidents"`).
- Le même plan donne le même fichier, octet pour octet, sur une même machine.
- Une prise déjà faite est gardée dans `build/films/.prises`. Seules celles qui changent sont refaites. Changer un texte ne refait aucune prise. `--refaire` refait tout, par exemple après l'arrivée de nouvelles images Roblox.
- **Le film d'une recette** (`--recette`, celui de `studio make`) va du dessin au fichier, sans prise gardée : 24 images par seconde, et seules celles qui se voient sont dessinées. Changer son titre refait donc tout le film. Une seule compression au lieu de deux.
- La réponse JSON donne le temps de chaque prise (`ms`, `ms_par_image`).
- **Fumée et étincelles sont là dès la première image d'une prise** : ce qui bouge vit avant elle aussi longtemps que son plus long effet, vingt secondes au plus. Avec `--still`, `effects` dit combien de particules, où, et la longueur des traînées ; `studio replay --at` dit pareil.

## Un plan

Un réglage par ligne. D'abord le film, puis ses prises. Exemple complet : [`exemples/CoinRush.film`](exemples/CoinRush.film).

| Film | |
| --- | --- |
| `titre COIN RUSH` | pour la dernière prise |
| `style or` | `or feu glace bonbon nature nuit` : couleurs des textes et des bandes |
| `police dessin` | `dessin bd forte technique legende` |
| `musique aventure` | `aventure combat boucle jeu aucune` ; `jeu` : celle que le jeu joue lui-même, en couches, telle que la partie la change |
| `rythme 120` | temps par minute. À 120, couper toutes les 0,5 s tombe sur la musique. |
| `images 30` | `24 30 60` par seconde |
| `poids 8` | le fichier entier, son compris, ne passe pas 8 Mo : écrit en deux à cinq passes, à la meilleure qualité qui y tient |
| `graine 1` | change la main qui tient la caméra et les variantes des sons |

| Prise | |
| --- | --- |
| `prise Nom 3` | nom et secondes, de 0,5 à 20. 60 s au plus pour le film. |
| `partie Win` | `play/Win.play` |
| `debut 2.5` | où commencer dans la partie : voir `--partie` |
| `vitesse 0.5` | ralenti, ou accéléré jusqu'à 4 |
| `camera action` | trois plans en un : il arrive, gros plan au coup, puis le lieu. Les coupes tombent sur le coup. |
| `camera suit` | un seul plan : `suit cote face orbite survol haut basse portrait gros large`, ou `fixe X Y Z` |
| `ralenti oui` | une demi-seconde au tiers de la vitesse, juste avant le premier coup, sinon le premier objet pris, sinon le premier saut |
| `angle 30`, `distance 1.5` | sans `angle`, le programme choisit le côté d'où l'on voit le mieux |
| `vise Coin2`, `suivre Leo` | regarder un objet, même créé par un script, ou un autre joueur ; `suivre` prend aussi un objet. La caméra recule assez pour le montrer entier |
| `cadre fixe` | l'image ne bouge pas, assez large pour le sujet à son plus grand : il grandit, ou change de modèle sous le même nom, dans le même cadre |
| `texte RAMASSE TOUT`, `place bas` | `bas milieu haut`. Peu de mots, en capitales. |
| `interface oui` | montre l'écran du joueur : boutique, score |
| `effet glisse` | l'arrivée de la prise : `coupe eclair zoom glisse fondu volet` |
| `geste danse` | quand le joueur ne fait rien : `saute salue danse` |
| `logo oui`, `appel JOUE` | le titre et le bouton de la fin |
| `son pieces_tas 1.2` | un son de `bloodstudio-audio list`, à 1,2 s. Les pas, coups et pièces viennent seuls, et **les sons que les scripts du jeu demandent** : un tir, une boutique, un cadeau. |

Un son demandé par le jeu s'entend à son instant, plus faible de loin. Il prend la place du nôtre pour la même chose. Le kit `sons` sans numéro, ou absent, n'empêche rien : le film a ses propres fichiers. Un `Sound` que seul Roblox possède est nommé dans la réponse : `"sons_de_roblox_absents":["Cloche"]`. **Ce qui tourne** dans le jeu (une ambiance, un moteur) dure, monte et baisse comme dans la partie, et une coupe ne le recommence pas. La musique du jeu ne s'entend qu'avec `musique jeu` : jamais deux musiques ensemble ; s'il n'en joue pas, la réponse nomme `musique`. Le kit `sons` la joue même sans numéro de fichier.

**Un jeu qui mène lui-même la caméra** (vue de côté, de dessus) est filmé par elle, quel que soit le mot `camera` ; seul `fixe` s'en écarte.

La caméra n'entre jamais dans un bloc, prend le côté d'où le joueur et ce qu'il frappe se voient, monte si tout est bouché, et coupe si aucun côté ne suffit. Le modèle (`--modele`) cherche dans toutes les parties les moments où il se passe le plus de choses, et met le plus fort dans les trois premières secondes.

## Avec Bloodshot

```sh
bash studio/film/bloodshot/construire.sh --paquets    # une fois : une à trois minutes
```

Le script prend [Bloodshot](https://github.com/anomalyco/bloodshot) à la révision de `bloodshot/REVISION` et fabrique `build/bloodstudio-montage`. Ensuite `studio film` lui confie le montage : flou de mouvement, passages, titres, couleurs, encodage. Le son, mélangé par `pkg/audio.sfx` de Blood, est le même dans les deux cas. Sans ce programme, ou s'il s'arrête, le montage est fait ici et la réponse le dit (`"montage":"studio"`). `--sans-bloodshot` le demande. `--rapide` et `--still` ne l'utilisent jamais.

## Ce que coûte le film de `studio make`

Un jeu de deux scripts (`studio new`), 15 s en 1280 x 720, quatre cœurs, 1er janvier 2027, la même heure :

| | avant | maintenant |
| --- | --- | --- |
| attente | 48 s | 19 s |
| processeur | 153 s | 56 s |
| images dessinées | 510 | 378 |

Ce qui a compté : ne plus écrire puis relire chaque prise ; 24 images au lieu de 30 ; les bandes d'une image montées sur tous les cœurs ; le ciel et le sol sous une Atmosphere dessinés huit points à la fois dans `studio/render`, aux mêmes octets.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `plan.blood`, `models.blood` | lire un plan ; en écrire un |
| `story.blood`, `boxes.blood` | la partie jouée, la marche, les obstacles |
| `joints.blood` | les articulations données au jeu, et les outils tenus |
| `camera.blood`, `body.blood`, `world.blood`, `shoot.blood` | cadrer, habiller, dessiner une prise |
| `letters.blood`, `edit.blood`, `score.blood` | textes, montage, son |
| `render/easel.blood`, `render/emoji.blood`, `lettres/` | l'écran du joueur : cadres, images, textes en Inter, emoji |
| `encode.blood` | écrire et relire les vidéos par `bloodstudio-clip` : le seul fichier qui le connaît |
| `shot.blood`, `bloodshot/` | le montage par Bloodshot |
| `actors_tests.blood` | épée tenue et agitée par le jeu, deux joueurs à la fois, un obby de dix étapes sans une chute |
| `film_tests.blood`, `render/easel_tests.blood` | le vrai programme, d'un plan à un film relu ; l'écran du joueur, paquets abîmés compris |

## Le dessin

Blood seul, sans pango, cairo ni OpenGL : le programme ne lie que la bibliothèque C. Le processeur dessine, sur tous les cœurs. `BLOODSTUDIO_ENGINE=gpu` demande la carte graphique ; les prises d'un moteur ne servent pas à l'autre.

`render/easel.blood` lit le paquet de `studio/panels`, celui que la fenêtre dessine avec `paint.h`, et prend ses contours dans `studio/render/font.blood`, comme `studio/paint`. Un changement dans `paint.h` va dans `render/easel.blood`, et inversement. Les différences voulues avec l'ancien dessin :

- les lettres sont posées à leur vraie place ; pango arrondissait chaque largeur au point entier de l'écran du joueur, d'où une ligne parfois coupée un mot plus tôt ou plus tard ;
- un mot coupé parce qu'il est trop long ne reçoit pas de tiret, comme dans Roblox ;
- Inter est livrée avec le programme : l'image ne dépend plus des polices de la machine, sauf pour les emoji.

Les emoji viennent de Noto Color Emoji quand la machine l'a, comme avant. Un signe que rien ne dessine (emoji sans cette police, chinois, arabe) devient une case vide, et la réponse le nomme : `"signes_sans_dessin":"U+1F525"`. Un emoji fait de plusieurs (famille, drapeau) est montré en morceaux, et sans sa couleur de peau.

Mesuré sur quatre cœurs, 1er janvier 2027, l'ancien avec la carte simulée par Mesa (llvmpipe), par image d'une prise :

| | avant | maintenant | `gpu` |
| --- | --- | --- | --- |
| CoinRush, 1920 x 1080 | 165 ms | 218 ms | 166 ms |
| CoinRush, `--rapide` | 27 ms | 37 ms | 26 ms |
| RoyaumeMine avec sa boutique, 1920 x 1080 | 254 ms | 358 ms | 255 ms |
| la même, `--rapide` | 39 ms | 62 ms | 38 ms |

Une prise demande deux fois la partie depuis le début : pour choisir la caméra, puis pour dessiner. Ces jeux avancent ensemble, et les prises au pas du jeu partagent le premier. Le temps qui reste est celui des scripts du jeu. Mesuré sur quatre cœurs :

En mémoire, une seule prise a un monde à la fois. Les parties jouées d'avance ne gardent que leurs lignes (`Warm.said`), et se prêtent un seul sol (`Boxes.trade`) ; celle dont un script creuse a le sien. Huit prises en `--rapide`, mer et terrain de 4 096 studs : 532 Mo au plus fort au lieu de 1 359, mêmes octets, pas plus lent. `film_tests` refuse plus de 380 Mo pour huit prises sur 2 048 studs (240 mesurés, 535 avant).

**Une prise ratée le dit** (`looks.blood`) : `"a_revoir"` dans sa ligne, et dans la réponse de `--still`. Tous les 0,4 s, une carte des objets vus (`render.maps_of`, 96 x 54) cherche la caméra dans un modèle ou tout contre, le sujet jamais visible, le sujet sous un dixième de l'image en largeur comme en hauteur, et plus de deux tiers de ciel vide autour d'un petit sujet. Chaque alerte donne la seconde et une `camera fixe X Y Z` essayée dans le même monde. `survol`, `haut` et la caméra du jeu ont droit à un petit joueur, `logo` à un grand ciel. La carte ne voit ni les particules, ni une image trop sombre.

| | avant | maintenant |
| --- | --- | --- |
| DernierPhare, `Bande --rapide --still 9`, à 74 s de la partie | 17,0 s | 11,0 s |
| ForgeDesAbysses, `Bande --rapide --still 15.5`, à 130 s | 29,3 s | 19,9 s |
| ForgeDesAbysses, `Bande --rapide` entière | 143 s | 125 s |

Le film entier de 15 s en `--rapide` : 23 s avant, 29 s maintenant. Mesa calcule huit points à la fois, `studio/render` un seul. Une vraie carte n'a pas été essayée.

## La vidéo

`bloodstudio-clip` écrit et relit tout : **aucun programme extérieur n'est appelé**, même avec un `PATH` vide. Il doit être à côté de `bloodstudio-film` : `bash tools/build-tools.sh clip`.

- Les prises sont gardées à la qualité 12, le film est écrit à 20, et à 26 avec `--rapide`, qui écrit aussi plus vite (`--for draft`).
- Le montage a trois mains : l'une relit les prises, l'autre finit les images, la dernière les donne à l'encodeur. Aucune n'attend les autres, et les octets restent les mêmes.
- Une prise abîmée n'est jamais montrée comme une image figée : le film est refusé, l'ancien reste, `--refaire` répare.
- Changer `bloodstudio-clip` refait les prises.
- Pour un autre encodeur, seules `film_out`, `take_out` et `take_in` de `encode.blood` sont à changer.

La bande de `games/CoinRush`, 15 s, 450 images en 1920 x 1080, 4 cœurs virtuels partagés :

| | avant | maintenant |
| --- | --- | --- |
| le film fini, de rien au fichier | 165 s | 80 s |
| `--rapide` | 33 s | 13 s |
| une image d'une prise, 1920 x 1080 | 262 ms | 115 ms |
| une image d'une prise au-dessus de la mer, 1920 x 1080 | 620 ms | 361 ms |
| montage seul, prises déjà faites | 42,7 s | 27 s |
| taille | 11,6 Mo | 10,1 Mo |

« Avant » le dessin : le commit 77a6e3db ; avant le montage et la taille : l'ancien encodeur. Le film est le même fichier, octet pour octet, que celui du dessin d'avant, avec 1, 2, 3, 4 et 9 fils.

Où partait le temps d'une image (CoinRush, part du dessin) : environ 24 % pour le ciel et la brume, 19 % pour les surfaces et leur lumière, 16 % pour les coins sombres, 7 % pour les copies et les effacements, 6 % pour le halo, 4 % pour savoir quel objet on voit ; le reste est éparpillé, montage compris. Dans DernierPhare et ForgeDesAbysses, les images des matières et l'eau transparente viennent en tête. Lire le son et les lettres : 2 s pour tout le film.

Ce qui a compté : huit points à la fois partout (`studio/render`) ; une prise s'écrit pendant que l'image suivante se dessine ; le montage commence dès la première prise finie (`News`). Reprendre les points de l'image d'avant n'aiderait pas : même `fixe`, la caméra d'un film bouge un peu à chaque image, comme tenue à la main. Les ombres des trois grands carrés sont déjà gardées quand seule la caméra bouge.

Les quatre cœurs sont occupés à 90 % : pour descendre sous la minute, il faudrait encore un quart de calcul en moins. Ce qui reste cher : l'encodeur, le halo, les images du sol. Essayé sans gain sur l'encodeur : arrêter la mesure d'un déplacement dès qu'il dépasse le meilleur (mêmes octets, 5 % d'instructions en plus). Ne pas dessiner la fin d'une prise que personne ne voit ôterait 36 images sur 510, mais la prise s'écrit alors un peu autrement (60 dB d'écart sur CoinRush) : pas fait.

## Limites

- Un `StarterCharacter` n'est pas dessiné avec ses pièces : ses articulations bougent notre personnage.
- `studio play` pose le joueur sur ce qu'il touche ; ici il marche. Une marche trop haute est touchée d'en bas et le jeu peut la refuser : `"accidents"` le dit, et `go` le met en haut.
- Le film agit plus vite que `studio play`, qui compte une seconde par action : un contrôle qui tient à une seconde près, comme une vague de nuit, peut différer.
- La découpe d'un parent (`ClipsDescendants`) coupe un élément avant qu'il soit tourné. Roblox ne la fait pas du tout.
- Les animations envoyées sur Roblox (`AnimationId`) ne se lisent pas ici : il garde alors notre marche.
- Un mur étroit d'ennemis peut encore passer devant lui : la caméra est choisie pour toute la prise.
- Les sons que le jeu joue lui-même ne sont pas dans le film, seulement les pas, sauts, coups et objets pris.
- Un véhicule ne porte pas son conducteur.
- Ce qui tue sans contact ni nom parlant (une zone lue par un script) n'est pas vu d'avance, seulement signalé.
- `poids` est tenu par `bloodstudio-clip` : Bloodshot n'est alors pas utilisé.
- Les images 3D plus riches de Bloodshot, annoncées comme telles, ne sont pas faites.
- Bloodshot montre 30 lettres à la fois au plus ; au-delà, le montage est fait ici.
- Bloodshot n'a pas été essayé avec les prises de `bloodstudio-clip`.
- Sans carte graphique, Bloodshot est lent, et `studio` arrête un outil au bout de 10 minutes. Relancer reprend les prises déjà faites.

Essais : `cd studio && blood test film`, puis `bash tests/studio_film.sh`. ffmpeg y est un témoin : sans lui, ils passent et disent ce qui n'est pas vérifié.
