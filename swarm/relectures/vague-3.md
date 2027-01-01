# Relecture de la troisième vague, 1er janvier 2027

Un seul relecteur, sur le commit `06bb471d`, avec les vrais programmes, sur de petits jeux d'essai faits par les fiches de `tests/game`. Chaque faute ci-dessous a été reproduite, sauf ce qui est dit « lu ». **La contre-relecture par quelqu'un qui n'a pas vu la preuve n'a pas été faite** : un agent du swarm n'ouvre pas d'autre session. Aucune correction n'a été essayée. Rien n'est allé vers Roblox ; les clés d'essai sont inventées.

Les deux premières perdent le travail de la personne. Elles sont corrigées par `10082eff` ; ce qui en reste est dans la troisième tranche.

| Gravité | Dossier | Faute |
| --- | --- | --- |
| grave | `studio/journal` | après une commande arrêtée, `studio check` efface ce qui a été écrit à la main depuis |
| grave | `studio/desk` | une réponse refusée dans la fenêtre efface ce qui a été fait pendant la question |
| important | `studio/journal` | un script créé pendant une commande est effacé par son `undo`, sans conflit |
| important | `studio/sauve` | `StoreName` changé : tous les joueurs à zéro, et `verifie` dit que personne ne perd rien |
| important | `studio/poids` | le jeu le plus lourd est dit « rien de trop lourd » |
| important | `studio/forge` | `studio sauve`, `graphe`, `demande` et `aide` répondent « unknown command » |
| important | `studio/prefab` | `piece nomme` casse un script sans le dire |
| important | `studio/regles` | un `$mot` dans un message devient du code |
| important | `studio/regles` | `quitte le jeu : donner 5 Or` ne donne jamais rien |
| important | `studio/ops` | après `renomme`, le jeu n'obéit plus à sa fiche |
| important | `studio/balance` | `--write` refuse toute fiche qui a des sacs |
| important | `studio/robot` | deux fausses alertes « grave » sur des jeux justes |
| grave | `studio/ops`, `studio/desk` | après la correction : Ctrl Z efface encore ce qui suit un arrêt, sans un mot |
| important | `studio/desk` | après la correction : fiche remise, jeu changé, « rien n'a changé » |
| important | `studio/ops` | `sortir` change ce que fait le script |
| mineur | `studio/forge` | une fabrication coupée ne se refait pas tout à fait pareille |
| mineur | `studio/api` | fausse alerte sur un objet qui vient d'une pièce |
| mineur | `studio/envoi` | un morceau de la clé peut s'afficher |
| mineur | `studio/desk` | la clé collée dans la mauvaise case se voit en clair (lu) |

## Pour `studio/journal`

### Après une commande arrêtée au milieu, la commande suivante efface ce que la personne a écrit entre-temps

`studio/journal/turn.blood`, `heal_open` ; appelée par `heal` avant toute commande, même celles qui ne font que lire. **Grave.**

**Ce qui arrive.** `heal_open` compare tous les fichiers du jeu au dernier état connu et rend tout ce qui diffère. Il ne sait pas ce que la commande arrêtée avait écrit : il rend aussi ce qui a été fait à la main après l'arrêt, une heure ou trois jours plus tard.

**Vérifié.** Jeu `K` fait de `CandyFactory.fiche`, un prix changé dans `K/studio.fiche`.
1. `timeout -s INT 0.1 studio game K` (Ctrl-C) : il reste `K/.studio/open.json`. Même chose avec `KILL`.
2. Créer `K/code/server/MonScript.blood` ; avec `KILL`, ajouter aussi une ligne à un script qui existait.
3. `studio check K` : sur la sortie d'erreur, « « game » was stopped after 7 files: the game is again as it was before it, and redo gives what it had written » ; sur la sortie, `"ok":true`. `MonScript.blood` n'existe plus, la ligne ajoutée non plus.

`studio redo` les rend, mais seulement tout de suite. Après un `studio game K`, `redo` répond `NOTHING_TO_REDO` : le contenu n'est plus que dans `.studio/blobs`, sous un nom que personne ne connaît.

**Attendu.** Rendre seulement ce que la commande avait écrit. Ce qui a changé après elle reste, et c'est dit.

