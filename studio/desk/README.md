# desk : la fenêtre du studio, en Blood

```sh
bash tools/build-tools.sh desk ops vm plugin find git
build/studio desk games/Mine                    # la fenêtre
build/studio desk games/Mine --texte 150 --clair
build/studio desk                               # sans jeu : l'accueil, pour faire son premier jeu ou en rouvrir un
build/studio desk Ville.rbxl                    # une place reçue : elle devient le jeu Ville/, à côté
build/bloodstudio-desk games/Mine --gestes GESTES.txt --image fenetre.png   # sans écran
```

La scène, la liste des objets, les réglages de l'objet choisi, l'historique, le jeu joué soi-même, ses scripts, ses outils ajoutés, et l'envoi. Un changement fait par une IA ou un autre programme apparaît en une demi-seconde environ, sans rien faire.

Le tableau « Ancienne et nouvelle fenêtre » n'a plus de « non » : `studio/native` peut partir, avec ce que dit « Ce qui peut partir ».

## Revoir une partie

Plus, puis Revoir une partie : une partie de `play/`, telle que son joueur l'a vue, à la vitesse voulue, en avant et en arrière. Elle se joue une fois (`studio replay --images 60`), et soixante instants de chaque seconde sont gardés dans `build/replay/PARTIE/images` ; rien d'autre n'est écrit.

| Touche | Fait |
| --- | --- |
| Espace, R | lire, reculer ; la même touche arrête |
| Gauche, Droite | une image ; avec Maj, dix ; la molette aussi |
| Haut, Bas | la vitesse, de × 0,05 à × 10 |
| Page haut, Page bas ; Début, Fin | l'action d'avant, d'après ; le début, la fin |
| E | ce qui a raté en premier |
| J, P | un autre joueur ; la liste des parties |

La ligne du temps se tire à la main. Dessous, les actions ; au-dessus, ce qui a raté. Sous l'image : la caméra, la dernière action, et ce que le joueur entend, en mots. L'image atteinte en reculant est la même qu'en avançant, point par point.

Mesuré sur un jeu de tir, 16 s et 18 Mo d'enregistrement, 4 cœurs : 4,5 s pour jouer et garder, 7 ms pour un pas en arrière sans le dessin, 220 Mo de plus que la fenêtre seule. Limites : aucun son n'est joué ; les écrans posés dans le monde n'y sont pas ; l'écran n'est gardé que pour le premier joueur ; d'une partie à plusieurs serveurs, le premier seul. Parcours : `exemples/revoir-partie.gestes`.

## Gestes

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Choisir | toucher l'objet, ou sa ligne | Tab jusqu'à la liste, puis Haut et Bas |
| En choisir plusieurs | Ctrl et toucher, dans la scène ou la liste ; Maj dans la liste : jusqu'ici ; Maj et tirer dans la scène : un cadre, qui prend ce qui s'y voit en entier, jamais le sol ni le ciel ; bouton En choisir plusieurs, pour le doigt ; bouton Choisir les pareils : tous ceux faits comme lui | Maj et Haut ou Bas dans la liste ; Ctrl A : toute la carte |
| Déplacer (D) | tirer l'objet choisi ou une flèche X, Y, Z ; Maj : en hauteur | flèches, Page ; Maj : 5 studs ; plusieurs choisis : aussi quand la liste a la main |
| Tourner (T) | tirer l'objet à droite ou à gauche ; boutons Gauche, Droite ; une flèche X, Y ou Z : autour d'elle | Gauche, Droite |
| Agrandir (G) | six poignées, X Y Z et −X −Y −Z : chacune tire son côté, l'autre ne bouge pas | flèches, Page |
| Changer le pas de l'outil : un pour la place, un pour la taille, un pour l'angle | bouton Pas, en bas de la scène | P, Maj P ; ou Ctrl K, « pas 2 », « pas taille 4 », « pas angle 15 » |
| Trouver une commande ou un objet par son nom | Plus, Chercher | Ctrl K, des mots, Entrée |
| Régler | toucher une valeur, l'écrire ; boutons − et + dessous | Tab, Entrée ; Haut et Bas changent un nombre |
| Caméra | tirer la scène ; bouton droit : glisser ; molette ; − + Cadrer | C cadrer, + et − ; Ctrl et flèches : tourner |
| Annuler, rétablir | boutons | Ctrl Z, Ctrl Y |
| Revenir à un moment, ou y repartir | toucher sa ligne dans l'historique | Ctrl K, « historique », puis Tab, Entrée |
| Un nouveau script | Plus, Nouveau script ; Nouveau, au-dessus des scripts | Ctrl K, « nouveau script », son nom, Entrée, Entrée |
| Copier, couper, coller, même dans une autre carte ou un autre jeu | boutons Copier, Coller | Ctrl C, X, V |
| Doubler à côté, supprimer | boutons | Ctrl D, Suppr |
| Ajouter | bouton Ajouter, puis toucher la scène ; Maj : plusieurs | A ; flèches, T tourner, Entrée poser, Échap laisser |
| Poser en ligne, ou en semis | boutons En ligne, En semis, puis tirer ; Écart change la distance | L ou M, Entrée, flèches, Entrée |
| Suivre la pente, ou rester droit | bouton Penché / Droit | N |
| Chercher dans la liste | la case au-dessus | |
| Changer de carte ou de dossier | réglage Dans : écrire le nom | Tab, Entrée |
| Aller à ce qu'un objet nomme (bouts d'une corde, bloc principal, ce qui le tient) | bouton sous ses réglages, jeu reçu | Tab, Entrée |
| Comparer deux versions | bouton Plus | |
| Jouer à deux | bouton Plus | F7 |
| Plein écran, grille, cacher un côté | bouton Plus | F11, Q |
| Jouer soi-même | bouton Jouer | J ou F5 |
| Faire défiler une liste ou les réglages | tirer, ou molette | Tab y va seul |
| Scripts du jeu | bouton Plus | S |
| Outils ajoutés, envoi, essais de `play/`, fond clair ou sombre | bouton Plus | dans le menu : Haut, Bas, Entrée ; E : les essais |
| Textes plus grands | | Ctrl + et Ctrl − |
| Abandonner | | Échap, même au milieu d'un geste |

Un geste sur plusieurs objets est un seul changement : déplacer, tourner autour de leur milieu, doubler, copier, couper, coller, supprimer, et les réglages qu'ils ont tous. Agrandir en change un à la fois. Annuler une suppression choisit de nouveau ce qui revient.

Le pas vaut 0,5 stud et 90° au départ ; en tirant avec Ctrl, un cinquième de pas, ou 1°. Avec Maj, les flèches font dix pas. Un geste est une seule annulation ; les touches qui se suivent à moins de 0,7 seconde aussi.

### Pixel art

