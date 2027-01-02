# Un jeu en un autre

```sh
build/studio variant --help                                    # une fiche d'exemple, avec tous les mots
build/studio variant games/Mine tests/variant/BatailleNavale.fiche games/BatailleNavale
build/studio variant games/Mine games/BatailleNavale           # après avoir changé games/BatailleNavale/studio.variant
build/studio variant prendre games/BatailleNavale tir games/Mine   # une seule pièce
```

La fiche d'une variante dit seulement ce qui change. Exemple : `tests/variant/BatailleNavale.fiche`, sur `RoyaumeMine.fiche`.

## Ce qui reste, ce qui change

| Reste | Change |
| --- | --- |
| prix, gains, coups, ordre des zones | noms, formes, couleurs |
| sauvegardes : ce qui a été acheté le reste | lumière, décors, couleurs du sol |
| la ville, le relief ou le terrain lisse du premier jeu | la carte entière, pour qui pilote ou tire |
| scripts du serveur, octet pour octet | gestes : piloter, viser, tirer |
| ce que le propriétaire a changé à la main | écrans, effets, sons, images, parties |

- **Les sauvegardes** rangent chaque chose sous son nom court d'origine. Dans la variante, la barque s'appelle donc encore `Rocher` dans les fichiers ; les joueurs lisent « Barque échouée ». Une monnaie, elle, change vraiment de nom. La première est rangée à sa place, pas sous son nom. Les autres sont suivies par une ligne `avant` : une sauvegarde du premier jeu s'ouvre dans la variante avec tout son argent. Pas l'inverse : le premier jeu ne sait pas lire le nouveau nom d'une deuxième monnaie.
- **Deux jeux à part.** Le premier est seulement lu. La variante garde une copie de sa fiche (`studio.premier`) et vit sans lui. Dans Roblox, deux jeux ont deux DataStore : lire l'ancienne sauvegarde dans le nouveau jeu demande qu'ils soient dans la même expérience.
- **Les kits.** `studio.kits` dit d'où vient chaque fichier : `studio add NOUVEAU --update` montre donc ce qui a été corrigé depuis, sans tout prendre pour un changement du propriétaire.
- **Refaire** garde les fichiers changés ou effacés (`kept`). `studio game` et `studio theme` refusent une variante : changer `studio.variant`, puis relancer.

## La carte

- **Une ville ou un relief** (`carte ville`, `monde.world`) : la variante a son propre `monde.world`, le même monde sous son nom. Avec `theme`, il prend les couleurs et la lumière du style (`teinte`, `ambiance`). Le changer, puis `studio variant PREMIER VARIANTE` : il reste. La réponse dit `proved_by: studio world` : c'est lui qui prouve la carte à pied.
- **Un terrain lisse** (`terrain vallee`) : la même terre, avec ce que le propriétaire y a tracé ; ses matières suivent le style. Le marcheur va de bloc en bloc sur la place du jeu, pas dans la terre autour.
- **Une carte simple** : refaite au style, comme avant.
- **Un engin, une arme ou un `terrain` de la variante** : il leur faut leur propre carte, celle du premier jeu ne suit pas ; `map_note` le dit.

## Mots

`nom`, `theme`, `engin`, `arme`, `vue`, `terrain`, `obstacle`, `consigne`, `dessin`, et `ANCIEN > NOUVEAU`. Chaque erreur donne sa ligne et une ligne juste.

Tout ce que la fiche nomme se change : monnaies, zones, objets, filons (`rare`), butins, ennemis, boss, coffres, arène, nuit, machines, étapes, circuits, parties, armes, adversaires, articles, œufs, animaux, gestes (`Éteindre > Colmater`) et leurs choses, outils et lieux. Si deux choses ont le même nom, mettre le mot de sa ligne devant : `rare Filon > Épave`, `chose Feu > Fuite`, `action Arroser > Pomper`. `Marchand > Comptoir` change ce que dit le marchand.

`vue dessus` ou `epaule` vont partout. `vue cote` va avec un obby sans zone : ses étapes deviennent des niveaux sur une seule ligne, en pixel art (`studio/niveau/README.md`).

`dessin` décrit une forme vue du dessus, une lettre par pixel : engin, obstacle ou objet que personne n'a prévu. `dessin tourelle` remplace le canon. 60 blocs au plus.