**Piste.** Au minimum, avant de rendre, refuser quand un fichier a une date bien plus récente que les autres, et laisser choisir. Mieux : la commande note dans `open.json` chaque chemin qu'elle écrit, avec son contenu ; un fichier qui n'y est pas, ou qui n'a plus ce contenu, n'est pas touché. Attention : les outils lancés par la commande écrivent sans passer par le journal.

### Ce que la personne écrit pendant une commande est noté au nom de cette commande, et part avec son `undo`

`studio/journal/turn.blood`, `end`. **Important.**

**Ce qui arrive.** `end` met dans l'événement tout ce qui a changé depuis `begin`. La règle « ce qu'une main a écrit n'est mêlé à rien » ne vaut donc pas pendant qu'une commande tourne : une seconde pour `game`, bien plus pour d'autres.

**Vérifié.** `studio game K5` en fond ; 0,4 s après, créer `K5/code/server/MonScript.blood` ; attendre la fin ; `studio undo K5` : `"finding":"UNDONE","what":"2 · sans nom · game · 7 fichiers"`, avec `code/server/MonScript.blood` dans `files`. Le script n'existe plus. Aucun conflit.

**Piste.** La même liste d'écritures réglerait les deux fautes : le reste devient un événement `outside`, que `undo` respecte déjà.

## Pour `studio/desk`

### Une réponse refusée rend tout le jeu comme avant la question, avec le travail fait pendant ce temps

`studio/desk/first_form.blood:172` (`sheet_heard`) et `first_style.blood:90` (lu), par `give_files_back`, `studio/desk/pages.blood:213`. **Grave.**

**Ce qui arrive.** La page « Le jeu en questions » photographie tous les fichiers, lance `studio game`, et la fenêtre reste vivante. Si la commande refuse, tous les fichiers reprennent la photo et ceux qui sont nés depuis sont supprimés. La fenêtre dit : « Refusé, le jeu n'a pas changé. »

**Vérifié.** Une épreuve jetable dans le paquet `desk`, avec les vrais programmes : jeu de `2-combat.fiche`, page `sheet`, la ligne devient `ennemi Slime vie 30 nombre`, `k.serve(mut d, false)` pour que la commande parte. Pendant qu'elle tourne, un fichier `code/server/MonScript.blood` est créé, et un bloc est déplacé par `d.commit` de `10.5 12.3 -204.2` à `3 40 3` (« pose. »). Après `k.serve(mut d, true)` : le bloc est revenu à `10.5 12.3 -204.2`, et le script n'existe plus.

C'est court quand la commande est seule. Mais `studio game` attend son tour jusqu'à 60 s quand une autre commande travaille : ce qu'un agent écrit pendant cette attente partirait aussi (lu, pas rejoué avec deux vraies commandes).

**Piste.** Ne rendre que la fiche, et seulement si elle a encore le texte que la fenêtre y a mis. Le journal a déjà le reste. Dans le cas où la réponse est acceptée, `keep_files` a le même défaut que `journal.end` (lu) : il attribue à la question tout ce qui a changé pendant.

### La clé collée dans la mauvaise case se voit, et passe dans une ligne de commande

`studio/desk/compte.blood`, `set_roblox`. Mineur, **lu**.

Quand une clé est déjà gardée, la première case de la page est « Ton nom Roblox ». Une clé collée là s'affiche en clair, et Entrée lance `studio compte jeux LA_CLÉ`, visible dans la liste des programmes. Elle ne part pas vers Roblox : `valid_name` la refuse. Refuser dans `set_roblox` ce qui n'est pas un nom, sans le garder.

## Pour `studio/sauve`

### Changer `StoreName` remet tous les joueurs à zéro, et `verifie` dit que tout va bien

`studio/sauve/witness.blood:15`. **Important.**

**Ce qui arrive.** Le témoin écrit l'ancienne sauvegarde dans le magasin de données que nomme le code d'aujourd'hui. Il la met donc sous le nouveau nom, où aucun vrai joueur n'a rien. Le nom du magasin n'est pas dans l'exemple gardé.

**Vérifié.** `bloodstudio-sauve V` garde `v1.json`. Dans `SauvegardeSettings`, `StoreName: "Players1"` devient `"Players2"`. `bloodstudio-sauve verifie V` : « Aucun joueur d'avant ne perd quelque chose dans ces 1 exemples. », sortie 0. `retour` ne dit rien non plus. `kits/sauvegarde/kit.txt` prévient pourtant : « le changer remet tous les joueurs à zéro ».