Plus, Pixel art : les dessins de `pixels/`, à la main. Chaque geste est une ligne du fichier `.pixel`, écrite par `studio pixel peint` ; une IA écrit les mêmes, et son dessin se voit ici en une demi-seconde.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Crayon, trait, cadre, ovale, remplir, gomme, pipette | tirer dans le dessin | B L R O G E I ; flèches, puis Entrée au début et à la fin ; Espace tient le crayon |
| Plein ou vide, épaisseur, symétrie | boutons | F, T, X |
| Image d'avant ou d'après, mouvement suivant, jouer, pelure | molette, boutons du bas | , et . ; M ; J ; P |
| Pour cette image seule | bouton Image seule | S |
| Nouveau calque | bouton | N |
| Annuler, rétablir | boutons | Ctrl Z, Ctrl Y |

Un calque tenu par un os se dessine debout. Faire la planche écrit l'image et ce que le kit `pixel` joue.

### En jeu

Les vrais scripts tournent dans `bloodstudio-vm --live` (`docs/PLAY.md`) ; la fenêtre déplace le joueur et montre les écrans du jeu. Rien n'est écrit dans le jeu, et Arrêter rend la scène telle qu'elle était.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Marcher | bouton Manette : un rond à tirer | Z Q S D, W A S D, Haut, Bas |
| Sauter | bouton Manette : Sauter | Espace |
| Tourner la vue | tirer l'image, n'importe quel bouton | Gauche, Droite |
| Approcher, éloigner | molette | |
| Cliquer un bouton du jeu, un objet, un panneau du décor | toucher | |
| Faire défiler une liste du jeu | molette | |
| Ce que disent les scripts | bouton Console ; il compte les erreurs | |
| Pause | bouton | F6 |
| Un deuxième joueur, puis changer de joueur | bouton À deux, ou toucher l'autre image | F7 |
| Arrêter | bouton | Échap ou F5 |

Une caméra dirigée par un script (`CameraType`, `CFrame`, `FieldOfView`, `CameraSubject`) est suivie, sans à-coups entre deux réponses du jeu ; les scripts lisent celle de la fenêtre. Toucher un champ de texte permet d'y écrire : Entrée le valide, Échap le laisse, Ctrl V colle. Chaque son qui part est nommé en haut à gauche, puis dans la Console ; il ne s'entend pas.

Les autres touches vont au jeu. Une erreur d'un script dit la même phrase que `studio play`, en entier, avec son fichier et sa ligne de Blood : « Monnaie.giv n'existe pas… peut-être Monnaie.give ». Voir la ligne y mène ; Laisser continue.

### Régler en jouant

F8, ou le bouton Réglages : chaque nombre, couleur et oui ou non des fichiers `*Settings`, avec ce que le fichier en dit. Le jeu change tout de suite ; aucun fichier ne change avant Garder.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Trouver | | écrire des mots dans le panneau |
| Changer | curseur, `+`, `−`, écrire la valeur | Gauche, Droite ; Maj : dix pas ; un chiffre, puis Entrée |
| Changer sans quitter le jeu | | Ctrl Haut, Ctrl Bas ; Ctrl Gauche, Ctrl Droite : un autre réglage épinglé ou essayé |
| Sentir la différence | Voir avant | F9 |
| Garder : seulement ces valeurs, un seul Annuler | Garder | Ctrl S |
| Oublier | Remettre | Ctrl Z |
| Épingler | Épingler | Ctrl P |
| Rejouer d'ici, avec les fichiers d'à présent | D'ici | Ctrl R |
| Poser un point, y revenir | Poser un point ici, Du point | Ctrl T, Ctrl G |

- « Vu après un redémarrage » : aucun script n'a relu la valeur ; il l'a peut-être recopiée au départ. Ctrl R la montre sans perdre sa place.
- Enregistrer un script pendant une partie reprend au même endroit : place, caméra, heure, scores, vie, et tout ce que le jeu sauvegarde. Le décor et les ennemis repartent du début ; ce qui manque est nommé. Arrêter, puis Jouer : du début.
- Ce qui est essayé et pas gardé revient à la partie suivante. Fermer la fenêtre l'oublie.
- Un jeu reçu de Roblox : seulement ses fichiers `*Settings`. Dans un script qui parcourt un réglage avec `pairs`, « relu » n'est pas dit.

Sans fenêtre, les mêmes ordres : `build/bloodstudio-desk --essai JEU "set code/shared/XSettings.blood:CLÉ 12" "give Joueur Or 500" "go Joueur 0 5 20" "wait 1"`.

À deux, chaque joueur a son corps, sa caméra, son écran et ses boutons, avec les mêmes commandes : elles vont à celui dont l'image est entourée. Côte à côte dans une fenêtre large ; bouton Une vue, ou fenêtre étroite : l'un après l'autre. Le moteur ne dit que l'écran du premier joueur : au lancement, `duo.blood` ajoute un ordre, `view NOM`, au programme du jeu. Si `studio/sim` change ces lignes, un test le dit, et F7 répond « Ce moteur ne montre qu'un joueur ».

### Ajouter

Un bloc, un départ, un siège, un modèle du jeu : il suit la main, puis se pose, en un seul changement. Les mots cherchés passent par `studio find` ; un modèle trouvé arrive dans la main, un morceau de jeu (`studio add`) arrive avec ses fichiers. Annuler enlève aussi ces fichiers tant que personne ne les a changés, même après avoir fermé la fenêtre ; une conversion de scripts aussi. Ils sont gardés dans `.studio/desk.json`, sur cet ordinateur seulement : quarante au plus, 64 Mio en tout, les plus anciens oubliés.

Sur une pente, l'objet se penche comme le sol, à l'endroit exact de la souris ; sur un mur, il reste droit. En ligne, chaque pièce regarde le long de la ligne : une clôture se suit. En semis, chaque pièce a son angle, toujours le même pour les mêmes gestes. Rien n'est posé sur un modèle, sur un mur ou dans le vide. Soixante au plus, un seul changement, une seule annulation.

### Ajouter au jeu

Mon jeu, puis Ajouter au jeu ; ou Ctrl K, « ennemi », « boss », « article »… Chaque ligne que la fiche connaît, même quand le jeu n'en a aucune : les mots viennent de `studio game`, et c'est lui qui dit, sur un brouillon, si l'une va dans ce jeu. Ce qui manque autour vient avec (un boss apporte son arène, un œuf ses animaux). Elle se range après les siennes, ou dans la zone de la ligne ouverte ; son prix suit ceux déjà là et n'est jamais le leur ; la caméra va la voir. « Une de plus » suit la même règle. Une quête s'ajoute dans `QuetesSettings`. Sans fiche : script, écran, bloc, arme et morceaux prêts.

### Un nouveau script

Un nom, où il travaille (serveur, joueur, partagé), ce qu'il fait au départ : quand on touche un objet (celui qui est choisi), quand un joueur arrive, un bouton à l'écran, une boucle qui attend, vide. Il s'ouvre sur la ligne où l'on écrit ; Ctrl Z l'enlève tant que rien n'y est écrit. C'est une opération de `studio change`, la même au terminal et pour une IA : `build/studio change games/Mine script Porte serveur touche objet=Mur`.

### Ce jeu : un jeu reçu

