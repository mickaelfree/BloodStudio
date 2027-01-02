# cause : d'une partie qui échoue à la ligne en cause, puis à la correction

```sh
bash tools/build-tools.sh vm robot cause
studio cause JEU                       # la première partie de play/ qui échoue
studio cause JEU PARTIE                # celle-là, ou un fichier .play
studio cause JEU --robot               # un faux joueur cherche ; chaque défaut reçoit un nom
studio cause JEU 02-argent-triche      # pourquoi ce défaut
studio cause JEU PARTIE --write        # écrit la correction montrée ; studio undo JEU la retire
```

Moins de quarante lignes, `--json` pour un programme. Même jeu, même réponse, pour du Blood comme pour le Luau d'un jeu reçu. Code 0 : la réponse est là ; 2 : refus, ou `--write` sans correction sûre, et rien n'est écrit. Dans la fenêtre : « Quoi faire maintenant ? », puis « Pourquoi ? » et « Corriger ». Pour une IA : l'outil `cause`, groupe `juger`.

## Comment la ligne est trouvée

1. La partie est jouée jusqu'au premier raté : contrôle, erreur, promesse cassée, action impossible.
2. Elle est rejouée avec son histoire (`studio/vm/arret`) : qui a écrit la valeur en dernier, quand, depuis quelle action, et quelles lignes ont tourné.
3. Un script qui est celui d'un kit à trois lignes près est d'abord remis comme dans le kit, sur une copie. Si tout passe, c'est fini en quelques secondes. `--sans-kits` saute cette étape.
4. Sinon, chaque ligne qui a tourné est changée seule, dans le programme et jamais dans le jeu : un signe retourné (`<`, `==`, `+`, `&&`, `true`…), ou la réponse d'une condition. La partie est rejouée à chaque fois.
5. La ligne qui fait passer **toutes** les parties est en cause. Plusieurs : elles sont toutes données. Aucune : la réponse dit que la cause n'est pas prouvée, et donne quoi lire.

Les noms et la distance ne servent qu'à l'ordre des essais, jamais à accuser.

Un défaut du robot a une partie qui **passe** tant que le défaut est là : l'étape 4 ne s'y applique pas. La réponse dit ce que le robot a vu, qui a écrit la somme, et la correction si une famille convient.

## Les corrections

Une famille est une forme du programme, lue dans son arbre. Elle propose ; l'essai sur une copie décide.

| Famille | Ce qui est vu | Ce qui est écrit |
| --- | --- | --- |
| `ligne-du-kit` | un script de kit, changé de trois lignes au plus | le texte du kit |
| `contradiction` | lire ce qu'on vient de trouver vide ; retirer plus que ce qu'on vient de compter ; ajouter au lieu de retirer | le signe retourné, s'il décide déjà à l'étape 4 |
| `nombre-negatif` | un nombre du joueur retiré de son argent, que rien ne regarde | un refus en tête |
| `prix-du-joueur` | le prix vient de l'écran, et le serveur a la même table | le prix lu dans la table |
| `droit-chez-le-joueur` | seul l'écran vérifie avant d'envoyer, avec ce que le serveur sait aussi | la même condition côté serveur |
| `gain-double` | l'objet paie, attend, puis disparaît | une marque avant de payer |
| `attente-jamais-levee` | `busy = true`, puis une sortie qui oublie de le remettre | la remise, avant cette sortie |
| `vide-apres-attente` | le joueur part pendant une attente, et la suite lit ce qu'il avait | une sortie |
| `connexion-empilee` | chaque vie du personnage branche une fois de plus ce qui dure | débrancher l'ancienne |

Rien n'est proposé si la partie qui échouait échoue encore, si une autre partie qui passait casse, si deux corrections différentes conviennent, ou si un signe retourné ailleurs conviendrait aussi : la correction pourrait alors cacher la faute.

## Limites

- Les essais retournent un signe ou une condition. Un mauvais nombre, un mauvais nom ou une ligne oubliée hors d'un kit ne sont pas prouvés ainsi : la réponse donne la dernière écriture et les lignes proches.
- « La seule ligne » vaut pour les essais faits, dont le nombre est dit. Un jeu avec peu de parties laisse passer plus d'explications.
- Une partie à plusieurs serveurs (`servers`) est refusée, et sautée parmi les autres.
- L'ancien Blood (sans `//! luau`) est expliqué, pas corrigé.
- Un défaut du robot qui n'est pas une somme (un mur qui reste fermé) est expliqué par le dernier paiement, sans la ligne du mur.
- Une longue partie coûte plus : chaque essai la rejoue jusqu'au raté.

## Mesures

2 janvier 2027, 4 cœurs, deux recherches à la fois. Cinq jeux faits par `tests/game` (DuelDesDocks, FortPirate, GarageTurbo, SlimeArena, SweetSpace), 60 fautes de `studio fautes` chacun, graine 7 : les 51 qu'une partie voit.

| | avec les kits | `--sans-kits` |
| --- | --- | --- |
| la bonne ligne en premier | 51 | 38 |
| la bonne ligne parmi cinq | 51 | 45 |
| dite seule, et juste | 51 | 26 |
| dite seule, et fausse | 0 | 0 |
| corrections écrites, identiques au texte d'avant | 51 | 4 |
| corrections fausses | 0 | 0 |
| temps, milieu | 9 s | 46 s |

Ces fautes flattent la recherche : `studio fautes` retourne un signe, et `studio cause` essaie justement de retourner des signes. Avec une instruction entière retirée, dans un script de kit : 24 sur 24 réparées avec les kits, en 6 s ; sans eux, 2 lignes sur 12 à trois lignes près, le bon fichier 7 fois, rien d'affirmé et rien d'écrit.

`mesure_tests.blood` refait la mesure sur SweetSpace et échoue si une ligne est dite seule à tort ou si une correction n'est pas le texte d'avant. `familles_tests.blood` : un petit jeu par famille, en Blood et en Luau reçu, corrigé, rejoué, annulé.