**Piste.** Écrire le nom du magasin dans l'exemple. S'il n'est plus le même : « PERDU : tout », sortie 2, dans `verifie` et dans `retour`.

## Pour `studio/forge`

### Quatre commandes décrites n'existent pas

`studio/forge/main.blood:627`, `TOOLS`. **Important.**

**Vérifié.** `build/studio sauve`, `graphe`, `demande` et `aide` répondent `unknown command, see studio --help`. `bloodstudio-sauve`, `bloodstudio-graphe` et `bloodstudio-demande` sont construits et ne se trouvent pas par `studio` ; `bloodstudio-sauve` et `bloodstudio-graphe` marchent appelés directement, `demande` n'a pas été essayé. Pour `aide`, aucun programme n'est construit, alors que `docs/COMMANDES.md`, `DEMARRAGE.md`, `DIX-MINUTES.md` et `AGENTS.md` envoient la personne vers elle. L'entête de `SauvegardeEtapes` demande aussi `studio sauve JEU` avant de publier.

**Piste.** Une ligne par outil dans `TOOLS` ; une épreuve qui lance chaque `build/studio MOT` des README et refuse « unknown command ».

## Pour `studio/poids`

### Un jeu trop lourd pour être compté est dit « rien de trop lourd »

`studio/poids/report.blood`, `text_of`. **Important.**

**Vérifié.** `RoyaumeMine` avec un script serveur qui crée 20 blocs libres à chaque image : après 85 s, « L2 : rien de trop lourd pour un téléphone dans 6 parties, 6 non comptées (Animaux : Luau runtime: not enough memory). », sortie 0. Aucune partie n'a été comptée.

Même phrase, sans réserve, pour un script `while true { n += 1 }` : `studio play` dit dans chaque partie « this loop never waits: it is stopped, as Roblox does », `poids` dit « rien de trop lourd pour un téléphone dans 6 parties ».

**Piste.** Une partie non comptée n'est jamais « rien de trop lourd » : la mettre en tête, avec sa raison, et sortir 2. Une boucle arrêtée est une cause, avec sa ligne.

## Pour `studio/prefab`

### `piece nomme` casse un script qui cite l'objet, et ne dit rien

`studio/prefab/work.blood`. **Important.**

**Vérifié.** Une pièce `Maison` avec un groupe `Toit` ; un script fait `workspace.WaitForChild("Village").WaitForChild("M1")`, puis `maison.WaitForChild("Toit")`, et la partie passe. `studio piece nomme P6 Maison Toit Chapeau --write` : `"finding":"CHANGED","lost":[],"notes":[]`. La partie échoue ensuite : « Infinite yield possible on Workspace.Village.M1:WaitForChild("Toit") ». `studio check` ne montre pas `Toit`. Le README promet « un autre nom, sans rien perdre ».

**Piste.** Chercher l'ancien nom entre guillemets dans `code/` et `play/`, et donner fichier et ligne dans `notes`, comme `uncertain` de `studio renomme`.

## Pour `studio/regles`

### Un `$` dans un message est lu comme du code

`studio/regles/write.blood:9`, `said`. **Important.**

**Vérifié.** `quand un joueur arrive : message "Tu as gagné $prix !"` est accepté, sortie 0, et écrit `"Tu as gagné $prix !"` tel quel dans `Regles_Jeu.blood`. `studio check` refuse alors le jeu en montrant le script généré, pas la règle : « « prix » n'est déclaré nulle part ». En jeu, le message est « Tu as gagné function: 0x00005592ff5f59a0 ! », différent à chaque fois. `studio dialogue` écrit bien `$$`.

**Piste.** doubler chaque `$` du texte avant de le mettre entre guillemets, dans `said`, et le même soin pour les autres textes écrits dans le script.

### `quand un joueur quitte le jeu : donner 5 Or` ne donne rien

`studio/regles/judge.blood:219`. **Important.**

**Ce qui arrive.** Le kit `sauvegarde` a déjà commencé à rendre le joueur quand la règle part : le don n'est pas gardé. Le jugement « vide » connaît `message`, `vitesse`, `tuer`… pour un joueur parti, pas l'argent. L'outil dit seulement « pas de partie ».