Un `.rbxl` voisin, ou téléchargé, est sur l'accueil : une touche l'ouvre sur cette page. Sinon `build/studio desk Ville.rbxl`, ou Mon jeu, puis Ce jeu. En une seconde elle dit ce qu'il contient, ses scripts risqués, les lignes que Roblox refuse et ce qui pèse sur un téléphone ; la note vient quand le faux joueur a fini. Rien n'est calculé ici : `studio reprise`, `api check`, `poids` et `note` répondent, et ce qu'ils disent d'une même ligne n'est dit qu'une fois.

| Geste | Ce qu'il fait |
| --- | --- |
| Voir | la caméra va à l'objet et la liste reste à côté, ou le script s'ouvre à la ligne |
| Corriger | seulement quand c'est sûr : un nom mal écrit, gardé si `api check` refuse alors moins de lignes ; ce que `studio fix` corrige et rejoue ; trois parties d'essai. Un seul Ctrl Z chacun |
| Avant / après | le jeu et le fichier tel qu'il est arrivé, même caméra, et les chiffres qui ont changé |
| Rendre le .rbxl | écrit `Ville-corrige.rbxl` à côté du fichier reçu ; aucun fichier n'est remplacé |
| Ce que vit un nouveau joueur | la visite de `studio note`, en peu de lignes |

« Un passage reste peut-être fermé » vient du robot, qui prend parfois un mur du décor pour une porte : il passe après ce qui est prouvé.

### L'historique

Chaque chose par son nom : « Prix de Bonne hache : 600 → 900 », « Souche et 9 de plus déplacés », « Style : Pirate ». Une touche sur une ligne ramène le jeu à ce moment ; les lignes d'après restent au-dessus, plus pâles, et y repartent d'une touche. « Plus loin : encore N » montre la suite. Les noms sont ceux du jeu, accents compris, et un script enregistré dans la fenêtre y est : « Script Porte modifié ».

### Chercher une commande

Ctrl K, puis des mots, sans accents ni ordre : « nuit », « semis », « poser tree », « aller à rocher », « sapin » (puis le catalogue). Avec un nombre : `pas 2`, `pas taille 4`, `pas angle 15`, `écart 6`, `tourner 30` (autour de Y), `pencher 10` (X), `rouler 10` (Z). Haut, Bas, Entrée ; Échap ferme.

### Les angles

Un jeu reçu garde tout angle. Dans un jeu écrit ici, cela dépend des outils du studio : la fenêtre leur demande à l'ouverture, sans rien écrire. S'ils ne gardent que des quarts de tour, un autre angle est refusé et c'est dit ; la pose reste droite et les flèches pour tourner ne se montrent pas. Le correctif qui les fait garder est `studio/scene/a-brancher.patch`, de la tâche `carte-libre`.

### Lumière, armes, vitrine, niveaux

Bouton Plus, ou Ctrl K.

| Page | Ce qu'elle fait | Programme |
| --- | --- | --- |
| Lumière et style | une ambiance change la scène tout de suite ; un style change tout le jeu, essayé d'abord sur une copie | `studio theme` |
| Armes | famille, élément, rang : la voir, en voir une autre, puis Dans le jeu : elle rejoint `armes/Jeu.armes`, avec celles du kit `armes` | `bloodstudio-armes` |
| Vitrine | l'icône et les quatre miniatures, regardées ici | `studio vitrine` |
| Niveau de côté | la scène vue de côté ; un carreau se choisit, puis se peint dans la scène. Le jeu est refait au bout du trait ; un passage que personne ne peut prendre est refusé et rien n'est écrit | `studio niveau` |
| Carte au carreau | une carte inventée (donjon, ville, nature), puis peinte d'en haut : terrains, gomme, portes, étages. Un trait après lequel on ne passe plus partout est refusé | `studio tuiles` |

Tout ce que ces pages écrivent dans le jeu s'annule et se rétablit comme le reste.

### Creuser et peindre le sol

Plus, puis Creuser et peindre le sol, ou Ctrl K, « sol » : le sol lisse de Roblox (`studio/terrain`). Creuser, Monter, Baisser, Lisser, Aplanir, Remplir, Peindre, de 4 à 40 studs de rayon, douze matières. Tirer sur le sol : chaque touche se voit aussitôt. Au lâcher, le geste est écrit dans `terrain/Retouches.terrain`, une ligne par touche, et **une annulation rend tout le geste**. Échap pendant le geste le laisse. Un jeu sans sol commence par une plaine ; une île ou des montagnes s'écrivent dans `terrain/NOM.terrain`.

En jouant, le corps marche sur ce sol, nage, et tombe dans ce qu'un script creuse. `soil.blood`, épreuve `soil_tests.blood`.

### Peindre le monde

Plus, puis Peindre le monde, ou Ctrl K, « monde » : le monde de `studio world`, vu de haut ou en volume (V). Sans monde, la page en commence un, ou prend la carte du jeu, même reçue de Roblox, sans changer un de ses blocs.

| Partie | Souris ou doigt | Clavier |
| --- | --- | --- |
| Tracer (1) | tirer un lieu ; son bord : l'agrandir ; Un lieu : toucher ; Chemin, Piste en arc, Parcours : tirer d'un lieu à un autre ; Rivière : d'un bord à l'autre. Un lieu choisi : nom, modèle, mur, enlever | flèches (Maj : 16 studs), Entrée commence et finit, Suppr |
| Peindre (2) | monter, creuser, lisser, aplatir, peindre le sol, garnir, vider : tirer | les mêmes ; R et F : rayon et force, Maj : moins |
| Lumière (3) | ambiance du monde ou du lieu choisi, heure, brume, vent | Tab, Entrée |
| Preuve (4) | ce qui est à corriger, entouré et numéroté ; où l'on va à pied, en sautant, jamais ; une promenade de trente secondes dans le vrai jeu | Tab, Entrée |

Chaque geste est un `studio world peindre` (`studio/world/README.md`). Il se voit tout de suite ; la preuve et l'écriture suivent derrière, sans attendre. Une carte qui ne tient pas sa preuve se voit, entourée, mais n'est pas écrite : corriger, ou Annuler. Mesuré sans écran sur l'île des exemples, 2 478 blocs, 4 cœurs : 6 ms par image pendant le geste, 40 ms du geste fini à l'image du monde refait, 90 ms de plus pour la preuve et l'écriture. Gestes écrits : `exemples/monde-*.gestes`, sur un jeu qui a l'île des exemples.

