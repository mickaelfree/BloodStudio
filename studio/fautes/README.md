# Les fautes plantées : les parties d'un jeu voient-elles ce qui casse ?

```
studio fautes JEU [N] [--graine G]     N fautes (120), une par copie ; le jeu n'est jamais écrit
  --json                               tout, faute par faute
  --parties DOSSIER                    écrit les parties prouvées, dans un dossier neuf
  --sans-parties                       compte seulement, sans chercher de partie
```

Code 0 : le travail est fait, quel que soit le compte. Code 2 : refus, `{"ok":false,"error":"…"}` : pas un jeu, aucune partie, ou une partie qui échoue déjà. Même jeu, même graine : mêmes octets.

## Une faute

Un seul mot change dans `code/server` ou `code/client` : `<` `>=`, `>` `<=`, `==` `!=`, `+` `-`, `+=` `-=`, `&&` `||`, `true` `false`. Les textes, les commentaires et les types n'en reçoivent pas.

| État | Sens | Compte dans le % |
| --- | --- | --- |
| vue | une partie échoue, ou le jeu s'arrête | oui |
| manquée | l'instruction est jouée, toutes les parties passent | oui |
| jamais jouée | aucune partie ne passe par cette instruction | non |
| illisible | ce n'est plus un script | non |

« Jouée » est mesuré instruction par instruction : une copie du jeu reçoit une fonction vide avant chaque instruction, et `studio play --count` nomme celles qui ont tourné. Un script qui refuse ces sondes est compté comme joué, et nommé dans la réponse. Dans une condition, la sonde dit que l'instruction est jouée, pas que chaque moitié d'un `&&` l'est.

## Les trois premières

Une faute manquée n'est pas toujours un défaut : certaines ne changent rien pour un joueur. Le tri le prouve au lieu de le deviner.

1. Chaque partie du jeu donne jusqu'à onze autres histoires : regarder plus souvent, partir et revenir, refaire les clics, sans argent offert, avec un de moins que le prix, à deux, douze clics au même instant, sauvegarde en panne, mourir, un client qui ment, attendre le lendemain.
2. Pour chaque faute manquée du serveur, celles qui passent par elle sont jouées, douze au plus. Une réponse change : argent, texte, vitesse, saut, journal. Elle devient un contrôle.
3. La partie est gardée si elle **passe sur le jeu et échoue avec la faute**, puis raccourcie. Une partie d'une journée n'est pas raccourcie.

Ordre : ce qu'une partie prouve, d'abord achat, argent, sauvegarde et demandes des clients ; puis le reste. `[visible]` : quelque chose a changé à l'écran ou dans le journal, sans contrôle. `kit NOM tel quel` : ce script n'a pas été changé, et le kit a ses propres épreuves dans `kits/tests`.

## Mesures

Jeux faits par les fiches de `tests/game`, graine 1, quatre cœurs :

| Jeu | Fautes | Vues | Manquées | Jamais jouées | Vues parmi les jouées |
| --- | --- | --- | --- | --- | --- |
| RoyaumeMine | 120 | 33 | 48 | 39 | 40 % |
| ArenaQuest | 60 | 20 | 32 | 8 | 38 % |
| TurboRun | 60 | 14 | 27 | 19 | 34 % |
| CandyFactory | 60 | 9 | 28 | 23 | 24 % |
| SkyJump | 60 | 9 | 34 | 17 | 20 % |
| CoinRush | 10 | 5 | 5 | 0 | 50 % |

RoyaumeMine : 16 s avec `--sans-parties`, environ une minute sinon. Une faute qui tourne sans fin coûte vingt secondes.

## Limites

- Les fautes de l'écran (`code/client`) sont comptées, mais aucune partie n'est cherchée pour elles.
- `code/shared` (réglages) et les scripts Luau de `src/` n'en reçoivent pas.
- Une manquée sans partie prouvée peut être sans effet, ou demander un geste que les onze histoires n'ont pas : deux serveurs, un réglage différent.
- Le sujet d'une faute se lit dans les mots de sa fonction. C'est un tri, pas une preuve.