**Vérifié.** Partie : `join Mia`, 50 Or, `leave Mia`, `wait 5`, `join Mia` : 50 Or et non 55.

**Piste.** Ajouter `donner`, `payer` et `enlever` une monnaie au cas `.Quit`.

## Pour `studio/api`

### « rien dans le jeu ne s'appelle M1 », alors qu'une carte en pièces le pose

`studio/api/traps.blood`, `waits_for_nobody`. Mineur.

**Vérifié.** Dans le même jeu, `maps/Village.pieces` a `piece Maison M1 -30 0 10`, et la partie trouve `M1` puis `Pente`. `studio check` dit pour les deux : « ce script attend pour toujours. Écrire : créer « M1 » ». Les noms posés par `maps/*.pieces` et `pieces/*.piece` ne sont pas donnés au lecteur.

## Pour `studio/envoi`

### Une réponse qui cite le début de la clé l'affiche

`studio/envoi/reseau.blood`, `clean`. Mineur : il faut que Roblox la cite.

**Vérifié.** Un faux serveur répond 403 avec `API key ` suivi des 30 premiers signes de la clé. `studio envoi G --write …` les affiche. `compte`, `versions` et `stats` affichent `***` devant la même réponse : `clean` ne remplace que la clé entière, alors que `compte.masked` cache tout morceau de huit signes.

**Piste.** `compte.masked(s.key, text)`.

## Deuxième tranche : `studio/ops`, `studio/balance`, `studio/robot`, kit `sauvegarde`

Même commit, mêmes réserves. Chaque faute est reproduite.

### Après `renomme`, le jeu n'obéit plus à sa fiche

`studio/ops/rename.blood` et la réunion de `studio/forge/game.blood`. **Important.**

**Ce qui arrive.** `renomme` change le jeu et la fiche, mais pas `studio.made`, qui dit ce que le studio avait écrit. Au `studio game` suivant, chaque nouveau nom passe pour un changement fait à la main. La réponse reste `"ok":true` ; seul le champ `kept` nomme les fichiers laissés de côté.

**Vérifié**, sur `RoyaumeMine.fiche`.
- **Un article, un animal ou une monnaie.** `renomme M3 "Bottes rapides" "Bottes vives" --write`, puis prix 80 → 81 dans la fiche, puis `studio game M3` : `"written":0,"kept":["code/shared/BoutiqueSettings.blood",…]`. Le jeu garde 80. Refaire n'aide pas, et changer ensuite un autre prix (`Ressorts` 300 → 301) ne passe plus non plus. Même résultat avec l'animal `Golem` et la monnaie `Or`. Sans `renomme`, 81 arrive. Avec un `studio game` lancé entre le nouveau nom et le changement de la fiche, les deux prix arrivent.
- **Une zone.** `renomme M "Grotte bleue" Caverne --write`, `studio game M` deux fois, puis `nombre 8` → `nombre 3` pour Fer : il en reste 8, contre 3 sans `renomme`. Ici le `game` intermédiaire ne suffit pas. `studio retouches` montre 65 retouches que personne n'a faites (`change Bloc_GrotteBleue_13 1 nom Bloc_Caverne_13…`). `rend tout` répond `"ok":true` et n'y change rien : `maps/Caverne.place` reste gardée entière.

**Piste.** Faire suivre `studio.made` et `studio.retouches` par `renomme`, dans le même événement. Lancer `studio game` à la fin ne suffirait pas pour une zone.

### `balance --write` refuse toute fiche qui a des sacs

`studio/balance/price.blood:241`, `rewrite`. **Important.**

**Vérifié.** `CampDesMines.fiche`, un exemple du dépôt : `studio balance … --write` répond « ces prix ne se relisent pas dans …/studio.fiche : rien n'est écrit », sortie 2. Sans ses lignes `sac`, plus d'erreur. Enlever les ennemis, la nuit, les marchands, les œufs ou la « Hache double » n'y change rien.

**Cause probable** (lue). `rewrite` cherche la énième ligne qui commence par le mot. Le premier sac, `sac 20`, n'a pas de prix : il est compté parmi les lignes, sans doute pas parmi les choses à vendre.

### Le robot accuse à tort deux jeux justes, au niveau « grave »

`studio/robot/pair.blood:284` et `studio/robot/promise.blood:93`. **Important** : un agent irait réparer ce qui marche.