Limites : pendant la page, un modèle courbe se voit en blocs, et le vent ne se voit pas dans la scène, seulement en jeu ; en la quittant, la scène est celle de la place construite.
### Dessiner les écrans
Plus, puis Dessiner les écrans. Au milieu, un écran du jeu sur un appareil ; dessous, le même sur les six de `studio ux`. Ce qui sort, se couvre, se lit mal ou est trop petit est entouré pendant que la main tire. Tout passe par `bloodstudio-ecrans` (`studio/ui/README.md`), comme une IA ou un terminal ; seuls les mots du geste changent dans le fichier `.ui`.
| Geste | Souris ou doigt | Clavier |
| Choisir ; encore : ce qui est dedans, puis autour | toucher ; Ctrl : plusieurs | L, puis Haut et Bas ; Échap : autour |
| Déplacer | tirer ; les bords et les milieux aimantent, Ctrl : sans ; Maj : tout droit | flèches ; Maj : 10 points |
| Agrandir | huit poignées ; Maj : garder la forme | Ctrl et flèches |
| Ranger dans une boîte, changer l'ordre | tirer sa ligne sur une autre ; dans une liste, tirer l'élément | Avant, Après, Sortir |
| Ajouter | Ajouter, puis tirer sa place | A, Tab, Entrée, Entrée |
| Texte, couleurs du jeu, coins, trait, dégradé, alignement | à droite | Tab, Entrée |
| Faire arriver une fenêtre, répondre au doigt, choisir ce que fait un bouton | à droite ; Voir l'arrivée | O : l'arrivée |
| La manette : voir l'ordre, le changer | Manette, puis tirer d'un bouton à un autre | M |
| Changer d'appareil, voir les défauts | toucher le petit | 1 à 6 ; E |
| Annuler, rétablir, doubler, supprimer | boutons | Ctrl Z, Ctrl Y, Ctrl D, Suppr |
Une fenêtre fermée au début du jeu se montre quand on la choisit. Annuler porte ici sur l'écran ouvert seulement. Ce qu'un autre change dans cet écran est entouré en vert ; s'il touche l'élément que l'on tire, son travail reste. Écrans, puis un chemin d'image : un premier écran deviné. Un lien de manette ne se trace qu'à la souris ; en ligne de commande : `next`.

### Effets et sons

Plus, puis Effets et sons : une attaque du kit `attaques` se joue en boucle là où l'on regarde, dans la carte du jeu. Ce qui se change, et les commandes que la page appelle : `studio/vfx/README.md`.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Arrêter, reprendre | bouton | Espace |
| Une image avant, après ; dix avec Maj | −1, +1 ; tirer la ligne de temps | Gauche, Droite ; Début, Fin |
| Ralentir : 1/2, 1/4, 1/10 | bouton Vitesse | V |
| Vu par un témoin, qui attaque, qui est touché, ta caméra | bouton Vu ; tirer la scène : ta caméra | O |
| Changer une valeur | l'écrire, ou − et + | Ctrl K et son nom ; Tab, Haut et Bas |
| Changer une courbe | tirer un point ; toucher la ligne : un point de plus | l'écrire : `0:1 0.3:6 1:0` |
| La durée d'un moment, l'heure et la durée d'une couche | tirer son bord, ou la barre | le nombre, dans Temps ou dans la couche |
| À côté : la version simple, ce que voit la victime, un essai B | À côté | Ctrl K ; B passe de A à B |
| Un son depuis un mot, ce qui couvre quoi | Sons | Ctrl K |

Un changement s'écrit aussitôt, en une annulation ; un nombre tiré n'est écrit qu'au lâcher. L'essai B n'est pas dans le jeu avant Garder B. Ce qu'un autre programme change dans l'effet se voit en une demi-seconde. Écouter écrit un fichier, et le joue si `pw-play`, `paplay` ou `aplay` est là. Parcours : `exemples/effets-*.gestes`.

Mesuré sur SlimeArena, 751 objets, 4 cœurs, sans carte graphique : moins de 50 ms par geste (les tests le refusent sinon), 0,4 s avant que l'effet changé se rejoue, 0,8 s de plus pour son coût, 24 ms par image seul et 27 ms à deux vues (médianes ; 64 et 114 ms pour les 5 % les plus lentes, quand des pièces naissent).

### Ouvrir, créer, recevoir

Plus, puis Ouvrir, créer : les jeux et les places `.rbxl` d'un dossier, un jeu neuf, une copie (sans le numéro de la place en ligne). Recevoir de Roblox fait `studio pull`, et Formes qui manquent fait `studio assets`. La clé est celle de la page Compte Roblox ; une autre écrite ici sert une fois : elle va dans l'environnement de cette seule commande, jamais à l'écran, dans un fichier ou dans `--note`.

### À plusieurs, et avec une IA

Un jeu dans Git reçoit seul ce que les autres publient (`BLOODSTUDIO_SYNC_MS`, 20 secondes sinon). Publier est un geste ; Publier tout seul se demande. La même page copie la connexion MCP et six missions à coller dans un assistant.

### Comparer deux versions

Plus, puis Lenteurs au téléphone (ou Ctrl K, « lenteurs ») : les parties se jouent et se comptent (`studio poids`), puis les causes les plus lourdes sont dites avec leur endroit et leur remède. « Voir la ligne » ouvre le script de la première. Rien n'est mesuré sur un vrai téléphone. Parcours : `exemples/lenteurs.gestes`.

Plus, puis Comparer : ce jeu à gauche, une copie ou un autre jeu à droite, avec la même caméra. Ce qui diffère est entouré des deux côtés et nommé (déplacé, couleur, seulement ici…) ; toucher un nom y mène. La page dit aussi les fichiers différents et la mesure de `studio ways diff`. Les gestes continuent à gauche, et la liste suit. Rien n'est écrit dans l'autre ; s'il change, comparer de nouveau.

### Modèles, images, films

Chaque texte de `models/`, `images/`, `videos/` et `films/` se dessine, se regarde et s'ouvre ici.

Pour faire un modèle à la main : Plus, Sculpter un modèle (ou Ctrl K). Les gestes : `studio/model/README.md`.
### Gestes des personnages

Plus, puis Modèles, images, films, puis Gestes des personnages (ou Ctrl K, « gestes »). À gauche les gestes de `anims/` et les créatures de `creatures/`, au milieu le corps et son temps, à droite la pose. Chaque changement est un ordre de `studio anim geste` (`studio/anim/README.md`) : un terminal et une IA font exactement la même chose, et ce qu'ils écrivent se voit ici en une demi-seconde.
| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Tirer une main, un pied, la tête, les hanches, un coude, un genou, la pointe de l'arme | tirer son rond ; Ctrl : cinq fois moins | Tab ou Maj Tab jusqu'à elle, puis flèches, Page ; Maj : 0,5 stud |
| Le temps | tirer sur la ligne | Gauche, Droite ; Maj : 0,1 s ; Début, Fin |
| Aller à une pose, la déplacer | toucher son signe, le tirer | Haut, Bas ; sa place s'écrit |
| Une pose ici ; l'enlever | boutons | N ou Entrée ; Suppr |
| Copier, coller une pose ; gauche devient droite | boutons | Ctrl C, Ctrl V ; M |
| Passe, frappe ou tient | bouton | F |
| Nommer un instant, son son, son effet | boutons, cases | Tab, Entrée ; K : contact |
| Jouer, au ralenti | boutons | Espace, L |
| R6 ou R15, ombres des poses voisines, ennemi, dans le jeu | boutons | R, O, E, J |
| Puis un autre geste, et leur fondu | bouton Puis… | Tab, Entrée |
| Vue | tirer, molette, boutons | 1, 2, 3 ; Ctrl et flèches ; + et − |
| Annuler, rétablir | boutons | Ctrl Z, Ctrl Y |
- Le corps s'arrête à ses limites, et c'est dit. Tirer un pied posé déplace tout son appui. Une pose naît à l'instant où l'on tire.
- Les remarques de `studio anim coach` arrivent à côté du travail, chacune à son instant : un point sur la ligne, un mot sur l'image quand on y passe.
- La courbe sur la ligne est la vitesse de la partie choisie : un coup est un pic.
- **Graphe** : avec le kit `animateur`, les états du corps à la place du corps ; une touche sur sa vie, en bas, choisit le moment. Un second appui montre le graphe suivant du jeu, puis le corps.
- **Dans le jeu** : la carte, l'arme tenue, un ennemi là où le premier coup arrive. En pause, la pose dessinée ; en jouant, ce que les scripts du jeu ont vraiment fait d'une copie, et l'écart avec le dessin quand il y en a un.
- **Mettre les gestes dans le jeu** ajoute le kit `mouvements`, les gestes et `GestesMoments`, qui lance les sons et les effets nommés. Annuler, dans la scène, retire le tout.
- **Depuis un dessin ou un film** : une image, ou un dossier d'images, un corps entier par image sur un fond uni. Ce qui est deviné (profondeur, côté, longueurs) est écrit à droite.
- Une créature a des vagues, et pas de poses : tirer un os change la vague qui le mène à cet instant.
Annuler, ici, ne reprend que ce geste ; cent changements sont gardés dans `.studio/gestes/`, sur cet ordinateur.

