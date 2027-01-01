# arret : s'arrêter dans un jeu et comprendre pourquoi

```sh
bash tools/build-tools.sh vm arret desk
studio arret JEU PARTIE --stop Boutique.blood:32 --si 'mine.Cash < price' --puis 'pas; vars; mine.Cash = 500; continuer'
studio arret JEU PARTIE --qui Cash=90            # qui a écrit cette valeur, et ce qui a mené là
studio arret JEU PARTIE --message Acheter        # parti ? arrivé ? sinon pourquoi
studio arret JEU PARTIE --objet PorteMine        # pourquoi cet objet ne change pas
studio arret JEU PARTIE --ligne Boutique:40      # pourquoi cette ligne n'est jamais passée
studio arret JEU PARTIE --erreur                 # à la première erreur, avant que rien ne ferme
studio arret JEU PARTIE --journal Ana            # un script, un joueur, serveur, joueur, erreur, un mot
studio arret JEU PARTIE --messages               # taille et rythme, par message
studio arret JEU PARTIE --cout                   # instructions par fonction et mémoire, seconde par seconde
studio arret JEU --poser 'Boutique:32 si mine.Cash < 0 après 2'   # gardé ; --enlever N|tout, --liste, --poser erreurs
```

La réponse est une ligne de JSON. Les lignes sont celles du Blood (`studio/lignes`). `--stop Boutique.donner` s'arrête au début de la fonction. Les conditions et les valeurs s'écrivent en Blood dans un script `.blood`, en Luau dans un `.luau`. Le jeu n'est jamais modifié ; seuls les arrêts gardés s'écrivent, dans `JEU/.studio/arrets.txt`, sur cet ordinateur.

```
$ studio arret JEU Achat --objet PorteMine
{"ok":true,"say":"rien n'a changé PorteMine. code/server/Porte.blood:25 : la ligne 24 est passée 3 fois, et sa condition était toujours fausse : …",
 "lines":[{…,"values":{"purse[player].Cash":"-35","Prix.Porte":"500","door":"Workspace.PorteMine"}}, …]}
```

## Les ordres

Les mêmes dans `--puis` (séparés par `;`), dans `--suite` (un par ligne, une réponse par ligne) et dans la fenêtre :

`continuer` `pas` `entrer` `sortir` `avance 2.5` · `vars` `dans N` `ouvrir N [DEPUIS]` `pile` `fils` `état` `mémoire` · `arrêt F:L [si COND] [après N]` `enlever N|tout` `arrêts` `erreurs oui|non` · `journal [MOT]` `messages` · `NOM = VALEUR` · une expression · `fin`. En `--suite` aussi : `qui`, `message`, `objet`, `ligne`, `relire` (les arrêts gardés ont changé).

`open` dans une valeur est le numéro à donner à `ouvrir` ; il ne vaut que pendant cet arrêt. `calls` : `n` à 0 est un appel qui a lancé celui-ci depuis un autre fil.

## Comment c'est fait

| Fichier | Rôle |
| --- | --- |
| `../halt.blood` | dans la machine : s'arrêter, lire, écrire, compter les lignes |
| `session` | une partie ouverte, ses pas, ses arrêts ; les mêmes instants que `studio play` |
| `orders` | les mots et leurs réponses |
| `trace`, `why` | remonter : la chaîne des fils, puis une deuxième partie pour les valeurs |
| `speak` | ce qui parle depuis l'intérieur du jeu ; en Luau, parce qu'il vit dans le simulateur |
| `relay` | `arret relais JEU` : entre la fenêtre et la machine, pour un jeu joué à la main |

La machine ne s'arrête que si elle est lancée avec `--halts` : le compilateur pose alors un appel devant chaque instruction d'un script. Sans `--halts`, le programme est le même, instruction pour instruction, et la boucle de la machine n'a pas changé.

Remonter rejoue la partie : même partie, mêmes nombres. `--qui` voit les objets, les attributs, et les variables ou champs de ce nom écrits par un script.

## Mesures

1er janvier 2027, 4 cœurs, CampDesMines (848 objets, 34 scripts du serveur).

| | |
| --- | --- |
| Une partie sans arrêt, avant et après, quatre parties, le meilleur de neuf essais, temps de processeur | de −0,7 à +1,7 % en tout selon l'essai : le bruit ; sorties identiques, octet pour octet |
| `--stop`, réponse entière, jeu compris | 0,4 s |
| `--qui`, `--objet`, `--journal` | 0,7 à 0,8 s |
| Un pas, dans la fenêtre | 0,5 ms |
| Poser un arrêt (F9) ; dessiner la page | 3,4 ms ; 9 ms |

## Limites

- Les promesses de `play/promesses.txt` ne sont pas vérifiées ici : `studio play` le fait.
- `--objet` et `--message` trouvent les lignes par le nom, et par les variables qui le reçoivent dans le même script. `"sure":false` : par le début du nom (`Porte_`). Un objet passé à une autre fonction n'est pas suivi.
- La taille d'un message est une estimation ; Roblox serre les siens autrement.
- Une valeur fixe (`kind` : `fixe`) est déjà écrite partout par le compilateur : elle ne se change pas.
- `a, b = f()` n'est pas suivi par `--qui` dans un script ; l'objet qu'il change l'est.
- Arrêter un fil n'arrête pas les autres ordinateurs d'un vrai serveur : ici tout attend, l'horloge du jeu aussi.
