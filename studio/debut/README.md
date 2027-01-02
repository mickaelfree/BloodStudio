# debut : les cinq premières minutes

Un joueur reste ou part dans les cinq premières minutes. Cet outil les joue comme quelqu'un qui n'a jamais vu le jeu, au clavier et au doigt, et dit ce qui lui manque, quand, et quelle ligne changer.

```sh
bash tools/build-tools.sh debut render_cli     # render_cli pour la planche

build/studio debut games/NOM                   # la ligne de temps, les défauts, la planche
build/studio debut games/NOM --essaie 2        # le changement du défaut 2 sur une copie : avant et après
build/studio debut games/NOM --compare games/AUTRE
build/studio debut games/NOM --seuils 'achat 240 trou 30'
```

| En plus | |
| --- | --- |
| `--sans-image` | sans la planche : deux à trois fois plus vite |
| `--tout` | chaque action du joueur, et tous les défauts |
| `--json` | pour un programme ; une erreur est `{"ok":false,"error":"…"}`, code 2 |

Le jeu n'est jamais changé. Seule la planche est écrite, dans `JEU/build/debut/planche.png`. Le même jeu donne les mêmes octets.

## Ce qui est dit

- **Les premières fois** : action à laquelle le jeu répond, récompense, achat payé.
- **Ce qui est neuf** : un but, un objet, un ennemi, un pouvoir, un lieu, un écran, une récompense d'une autre sorte, un achat.
- **Les trous** : plus de 20 secondes sans rien de neuf, et ce que le joueur faisait.
- **Les silences** : plus de 10 secondes sans phrase, sans compte (`1/5 pièces`), sans flèche et sans bouton d'action proche qui dise quoi faire. Un panneau ouvert n'est pas un silence.
- **Les messages partis trop vite** pour être lus, et les boutons trop petits pour un doigt.
- **Les deux plus longs** trous et silences sont des défauts ; la ligne de temps montre tous les autres.

## Le joueur d'essai

Ses mains sont celles du débutant de `studio/balance` : 0,4 s entre deux clics, 1,2 s pour regarder, 5 s pour lire un écran. Il lit 12 lettres par seconde, suit le but, va vers ce qui est proche, ouvre les menus quand il s'ennuie, achète quand il peut payer, et prend le deuxième meilleur choix une fois sur six.

Il ne triche pas :

| Il sait | Il ne sait pas |
| --- | --- |
| les textes et les boutons que la fenêtre montre, s'ils sont assez grands et que rien ne les couvre | ce qu'un écran fermé contient, ni le nom d'un bouton caché |
| les objets qu'aucun mur ne cache, à moins de 120 studs, ou montrés par une flèche | un objet transparent, ou derrière un mur |
| ce qui est écrit dessus, et un prix déjà lu | si un script écoute un objet : il essaie aussi les tonneaux qui ne font rien |
| son score | les fichiers du jeu, lus seulement après, pour trouver la ligne à changer |

**Le nom d'un objet remplace son apparence** : le simulateur ne sait pas reconnaître un rocher à sa forme. `Rocher3` se lit donc « rocher », seulement quand l'objet est visible. Un objet mal nommé le trompe. Les tests cachent des pièces derrière un mur, puis posent un trésor transparent : il n'y va pas.

## Les seuils

Ce sont des valeurs de départ. De vrais chiffres de joueurs doivent les remplacer. Une ligne de `studio.fiche` les change : `debut achat 240 trou 30`.