### Compte Roblox

Un bouton de l'accueil, et de Plus. Une page, trois parties :

- **Ta clé** : collée une fois (Ctrl V), jamais réaffichée, même en partie. « Garder sur cet ordinateur » l'écrit par [`studio/compte`](../compte/README.md), qui dit où et comment elle est protégée ; « Seulement cette fois » la garde dans la fenêtre jusqu'à sa fermeture. « Essayer la clé » ne fait que lire, et dit pour chaque travail s'il est prêt, ou quelle case cocher chez Roblox. « Oublier la clé » efface le fichier tout de suite.
- **Tes expériences** : ton nom Roblox, ou `groupe 123`, donne la liste publique, sans la clé. Toucher une expérience, ou écrire le numéro d'une place, lie le jeu ouvert : deux lignes de `studio.game`, qu'un seul Annuler enlève.
- **Le jeu** : Envoyer (la page ci-dessous, avec son numéro écrit deux fois), Recevoir, Versions en ligne, Chiffres (`studio stats`, avec ce qui est à regarder).

Chaque bouton lance la commande que l'on écrirait : `studio compte`, `versions`, `stats`. Jamais essayé sur le vrai Roblox.

### Compte et avatar

La connexion passe par le navigateur (OAuth, PKCE), sans mot de passe ; rien n'en est gardé, sauf le numéro public de l'application. Un avatar public, ou un vêtement du catalogue, habille le premier joueur : couleurs vraies, vêtements en formes simples. Poser ce personnage ajoute un script au jeu.

### Les scripts

La liste montre les `.blood` et `.luau` de `code/` et de `src/`. Enregistrer vérifie le jeu : une faute marque sa ligne et dit pourquoi ; sinon le jeu rejoue seul, à droite du texte (bouton Rejoue seul pour ne plus le faire). La partie se prépare pendant la vérification, et la scène n'est refaite que si une carte, un modèle, une image ou la lumière a changé. Une erreur pendant la partie marque aussi sa ligne : celle du Blood, retrouvée depuis le Luau produit.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Enregistrer et rejouer | bouton | Ctrl S |
| Choisir du texte | tirer ; Maj : jusqu'ici | Maj et flèches, Ctrl A |
| Annuler, rétablir, dans ce script seulement | boutons | Ctrl Z, Ctrl Y |
| Couper, copier, coller, avec les autres programmes aussi | | Ctrl X, C, V |
| Décaler des lignes | | Tab, Maj Tab |
| Chercher | bouton | Ctrl F, puis Entrée |
| Chercher dans tous les scripts | bouton Plus | Ctrl Maj F |
| Écrire le mot proposé sous le curseur ; un module arrive avec sa ligne `require` | toucher le mot | Haut, Bas, Entrée ou Tab ; Échap ferme ; Ctrl Espace redemande |
| Ce qu'est un mot : type, commentaire, piège connu | bouton Plus | F1 |
| Aller où il est fait ; voir ses emplois dans tout le jeu | bouton Plus | F12, Maj F12 |
| Le renommer dans tous les scripts ; refusé s'il y a un doute | bouton Plus | F2, le nom, Entrée |
| Plier, tout plier | toucher un numéro ; bouton Plus | Ctrl E, Ctrl Maj E |
| Blood ↔ Luau, un script ou tout le jeu reçu | bouton Plus | |
| Écrire, ou jouer à côté | toucher le texte, ou le jeu | |
| Aller aux boutons, revenir à la scène | | Échap puis Tab ; Échap deux fois |

Si quelqu'un a changé le même script entre-temps, rien n'est écrit : on prend son texte ou on garde le sien, et l'autre reste à un Annuler. La fenêtre ne se ferme pas sans le dire sur un script qui n'est pas enregistré.

### S'arrêter et comprendre

F9 sur une ligne d'un script pose un arrêt ; Plus, puis Arrêts et causes, ouvre la page : les parties de `play/`, les arrêts, le script, et un panneau. Un jeu joué à la main s'arrête aux mêmes arrêts : la page s'ouvre seule, tout attend, puis la partie reprend où elle en était. Sans arrêt, rien n'est entre la fenêtre et la machine. Les arrêts sont dans `.studio/arrets.txt` : ceux qu'une IA pose avec `studio arret JEU --poser` arrivent en une demi-seconde, même dans une partie qui court.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Poser, enlever un arrêt | toucher le numéro de la ligne, ou Arrêt ici | F9 ; Suppr sur sa ligne dans la liste |
| Jusqu'au prochain arrêt, un pas, entrer, sortir | boutons | C P E S, ou F8 F10 F11 Maj F11 |
| S'arrêter à chaque erreur | bouton Erreurs | Tab, Entrée |
| Valeurs, Appels, Fils, Jeu, Journal, Réponse | les six boutons | 1 à 6 |
| Ouvrir une table, un objet ; suivre un appel, une ligne | toucher | Haut, Bas, Droite, Gauche, Entrée |
| Changer une valeur | toucher sa ligne, puis écrire | V, la valeur, Entrée |
| Demander : `mine.Cash`, `qui Cash=90`, `message Acheter`, `objet Porte`, `ligne Main:12`, `journal Ana`, `arrêt Main:12 si x < 0` | la case du bas | Q |
| Annuler, rétablir un arrêt ou une valeur | bouton Annuler | Ctrl Z, Ctrl Y |
| Lire le script | molette | Page, Maj et Haut ou Bas |
| Ouvrir le script pour l'écrire | bouton | O |

Exemples : `exemples/arret-valeur.gestes`, `arret-cause`, `arret-main`, `arret-telephone`. La page appelle `studio arret` ([`studio/vm/arret`](../vm/arret/README.md)) : mêmes mots, mêmes réponses.

