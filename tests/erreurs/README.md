# erreurs : ce que le studio répond quand on se trompe

Vingt-quatre mauvaises entrées vraisemblables pour chaque commande de `build/studio` : faute de frappe, mauvais dossier, fichier coupé, accents, mot vide, nombre trop grand, option d'une autre commande, jeu à moitié fait, disque plein, deux commandes à la fois, arrêt au milieu. Tout se passe dans un dossier neuf, sans clé, et Roblox est à une adresse où personne n'écoute.

```sh
make game-tools
cd tests/erreurs && blood build --release erreurs.main --opt 2 -o /tmp/erreurs
/tmp/erreurs ../../build /tmp/essai                          # les commandes courtes, une minute et demie
/tmp/erreurs ../../build /tmp/essai --longues                # make, vitrine, ways, niveau, armes, compat
/tmp/erreurs ../../build /tmp/essai --commande play --voir   # une commande, chaque réponse mauvaise
/tmp/erreurs ../../build /tmp/essai --cas disque-plein       # un cas, pour toutes
/tmp/erreurs ../../build /tmp/essai --restes restes.txt      # 1 si une réponse est redevenue mauvaise
cd tests/erreurs && blood test                               # les commandes courantes, contre restes.txt
```

Le dossier doit être nouveau ; il est effacé à la fin.

## Une bonne réponse

Elle dit ce qui ne va pas, nomme le mot, le fichier ou la ligne, et donne quoi écrire. Code 1 ou 2. Rien d'écrit à moitié. Moins de deux secondes, sauf les commandes qui en prennent plus quand tout va bien (`lent=`).

Du pire au moins grave : `faux-ok` (dit que tout va bien), `bloque`, `plante`, `abime` (refuse, mais a changé des fichiers), `reste` (fichiers commencés), `refus` (refuse ce qui devait marcher), `muet`, `obscur`, `lent`.

`obscur` se lit dans le texte (`juger.blood`) : un mot du système ou du programme (`No such file`, `Main:8900`), la faute pas nommée, ou aucun conseil. C'est un filtre, pas un lecteur : une phrase juste en grammaire et fausse en sens passe.

## Ajouter une commande

Une ligne dans `commandes.txt` : ses mots quand tout va bien, puis ce qu'on sait d'elle. L'en-tête du fichier explique chaque mot. Un test refuse une commande du studio sans ligne. `restes.txt` est écrit par `--ecrire-restes` et ne s'allonge pas à la main : le but est qu'il soit vide.

## Où c'est corrigé

`studio/forge/clair.blood`, autour de toutes les commandes : avant, le dossier du jeu et les mots vides ; après, ce qu'un outil a oublié de dire (le mot en trop, le nom le plus proche, le fichier, quoi faire). Ce qu'un outil dit déjà bien ne change pas.

Un outil qui tombe laisse `JEU/build/studio-incident.txt`, ou `studio-incident.txt` ici : la commande, l'outil, ce qu'il a dit, le nombre de fichiers et les kits du jeu. Sans clé, sans adresse, sans nom de personne ni dossier personnel.

## Mesure du 2 janvier 2027

Bonnes réponses sur essais. Avant : la base `10082eff`, avec ce même corpus. Une commande sans « avant » est arrivée depuis.

| | Avant | Après |
| --- | --- | --- |
| essais (commandes courtes) | 1294 | 1505 |
| bonnes réponses | 646 | 1498 |
| « ok » à tort | 65 | 1 |
| obscures | 577 | 5 |
| plantages | 2 | 0 |
| fichiers changés par un refus | 1 | 0 |

game 15/31 → 31/31; new 2/8 → 16/16; play 18/46 → 46/46; check 6/15 → 15/15; build 8/18 → 18/18; test 6/15 → 15/15; watch 11/15 → 15/15; add 20/36 → 36/36; context 12/29 → 29/29; next 11/15 → 15/15; note 11/15 → 15/15; fix 13/18 → 18/18; pret 13/15 → 15/15; state 13/15 → 15/15; query 14/16 → 16/16; change 13/19 → 17/19; undo 15/18 → 18/18; redo 15/18 → 18/18; point 15/18 → 18/18; renomme 12/15 → 15/15; risque 13/16 → 16/16; inutile 13/15 → 15/15; doublons 13/15 → 15/15; regles 13/15 → 15/15; robot 2/15 → 15/15; fautes 11/16 → 16/16; replay 10/16 → 16/16; balance 8/15 → 15/15; ux 2/15 → 15/15; ui 8/19 → 19/19; lang 5/15 → 15/15; theme 8/19 → 19/19; map 7/18 → 18/18; api 5/16 → 16/16; poids 9/15 → 15/15; film 12/18 → 18/18; vfx 6/16 → 16/16; pixel 6/16 → 16/16; anim 6/16 → 16/16; model 11/16 → 16/16; sons 10/16 → 16/16; tables 6/15 → 15/15; maillage 0/15 → 15/15; code 5/16 → 16/16; ligne 10/11 → 11/11; ecrans 16/32 → 32/32; piece 11/16 → 16/16; plugin 7/16 → 16/16; retouches 6/15 → 15/15; compte 13/31 → 31/31; envoi 5/15 → 15/15; cost 6/15 → 15/15; stats 1/16 → 16/16; assets 5/13 → 13/13; versions 2/15 → 15/15; push 7/15 → 15/15; rollback 2/16 → 15/16; pull 1/6 → 6/6; sync 6/15 → 15/15; share 6/15 → 15/15; convert 7/16 → 16/16; import 3/13 → 13/13; reprise 2/10 → 10/10; desk 4/11 → 11/11; variant 10/23 → 22/23; ways 10/16 → 16/16; world 11/19 → 19/19; tuiles 19/23 → 23/23; objets 5/13 → 13/13; effets 1/11 → 11/11; texture 2/6 → 6/6; perso 2/6 → 6/6; plan 3/12 → 11/12; find 1/4 → 4/4; kit 2/6 → 6/6; media 4/11 → 11/11; rig 1/11 → 11/11; dialogue 10/15 → 15/15; comportement 7/15 → 15/15; script 1/1 → 1/1; swarm 1/5 → 5/5; mcp 4/6 → 6/6; suivi 14/14; demande 17/18; chemins 15/15; terrain 6/6; retour 20/20; enligne 15/15; ensemble 29/30; git 4/4; aide 4/4; arret 16/16; messages 17/17; sauve 14/14; graphe 15/15; contenus 15/15.

Les commandes longues, après seulement : 67 bonnes sur 68. Trois cas de `make` qui vont au bout ne sont pas essayés : sa vidéo prend plus de deux minutes quand les cœurs sont pris.

Encore en anglais : 229 réponses, surtout celles de `studio/ops`.
