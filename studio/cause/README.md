# cause : d'une partie qui échoue à la ligne en cause

```sh
bash tools/build-tools.sh vm cause
studio cause JEU                 # la première partie de play/ qui échoue
studio cause JEU PARTIE          # celle-là, ou un fichier .play
studio cause JEU PARTIE --json
```

Moins de quarante lignes. Le jeu n'est pas modifié. Mêmes fichiers, même réponse. Pour un script Blood comme pour le Luau d'un jeu reçu.

## Comment

1. La partie est jouée jusqu'au premier raté : contrôle, erreur, promesse cassée, action impossible.
2. Elle est rejouée avec son histoire (`studio/vm/arret`) : qui a écrit la valeur en dernier, quand, depuis quelle action, et quelles lignes ont tourné.
3. Chaque ligne qui a tourné est changée seule, dans le programme et jamais dans le jeu : un signe retourné (`<`, `==`, `+`, `&&`, `true`…), ou la réponse d'une condition. La partie est rejouée à chaque fois, un dixième de seconde.
4. La ligne qui fait passer **toutes** les parties est en cause. S'il y en a plusieurs, elles sont toutes données, la plus proche d'abord. S'il n'y en a aucune, la réponse le dit : la cause n'est pas prouvée.

Les noms et la distance ne servent qu'à l'ordre des essais, jamais à accuser.