### Les outils ajoutés

Plus, puis Outils ajoutés : ceux de `studio plugin list` (`docs/PLUGINS.md`), avec ce qu'ils ont le droit de faire. Ce qui est demandé a déjà une valeur : la zone où l'on regarde, un modèle du jeu. Un même bouton fait le tour :

1. **Voir ce qu'il ferait** : l'outil travaille sur une copie du jeu, et la scène montre cette copie, ce qui change entouré. Rien n'est écrit.
2. **Écrire dans le jeu** : exactement ce qui était montré, en un seul changement.
3. **Annuler tout**. Si quelqu'un a changé le jeu depuis, rien n'est annulé, et c'est dit.

### L'envoi

Plus, puis Envoyer à Roblox : le jeu est construit, et la fenêtre dit ce qui partirait. Rien n'appelle Roblox avant que le numéro de la place soit écrit **une deuxième fois** ; il s'efface après chaque envoi. Par défaut, c'est un brouillon. La clé est celle de la page Compte Roblox, ou une autre écrite pour une fois ; elle n'est pas montrée. `studio push` fait l'envoi ; une version en ligne jamais vue ici n'est remplacée que si on le demande. Le premier appui demande à Roblox ce qui serait perdu en ligne et n'envoie rien ; le second envoie exactement ce qui a été montré. Publier sur Git fait de même. « Publier tout seul » est éteint au départ, ne va que vers Git, et se lit en bas tant qu'il est allumé.

Jamais essayé sur le vrai Roblox : seulement sur le faux, `tests/cloud/witness`.

## Ancienne et nouvelle fenêtre

Geste par geste, les commandes qui marchent dans `studio/native` (celles qui y sont grisées ne comptent pas). Preuve : le test de `desk` qui le fait.

| Geste de l'ancienne | Ici | Preuve |
| --- | --- | --- |
| Choisir, déplacer, agrandir, tourner, pas d'aimant | oui | `the pointer moves, turns and resizes` |
| Dupliquer, supprimer, annuler, rétablir | oui | `gestures without sense…` |
| Cadrer, approcher, remettre la vue | oui | `everything can be done with the keyboard alone` |
| Nom, place, taille, couleur et autres réglages | oui | idem |
| Suivre ce que d'autres changent | oui | `a person and another program work on the same game` |
| Ouvrir un jeu reçu de Roblox | oui | `a game received from Roblox…` |
| Jouer, pause, arrêter, marcher, sauter, tourner la vue | oui | `a person plays the real game…` |
| Cliquer les boutons du jeu, objets, panneaux du décor | oui | idem |
| Sortie des scripts | oui, Console | `a script that fails…` |
| Deux joueurs (F7) | oui | `two players in one game…` |
| Ajouter un bloc, un départ, un siège | oui | `a block, a model of the catalogue…` |
| Couper, copier, coller entre deux endroits | oui | `what is copied or cut in a map…` |
| Plein écran, cacher un panneau, grille, filtre des listes | oui | `a block put in a real window…` |
| Ouvrir et changer un script, chercher, aller à la ligne d'une erreur | oui | `a script is opened, written, saved…` |
| Chercher dans tous les scripts, plier le code | oui | `scripts go from Luau to Blood…`, `a fold hides…` |
| Convertir un script ou tout le jeu, Blood ↔ Luau | oui, dans un jeu reçu | `scripts go from Luau to Blood…` |
| Envoyer le jeu, brouillon ou publié, numéro retapé | oui, sur un faux Roblox | `nothing is sent before…` |
| Écrire la clé dans la fenêtre | oui | `a game is received…` |
| Recevoir un jeu de Roblox | oui, sur un faux Roblox | idem |
| Ouvrir, créer, enregistrer sous | oui, dans la fenêtre | `a place of Roblox is opened…` |
| Garder la clé, l'essayer, lier une expérience, versions, chiffres | oui, sur un faux Roblox (l'ancienne ne les avait pas) | `the whole road of the account…`, `the key is kept…` |
| Compte Roblox, avatar et vêtements | oui, sur un faux Roblox | `a person signs in…` |
| Recevoir et publier par Git | oui | `what others publish on Git…` |
| Outils ajoutés (l'ancienne ne les avait pas) | oui | `a tool shows, writes what it showed…` |
| Agents : connexion et missions à copier | oui | `a model and a film…` |
| Agents : comparer deux copies côte à côte | oui | `two versions are looked at side by side…` |
| Attaches, cordes et pivot d'un modèle montrés ; aller au bout, au bloc principal, au parent | oui | `a rope shows its two ends…` |
| Sculta, Blood Photo, film | oui, par leur texte : écrire, dessiner, poser. Les curseurs de Blood Photo, son A/B et son import de PNG partent avec l'ancienne ; `bloodstudio-paint` fait ces réglages en ligne de commande | `a model and a film…` |
| Ouvrir le studio par son icône, sans dire de jeu | oui | `a place of Roblox is opened…` |

Essai par essai : `tests/studio_*.sh` et le test qui demande la même chose ici.

| Ancien essai | Ici |
| --- | --- |
| `studio_editor.sh` | `what others publish on Git…` |
| `studio_roblox_editor.sh` | `a received game is changed block by block…`, `scripts go from Luau to Blood…`, `nothing is sent before…` |
| `studio_play.sh` | `seventeen thousand blocks…`, `a person plays the real game…`, `a script that fails…`, `a script leads the camera…` ; le protocole seul reste dans la première partie de cet essai |
| `studio_play_gui.sh` | `the screens of a game…`, `the pictures of a screen are right in every ScaleType…` |
| `studio_boards.sh` | `a sign on a wall…` |
| `studio_view.sh` | `forms and pictures…` ; il n'y a plus de programme d'image à remplacer par des boîtes |
| `studio_effects.sh` | `what scripts mark, throw, light and cover…` ; les lignes du moteur restent dans la première partie de cet essai |

## Ce qui peut partir

La liste exacte est dans `swarm/tasks/ancienne-fenetre.task`, essayée sur une copie du dépôt : sans ces fichiers, `blood check`, `blood lint`, les essais Python restants et deux essais de `desk` passent. Restent :

- `studio/native/luau.cpp`, tant que la machine Luau en C++ sert de témoin (`tools/outils/luau.blood`, `studio/proof/make.blood`) ;
- `tests/sim/gui/window/Screens.client.luau`, lu par `parity_tests.blood`.

## Règles tenues

- Cette fenêtre n'écrit elle-même que ceci : un texte du jeu, en entier et jamais par-dessus celui d'un autre ; les lignes `name`, `place` et `version` de `studio.game` ; la clé, dans le dossier de la personne et jamais dans le jeu, quand elle le demande ; une carte vide quand un jeu n'en a pas ; le script du personnage ; les fichiers d'un ajout que l'on annule, et `.studio/desk.json` qui les garde. Le reste finit en une commande de `build/bloodstudio-ops` (`studio/ops/README.md`). Pendant le geste, seule l'image bouge. `studio build` refait la place dans `build/` quand la main s'arrête (0,7 s), ou à la fermeture.
- Si quelqu'un d'autre a changé le jeu pendant un geste : autre objet, les deux changements restent ; même objet, le geste est refusé et son travail reste.
- Mêmes gestes, mêmes fichiers et même image, octet pour octet, dans la fenêtre et sans elle.
- Contraste de 4,5 au moins, boutons de 44 points à 8 points l'un de l'autre, textes de 14 points au moins, agrandis jusqu'à 150 %. Rien ne bouge tout seul : il n'y a pas de mouvement à réduire.

## Sans écran

Exemple : [`exemples/village.gestes`](exemples/village.gestes), un petit village sur un jeu neuf de `studio new`. La page Gestes a les siens, sur un jeu neuf aussi : `gestes-souris`, `gestes-clavier`, `gestes-suite`, `gestes-creature`.
Exemple : [`exemples/village.gestes`](exemples/village.gestes), un petit village sur un jeu neuf de `studio new`. Et trois écrans, sur un jeu neuf de `tests/game/RoyaumeMine.fiche` : `ecrans-neuf` (une fenêtre, ses boutons), `ecrans-vivant` (arrivée, actions, manette), `ecrans-devine` (d'après l'image `/tmp/bs-ecran.png`, à fournir).

`--gestes` suit un fichier, une ligne par geste, et rend une ligne de JSON (révision, objet choisi, annulations possibles). `--image` dessine la fenêtre. `--note FICHIER` écrit, dans ce même format, ce qu'une personne fait dans la vraie fenêtre. `--main` fait suivre le fichier par une souris et un clavier d'essai (XTEST) dans la vraie fenêtre ; `--image` relit alors l'écran.

```
down 420 300 [BOUTON] [shift] [ctrl]
move 500 360
up 500 360
key Left [shift] [ctrl]
size 1024 768
pause
lift NOM          la touche remonte ; sans cette ligne, elle remonte aussitôt
wait 1.5          le jeu que l'on joue avance de 1,5 seconde
```

Une partie suivie ainsi ne dépend pas de la vitesse de la machine : mêmes lignes, même état, même image, avec ou sans fenêtre. `--temps FICHIER` avec `--main` joue au contraire à l'heure réelle et écrit ce qu'a coûté chaque image, en millisecondes.

## Pourquoi X11 et pas `pkg/ui`

Essayé avec Blood 0.0.29 sous Linux : l'exemple de `blood guide ui` se construit, puis rend 2 avec « built without the wgpu-native v29 renderer ». `pkg/ui` demande là `wgpu-native` (Rust), un pilote Vulkan, et compile environ 12 000 lignes de C. Il chargerait aussi harfbuzz, freetype, fontconfig, wayland, xcb et glib. `gpu` passe par le même moteur. Avec `wgpu-native`, rien n'a été essayé. `motion` ne sert pas : rien n'est animé. `image` n'est pas pris : `render` écrit déjà les PNG.

Ici, `x11.blood` parle à l'écran par sa socket et `studio/render` dessine avec le processeur. Le programme ne charge que `libc` et `libm`.

## Mesures

RoyaumeMine, 774 blocs, fenêtre de 1280 x 800, 4 cœurs, sans carte graphique : 20 ms par image pendant un geste, 118 ms pour l'image fine quand la main s'arrête, 8 ms pour trouver l'objet touché, 56 ms pour tout relire.

Un changement ne refait que ce qu'il touche : ses fichiers sont relus, ses blocs bougent dans la scène déjà là. Un autre modèle, une matière ou un objet sans pareil dans la scène la refont en entier. Par changement, commande `ops` comprise, sans écran :

| Jeu | Avant | Maintenant |
| --- | --- | --- |
| RoyaumeMine, 700 objets | 146 ms | 23 ms |
| 20 000 blocs, un modèle déplacé | 1 426 ms | 135 ms |

Après chaque geste, les essais comparent la fenêtre à une lecture neuve du jeu : objets, ordre, historique, place et couleur de chaque bloc.

En jeu, sans carte graphique, 4 cœurs, fenêtre de 1280 x 720 d'un écran virtuel, en marchant, sautant et tournant la vue (de l'image demandée à l'image envoyée à l'écran) :

