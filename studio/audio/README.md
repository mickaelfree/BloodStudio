# BloodStudio audio

Procedural sound for Roblox places. The `bloodstudio-audio` program uses Blood `pkg/audio` and `pkg/audio.sfx` for synthesis, editing and loudness checks. WAV, OGG Vorbis and MP3 are read and written in Blood: no other program is called.

```sh
make studio
build/bloodstudio-audio presets
build/bloodstudio-audio sfx --preset jump --seed 1 --out build/jump.wav
build/bloodstudio-audio music --preset loop --bpm 120 --bars 2 --loop --out build/loop.wav
build/bloodstudio-audio loudness --in build/jump.wav
build/bloodstudio-audio export --in build/jump.wav --out build/jump.ogg --format ogg
```

SFX presets: `hit`, `jump`, `coin`, `explosion`, `laser`, `click`, `footsteps`, and every name of `bloodstudio-audio list`, such as `horloge_tic` (seeds 1 to 18 are its variants and takes). Music presets: `loop`, `adventure`, `battle`, and the twelve moods below. Editing covers trim, fade, peak normalize, layering, pitch (semitones) and speed. Playing faster first removes what the file could not hold: a pure 15 kHz at speed 2 used to come back as a false note at 18 kHz, as strong as the first one; it is now more than 60 dB under (`edit_tests.blood`).

The seven presets are layered sounds since this version: same names, new recipes.

## De vrais sons de jeu, en couches

```sh
build/bloodstudio-audio list                        # les 102 sons, avec ce qu'ils doivent évoquer
build/bloodstudio-audio sons MonJeu orbe vague      # page MonJeu/build/sons.html pour écouter et choisir
build/bloodstudio-audio judge                       # mesures de chaque son et paires trop proches
build/bloodstudio-audio sound --name orbe_charge --take 2 --out a.wav --image a.png   # l'onde et le spectre
build/bloodstudio-audio variants --name ennemis_coup --image six.png     # six variantes côte à côte
build/bloodstudio-audio ab --name orbe_charge --set light=1.5 --out ab.wav --image ab.png   # A, puis B : un seul réglage changé
build/studio sons imite exemple.mp3 --out proche.wav --image proche.png                      # imiter un son donné, avec l'écart avant et après
build/bloodstudio-audio like --in exemple.mp3                            # les trois recettes les plus proches
build/bloodstudio-audio stages --name armes_pistolet --image etapes.png  # attaque, corps, queue, puis le tout
build/bloodstudio-audio space --name orbe_eclat --far 120 --wall --side -0.5 --out loin.wav --image loin.png
build/bloodstudio-audio follow --levels '0:0 8:1 16:2 24:0' --seconds 32 --out partie.wav   # la musique suit l'action
build/studio sons mot une pièce brillante --out piece.wav                                    # un son depuis des mots
build/bloodstudio-audio mix --cue name=orbe_eclat,at=1 --cue name=musique_calme,long=4,loop=1,db=-12 --out mix.wav   # qui couvre quoi
build/bloodstudio-audio levels MonJeu/build/sons [--write]               # chaque fichier à son niveau
```