- **`frappe-loin`, sur `ArenaQuest.fiche`.** « Ami perd de la vie quand Joueur frappe à 500 studs ». Dans ce jeu, seul `Ennemis.blood` enlève de la vie. Une partie le montre : Ana, seule dans la Clairière, perd toute sa vie ; à côté de Bob, qui appuie sur E, F, Q et R loin des ennemis, elle reste à 100. Le robot compte donc les coups des ennemis. **Piste** : mesurer la même attente sans frapper, et ne garder que la différence.
- **`barriere-fermee`, sur `SautDesFruits.fiche` après `balance --write`.** Trois « grave » : « `Bloc_Verger_29` reste fermé : il bloque encore le chemin ». La porte `Wall_Verger` s'ouvre bien après l'achat (`CanCollide` passe de `true` à `false`, partie jouée). `Bloc_Verger_29` est une haie de bord, longue de 62 studs. Sur le jeu neuf, les mêmes alertes sont « à regarder ».

### Ce qui a tenu

- **Kit `sauvegarde`.** 40 parties au hasard avec le faux magasin de données, en panne, lent, ou qui écrit sans répondre, et une joueuse qui part et revient : 121 arrivées, aucune visite perdue, aucun verrou resté. Un seul serveur ; deux serveurs à la fois n'ont pas été essayés.
- **`renomme` puis `undo`.** Six noms (monnaie, objet, deux zones, animal, article) : le jeu se construit, ses parties passent, et `undo` rend les mêmes octets.
- **Les fiches d'exemple.** 14 sur 15 : faites, équilibrées, refaites, toutes leurs parties passent, et un deuxième `balance --write` n'écrit plus rien. `NeonTeams` n'a pas fini dans le temps donné : non jugée.

## Troisième tranche : les corrections `10082eff`, puis la suite de la liste

Sur le commit `10082eff`. Les deux entrées graves d'origine sont réparées : `check` garde le travail et le dit ; dans la fenêtre, le bloc et le script restent après une réponse refusée.

### Le travail fait après un arrêt part encore au premier Ctrl Z

`studio/ops/main.blood`, le cas `STOPPED`, et `studio/desk`. **Grave.**

**Ce qui arrive.** La liste des fichiers n'est montrée que si `undo` est la commande qui découvre l'arrêt. Dès qu'une autre est passée, l'événement est un événement comme un autre, et `undo` rend tout, le travail à la main compris.

**Vérifié.** `studio game` tué après 0,06 s ; créer `code/server/Deux.blood` ; ouvrir le jeu dans la fenêtre (`Desk.new`) : la note est celle de tous les jours. Une annulation : « Annulé. », et `Deux.blood` n'existe plus. `studio state` donne l'avertissement dans `repaired`, qu'aucun fichier de `studio/desk` ne lit. En ligne de commande, `check` puis un seul `undo` : pareil. Un `redo` tapé aussitôt le rend.

**Piste.** Le refus tient au genre de l'événement (`stopped`), pas au moment ; la fenêtre montre `repaired` et demande.

### Une partie qui échoue : la fenêtre remet la fiche, et le jeu garde le changement

`studio/desk/first_form.blood`, `sheet_heard`. **Important**, arrivé avec la correction.

**Vérifié.** `studio game` répond 2 aussi après avoir tout écrit, quand une partie échoue. Avec `play/Mienne.play` qui attend un nombre faux, le prix de la zone passe de 300 à 450 dans la page des questions. La fenêtre dit « Refusé, le jeu n'a pas changé. » ; la fiche dit 300 et le jeu `Price: 450`. Une annulation le répare, mais rien ne dit de la faire.

**Piste.** Séparer « rien n'est écrit » de « écrit, mais une partie échoue ».

### `studio sortir` change ce que fait le script, et répond `CHANGED`

`studio/ops/extract.blood`. **Important.**

**Ce qui arrive.** Une variable que la fonction change, ou qu'une autre change pour elle, est recopiée dans le nouveau module. Il y en a alors deux, et chacun compte de son côté.

**Vérifié.** Dans un script : `let compte = 0`, `fn ajoute(n) { compte += n ; return compte }`, `fn lit() { return compte }`, `ajoute(2)`, `ajoute(3)`, puis `print("un ${lit()}")`. La partie lit `un 5`. Après `studio sortir O code/server/Essai.blood:ajoute Sorti --write` : `CHANGED`, `check` est vert, et le jeu écrit `un 0`. Pareil en sortant `lit`. Le README de `ops` promet « le même programme à sa nouvelle place ».