| Mot | Valeur | Pourquoi | Source |
| --- | --- | --- | --- |
| (la visite) | 300 s | s'amuser dans les cinq premières minutes, un accueil de cinq minutes au plus | [Roblox, Retention](https://create.roblox.com/docs/production/analytics/retention), [Engagement](https://create.roblox.com/docs/production/analytics/engagement) |
| `objectif` | 10 s | Roblox compare un conseil donné après 5 ou 10 secondes | [Roblox, Onboarding techniques](https://create.roblox.com/docs/production/game-design/onboarding-techniques) |
| `action` | 15 s | ces 10 secondes, et 5 secondes de marche | `FAR`, `studio/judge/player.blood` |
| `recompense` | 30 s | 10 secondes pour regarder, 20 pour agir | `SLOW`, `studio/judge/player.blood` |
| `achat` | 180 s | deux minutes, et la marge d'une fois et demie | `FIRST` et `LOOSE_UP`, `studio/balance/targets.blood` |
| `trou` | 20 s | demandé pour cet outil ; aucune source publique ne donne ce nombre | la tâche |
| `lecture` | 17 lettres/s | limite citée pour les sous-titres d'enfants en anglais ; la vitesse compte vraiment | [étude sur la vitesse des sous-titres](https://www.cambridge.org/core/journals/applied-psycholinguistics/article/why-subtitle-speed-matters-evidence-from-word-skipping-and-rereading/A7DB0CBF5910353143738CF9C1721317) |

Les pages de Roblox ont été lues par une recherche, pas ouvertes : le réseau de la machine les refusait. Le nombre de 17 vient de guides qui citent Netflix, pas du guide lui-même.

## La ligne à changer

- Un prix trop haut : la ligne de `studio.fiche`, ou du réglage, avec le prix que ce joueur pouvait payer à ce moment. Jamais moins du tiers. Un prix change tout le mois : `studio balance JEU` ensuite.
- Un silence : le kit `tutoriel` s'il manque, sinon une étape de plus dans `TutorielSettings`.
- Un message : le nombre qui semble être sa durée.
- Le reste (un objet trop loin, un bouton trop petit) donne le fichier et la ligne, à changer à la main.

**Un conseil est une idée à essayer, pas une preuve.** `--essaie` fait chaque changement possible sur sa copie (un prix, des buts qui durent jusqu'à l'achat, les deux), rejoue les cinq minutes, garde celui qui marche, et dit si aucun ne suffit.

Mesuré le 2 janvier 2027 sur vingt et un jeux (les six de `games/`, les quinze fiches de `tests/game`), 51 défauts essayés, juste avant les deux dernières corrections du joueur (la lave, les étiquettes) :

| Défaut | Essayés | Partis sur la copie |
| --- | --- | --- |
| silence | 1 | 1 |
| message trop court | 1 | 1 |
| achat trop tard ou jamais | 4 | 2 |
| trou | 45 | 13 |

Un trou se remplit surtout avec du contenu : un prix ou un but de plus n'en répare pas un sur trois. L'outil dit où il est, et à quelle seconde mettre quelque chose de neuf.

## Fausses alertes

Six planches ont été relues à l'œil (RoyaumeMine, CandyFactory, CoinRush, ForgeDesAbysses, SkyJump, DernierPhare). Elles ont montré que le joueur se trompait plus souvent que les jeux, et chaque cas est corrigé : « Achète » pas reconnu comme un but, la flèche de l'écran ignorée, `1/5 COINS` pris pour un silence, une récompense payée à la fin du geste, la lave qui bloquait tout un parcours, l'étiquette d'un personnage pas lue, un but atteint pris pour un message trop court. Il en reste sûrement : avant de changer un jeu, regarder la planche.

Temps, quatre cœurs : 0,5 à 14 s sans image, 2 à 35 s avec la planche.

## Limites

- **Il ne conduit pas.** Un jeu de véhicules dit « pas mesuré » et ne compte ni ses gains ni ses trous. Une course à pied, il la finit.
- Il vise mal : un jeu de tir est joué de près, à l'outil. Il ne fait pas défiler une liste.
- Il ne rate pas ses sauts : un parcours lui paraît plus facile qu'à un enfant.
- Une phrase dans une autre langue que le français et l'anglais n'est pas comprise ; dans une autre écriture, les silences ne sont pas jugés.
- La planche montre la visite sur ordinateur.

## Comment

| Fichier | Rôle |
| --- | --- |
| `eyes.blood`, `words.blood` | ce qui se voit, ce que dit un texte |
| `player.blood` | le joueur ; il marche avec la carte du robot (`studio/robot`) |
| `bar.blood` | les seuils et leurs sources |
| `line.blood` | trous, silences, défauts |
| `mend.blood` | la ligne à changer, l'essai sur une copie |
| `board.blood` | les mêmes ordres rejoués avec la sonde de `studio/replay`, et douze images |
| `report.blood`, `main.blood` | la réponse, la commande |

Preuves : `cd studio && blood test debut`.