- **`sons mot`** : `studio sons mot une grosse explosion grave --out boum.wav` trouve les recettes qui ressemblent à ces mots ; les adjectifs (grave, court, lourd, doux…) deviennent des réglages.
- **`mix`** : des sons à leur heure, en un fichier, et lequel en cache un autre pour plus de la moitié de ce qu'il est (4 dB dessous dans la même bande). `studio vfx JEU ecouter NOM` s'en sert pour une attaque entière et la musique. Calculé, pas écouté.
- **`ab`** : réglages `pitch`, `mass`, `light`, `grit`, `long`, multipliés par 0,25 à 4. Même graine, même niveau, même échelle sur l'image. `--in A --with B` compare deux fichiers.
- **`sons imite`** : mesure l'exemple (forme, bandes, hauteur, rythme), règle notre recette la plus proche et dit l'écart avant et après. Il ne fabrique pas de recette : au-dessus de 2 dB, il dit que c'est encore loin. Essayé sur des sons d'une recette cachée, dans tout le catalogue : une cloche, 37 % de moins (reste 9,1 dB) ; un boum, 44 % (3,9 dB) ; un bip carré, 17 % seulement (8,8 dB), sous le seuil de 20 %.
- **`stages`** : `armes_pistolet`, `grand_explosion` et `grand_magie` sont faits de trois étapes séparées ; `--out DOSSIER` écrit chacune.
- **Mitrailleuse** : jouer `armes_elan`, puis `armes_rafale` en boucle, puis `armes_arret`, de la même prise.
- **`like`** : un son donné sert d'exemple. L'outil rend la recette du catalogue et les réglages les plus proches, à recopier après `sound`. Rien de l'exemple n'est copié. Il ne sait faire que ce que ses recettes savent faire : regarder l'image, et la distance donnée.
- **`space`** : plus faible et plus sourd avec la distance (mêmes 14 et 180 studs que le kit), étouffé par un mur, une oreille avant l'autre sur un côté. C'est un essai hors du jeu : Roblox place les sons à sa façon, et les deux n'ont pas été comparés.
- **`follow`** : 0 calme, 1 action, 2 danger. Les trois couches `musique_*` ont la même longueur et les mêmes accords ; prendre la même prise pour les trois. Le kit `sons` fait ce mélange dans le jeu : `Music` dans SonsSettings, même rang dans `Files` pour les trois.
- **`levels`** : un son inconnu du catalogue vise -16 LUFS. `--write` ne change que les WAV, sans dépasser -1 dB de crête.

1. **Écouter.** La page marche seule, sans réseau. Trois prises par son : équilibrée, plus lourde, plus vive.
2. **Choisir.** Le bouton enregistre `sons.txt`, à mettre dans le dossier du jeu. Une ligne par son : `orbe_charge 2` ou `orbe_charge aucune`.
3. **Relancer la commande.** Elle écrit les prises gardées dans `build/sons/`, trois variantes de chacune. `ennemis_coup 1 6` en demande six : utile pour un coup entendu toute la journée.
4. **Envoyer sur Roblox**, par une personne, puis mettre les numéros dans `code/shared/SonsSettings.blood` du kit `sons`.

| Fichier | Contenu |
| --- | --- |
| `synth.blood` | les couches : air, masse grave, notes, grains, corps frappés, choc, écho, niveau |
| `attacks.blood`, `everyday.blood`, `combat.blood`, `around.blood` | les recettes ; `around` : ambiances, moments d'une partie, objets, musique |
| `space.blood`, `compare.blood` | près, loin, mur ; A et B, niveaux d'un dossier |
| `like.blood`, `imitate.blood` | la recette la plus proche d'un son donné, et ce qui les sépare |
| `stages.blood` | sons faits par étapes, mitrailleuse |
| `catalog.blood` | la liste : mots, durée, niveau |
| `measure.blood`, `judge.blood` | mesures, image du spectre, défauts |
| `page.blood` | la page et le choix |

`judge` refuse ce qui sort des seuils plus bas, et aussi : un coup en retard, plus de 6 dB perdus sur un petit haut-parleur, deux sons presque aussi proches que deux variantes d'un même son. **Ces mesures ne disent pas qu'un son est beau : il faut l'écouter.**

## Ce qu'un son livré doit tenir

Seuils écrits le 1er janvier 2027, avant la première mesure des sons ajoutés ce jour-là. `judge` applique ceux d'un son seul, `around_tests.blood` les autres.

Seuils des sons faits par étapes et de l'imitation, écrits avant de les fabriquer :

| Mesure | Seuil |
| --- | --- |
| attaque, corps, queue (pistolet, grosse explosion, magie) | le milieu de l'énergie de chacun vient au moins deux fois plus tard que celui du précédent ; l'attaque est plus claire que la queue |
| mitrailleuse : l'élan | l'écart entre deux coups passe de 110 ms au moins à celui de la rafale, à 10 % près, sans jamais grandir |
| mitrailleuse : la rafale | tous les écarts égaux à 5 % près, et la boucle sans couture |
| mitrailleuse : l'arrêt | part de l'écart de la rafale, à 10 % près, finit à 150 ms au moins, sans jamais raccourcir |
| imiter un son d'une recette cachée | l'écart mesuré baisse d'au moins 20 % entre la recette telle quelle et la recette réglée |

