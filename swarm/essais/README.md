# Essais de la petite IA

`MineRush` : le jeu livré par un petit modèle le 1er janvier 2027, gardé tel quel comme point de départ.

- Demande : un simulateur de minage, avec boutique, pets et seconde zone.
- Coût : environ 95 000 tokens, 15 appels d'outils, 1 min 45, 70 lignes de code du jeu.
- Résultat : 7 parties sur 7 passent. Carte vide, sons muets, modèle 3D jamais posé, 1 défaut UX grave et 28 moyens. Les menus des kits ont été refaits depuis.

`essai-petite-ia`, même jour, après la vague des fiches : la même demande, sans garder le jeu.

- Coût : 9 430 tokens écrits et 159 052 lus, 8 appels d'outils, 6 min 10. Une fiche de 20 lignes, aucune ligne de code.
- Résultat : 6 parties sur 6, aucun défaut du robot, note 92 sur 100. Les 8 points perdus : les sons n'ont pas de numéro Roblox, il faut la clé.
- Gêne relevée : `studio game` refuse un dossier où l'agent vient d'écrire seulement la fiche.

Refaire la même demande à chaque grande version et ajouter une ligne ici.

## Cinq demandes figées, et deux que personne n'avait prévues

1er janvier, commit `5c78512`, protocole de `studio/plan/essai/README.md` : sept sessions neuves du plus petit modèle, une par copie gelée du dépôt, et un témoin qui répond « ok ». Une seule tentative chacune, aucune aide.

| Demande | Note | Parties | Tokens du jeu | dont écrits | Appels | Durée | Fiche changée |
| --- | --- | --- | --- | --- | --- | --- | --- |
| simulateur | 90 | 6 sur 6 | 7 947 | 1 534 | 4 | 33 s | 0 ligne |
| combat | 91 | 8 sur 8 | 7 984 | 1 559 | 3 | 48 s | 0 ligne |
| tycoon | 90 | 6 sur 6 | 7 997 | 1 419 | 3 | 26 s | 0 ligne |
| obby | 91 | 5 sur 5 | 9 163 | 1 988 | 6 | 37 s | 0 ligne |
| course | 90 | 5 sur 5 | 7 941 | 1 529 | 4 | 39 s | 0 ligne |
| inconnue : des abeilles sur des îles volantes, des ours la nuit | 91 | 6 sur 6 | 9 493 | 2 547 | 5 | 27 s | 13 lignes |
| transfert : une bataille navale | 91 | 7 sur 7 | 9 649 | 2 112 | 6 | 36 s | 0 ligne |

- Tokens du jeu : ce que la conversation contient à la fin, moins le début commun du témoin (65 626, consignes de l'outil et `CLAUDE.md`). Début compris : de 73 000 à 75 000. Zéro ligne de code écrite.
- Objectif de la mission (moins de 20 000 tokens, 80 sur 100, aucun code) : tenu sur les cinq. **Mais le modèle n'y est pour rien** : il a recopié la fiche de `studio plan`, qui donne déjà 90 sans lui. L'essai prouve l'usine, pas le petit modèle.
- Les abeilles sont devenues une mine où les noms seuls ont changé : mêmes rochers, mêmes galeries, pas de nuit ni d'ours, et 91 sur 100. La bataille navale n'a pas de bateau ; le plan, lui, le dit (`navigation`, `tourelles` manquent). Une note de 90 ne dit donc pas que le jeu est celui qu'on a demandé : tâche `idee-comprise`.
- Le point perdu en commun vient des kits, pas des jeux : un libellé trop petit sur une télé. Tâche `menu-lisible`.
- `plan verifie --temoin` compte maintenant la taille de la conversation à la fin, moins le début du témoin : le cache ne change plus le résultat.

## Le chemin court, compté par un programme

1er janvier, `build/studio plan banc` : les cinq mêmes demandes, `CLAUDE.md` compris, un agent qui lit d'abord `studio aide`. De 25 900 à 28 400 tokens avant, de 6 700 à 7 000 après `studio plan jeu` et l'aide courte ; notes de 83 à 89. Estimé à 1 token pour 2 octets, sans la pensée du modèle : ce n'est pas un essai de petit modèle en session neuve, qui reste à faire sur ce chemin.
