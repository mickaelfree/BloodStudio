# L'essai des petits modèles

Une session neuve fait un jeu, sans connaître la solution. Cinq demandes figées, une par genre : les fichiers `1-simulateur.txt` à `5-course.txt`. La première est celle des essais d'avant (`swarm/essais/README.md`).

Cet essai coûte des tokens : il se lance avec l'accord du propriétaire, par le chef. Aucune commande du studio ne le fait.

## Le faire

1. Mettre à jour la base, puis `bash tools/build-tools.sh` et `make studio`. Noter le commit.
2. Pour chaque demande, ouvrir une session neuve avec un petit modèle, chacune sur sa propre copie du dépôt, jamais envoyée. Son message : `consigne.txt`, avec `DEMANDE` remplacé par le nom du fichier sans `.txt`. Rien d'autre.
3. Une sixième session, le témoin, répond seulement « ok » : elle donne ce que coûte une session avant tout travail.
4. Garder les journaux (`.jsonl`) hors du dépôt. Compter : `build/studio plan verifie games/NOM --plan build/essai --session JOURNAL.jsonl --temoin TEMOIN.jsonl`.
5. Ajouter une ligne par demande dans `swarm/essais/README.md`, réussie ou non. Ne pas refaire une demande ratée pour garder la meilleure.

Ne rien changer au studio, aux demandes ni à la consigne entre la première et la cinquième.

## Compter

| Mesure | D'où | Objectif |
| --- | --- | --- |
| tokens du jeu | `jeu` : `fin` + `dernierEcrit` - `debutTemoin`, la taille de la conversation à la fin sans le début que toute session a | moins de 20 000 |
| tokens neufs | `neufs` : entrée + mis en cache + écrits. Dépend de ce qui était déjà dans le cache : ne pas le comparer au témoin | aucun, toujours donné |
| tokens relus du cache | à part, toujours donnés à côté | aucun |
| mots de l'idée gardés | `fidele.part` | 50 au moins |
| ce que le modèle a changé | `apport` : lignes, mots rendus | aucun, toujours donné |
| lignes de code écrites | fichiers de code qui ne viennent ni de la fiche ni d'un kit | 0 |
| note | `studio note` | 80 |
| parties, défauts graves | `studio play`, robot | toutes passent, aucun |
| appels d'outils | le journal | aucun |
| durée, tentatives, aide humaine | noté par le chef | aucun |

- `"ok":true` veut dire que tous les objectifs sont tenus. `manque` dit lesquels ne le sont pas.
- Une valeur que le journal ne donne pas est `null` et s'écrit « inconnue ». Elle ne compte pas comme réussie.
- Si la session a ouvert d'autres agents, `verifie` le dit quand le journal le montre : ajouter leurs tokens, ou dire que l'essai ne vaut rien.
- Une conversation résumée en route rétrécit : `jeu` est alors trop petit. Regarder `neufs`.
- Le témoin retire le début de chaque session : consignes de l'outil et `CLAUDE.md`. Sans témoin, tout compte.

Ce que fournit le studio : la première fiche, les kits, la carte, les écrans, les parties et le Luau. Ce que fournit le modèle : les noms, les nombres et les choix de la fiche. Ce que fournit un humain : la demande.

## Le témoin

Sans aucun modèle, `studio plan` puis `studio plan usine` donnent déjà, sur ces cinq demandes : 90, 90, 90, 91 et 90 sur 100. Un modèle doit donc rendre le jeu plus proche de l'idée **sans** faire baisser la note ; la note seule ne montre pas ce qu'il apporte. `apport` dit ce qu'il a changé, `fidele` ce que le jeu garde de l'idée.

Après les cinq, le chef ajoute une demande que personne n'a prévue.