La première mesure a rendu 291 défauts : surtout des variantes presque identiques, dans les anciens sons aussi. Un seul seuil a changé ensuite, et il est marqué : ambiance et musique n'ont plus à différer entre variantes. Une boucle de plus de 3,5 s est comparée entière, car elle n'a pas de début.

| Mesure | Seuil |
| --- | --- |
| durée | de 50 ms à la durée annoncée + 30 % + 0,3 s |
| niveau | à 2 dB de celui du catalogue |
| crête réelle | au plus -0,5 dB |
| silence au début | 5 ms pour un coup, 60 ms pour le reste, sous -40 dB de la crête |
| coupure à la fin | les 2 dernières ms sous -50 dB ; une boucle : couture au plus 1,05 |
| bande vide | de 500 Hz à 4 kHz : au plus 12 dB sous le tout ; au-dessus de 4 kHz : au plus 45 dB sous le tout |
| six variantes d'un son (sauf ambiance et musique, qui durent) | deux à deux à 1 dB au moins ; chacune plus proche de la première que de tout autre son |
| loin (120 studs) contre près (10) | au moins 10 dB de moins, et plus sourd |
| derrière un mur | au moins 6 dB de moins ; au-dessus de 2 kHz, 12 dB de plus perdus que sous 500 Hz |
| à droite | l'oreille droite 3 dB plus forte, la gauche en retard de 0,3 à 0,7 ms |
| ambiance et musique | au moins 4 dB sous le son le plus faible du jeu |
| musique qui suit l'action | chaque cran ajoute 2 dB au moins, sans saut |

## Une musique qui suit le jeu

```sh
build/studio sons musique                                    # les douze ambiances
build/studio sons musique MonJeu mine neige --theme "1 3 5 4"   # les fichiers, une page pour écouter, et les réglages du kit
build/studio sons musique --juge                             # tout mesurer, une minute
build/bloodstudio-audio music --preset mine --state combat --out a.wav --image a.png
build/bloodstudio-audio moves --mood mine --steps '0:calme 10:combat 30:victoire' --seconds 50 --out suite.wav --image suite.png
```

