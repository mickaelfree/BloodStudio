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
cd tests/erreurs && blood test                               # vingt-deux commandes, contre restes.txt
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