**Piste.** Refuser (`NOT_SAFE`), comme l'outil le fait déjà pour `plus_tard uses suite`, dès qu'une variable recopiée reçoit une valeur ailleurs qu'à sa naissance.

### Une fabrication coupée entre deux cartes ne se refait pas tout à fait pareille

`studio/forge/game.blood`. Mineur.

**Vérifié.** `studio game` coupé à chaque écriture avec `strace`, puis refait. À 2 points de coupe sur 50, `maps/Volcan.place` garde ses anciennes places alors que sa zone a avancé de 23 studs. Le jeu se construit, ses parties passent, et refaire encore n'y change rien.

### Ce qui a tenu

- **L'arrêt.** Réparation coupée à 18 endroits ; `undo` coupé à 10 endroits ; un fichier supprimé à la main, rendu par `undo` ; trois `undo` puis `redo`, retour exact ; `check`, `game` et deux `undo` lancés ensemble, cinq fois : le jeu se construit toujours.
- **`ops`.** `deplace` vers `shared`, et refusé vers `client` quand le serveur en a besoin ; `sortir` sur des fonctions sans variable partagée ; `fusionne` ; `ecris` à deux, avec l'annulation d'un seul, et refusé quand une main a écrit ; chaque `undo` essayé rend les mêmes octets.
- **`studio make`** dit `"ok":false` et sort 2 quand une partie échoue. La vitrine et une bande-annonce rapide se font ; **leurs images n'ont pas été regardées**.
- **Armes.** Deux noms pour un même fichier sont refusés, et un `$` dans un nom est bien écrit : les deux fautes de `vague-2.md` sont réparées.

## Ce qui a tenu

- **La clé.** Chemin lu en entier : `studio/compte`, `studio/cloud`, `link.blood`, `compte.blood`. Elle passe par un tuyau ou par l'environnement du seul programme demandé, jamais dans ses mots ; elle ne suit ni redirection ni adresse de téléchargement ; les frappes dans sa case ne sont pas notées ; `plan usine` et le serveur MCP ne la donnent pas.
- **Annuler, une commande après l'autre.** 36 suites de 14 gestes au hasard (déplacer, tourner, supprimer, écrire à la main, refaire la fiche, changer de style, annuler, refaire) : aucune ligne écrite à la main perdue, chaque `undo` vérifiable rend les mêmes octets. Beaucoup de ces `undo` n'avaient rien à annuler.
- **Retouches.** 32 cartes changées au hasard (un objet sur quatre enlevé, déplacé, tourné, remplacé ou ajouté), fiche changée puis remise : toutes reviennent, sans attente. Seule l'écriture `-112.0` devient `-112`. Seuls les fichiers `.place` ont été changés au hasard. Un aller-retour de style rend aussi les ajouts et la remarque.
- **Pièces.** `rend`, `remonte`, `defait`, `fait` et `nomme` : le reste de la carte ne bouge pas. Un nom repris par une autre pièce est dit « perdu ».
- **Dialogues.** `$`, `%`, guillemets et barres passent ; un dialogue effacé part du jeu.

## Ce qui n'a pas été relu

- `studio/sim`, `studio/perso`, `tools/outils`, les lignes neuves de la fiche, et les kits `pets`, `ennemis` et `boss` : pas relus. Le film, la vitrine, `studio make`, `studio/armes`, `studio/balance`, le genre `tir` et le robot : lancés sur des exemples, pas lus.
- Parmi les fautes de `vague-2.md`, seules les deux des armes ont été rejouées.
- Le kit `sauvegarde` à deux serveurs. Un nombre NaN dans une sauvegarde reste une question ouverte : rien ici ne dit ce que Roblox en fait.
- `kits/comportement` et `studio/graphe` : lus en partie, lancés une fois ; rien trouvé, ce qui ne prouve rien.
- Dans `studio/desk` : seulement le compte, la fiche, le style et l'annulation. La correction pour une arme et un trait de niveau a été lue, pas essayée.
- La page du compte n'a pas été ouverte dans une vraie fenêtre.
- Les suites du dépôt n'ont pas été lancées : rien d'autre que ce fichier n'a changé.