1. **Une ambiance, cinq états** : `calme`, `tendu`, `combat`, `boss`, `victoire`. Les quatre premiers sont des boucles de même longueur, avec les mêmes accords et le même air : l'un remplace l'autre à n'importe quelle mesure. La victoire se joue une fois et finit en majeur.
2. **Le thème** : quatre notes de la gamme, de 1 à 8, dans toutes les musiques du jeu. `--theme` les garde dans `MonJeu/musique.txt`. Sans lui, elles viennent du nom du dossier.
3. **Écouter** `MonJeu/build/sons/musique/musique.html`. Une personne envoie les fichiers sur Roblox et met les numéros dans `reglages.txt`, à copier dans `MusiqueSettings`. `Bar` (secondes d'une mesure) est ce qui permet au kit `musique` de changer sur le temps fort.

| Fichier | Contenu |
| --- | --- |
| `moods.blood` | les douze ambiances : gamme, accords, rythmes, instruments ; le thème |
| `score.blood` | écrit les notes, compte le thème, refuse un air connu |
| `band.blood` | les instruments, la salle, l'équilibre, le niveau |
| `suite.blood` | d'un état à l'autre, mesures, fichiers d'un jeu |

Seuils, écrits avant la première mesure et gardés ensuite ; c'est la musique qui a changé :

| Mesure | Seuil |
| --- | --- |
| niveau moyen | calme -21, tendu -20, combat -17, boss -15,5, victoire -16 LUFS, à 1 dB près |
| crête réelle | au plus -1 dB |
| couture d'une boucle | pas plus grande que les sauts des 5 ms autour |
| longueur d'une boucle | 60 s au moins |
| deux groupes de quatre mesures d'une boucle | 1 dB d'écart au moins, moment par moment : aucun n'est la copie d'un autre |
| deux ambiances | 0,12 au moins d'écart en harmonie, en rythme et en mélodie, sur une échelle de 0 à 1 |
| le thème | 4 fois au moins par boucle, 2 fois par victoire |
| un changement | sur un temps fort, moins de 6 dB de creux, aucun saut nouveau |

- L'harmonie et le rythme sont mesurés dans le son, la mélodie dans les notes. Une ambiance transposée et ralentie est refusée. La première mesure a refusé des copies dans six boucles et sept paires au rythme trop proche ; elles ont été réécrites.
- La mesure de la couture a changé une fois : comparée au plus grand saut de toute la boucle, elle ne voyait pas un clic caché par les tambours.
- **Rien de copié** veut dire ceci seulement : aucune suite de sept notes n'a les intervalles d'un des 18 airs du domaine public de `score.blood`. Le thème `3 3 3 1` est refusé dans une ambiance en majeur : c'est la Cinquième de Beethoven.
- **Personne n'a écouté.** Ces mesures ne disent pas qu'une musique est belle, ni qu'elle ne lasse pas.
- Un fichier OGG d'une minute pèse 1,0 à 1,4 Mo.

## OGG and MP3

Every `--in` takes a WAV, an OGG Vorbis or an MP3 file: its bytes say what it is, not its name. To use a sound of yours in a film or a game: `bloodstudio-audio export --in mine.mp3 --out mine.wav --format wav`.

| | read | written |
| --- | --- | --- |
| OGG Vorbis | mono and stereo, any rate | variable rate, long and short blocks, codes made for each file |
| MP3 | MPEG 1, 2 and 2.5 layer III, fixed or variable rate | variable rate, from 8 to 48 kHz; another rate becomes 48 kHz |

- The length is exact: what an encoder adds before and after a sound is taken away when the file says it.
- Equal sides are written as mono. Same sound, same bytes.
- A file that stops too soon is refused. So is an OGG with any byte changed. An MP3 has no sum over its sound: a changed byte there may pass.
- Not read: Opus, more than two channels, floor 0 of the first Vorbis files, MP3 layers I and II, "free" rates.

Measured on 17 sounds of this package, as the mean distance between sound and error over twelve bands of the ear. More is better. **Nobody listened.**

| | rate | distance |
| --- | --- | --- |
| this OGG | 98 kb/s | 21.7 dB |
| libvorbis, quality 5 (the former export) | 118 kb/s | 17.0 dB |
| this MP3 | 106 kb/s | 23.5 dB |
| LAME V4 (the former export) | 104 kb/s | 19.3 dB |

The very top of the spectrum, over 15 kHz, is the one place where the former ones were closer. 170 s of music are read in under a second.

| File | |
| --- | --- |
| `ogg.blood`, `vorbis.blood`, `vorbis_out.blood` | pages and packets, reading, writing |
| `mp3.blood`, `mp3_out.blood`, `mp3_tables.blood` | reading, writing, the numbers of the norm (from minimp3, public domain) |
| `turn.blood` | from sound to spectrum and back |
| `files_tests.blood` | files made, cut, damaged and forged; ffmpeg as a witness |

## Checks

Roblox checks expect WAV, OGG or MP3, 22.05/44.1/48 kHz, mono or stereo, at most 7 minutes and 20 MiB, with true peak at most −0.5 dBTP and integrated loudness between −28 and −8 LUFS.

Optional AI generation reads `BLOODSTUDIO_AUDIO_API_URL` and `BLOODSTUDIO_AUDIO_API_KEY` from the environment. Do not commit those values. The hook accepts HTTPS endpoints, or HTTP on loopback for local tests.

The request goes through `curl`, or through the client in Blood when `STUDIO_HTTPS` gives its whole path ([`studio/cloud/https`](../cloud/https/README.md)). The key reaches it by its standard input: never in arguments, in its environment or in a file. Redirects are not followed, so that the key stays with its host: give the final address. Tried with a false service and a false key only (`ai_tests.blood`).

The same operations are available to agents through the MCP tools `audio_presets`, `audio_sfx`, `audio_music`, `audio_edit`, `audio_layer`, `audio_loudness`, `audio_export` and `audio_ai` when the native audio binary is present.
