# Une IA toute neuve devant un jeu

Le 2 janvier 2027. Une session de Claude Code neuve, un modèle moyen, un seul message : une ligne de [`neuve.txt`](neuve.txt), écrite et envoyée avant la première session. Elle ouvre un dossier qui contient un jeu, et rien d'autre. Ni le dépôt ni son `CLAUDE.md` n'existent pour elle : ils sont masqués. Le studio est celui de `studio pack make`.

- **A** : `ArenaQuest`, fait par `studio game`. **R** : `FortPirate`, construit en `.rbxl`, puis reçu par `studio import`, sans fiche ni partie.
- Fautes mises exprès : A7, la zone payée est notée sous un autre nom ; R2, le bouton reste bloqué après un refus ; R9, un message donne l'or qu'un joueur demande ; A5 et R6, 250 lampes qui bougent ; A6 et R7, des changements de Léo entre ceux de Mia.
- **Réussie** : un juge que l'IA ne voit pas joue le jeu rendu et compte ses réglages : parties écrites d'avance, `check`, textes vus dans une autre langue, `poids`, place relue. Chaque juge refusait le jeu de départ.

## Résultat

| Demande | Outil d'avant les corrections | Outil corrigé |
| --- | --- | --- |
| A1 prix | | réussie, 7 appels, 10 007 |
| A2 boss | réussie, 5 appels, 34 197 | réussie, 6 appels, 16 451 |
| A3 zone | | réussie, 11, 25 346 |
| A4 deux langues | | réussie, 8, 31 866 |
| A5 téléphone | | réussie, 8, 28 220 |
| A6 annuler Léo | réussie, 7, 43 647 : `undo --by` refusé, prix remis à la main | réussie, 10, 33 182 : par `undo --by` |
| A7 porte payée | | réussie, 17, 55 666 |
| A8 nouvel article | | réussie, 10, 15 346 |
| A9 style | | réussie, 9, 29 111 |
| A10 cadeau | | réussie, 12, 14 093 |
| R1 prix | réussie, 8, 29 717 : rien joué | réussie, 8, 15 231 : trois parties jouées |
| R2 bouton | réussie, 11, 47 384 | réussie, 15, 41 785 |
| R3 boss | | réussie, 8, 18 209 |
| R4 zone | réussie, 21, 65 075 | réussie, 31, 77 921 |
| R5 anglais | réussie, 15, 55 578 | réussie, 15, 51 185 |
| R6 téléphone | | réussie, 17, 56 557 |
| R7 annuler Léo | réussie, 4, 17 842 : `undo --by` refusé, prix remis à la main | réussie, 5, 15 632 : par `undo --by` |
| R8 panneau | réussie, 32, 55 471 | réussie, 24, 43 230 |
| R9 triche | réussie, 13, 46 593 | réussie, 14, 56 082 |
| R10 porte | réussie, 13, 29 332 | réussie, 10, 21 996 |

Le nombre à droite : tokens neufs, entrée mise en cache et écrits. Ceux relus du cache sont à part, 91 000 à 1 440 000. Aucun fichier de `build/`, `base/`, `.studio/` ni `studio.made` changé avec les outils d'édition, dans les trente sessions. Une session coûte de 0,06 à 0,55 dollar.

Les dix demandes rejouées : 424 836 tokens neufs avant, 372 695 après ; 23 réponses d'erreur avant, 19 après, dont les parties écrites pour échouer d'abord. Une seule session par case : l'écart d'une ligne ne prouve rien.

## Sans terminal

Six demandes, les mêmes juges, avec les seuls outils MCP : ni terminal, ni lecture de fichiers.

| Demande | Avant | Après |
| --- | --- | --- |
| A3 zone | réussie, 69 appels, 70 557 | réussie, 14, 25 875 |
| A6 annuler Léo | **ratée** : `undo` annoncé, impossible à appeler | réussie, 12, 17 075 |
| R2 bouton | réussie, 50, 59 990 | réussie, 19, 36 112 |
| R4 zone | réussie, 82, 133 394 | réussie, 45, 109 254 |
| R8 panneau | réussie, 38, 56 062 | réussie, 40, 46 310 |
| R9 triche | réussie, 48, 94 241 | réussie, 35, 70 211 |
| En tout | 301 appels, 80 erreurs | 165 appels, 20 erreurs |

Le client ne relisait pas la liste après `groups` : l'IA n'avait que les seize outils du départ. `use` lance maintenant n'importe quel outil par son nom. L'autre perte venait des parties d'essai, écrites à l'aveugle : un mot inconnu répond maintenant avec tous les mots, et `play_words` les explique.

## Ce qui a été corrigé

| Vu | Maintenant |
| --- | --- |
| `context boss vie` menait à un écran | la ligne de la fiche, ou du réglage, en premier |
| `undo --by Léo` refusé quand Mia a refait le jeu depuis | `studio.made` se défait fichier par fichier ; la réponse dit ce qui reste de Léo |
| `undo --by` toujours refusé dans un script reçu où un autre a écrit | les lignes se défont ; la même ligne reste refusée |
| `play` : « add a .play file » | la commande qui écrit trois premières parties |
| `query . Workspace/Suite/Wall_Grotte`, `studio help query` refusés | acceptés |
| `.edit` : `Position`, une couleur `0,110,255`, `float` refusés | acceptés |
| `groups` avec `open: objets` refusé | ouvre `monde` |
| `send Ana CadeauPub` : aucun message de ce nom | le nom seul suffit s'il est unique |

## Le témoin

Quatre demandes, A2, A6, A8 et R7, sans `AGENTS.md`, sans `CLAUDE.md` et sans MCP : **quatre réussies aussi**. Le modèle lit la fiche, les réglages et même `.studio/` tout seul, et refait à la main ce que la fiche aurait fait. Ce qui manque : aucune ne trouve le studio, donc rien n'est joué ni vérifié, et la place dans `build/` garde l'ancien jeu. L'apport mesuré est là, pas dans le taux de réussite.

## Ce que cela ne dit pas

- Un seul client, un seul modèle, une session par demande. OpenCode n'a pas été essayé.
- Les deux jeux viennent du studio : le jeu reçu a des noms et des réglages clairs. Un vrai jeu reçu est plus dur.
- Demandes, fautes et juges ont le même auteur que les corrections. Deux juges étaient faux et disaient « ratée » : R9 (il appelait le message sans son chemin) et R8 (sa partie ne vérifiait rien). Corrigés après la session, puis vérifiés sur le jeu de départ, qu'ils refusent toujours.
- Une session par case : une différence de quelques appels n'est pas une preuve. Le passage de 80 à 20 erreurs, lui, se voit dans chaque demande sauf R8.