| Jeu | Médiane | 95 % | Pire |
| --- | --- | --- | --- |
| RoyaumeMine | 24 ms | 29 ms | 30 ms |
| RoyaumeMine, deux joueurs côte à côte | 26 ms | 28 ms | 33,4 ms, la toute première |
| SkyJump | 21 ms | 23 ms | 25 ms |
| SkyJump, deux joueurs | 22 ms | 24 ms | 27 ms |
| CoinRush | 21 ms | 21 ms | 22 ms |
| CoinRush, deux joueurs | 21 ms | 23 ms | 25 ms |

La lumière autour se refait quand le joueur s'arrête depuis une demi-seconde : cette image-là prend environ 50 ms. Sous la carte, la caméra ne suit plus la chute.

Au-delà de 30 ms, l'image se dessine avec moins de points, puis redevient fine quand elle le peut ; en pause elle est entière. Le pas des scripts tourne dans un autre programme, en même temps. Pour refaire la mesure : `xvfb-run -s "-screen 0 1400x900x24" build/bloodstudio-desk JEU --taille 1280x720 --main GESTES.txt --temps temps.txt`.

Page Gestes, même machine, fenêtre de 1280 x 800, l'épée du studio : 15 ms par image en tirant une main (18 au pire), commande et dessin compris ; 7 ms pour écrire à la fin. La remarque du contrôleur vient 0,2 s après, le jeu joué 0,4 s. `blood test desk -k "a pull is seen" --release --show-output` refait la mesure.

## Limites

Un jeu de 20 000 blocs et 301 scripts, sur cette machine : ouvert en 1,3 s sans écran et 2,1 s dans une fenêtre ; un cran de molette 31 ms, une lettre cherchée 160 ms, une flèche 50 ms, un bloc déplacé 0,4 s, annulé 0,6 s.

- Gestes : une vidéo se donne en images, le studio ne lit ni MP4 ni WebM. Un corps penché, couché ou caché en partie est mal reconnu. Une créature n'est ni jugée par le contrôleur, ni jouée par les scripts. L'ennemi est une figure, pas un personnage du jeu.

Un écran tiré à la main (Boutique de RoyaumeMine, sa fenêtre ouverte), fenêtre réelle de 1280 x 800 : 23 ms par mouvement, les six appareils jugés et dessinés compris. Le moteur des écrans en prend 16.
- Dessiner les écrans : l'arrivée d'une fenêtre se regarde image par image ; dans une partie d'un jeu écrit ici, elle saute à sa fin. Pas de loupe : sur PC et Télé, un petit élément se règle par ses nombres. Les images d'un `ImageLabel` ne sont pas dessinées. Un jeu reçu de Roblox n'a pas d'écrans à dessiner ici.
- Pendant une partie, ce qu'un autre programme change dans le jeu se voit à l'arrêt.
- En jeu : deux joueurs au plus, un corps simple, des vêtements en formes simples ; les sons sont nommés, pas entendus, et un son mis en marche par `Playing = true` ne l'est pas ; une caméra penchée sur le côté est montrée droite ; un champ de texte s'écrit par la fin, et pas sur un écran du décor. Un `ProximityPrompt` répond à sa touche, mais son étiquette ne se montre pas. Les émojis d'un texte gardent leur place, vides.

