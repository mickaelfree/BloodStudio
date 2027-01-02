# Les joueurs d'hier dans le jeu de demain

```
build/studio sauve JEU                       garde dans saves/ ce qu'un joueur a gardé : v1.json, puis v2.json quand la forme change
build/studio sauve JEU riche --partie Riche  un exemple de plus, sous un nom
build/studio sauve verifie JEU               rejoue chaque exemple avec le code d'aujourd'hui : perdu, remis à zéro, changé de sens
build/studio sauve retour JEU [ANCIEN]       revenir en arrière : ce que l'ancien code ne saura pas lire
```

`--json` pour un programme. Sortie : 0 rien n'est perdu, 2 un joueur perdrait quelque chose. Le jeu est joué dans une copie ; rien n'est en ligne, aucune sauvegarde d'un vrai joueur n'est lue.

## Dans l'ordre

1. Avant de publier une version : `build/studio sauve JEU`, et garder `saves/` dans Git.
2. Changer le jeu.
3. `build/studio sauve verifie JEU`. Ce qui est « PERDU » se répare par une étape dans `code/server/SauvegardeEtapes.blood` (son entête montre comment), ou par une ligne de `Before` pour un simple nom.
4. Quand tout est vert : publier, puis `build/studio sauve JEU` garde l'exemple de la nouvelle version.

## Ce qui est comparé

Un faux joueur reçoit l'exemple, arrive, reste six secondes et part. Ce qui est gardé ensuite est comparé, valeur par valeur, à l'exemple et à ce qu'a un joueur tout neuf :

- le magasin de chaque kit (`StoreName`) : un autre nom est un magasin vide, tout y repart à zéro ;
- une valeur absente, plus petite, revenue à celle du départ, ou d'un autre genre ;
- une partie mise de côté par le kit (`KeptAside`), ou qu'aucun script ne nomme plus ;
- une valeur gardée sous une forme, alors que le jeu commence maintenant sous une autre ;
- une erreur de script que n'a pas un joueur neuf.

Une partie changée par une étape est « à relire », jamais « perdue » : l'étape a été voulue. Pour jeter exprès une partie, écrire une étape qui rend une table vide.

Le fichier : `de` la partie jouée, `magasins` le `StoreName` de chaque kit ce jour-là, `bouge` ce que le jeu d'alors changeait de lui-même entre deux visites (jamais compté comme une perte), `neuf` un joueur neuf ce jour-là, `garde` l'exemple. Un nom `"#5"` est le nombre 5. Le nom du joueur de la partie est remplacé par « Joueur ».

## Limites

- Un exemple gardé avant que `magasins` existe ne dit pas son `StoreName` : c'est « à relire », et le garder à nouveau suffit.
- Une sauvegarde de plus de 200 Ko est refusée, et dite. Un nombre qui n'en est pas un (NaN) est lu comme absent.
- Seulement les jeux qui ont le kit `sauvegarde`, et le premier joueur de la partie.
- Une valeur que le jeu ne regarde qu'au bout d'une minute, ou après un clic, n'est pas essayée.
- L'exemple ne vaut que ce que la partie a fait gagner. En garder plusieurs : débutant, riche, dernière zone.
- Un nombre qui change de sens sans baisser (des secondes devenues des minutes) n'est pas vu.
- Une partie encore nommée par un script, mais que le jeu ne lit plus et n'ouvrait qu'après un geste, n'est pas vue non plus.