| Genre | `engin` et `arme` | `theme`, `vue`, noms |
| --- | --- | --- |
| simulateur, combat | oui ; un combat en engin veut une arme | oui |
| tycoon, obby, course | refusés | oui |

## Les gestes

- **Engin.** Le joystick de Roblox donne le cap et les gaz ; au clavier, W et S par crans, A et D de 15 degrés. Élan, et les obstacles arrêtent. Une vitesse achetée va au moteur, un saut acheté rend plus vif.
- **Arme.** Toucher une cible, ou Viser puis Tir. Le serveur décide : portée, rythme, obstacle sur la ligne, temps de vol. Un tir lointain compte double. Les kits `recolte` et `ennemis` ne changent pas : `Tir` prend la place de leur fonction `strike`.

## La réponse

`same` : scripts et modules identiques aux deux jeux. `not_renamed` : les noms du premier jeu qu'un joueur lit encore, chacun avec ses `fichier:ligne`. Ils viennent des fichiers, puis de la place construite : un nom que seule la place montre y est avec l'objet qui le porte. Vide : plus rien de l'ancien jeu ne se lit. Une ligne dont le nom est resté parce que la demande n'en parle pas y est aussi. `tuned` : réglages du propriétaire gardés. `unstyled` : écrans changés à la main, gardés sans le thème. `left_behind` : fichiers du premier jeu sans place ici. `map.walked` faux : le marcheur de la carte ne connaît pas ce genre (gestes, tycoon avec des zones) ; la regarder, rien ne la juge. `loop.alike` : part des gestes communs aux deux histoires, en pour cent. `map` : la carte relue et parcourue à pied.

## Prendre une pièce

`studio variant prendre JEU PIECE AUTRE` : `carte`, `lumiere`, `engin`, `tir`, `vue`, un kit de JEU, ou un de ses sons. Les parties d'AUTRE sont rejouées ; si une échoue, AUTRE redevient comme avant, au fichier près.

- `carte` : même genre et même nombre de zones. Les choses d'AUTRE gardent leur forme. Une ville ou un relief va aussi d'un simulateur à un combat. L'ancienne carte d'AUTRE s'en va en entier ; sa fiche dit la nouvelle, et le prochain `studio game AUTRE` la garde.
- `tir` change `RecolteSettings` : `studio game` ne remplira plus ce fichier tout seul.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `wish.blood` `names.blood` | lire la demande ; renommer sans perdre un nom court |
| `seen.blood` | ce qu'un joueur lit encore du premier jeu |
| `sprites.blood` | les dessins en lettres et leur bibliothèque |
| `carte.blood` | la carte où l'on navigue ; lire une carte qui existe |
| `sol.blood` | la ville, le relief ou le terrain du premier jeu sous le nouveau ; `studio/site` dessine le monde, pour `studio game` aussi |
| `engin.blood` `tir.blood` `vue.blood` | les trois pièces, écrites comme des kits |
| `plays.blood` | raconter les parties avec les nouveaux gestes, et les mesurer |
| `make.blood` `take.blood` `main.blood` | tous les fichiers ; une seule pièce ; la commande |

Essais : `make game-tools`, `bash tools/build-tools.sh theme variant`, puis `cd studio && blood test variant`.

`rename_tests.blood` prend chaque fiche de `tests/game` et change tous ses noms, deux fois.

## Limites

- `not_renamed` cherche les noms comme la fiche les écrit : ni pluriel, ni autre majuscule, ni image. Un nom d'un seul mot, seul dans une liste d'un script à soi, passe pour un nom de bloc.
- `studio renomme` change aussi les noms courts, donc ce que les sauvegardes lisent : une variante ne s'en sert pas.
- Essayé dans le simulateur, pas dans Roblox. À y regarder d'abord : le joystick, un personnage déplacé par son propre script, et ce que voit un deuxième joueur.
- Les dessins sont des blocs. Les planches de `studio pixel` demandent des images envoyées à Roblox.
- La bande-annonce d'une variante avec la pièce `vue` se filme du dessus, à la hauteur de `VueSettings`. Pour changer : `vue`, `hauteur`, `distance` dans `videos/Trailer.video`.
- Un kit ajouté à la main peut poser son bouton sous Viser ou Tir : lancer `studio ux`. Avec le kit `menu`, non.