- Linux avec X11, ou Wayland par XWayland. Le langage de Wayland n'est pas écrit : sur un Wayland sans XWayland, la fenêtre le dit et s'arrête. Essayé seulement sur un écran virtuel (Xvfb) ; ni vrai bureau, ni Wayland, ni écran tactile. Le doigt compte sur X11, qui en fait une souris ; pas de geste à deux doigts.
- Compte, avatar, réception et envoi : jamais essayés sur le vrai Roblox. L'ouverture du navigateur (`xdg-open`) non plus, ni le plein écran avec un gestionnaire de fenêtres.
- À deux, les particules et les surbrillances qu'un seul joueur possède sont refaites à chaque changement de vue.
- Un bloc ajouté dans la main se voit avec la forme d'un objet déjà posé ; un modèle courbe jamais posé se voit comme une boîte.
- Pas de macOS ni de Windows.
- Pas d'accents composés par deux touches, pas de lecteur d'écran. Coller plus de 1 Mio, ou un texte que l'autre programme envoie en morceaux, ne fait rien.
- Dans une valeur des réglages, le curseur reste au bout de ce que l'on écrit. Dans un script, l'historique de chaque frappe vit tant que le script reste ouvert ; ensuite, `studio undo` rend un enregistrement à la fois.
- La ligne de Blood d'une erreur en marche est retrouvée par les mots de la ligne de Luau. Sans ressemblance suffisante, la ligne de Luau est dite, et rien n'est marqué.
- Une flèche qui vient droit vers l'œil ne se montre pas : tourner la vue la rend.
- Le sol d'une ligne ou d'un semis est vu d'en haut, depuis le départ : sous un toit ou dans une grotte, des places manquent.
- La fenêtre attend pendant qu'un style (1 à 3 secondes), une arme mise dans le jeu (5 secondes) ou un trait de niveau (1,5 seconde) s'écrit. Une ambiance est refusée dans un jeu dont la lumière vient d'un script : elle se change dans `AmbianceSettings`.
- Un modèle posé garde sa taille. Dans un jeu reçu de plus de 40 000 objets, un modèle entier ne se tourne pas.
- Plusieurs objets copiés ne se collent que dans leur jeu. Dans un jeu écrit ici, un objet qui change de carte y est écrit de nouveau : il reçoit une autre identité.
- Un jeu montre ses 40 000 premiers objets ; au-delà, un objet se voit mais ne se choisit pas.
- L'historique lit les 400 derniers événements ; au-delà, `studio undo`.
- Le cadre juge sur ce qui se voit : un objet caché derrière un mur n'est pas pris. Un bloc plat de trois studs ou plus compte pour du sol.
- Dans l'historique, une chose sans nom écrit dans les réglages garde le nom court de son fichier, sans accents.

## Preuves

`blood test desk`, depuis `studio/`, avec les programmes de `build/` à jour et `xvfb-run` installé. Une épreuve sans `xvfb-run` échoue, elle n'est pas passée sous silence.

| Fichier | Rôle |
| --- | --- |
| `x11.blood` | la fenêtre, ses événements, la main d'essai |
| `window.blood` | la boucle : attendre, dessiner, regarder si le jeu a changé |
| `desk.blood` | ce que fait chaque geste |
| `look.blood` | où est chaque bouton, et le dessin |
| `game.blood`, `ask.blood` | le jeu lu par `ops`, `build` et `play` |
| `letters.blood`, `sheet.blood` | lettres et formes |
| `tiles.blood` | la carte au carreau |
| `gesture.blood` | les gestes écrits en lignes |
| `rerun.blood`, `rerun_look.blood` | une partie revue, en avant et en arrière |
| `play.blood`, `link.blood` | la partie jouée, et les programmes derrière elle |
| `walk.blood` | le corps : marcher, sauter, se heurter |
| `faces.blood`, `boards.blood` | les écrans du jeu, et ceux du décor |
| `code.blood`, `code_look.blood` | les scripts : le texte, puis son dessin |
| `bench.blood` | les outils ajoutés, et l'envoi |
| `compte.blood`, `compte_look.blood` | la page Compte Roblox |
| `free.blood` | angles, pas, et le sol sous la souris |
| `sow.blood` | en ligne, en semis |
| `seek.blood` | les commandes par leur nom |
| `land.blood`, `land_look.blood` | le monde peint à la main |
| `first.blood`, `first_look.blood` | l'accueil, un nouveau jeu, « Mon jeu », et leur dessin |
| `first_form.blood` | la fiche en questions, les réglages des kits |
| `first_style.blood` | un style essayé sur une copie |
| `first_hall.blood` | la bibliothèque en images |
| `first_todo.blood` | quoi faire maintenant |
| `ajout.blood`, `ajout_fiche.blood` | un nouveau script ; ce que l'on ajoute à la fiche |
| `ajout_recu.blood` | « Ce jeu » : quoi faire d'abord dans un jeu reçu, avant et après, le fichier rendu |
| `ajout_faute.blood`, `ajout_passe.blood` | une faute en jouant ; l'historique nommé |
| `looks.blood` | lumière, armes, vitrine, niveaux |
| `carry.blood` | ce que l'on tient avant de le poser, et le presse-papiers des objets |
| `pages.blood` | les pages à droite, le catalogue, les fichiers que l'on annule, la grille |
| `files.blood` | ouvrir, créer, copier, recevoir |
| `search.blood` | chercher partout, convertir, plier |
| `duo.blood` | le deuxième joueur |
| `account.blood`, `wardrobe.blood` | qui est là, et ce qu'il porte |
| `workshop.blood` | modèles, images, films, Git et assistants |
| `change.blood` | ne refaire que ce qu'un changement touche |
| `group.blood` | plusieurs objets à la fois |
| `moves.blood`, `moves_hand.blood`, `moves_look.blood` | la page Gestes : ce que dit la commande, la main, le dessin |
| `ties.blood` | cordes, attaches, pivots |
| `voice.blood` | caméra, champs et sons du jeu joué |
| `versus.blood` | deux versions côte à côte |
| `effects.blood`, `effects_look.blood` | effets et sons : la prise rejouée, la ligne de temps, les courbes |
| `kept.blood` | ce qu'Annuler garde après la fermeture |
| `screens.blood`, `screens_look.blood` | dessiner les écrans du jeu, et leur page |
| `tune.blood`, `tune_look.blood` | régler en jouant, et son dessin |
| `tune_read.blood` | les réglages lus dans leurs fichiers, avec leurs remarques |
| `tune_past.blood` | reprendre une partie où elle était |
| `tune_live.blood` | les mêmes ordres depuis un terminal |
| `parity_tests.blood` | ce que demandaient les essais de l'ancienne fenêtre |
